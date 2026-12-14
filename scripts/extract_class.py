#!/usr/bin/env python3
"""Recover a TOD script class's registration table from TOD-GOG.exe.

A script class (e.g. character_weapon_ctrl) is a Scriptbaked instance built by
a native factory function that calls AddMember / AddMethod / AddLocal and ends
with CalculateSize. Those calls carry the exact property ids, method ids and
handler addresses the engine dispatches on, so the factory is the single
authoritative source for a class's shape.

This tool parses one factory and emits:
  * members: (property id, default string or None)
  * methods: (method id, thread handler VA, state handler VA)
  * locals:  (handler VA or None, type)
  * field_60: the per-class entry handler stored at object offset 0x60
  * the deduplicated set of handler body addresses to port

The registration calls are distinguished by their callee:
  AddMember @0x48AF10 (id, string, flags)
  AddMethod @0x48A690 (id, thread, state)
  AddLocal  @0x48A700 (handler, type)

x86 instructions are variable length, so all traversal is done over the sorted
address list returned by parse(); never incremented by one.

Usage:
    ./scripts/extract_class.py --ctor 0x5EA5B0
    ./scripts/extract_class.py --name character_weapon_ctrl --push 0x61CF6B
    ./scripts/extract_class.py --all --outdir /tmp/opencode/specs
"""

import argparse
import bisect
import json
import os
import re
import subprocess
import sys

EXE = "TOD-GOG.exe"
DIS_CACHE = "/tmp/opencode/tod.dis"

TEXT_LO, TEXT_HI = 0x401000, 0x9B1394
RDATA_LO, RDATA_HI = 0x9B3000, 0xA08000

# Name-string push VA inside each factory (established from earlier sessions).
CLASSES = {
    "character_action_ctrl": 0x50A79B,
    "character_weapon_ctrl": 0x61CF6B,
    "character_Combat_Move_ctrl": 0x53E54B,
    "character_combat_ctrl": 0x5228DB,
    "character_placeholder": 0x5AA9EB,
    "character_Take_A_Hit_Move_ctrl": 0x60B56B,
    "character_sound_ctrl": 0x5EEE7B,
    "character_Inside_vehicle_Move_ctrl": 0x558DEB,
    "character_special_Move_ctrl": 0x5FBC7B,
    "character_health_bar": 0x543ACB,
}

INSN_RE = re.compile(r"^\s*([0-9a-f]+):\t([0-9a-f ]+)\t(\S+)\s*(.*)$")
IMM_RE = re.compile(r"^\$0x([0-9a-f]+)$", re.I)
ABS_RE = re.compile(r"^0x([0-9a-f]+)$", re.I)

ADDRS = []  # sorted instruction addresses


def load_text():
    if not os.path.exists(DIS_CACHE):
        with open(DIS_CACHE, "wb") as fh:
            subprocess.run(["objdump", "-d", EXE], stdout=fh, check=True)
    with open(DIS_CACHE, encoding="utf-8", errors="replace") as fh:
        return fh.read()


def parse(text):
    global ADDRS, FUNCS
    insns = {}
    for line in text.splitlines():
        m = INSN_RE.match(line)
        if not m:
            continue
        insns[int(m.group(1), 16)] = (m.group(3), m.group(4).strip())
    ADDRS = sorted(insns)
    FUNCS = build_function_index(insns, ADDRS)
    return insns


def addr_range(lo, hi):
    i = bisect.bisect_left(ADDRS, lo)
    while i < len(ADDRS) and ADDRS[i] <= hi:
        yield ADDRS[i]
        i += 1


def read_cstring(va):
    """Read a NUL-terminated string at a VA (file offset == VA - 0x400000)."""
    if va is None or not (RDATA_LO <= va < RDATA_HI):
        return None
    with open(EXE, "rb") as fh:
        fh.seek(va - 0x400000)
        raw = fh.read(96)
    s = raw.split(b"\x00", 1)[0]
    try:
        return s.decode("ascii")
    except UnicodeDecodeError:
        return None


def build_function_index(insns, addrs):
    """Map every instruction address to the start of its containing function.

    Functions are delimited by runs of 0xCC (int3) padding, which is how MSVC
    separates them here. This is exact and cheap compared with guessing a
    prologue pattern, and it is what makes ctor lookup unambiguous when many
    factories share the same init-guard sentinel sequence.
    """
    owner = {}
    start = None
    prev = None
    for addr in addrs:
        if insns[addr][0] == "int3":
            start = None
            prev = addr
            continue
        if start is None:
            start = addr
        owner[addr] = start
        prev = addr
    return owner


FUNCS = {}


def find_ctor(insns, push_va):
    """Start of the function containing the name-string push."""
    return FUNCS[push_va]


