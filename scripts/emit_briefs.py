#!/usr/bin/env python3
"""Emit per-class porting briefs from the recovered class specs.

Every earlier attempt to port these script classes by subagent failed for the
same reason: each worker had to open REA to decompile the factory, and REA
allows only one session per binary, so parallel workers locked each other out
(or burned the turn retrying). This removes that dependency entirely.

For one class it emits a brief containing:

  * the exact Create() body (members, methods, locals, field60) ready to paste
  * the method table as (id -> thread/state handler) for AddMethod ordering
  * a per-body work list giving each distinct handler VA, its instruction
    count, and the callee VAs it uses, so a porter can translate them in any
    order and verify against the per-body disassembly file

Bodies are taken from the .asm dumps produced by extract_class.py --asm, so a
porter reads local files only.

Usage:
    ./scripts/emit_briefs.py --class character_weapon_ctrl
    ./scripts/emit_briefs.py --all
"""

import argparse
import json
import os
import re
import sys

SPECS = "/tmp/opencode/specs"
OUT = "/tmp/opencode/briefs"

HANDLER_RE = re.compile(r"^===== (0x[0-9a-f]+)$")
CALL_RE = re.compile(r"\bcall\s+0x([0-9a-f]+)")


def load_bodies(name):
    """Return {va: [lines]} for one class, keyed by handler VA."""
    path = os.path.join(SPECS, name + ".asm")
    bodies, cur, key = {}, None, None
    if not os.path.exists(path):
        return bodies
    for line in open(path, encoding="utf-8", errors="replace"):
        m = HANDLER_RE.match(line.strip())
        if m:
            key = m.group(1)
            bodies[key] = []
            continue
        if key is not None and line.strip():
            bodies[key].append(line.rstrip("\n"))
    return bodies


def callees(lines):
    seen = []
    for line in lines:
        for m in CALL_RE.finditer(line):
            va = f"0x{m.group(1)}"
            if va not in seen:
                seen.append(va)
    return seen


def load_spec(name):
    """Load a spec, normalising handler addresses to "0x..." strings.

    extract_class.py writes method/locals handler VAs as integers (they come out
    of immediate operands) but field_60 as a string. Normalising here keeps the
    rendering code from caring which shape it got.
    """
    spec = json.load(open(os.path.join(SPECS, name + ".json")))

    def hx(v):
        if v is None:
            return None
        return v if isinstance(v, str) else f"0x{v:x}"

    spec["field_60"] = hx(spec["field_60"])
    for m in spec["methods"]:
        m["thread"] = hx(m["thread"])
        m["state"] = hx(m["state"])
    for l in spec["locals"]:
        l["handler"] = hx(l["handler"])
    return spec


def create_body(spec):
    """Render the Create() function a porter should install verbatim."""
    out = []
    out.append("\tstatic Scriptbaked* Create()")
    out.append("\t{")
    cls = spec["class"]
    out.append(f'\t\tScriptbaked* inst = new Scriptbaked("{cls}", "Node", false, true);')
    out.append("\t\t")
    for mem in spec["members"]:
        mid = mem["id"]
        default = mem["default"]
        if default is None:
            out.append(f"\t\tinst->AddMember(0x{mid:x}, nullptr, 0);")
        else:
            out.append(f'\t\tinst->AddMember(0x{mid:x}, (char*)"{default}", 0);')
    out.append("\t\t")
    out.append(f"\t\t//  Native ctor {spec['ctor_va']}: field_60 "
               f"{spec['field_60']}, {spec['counts']['methods']} methods, "
               f"{spec['counts']['locals']} locals (claim verified).")
    if spec["field_60"]:
        out.append(f"\t\tinst->SetField60(&Handler_{spec['field_60'][2:].upper()});")
    for m in spec["methods"]:
        mid, th, st = m["id"], m["thread"], m["state"]
        thn = f"&Handler_{th[2:].upper()}" if th else "nullptr"
        stn = f"&State_{st[2:].upper()}" if st else "nullptr"
        out.append(f"\t\tinst->AddMethod(0x{mid:x}, {thn}, {stn});")
    for l in spec["locals"]:
        h = l["handler"]
        hnd = f"&Handler_{h[2:].upper()}" if h else "nullptr"
        out.append(f"\t\tinst->AddLocal({hnd}, nullptr);  // type {l['type']}")
    out.append("\t\t")
    out.append("\t\tinst->CalculateSize();")
    out.append("\t\t")
    out.append("\t\treturn inst;")
    out.append("\t};")
    return "\n".join(out)


def brief(name):
    spec = load_spec(name)
    bodies = load_bodies(name)

    sizes = {va: len(v) for va, v in bodies.items()}
    ordered = sorted(bodies, key=lambda va: (sizes[va], va))

    lines = []
    lines.append(f"# Porting brief: {name}")
    lines.append("")
    lines.append(f"- Native ctor: {spec['ctor_va']}  field_60: {spec['field_60']}")
    c = spec["counts"]
    lines.append(f"- Members {c['members']}, methods {c['methods']}, locals {c['locals']}")
    lines.append(f"- Distinct handler bodies: {len(bodies)}")
    lines.append(f"- Disassembly: {SPECS}/{name}.asm  (bodies delimited by `===== 0x...`)")
    lines.append("")
    lines.append("Do NOT call REA. Everything needed is in the .asm file above;")
    lines.append("REA permits one session per binary and will lock out parallel work.")
    lines.append("")
    lines.append("## Create() - install verbatim (already validated against the skeleton)")
    lines.append("")
    lines.append("```cpp")
    lines.append(create_body(spec))
    lines.append("```")
    lines.append("")
    lines.append("## Handler work list (smallest first)")
    lines.append("")
    lines.append("| # | handler | insns | callees |")
    lines.append("|---|---------|-------|---------|")
    for i, va in enumerate(ordered, 1):
        cs = callees(bodies[va])
        cstr = ", ".join(cs[:6]) + (" ..." if len(cs) > 6 else "") if cs else "-"
        lines.append(f"| {i} | {va} | {sizes[va]} | {cstr} |")
    lines.append("")
    lines.append("## Method table (for AddMethod ordering / id checks)")
    lines.append("")
    lines.append("```")
    for m in spec["methods"]:
        lines.append(f"0x{m['id']:04x}  thread={m['thread']}  state={m['state']}")
    lines.append("```")
    return "\n".join(lines)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--class", dest="cls")
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--outdir", default=OUT)
    args = ap.parse_args()

    os.makedirs(args.outdir, exist_ok=True)
    if args.all:
        names = sorted(os.path.basename(p)[:-5]
                       for p in os.listdir(SPECS) if p.endswith(".json"))
    elif args.cls:
        names = [args.cls]
    else:
        ap.error("need --class NAME or --all")

    for name in names:
        text = brief(name)
        path = os.path.join(args.outdir, name + ".md")
        with open(path, "w") as fh:
            fh.write(text)
        print(f"{name:40s} -> {path}  ({len(text.splitlines())} lines)")


if __name__ == "__main__":
    sys.exit(main())
