# LIMINAL — Morphic Keyboard: Visual Implementation Blueprint

**Branch:** `ui/voynich-codex`  
**Status:** graphical implementation contract. The 12+15 split, its LEDs and the screen register are implemented in `main` (host-tested; the register laid out in one row in v0.9.8); not hardware-validated.  
**Purpose:** make the physical keyboard legible at a glance while preserving the living, manuscript-like character of LIMINAL.

## 1. Design decision: one instrument, two kinds of action

The 27-key surface is represented as one continuous instrument with two clearly separated roles:

- **PITCH / 12 keys:** a compact chromatic octave. These keys make notes.
- **MORPHIC / 15 keys:** five adjacent three-key roots. These keys shape the sound; they never make notes.

The visual design must teach this distinction immediately, without looking like a conventional settings panel. The pitch octave is the stable alphabet; the parameter field is the living grammar around it.

The display is a map of the physical surface, not a touch interface. No drawn key may imply touch input.

## 2. Screen composition (240 × 240)

The current UI has a 116 px upper canvas and a 124 px lower canvas. Preserve that architecture and the existing four visual lenses. The keyboard map is a shared lower-canvas instrument legend, drawn after the world artwork so it remains consistently discoverable.

### Lower canvas hierarchy

| Vertical band | Content | Visual priority |
|---|---|---|
| y=0–75 | Existing world artwork: CONSTELLATION / ORGANISM / TERRAIN / MANUSCRIPT | expressive, adaptive |
| y=76–83 | Two headings: PITCH + actual octave range; MORPHIC FIELD | quiet orientation |
| y=85–95 | Twelve pitch positions, evenly spaced, with octave landmarks | strongest structural clarity |
| y=97–105 | Five triads, each with three tiny depth marks and a short root name | immediate control reference |
| y=108–123 | Existing note / octave / voices / tempo and status information | compact system feedback |

This is a layout contract, not a pixel-perfect mandate. If text metrics or firmware font sizes require a few pixels of adjustment, retain the hierarchy and keep the keyboard map legible.

### PITCH row

- Render exactly twelve positions, in chromatic order.
- Use equal spacing and a stronger octave/root landmark at the first key.
- Show the actual current low/high note names, derived from `KEY_BASE_NOTE + 12 * sys.octave`; do not hardcode a register.
- A physically held pitch key gets the accent mark; a TOTEM object may use its own quieter marker only if the underlying model actually reports it.
- Never index the twelve-key map as if it were the old 27-note register.

### MORPHIC FIELD row

Five groups, in physical order:

1. MATERIE — TIMBRE
2. LEVEN — MOTION
3. PULSE — RHYTHM
4. WERELD — SPACE
5. VERBINDING — MORPHIC COUPLING

Each group contains three small positions in physical order: ROOT, GROW, BLOOM. The labels can be abbreviated on the 240 px display, but the complete names belong in MANUSCRIPT and the documentation.

A restrained family mark differentiates the five roots: material grain, branching vein, pulse ring, spatial orbit, and linked nodes. These are symbolic visual signatures, not extra functions.

## 3. State-to-visual grammar

The display and the key LEDs must be projections of the same authoritative runtime state. Do not maintain a second UI-only interpretation of which key is active.

| State | Screen | Key LED |
|---|---|---|
| Available pitch key, idle | quiet outline / tick | dim glow (conceptual 16) |
| Held pitch key | accent marker | fully lit (127) |
| Available parameter depth | faint position | dim glow (16) |
| Triad root / group landmark | small root seal | steady mid-level (40) |
| Winning held depth | filled / accented mark, ROOT–GROW–BLOOM label | **fully lit (127)** |
| Lower depth still held but superseded | visible as a quieter held mark | contextual mid-level |
| Returning influence after release | fading trace / short return indicator | breath (72), time-bounded |
| Unavailable octave direction | no active arrow/mark | off (0) |

The conceptual values are a mapping to the FM-1's discrete LED modes, not a claim of per-key 0–127 PWM. The active winning step is always 127. Several different triads may each have a winning key at 127 simultaneously.

## 4. Interaction clarity

