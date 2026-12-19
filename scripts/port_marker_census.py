#!/usr/bin/env python3
"""Classify port/stub markers in the TOD1 sources.

The repository's p0_census.py checks script headers for stub bodies and TODO
markers. This census is broader: it lists every file whose comments mention a
port or stub marker and separates files that still describe open work
("not ported", "unported", "LEFT OPEN") from files that only document a
deliberate deviation or a verified native no-op.

Exit code is 0 when no open marker remains, 1 otherwise, so it can be used as
a checklist gate while the remaining ports are completed.
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SOURCE_DIR = ROOT / "TOD1"
SUFFIXES = (".h", ".cpp")

MARKERS = {
    "todo": re.compile(r"\bTODO\b", re.IGNORECASE),
    "not_ported": re.compile(r"\bnot ported\b", re.IGNORECASE),
    "unported": re.compile(r"\bunported\b", re.IGNORECASE),
    "left_open": re.compile(r"\bLEFT OPEN\b", re.IGNORECASE),
    "stub": re.compile(r"\bstub(?:bed)?\b", re.IGNORECASE),
    "deviation": re.compile(r"\bDEVIATION\b", re.IGNORECASE),
    "documented_noop": re.compile(r"\bdocumented no-op\b", re.IGNORECASE),
}
OPEN_MARKERS = ("not_ported", "unported", "left_open")
#  A marker is BLOCKED when its own comment records that the native body
#  cannot be recovered statically (SecuROM VM thunk, stripped copy-protection
#  section, or an explicitly unreconstructable import).
BLOCKER_PHRASES = (
    "not recoverable",
    "cannot be reconstructed",
    "does not decode",
    "do not decode",
    "encrypted vm",
)


def comment_block(lines: list[str], number: int) -> str:
    """Contiguous comment/blank block around a 1-based line number."""
    index = number - 1
    first = last = index

    def is_comment(k: int) -> bool:
        stripped = lines[k].strip()
        return stripped.startswith("//") or not stripped

    while first > 0 and is_comment(first - 1):
        first -= 1
    while last + 1 < len(lines) and is_comment(last + 1):
        last += 1
    return "\n".join(lines[first:last + 1]).lower()


def files() -> list[Path]:
    return sorted(p for p in SOURCE_DIR.rglob("*") if p.suffix in SUFFIXES)


def main() -> int:
    counts = {name: 0 for name in MARKERS}
    marker_totals = {"open": 0, "blocked": 0, "guard": 0}
    open_files: list[tuple[Path, list[str], list[str]]] = []
    blocked_files: list[tuple[Path, list[str], list[str]]] = []
    documented_files: list[tuple[Path, list[str], list[str]]] = []

    for path in files():
        try:
            text = path.read_text(errors="replace")
        except OSError:
            continue
        lines = text.splitlines()
        found = [name for name, pattern in MARKERS.items() if pattern.search(text)]
        if not found:
            continue
        for name in found:
            counts[name] += 1
        #  Keep the first matching lines of each open marker so the report
        #  itself carries the native address / reason for the next port.
        context: list[str] = []
        if any(name in OPEN_MARKERS for name in found):
            for number, line in enumerate(lines, 1):
                if len(context) >= 3:
                    break
                if any(MARKERS[name].search(line) for name in OPEN_MARKERS):
                    context.append(f"      {number}: {line.strip()[:150]}")
        entry = (path.relative_to(ROOT), found, context)
        if any(name in OPEN_MARKERS for name in found):
            #  Check every open-marker line: a marker that documents a
            #  defensive "Port guard" is already resolved; otherwise the file
            #  is BLOCKED only when the marker is explained by unrecoverable
            #  native code.
            is_open = False
            is_blocked = False
            for number, line in enumerate(lines, 1):
                if not any(MARKERS[name].search(line) for name in OPEN_MARKERS):
                    continue
                if "port guard" in line.lower():
                    marker_totals["guard"] += 1
                    continue
                window = comment_block(lines, number)
                if any(phrase in window for phrase in BLOCKER_PHRASES):
                    is_blocked = True
                    marker_totals["blocked"] += 1
                else:
                    is_open = True
                    marker_totals["open"] += 1
                    break
            if is_open:
                open_files.append(entry)
            elif is_blocked:
                blocked_files.append(entry)
            else:
                documented_files.append(entry)
        else:
            documented_files.append(entry)

    print(f"scanned {len(files())} source files under {SOURCE_DIR.relative_to(ROOT)}")
    print("marker files:", ", ".join(f"{name}={count}" for name, count in counts.items() if count))
    print(f"open-marker instances: {marker_totals['open']} "
          f"(guards resolved: {marker_totals['guard']}, blocked: {marker_totals['blocked']})")
    print(f"open-marker files: {len(open_files)}")
    print(f"blocked (unrecoverable native body) files: {len(blocked_files)}")
    print(f"documented-only files: {len(documented_files)}")

    print("\nOPEN (needs a port or a verified correction):")
    for path, found, context in open_files:
        print(f"  {path}: {', '.join(found)}")
        for line in context:
            print(line)

    print("\nBLOCKED (marker checked: native body not statically recoverable):")
    for path, found, context in blocked_files:
        print(f"  {path}: {', '.join(found)}")
        for line in context:
            print(line)

    print("\nDOCUMENTED (deviation or verified native no-op):")
    for path, found, _context in documented_files:
        print(f"  {path}: {', '.join(found)}")

    return 1 if open_files else 0


if __name__ == "__main__":
    sys.exit(main())
