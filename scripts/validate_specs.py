#!/usr/bin/env python3
"""Validate recovered class specs against the existing script skeletons.

Two independent checks, so the extractor is falsifiable rather than trusted:

1. Count parity - the skeleton's "TODO: unported N method handler(s) and M
   local(s)" comment records what a previous session measured. The recovered
   numbers must match. A mismatch means the extractor or the factory range is
   wrong.

2. Member parity - the skeleton body already lists AddMember(...) rows that are
   considered correct (they came from the same binary). The recovered member
   ids and defaults must match them row for row, in order.

Also reports a body-size histogram so porting effort can be planned instead of
guessed.
"""

import glob
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SCRIPTS = os.path.join(ROOT, "TOD1", "scripts")
SPECS = "/tmp/opencode/specs"

TODO_RE = re.compile(r"unported (\d+) method handler\(s\) and (\d+) local")
MEMBER_RE = re.compile(
    r"AddMember\(\s*(0x[0-9a-fA-F]+)\s*,\s*(nullptr|\(char\*\)\"([^\"]*)\")"
)


def skeleton(path):
    text = open(path, encoding="utf-8", errors="replace").read()
    todo = TODO_RE.search(text)
    expected = (int(todo.group(1)), int(todo.group(2))) if todo else None
    members = []
    for m in MEMBER_RE.finditer(text):
        mid = int(m.group(1), 16)
        default = None if m.group(2) == "nullptr" else m.group(3)
        members.append((mid, default))
    return todo, expected, members


def body_sizes(name):
    path = os.path.join(SPECS, name + ".asm")
    if not os.path.exists(path):
        return []
    sizes, cur = [], None
    for line in open(path, encoding="utf-8", errors="replace"):
        if line.startswith("====="):
            if cur is not None:
                sizes.append(cur)
            cur = 0
        elif cur is not None and line.strip():
            cur += 1
    if cur is not None:
        sizes.append(cur)
    return sizes


def main():
    names = sorted(os.path.basename(p)[:-5] for p in glob.glob(os.path.join(SPECS, "*.json")))
    ok = True
    for name in names:
        spec = json.load(open(os.path.join(SPECS, name + ".json")))
        skel_path = os.path.join(SCRIPTS, name + ".h")
        print(f"\n=== {name}")

        if not os.path.exists(skel_path):
            print("  no skeleton on disk - skip parity checks")
            continue

        todo, expected, skel_members = skeleton(skel_path)
        counts = spec["counts"]

        if expected:
            got = (counts["methods"], counts["locals"])
            status = "OK" if got == expected else "MISMATCH"
            if got != expected:
                ok = False
            print(f"  counts: skeleton TODO {expected} vs recovered {got} -> {status}")
        elif todo is None:
            print(f"  counts: no TODO marker; recovered {counts}")

        # Member parity
        rec = [(m["id"], m["default"]) for m in spec["members"]]
        if len(rec) != len(skel_members):
            print(f"  members: COUNT MISMATCH skeleton={len(skel_members)} recovered={len(rec)}")
            ok = False
        else:
            diffs = [(i, s, r) for i, (s, r) in enumerate(zip(skel_members, rec)) if s != r]
            if diffs:
                ok = False
                print(f"  members: {len(diffs)} differing row(s), first 3:")
                for i, s, r in diffs[:3]:
                    print(f"    row {i}: skeleton 0x{s[0]:x}/{s[1]!r}  recovered 0x{r[0]:x}/{r[1]!r}")
            else:
                print(f"  members: all {len(rec)} rows match skeleton exactly")

        sizes = body_sizes(name)
        if sizes:
            tiny = sum(1 for s in sizes if s <= 8)
            small = sum(1 for s in sizes if 9 <= s <= 40)
            big = sum(1 for s in sizes if s > 40)
            print(f"  bodies: {len(sizes)} total, {tiny} tiny(<=8), {small} small(9-40), "
                  f"{big} large(>40), max {max(sizes)} insns")

    print("\nVALIDATION:", "PASS" if ok else "FAIL")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
