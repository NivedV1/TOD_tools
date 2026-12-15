#!/usr/bin/env python3
"""P0 stub census for TOD_tools script ports.

Reports, per TOD1/scripts/*.h script header file:
  stubs  - bodies that are only `...->DecreaseStateMessageCount();`
           (State_* tails, `thread` or `t` parameter), or Proc_*
           pop-frame bodies that only `...->PopFromCallstack();`
  todo   - lingering "TODO: unported" marker comments
  dupes  - duplicate method definitions (a splice failure mode we hit once)

Exit status is 0 when a file is clean, 1 if anything remains, so it can be
used as a gate in CI or before a commit.
"""

import glob
import os
import re
import sys

SCRIPTS = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "TOD1", "scripts")

STUB_RE = re.compile(
    r"static void ((?:State|Proc)_[0-9A-F]+)\(ScriptThread\* (?:thread|t), void\*\)\s*"
    r"\{\s*(?:Trace\([^;]*\);\s*)?(?:thread|t)->DecreaseStateMessageCount\(\);\s*\}",
    re.S,
)
# Pop-frame stub shape used by character_sentry_ai.h Proc_* handlers:
# a lone Trace plus `if (t) t->PopFromCallstack();` (or the thread-
# named equivalent), with no state switch at all.
POP_RE = re.compile(
    r"static void (Proc_[0-9A-F]+)\(ScriptThread\* (?:thread|t)\)\s*"
    r"\{\s*(?:Trace\([^;]*\);\s*)?(?:if\s*\(\s*(?:thread|t)\s*\)\s*)?"
    r"(?:thread|t)->PopFromCallstack\(\);\s*\}",
    re.S,
)
TODO_RE = re.compile(r"TODO: unported")
DEF_RE = re.compile(r"^\tstatic [\w:<>\*&\s]+?\b(\w+)\(([^)]*)\)", re.M)


FAITHFUL_RE = re.compile(r"Verified faithful")


def census(path):
    text = open(path, encoding="utf-8", errors="replace").read()
    stubs = []
    for m in list(STUB_RE.finditer(text)) + list(POP_RE.finditer(text)):
        # A Decrease-only body is not a stub when its purpose comment
        # documents it as verified faithful (native body really is just
        # the tail-call into DecreaseStateMessageCount, e.g.
        # character_sentry_draw State_5EA570/80/90). Look back over the
        # contiguous comment block immediately above the definition.
        # text[:m.start()] ends mid-line (the tab before "static");
        # drop that partial line, then walk the comment block above.
        lines = text[: m.start()].splitlines()
        if lines:
            lines.pop()
        block = []
        for line in reversed(lines):
            if line.lstrip().startswith("//"):
                block.append(line)
            else:
                break
        if FAITHFUL_RE.search("\n".join(block)):
            continue
        stubs.append(m.group(1))
    stubs = sorted(set(stubs))
    todos = len(TODO_RE.findall(text))
    # Key dupes on name + normalized parameter list so legal
    # overloads (e.g. ParamFloat(uint32_t*, int) vs
    # ParamFloat(Node*, int)) are not false positives.
    seen, dupes = set(), set()
    for name, params in DEF_RE.findall(text):
        key = (name, re.sub(r"\s+", "", params))
        if key in seen:
            dupes.add(name)
        seen.add(key)
    return stubs, todos, sorted(dupes)


def main():
    files = sorted(glob.glob(os.path.join(SCRIPTS, "*.h")))
    dirty = 0
    total_stubs = 0
    for path in files:
        stubs, todos, dupes = census(path)
        if not (stubs or todos or dupes):
            continue
        dirty += 1
        total_stubs += len(stubs)
        base = os.path.basename(path)
        print(f"{base:45s} stubs={len(stubs):4d} todo={todos:3d} dupes={len(dupes):3d}")
        for name in stubs:
            print(f"    stub {name}")
        for name in dupes:
            print(f"    DUP  {name}")

    print(f"\n{len(files)} script headers censused; {dirty} not clean; {total_stubs} stub bodies")
    if dirty:
        print("P0 NOT complete")
        return 1
    print("P0 script ports complete: no stubs, no TODO markers, no duplicate definitions")
    return 0


if __name__ == "__main__":
    sys.exit(main())
