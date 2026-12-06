# LIMINAL — Voynich Codex UI implementation

> Shared folio source of truth: [LIMINAL — Voynich Folio Atlas](../architecture/LIMINAL_VOYNICH_FOLIO_ATLAS.md).

> Shared folio source of truth: [LIMINAL — Voynich Folio Atlas](../architecture/LIMINAL_VOYNICH_FOLIO_ATLAS.md).

**Status:** in `main` (the branch `ui/voynich-codex` is fully merged); CI green; hardware validation pending.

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

## Physical-first reframe

A source-audited physical-control inventory is documented in `LIMINAL_PHYSICAL_CONTROL_AUDIT.md`. The Morphic Keyboard is now treated as the primary visual anchor rather than a secondary input beneath the manuscript art.

- A persistent 12+15 Morphic Keyboard register is rendered at the lower edge of all four visual lenses.
- It separates the twelve local pitch keys from the fifteen momentary parameter keys, reflects actual held-key / gesture state and persistent TOTEM objects, and does not invent velocity, pressure or aftertouch.
- It is a physical-control folio, not a virtual/touch keyboard. The lower twelve keys are local pitches; the upper fifteen are five three-depth parameter triads.
- Held-key feedback is rendered once by the shared register in every lens; TERRAIN no longer draws a competing second key strip. The twelve pitch marks and fifteen parameter marks use distinct visual grammars across the full register span.
- The audit records the 14 physical buttons, seven rotary encoders, MASTER pot and LED matrix, and distinguishes implemented actions from physically present but currently unassigned buttons. No encoder push, velocity or aftertouch is implied.

- The displayed lower and upper note names are calculated from `KEY_BASE_NOTE`, `NKEYS` and the current octave offset, so the register label follows OCT− / OCT+ truthfully.
- Performance macro labels now use MATERIE, LEVEN, PULSE and WERELD, with K1–K4 identifiers in the MANUSCRIPT folio. Their technical mappings remain TIMBRE, MOTION, RHYTHM and SPACE; no control behaviour changed.
- While HOME is physically held in performance context, the status line reveals its three real modifier actions: PRESETS = play model, SELECT = visual lens, ALGORITHM = Morphic Coupling. This is a temporary hint only; no gesture or mapping was added.

## Five play-model grammars

The MANUSCRIPT folio now gives each existing Morphic Keyboard model its own compact emblem and a short descriptor. These are interpretive signatures of the documented model behaviour, not new play modes or hidden input measurements.

| Existing model | Codex descriptor | Visual grammar | Grounded behaviour |
|---|---|---|---|
| KEYS | CHROMATIC | Ordered ladder | Physical keys play their direct chromatic notes. |
| ORBIT | FIFTHS | Twelve-part cycle with fifth-step connections | The model maps successive physical keys around the circle of fifths. |
| MYCELIUM | BRANCH | Root with branching generations | A key can seed three delayed notes using third/fifth interval choices. |
| FLUX | GLIDE | Continuous path and return | The sounding note glides toward the most recently held remaining key. |
| TOTEM | OBJECT | Three stacked seals | A press creates a persistent note object; pressing that key again ends it. |

The emblem is a symbolic model identity, not a live trace of inaccessible internal state. The persistent key register remains the authoritative display of physical pitch-key state, parameter-key gestures and TOTEM objects. No velocity, pressure, aftertouch or touch input is implied. The later Morphic Keyboard implementation is documented separately in LIMINAL_MORPHIC_KEYBOARD_SPLIT.md.


## Voynich as synthesis language

The manuscript families are not only decorative motifs. Their acoustic interpretation is specified in [LIMINAL_VOYNICH_SYNTHESIS_GRAMMARS.md](../architecture/LIMINAL_VOYNICH_SYNTHESIS_GRAMMARS.md). The six grammars are an upcoming synthesis architecture, distinct from play models and visual lenses; this UI document does not claim that their DSP is implemented.
