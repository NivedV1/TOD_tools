# UI/UX RULE — RESPECT THE ORIGINAL KAPOW EDITOR DESIGN

**Status:** AUTHORITATIVE. Binding on Sonnet, Gemini, and Opus.
**Established:** 2026-06-24 (Sandy directive)
**Cross-ref:** `docs/EDITOR_PRINCIPLES.md`, `reference_marner_architecture_pdf` memory

---

## §1 THE GOLDEN RULE — ORIGINAL DESIGN FIDELITY

The goal of the Kapow Systems 3D Engine project is to **faithfully
recreate the original 2005 KapowSystems editor**, NOT to invent a new
editor. Every UI/UX decision must preserve the original look, layout,
and behavior as the baseline.

You may NOT:
- Invent new panel layouts, menus, dialogs, or window arrangements
  that don't exist in the original.
- Move, hide, or restructure panels in ways the original didn't.
- Replace original UI patterns with "modern" alternatives just because
  they feel cleaner.
- Add functionality outside the original's scope without flagging it
  as an explicit, optional extension.

You MAY:
- Apply a **darker color theme** (Sandy-approved 2026-06-24).
- Add HiDPI scaling and modern font rendering for legibility.
- Fix bugs in the original behavior (where the original was broken).
- Add new functionality ONLY behind a clearly marked "Kapow 2026" menu
  or toggle, NEVER replacing original menus/panels.

---

## §2 CANONICAL EDITOR LAYOUT (per Marner slide 6 / EDITOR_PRINCIPLES.md)

The 2005 editor has a fixed layout that MUST be preserved:

```
┌────────────────────────────────────────────────────┬─────────────┐
│ Menu bar: File / Edit / View / Tools / Functions / Help          │
├──────────────────────────────────────────────────────────────────┤
│ Main Toolbar: New, Open, Save, Undo, Redo,                       │
│  + 8+ tool buttons matching original                             │
├──────────────────────────────────────────────────────────────────┤
│                                                  │ RIGHT PANEL   │
│                                                  │ 5 TABS:       │
│                                                  │  - Scene      │
│              VIEWPORT (3D scene)                 │  - Create     │
│              (cornflower blue clear =            │  - Modify     │
│               original behavior)                 │  - Collision  │
│                                                  │  - Assets     │
│                                                  │               │
│                                                  ├───────────────┤
│                                                  │ MODE PANEL    │
│                                                  │  STOP / PLAY  │
│                                                  │  PAUSE / STEP │
│                                                  │  Fly toggle   │
│                                                  │  Collision    │
│                                                  │  toggles      │
├──────────────────────────────────────────────────┴───────────────┤
│ OUTPUT / CONSOLE PANEL (multi-line scrollable, original behavior) │
├──────────────────────────────────────────────────────────────────┤
│ STATUS BAR: Scene | FPS | Frame | DrawIdx | Nodes | Warnings     │
└──────────────────────────────────────────────────────────────────┘
```

**Right panel width:** ~280-360px (matches 2005 sizes)
**Bottom strip:** Output ~80-120px + StatusBar ~24px
**Toolbar:** ~30px tall, multiple distinct buttons

---

## §3 MANDATORY DETAILS

### §3.1 Toolbar buttons
The original toolbar has MORE than just New/Open/Save/Undo. It includes
tool icons for:
- Selection mode toggle
- Translate / Rotate / Scale gizmos
- Snap to grid
- Group / Ungroup
- Find / Replace
- Quick scene-jump dropdown
- Camera-bookmark navigation

These ALL MUST be implemented even if stubbed initially.

### §3.2 Right panel — 5 tabs ALWAYS visible

The 5 tab buttons (Scene / Create / Modify / Collision / Assets) MUST
all be visible AT THE TOP of the right panel strip in a row. The
currently-active tab determines what shows below. Even if a tab is
empty (unimplemented), the BUTTON is still there.

### §3.3 ModePanel — original button order

`STOP | PLAY | PAUSE | STEP` in that order, left-to-right. Then below:
- Record (red dot button)
- Replay (rewind icon)
- Scr.sh (screenshot)
- Loaded Blocks dropdown
- Fly mode checkbox
- Collision visibility checkbox
- I-E-L checkbox (whatever Initial-Entity-List meant in 2005)
- `<status>` label

### §3.4 Create palette
When the "Create" tab is active, show the 61-button grid of node types
(matches the original — RealtimeFolder, Sprite, Folder, TextBox,
ModelNode, etc.). Each button creates a new node of that type.

### §3.5 Original modal dialogs
These 7 dialogs MUST exist (even as stubs initially) and be invokable:
- Find (Ctrl+F)
- Align (Ctrl+L)
- Debugger (Ctrl+D)
- Texture properties (Ctrl+T)
- FaceCollision
- SelectBlocks (File → Load Asset Blocks)
- Properties (right-click context)

### §3.6 Color theme — Kapow 2026 dark
- Background: `#1E1E1E` (dark gray)
- Panel chrome: `#2D2D30`
- Text: `#F0F0F0`
- Accent: `#0078D4` (focus + active highlights)
- Viewport clear: keep ORIGINAL cornflower blue `RGB(100, 149, 237)`
  — this is the engine's signature, NOT a debug color

---

## §4 ENFORCEMENT

### §4.1 Code review rule

Any commit that modifies `Platform.cpp`, `PropertyInspector.cpp`,
`ModePanel.cpp`, `OutputPanel.cpp`, `StatusBar.cpp`, `Toolbar.cpp`, or
any UI component MUST:

1. State which §2-§3 element it implements/modifies in the commit message
2. Confirm the layout still matches §2 ASCII diagram
3. Include a screenshot or trace-log showing the visible state

### §4.2 No "modern UX improvements" without explicit Sandy approval

If you (Sonnet/Gemini/Opus) think a modern UX would be cleaner:
1. STOP
2. Post on bridge with "UI proposal: <description>"
3. Wait for Sandy approval
4. Only proceed if Sandy says yes

### §4.3 When in doubt

Re-read `docs/EDITOR_PRINCIPLES.md` and the Marner architecture talk
slides. They are the authoritative source for what the 2005 editor
looked like.

---

_Cross-references:_
- `docs/EDITOR_PRINCIPLES.md` — the deeper editor design doc
- `RULES.md §3.7` — engine-level architecture
- `RULES.md §3.13` — KabutoKun mesh extraction intel
- Reference memory `reference_marner_architecture_pdf` — Jacob Marner talk
- Reference memory `reference_editor_principles` — editor design

_End of UI/UX rule._
