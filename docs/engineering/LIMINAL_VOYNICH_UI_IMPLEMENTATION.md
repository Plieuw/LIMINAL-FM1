# LIMINAL — Voynich Codex UI implementation

**Status:** Implemented in source on `ui/voynich-codex`; CI and hardware validation pending.

## What changed

The MANUSCRIPT canvas now reads as a compact illustrated codex page rather than a generic visualizer with a folio label.

- The upper instrument region becomes a folio index in MANUSCRIPT mode. Species, play model and mode remain legible; the existing five physical macro dimensions remain visible as small botanical gauges.
- The character's existing coupling matrix is drawn as fine connective annotations. The UI does not change any control mapping or synthesis behaviour.
- The lower page combines original marginal GLYPH marks, live HERBARIUM specimens, a BALNEA root-channel, an ASTROLABE/COSMOGRAPH circular seal and an APOTHECA vessel.
- Live specimens are derived from actual voice note, envelope, release stage, timbre and space state. The vessel fill is derived from the average active voice envelope. The circular pointer is derived from the mean active pitch.
- The glyph family is deterministic from the existing species seed. No invented text is presented as a translation of the historical Voynich manuscript.

## Preserved behaviour

- MANUSCRIPT remains the existing fourth canvas lens, selected by HOME + SELECT.
- CONSTELLATION, ORGANISM and TERRAIN remain unchanged.
- PRESETS, SELECT, KNOB 1–4, ALGORITHM, SAVE, GLO, MIDI and LED mappings are unchanged.
- The audio path is untouched. Rendering remains in the existing bounded 30 fps UI path.
- No new heap allocation, graphics dependency, touch control or hardware requirement was added.

## Validation

- Source updated in `firmware/src/ui.c`.
- The existing host screenshot harness `tests/ui_shot.c` already renders all four canvas worlds and checks off-screen drawing; it should be run by CI on this branch's pull request.
- The first CI attempt exposed two `cv_text_r` calls missing the required canvas-background argument; both are fixed in commit `8ae7941`.
- **Not yet verified:** a fresh CI run for the fix, generated screenshots, actual FM1 rendering, frame cost and hardware LED behaviour.
- This change is a UI source implementation, not a flashable or hardware-tested beta.