def ctor_end(insns, start, limit=0x4000):
    """Last instruction of the function containing start (exact via index)."""
    for addr in reversed(list(addr_range(start, start + limit))):
        if FUNCS.get(addr) == start:
            return addr
    return start + limit


def decode_call_args(insns, call_va, max_args=4):
    """Collect immediate args pushed for the cdecl call at call_va.

    cdecl pushes right-to-left, so the push closest to the call is argument 0.
    Walking addresses downwards therefore yields args already in call order.
    A non-immediate push yields None, unless a preceding `mov $imm,%reg`
    supplied it.
    """
    pushed = []
    for addr in reversed(list(addr_range(call_va - 0x30, call_va - 1))):
        if len(pushed) >= max_args:
            break
        mnem, ops = insns[addr]
        if mnem == "push":
            imm = IMM_RE.match(ops)
            pushed.append(int(imm.group(1), 16) if imm else None)
            continue
        if mnem.startswith("mov") and pushed and pushed[-1] is None and "," in ops:
            imm = IMM_RE.match(ops.split(",")[0].strip())
            if imm:
                pushed[-1] = int(imm.group(1), 16)
            continue
        if mnem in ("call", "pop"):
            break
        if mnem == "lea":
            continue
    return pushed


def extract(insns, ctor_va):
    end = ctor_end(insns, ctor_va)
    members, methods, locals_, field60 = [], [], [], None

    for addr in addr_range(ctor_va, end):
        mnem, ops = insns[addr]

        if mnem.startswith("mov") and "0x60(" in ops and "," in ops:
            imm = IMM_RE.match(ops.split(",")[0].strip())
            if imm:
                field60 = int(imm.group(1), 16)

        if mnem != "call":
            continue
        t = ABS_RE.match(ops.strip())
        if not t:
            continue
        target = int(t.group(1), 16)
        if target not in (0x48AF10, 0x48A690, 0x48A700):
            continue

        a = decode_call_args(insns, addr)  # call order: a[0] = first argument
        n = len(a)
        if target == 0x48AF10 and n >= 3:
            members.append({"id": a[0], "default": read_cstring(a[1])})
        elif target == 0x48A690 and n >= 3:
            methods.append({"id": a[0], "thread": a[1], "state": a[2]})
        elif target == 0x48A700 and n >= 2:
            locals_.append({"handler": a[0], "type": a[1]})

    bodies = sorted({m["thread"] for m in methods} | {m["state"] for m in methods}
                    | {l["handler"] for l in locals_ if l["handler"]})
    if field60 is not None:
        bodies = sorted(set(bodies) | {field60})

    return {
        "ctor_va": f"0x{ctor_va:x}",
        "ctor_end": f"0x{end:x}",
        "field_60": f"0x{field60:x}" if field60 else None,
        "members": members,
        "methods": methods,
        "locals": locals_,
        "handler_bodies": [f"0x{b:x}" for b in bodies],
        "counts": {"members": len(members), "methods": len(methods), "locals": len(locals_)},
    }


def body_asm(insns, start, limit=0x3000):
    end = ctor_end(insns, start, limit)
    return "\n".join(f"  {a:08x}  {insns[a][0]:7s} {insns[a][1]}"
                     for a in addr_range(start, end))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--ctor", help="factory VA, e.g. 0x5EA5B0")
    ap.add_argument("--name")
    ap.add_argument("--push")
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--outdir", default="/tmp/opencode/specs")
    ap.add_argument("--asm", action="store_true", help="also dump handler bodies")
    args = ap.parse_args()

    os.makedirs(args.outdir, exist_ok=True)
    insns = parse(load_text())

    if args.ctor:
        targets = [(args.name or "class", int(args.ctor, 16), True)]
    elif args.name and args.push:
        targets = [(args.name, int(args.push, 16), False)]
    elif args.all:
        targets = [(n, p, False) for n, p in CLASSES.items()]
    else:
        ap.error("need --ctor, --name/--push, or --all")

    for name, va, is_ctor in targets:
        ctor = va if is_ctor else find_ctor(insns, va)
        spec = extract(insns, ctor)
        spec["class"] = name
        with open(os.path.join(args.outdir, name + ".json"), "w") as fh:
            json.dump(spec, fh, indent=2)
        if args.asm:
            chunks = [f"===== {b}\n" + body_asm(insns, int(b, 16))
                      for b in spec["handler_bodies"]]
            with open(os.path.join(args.outdir, name + ".asm"), "w") as fh:
                fh.write("\n\n".join(chunks))
        c = spec["counts"]
        print(f"{name:40s} ctor={spec['ctor_va']} field60={spec['field_60']} "
              f"members={c['members']:3d} methods={c['methods']:3d} locals={c['locals']:3d}")


if __name__ == "__main__":
    sys.exit(main())