- The physical 12-note octave remains stable across KEYS, ORBIT, MYCELIUM, FLUX and TOTEM. Those models may change how notes behave, not which physical keys are pitch keys.
- OCT− and OCT+ change only the pitch register. The visual range label changes with them.
- HOME-held encoder hints remain visible in the existing status area; do not overload the keyboard legend with encoder instructions.
- KNOB 1–4 remain continuous base controls. The 15 keys are momentary gestures layered over those base values.
- When a parameter key is held, show its root name and depth in the status line briefly; do not cover the musical canvas with a modal.
- On release, show a short return trace, then settle to the base-state appearance.
- A group can be active while another is active. The graphic must not imply a single global selection.

## 5. MANUSCRIPT treatment

MANUSCRIPT is the richest reading of the same instrument state, not a separate control mode.

- The twelve pitch marks become a small chromatic staff / folio index.
- Each parameter triad is drawn as a tiny three-stage botanical or alchemical specimen: seed (ROOT), tendril (GROW), flower (BLOOM).
- The five specimens share one root line, suggesting that the five dimensions belong to one instrument.
- VERBINDING is the connective root between the other four, not a sixth parameter.
- Live activity may illuminate the corresponding specimen, but it must derive from real key-down/up and modulation state.
- The existing Voynich-inspired marginal glyphs remain original invented marks. Do not label them as decoded Voynich text.

Other worlds retain their own visual language. The shared keyboard legend remains in the same physical order and same visual grammar across all four worlds.

## 6. Implementation contract for firmware

The current `draw_key_register()` still treats all `NKEYS` positions as a note register, and the current key state bitmap represents the existing 27-key input path. It must not be cosmetically changed to a 12+15 split before the event/model layer has been split.

When the Morphic Keyboard implementation lands:

1. Add an authoritative 27-key role map: indices 0–11 are pitch; 12–26 are parameter controls.
2. Expose bounded, read-only UI state for pitch-held bits, parameter-held bits, winning depth per triad, and short-lived return tails.
3. Keep the existing audio path bounded and non-blocking. The UI must never be called from the key scan or audio interrupt.
4. Rewrite `draw_key_register()` as a 12-position pitch map plus five triad maps. Remove 27-note assumptions from this legend only after the actual key split is active.
5. Update note-range helpers such as `note_x()` and every canvas that maps physical key positions, so they refer to the 12-note local octave without clipping or falsifying external MIDI notes.
6. Keep external USB / TRS / BLE / SYNAPTIC MIDI note streams independent of the local 12-key physical split.
7. Drive LEDs from the same authoritative role and gesture state. Preserve the five-second OCT− + OCT+ update gesture.
8. Test simultaneous triads, depth priority and fallback, key release, octave limits, model changes, SAVE while held, all-off, and MIDI input/output independence.

### Important source-boundary note

The existing firmware still routes all 27 physical keys through the current play models. The Morphic Keyboard Split document is a design specification, not proof of implementation. Until the event/model/LED work is merged and tested, the current 27-key behaviour must remain accurately represented in the running UI.

## 7. Acceptance criteria

- A player can distinguish pitch from parameter keys in under a glance.
- The 12-note octave is visibly and musically stable across all visual worlds.
- The five parameter roots are always in physical order and never appear as five new screens or menus.
- ROOT / GROW / BLOOM priority is legible without implying pressure or velocity sensing.
- Every 127 LED corresponds to a real active key / winning step.
- Multiple active roots are visible simultaneously.
- The interface remains quiet when nothing is happening and becomes expressive in response to actual playing.
- The audio path is unaffected by drawing, animation, or screen refresh.
- The screen never suggests touch, encoder-click, velocity or aftertouch capabilities that the FM-1 does not expose.

## 8. Relationship to the core concept

This is the graphical expression of the LIMINAL principles:

- **Reciprocal:** the instrument responds to the player's physical action.
- **Morphic:** the field changes with actual held gestures and musical state.
- **Remembering:** the world may retain a quiet musical trace, without confusing memory with live control state.
- **Generative:** each of the four visual lenses reveals the same musical reality in a different visual grammar.

The keyboard is the player's alphabet. The five roots are its grammar. The screen is the illuminated page on which their musical conversation becomes visible.
