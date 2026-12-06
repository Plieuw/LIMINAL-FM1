# LIMINAL — Play-model folio interface contract

**Status:** initial full-screen renderer implemented; encoder refinement and FX-margin integration in progress  
**Target:** M-VAVE FM-1, 240×240 display  
**Purpose:** make each of the five playable keyboard models immediately legible as a living Voynich-inspired instrument, not as a conventional settings page.

## 1. One full-screen instrument

The screen is one continuous composition occupying the complete 240×240 display. No virtual buttons, drawn knobs, menu bars, parameter panels, or permanent text labels. The physical FM-1 controls remain the controls. The renderer is read-only: it visualises state and never changes notes, gates, voice allocation, MIDI routing, or DSP parameters.

The five play models are selected by the existing HOME + PRESETS gesture. A model change transforms the composition itself. It must not create a new control scheme or change the stable encoder/key assignments.

## 2. Folio grammar for each playable model

| Play model | Primary folio | Living composition | What the player sees |
|---|---|---|---|
| **KEYS** | f113r — GLYPH | Discrete marks become a phrase inscription | Each actual note onset writes a distinct mark; note release closes its duration. Related intervals form a phrase. Silence leaves remembered writing, not fake activity. |
| **ORBIT** | f71r — ASTROLABE | Notes occupy positions on a fifths-derived circular path | The 12 physical note keys map to their actual circle-of-fifths pitch positions. Held notes illuminate their positions; intervals form arcs. This is a pitch map, not an LFO animation. |
| **MYCELIUM** | f3r — HERBARIUM | A note grows a branching organism | The root is the played note; each scheduled branch appears only when its real delayed event is queued or sounding. Branch depth and fading follow the actual event/envelope state. No decorative branches. |
| **FLUX** | f79r — BALNEA | One continuous stream changes course | The active voice is a continuous channel. Glide is shown as a moving trace between actual source and destination pitches; releasing a key shows the real return-to-held-key or voice-ending behaviour. No new note is implied by a glide. |
| **TOTEM** | f93r — APOTHECA | Pressed keys become persistent vessels/objects | Keys 0–3 appear as drone vessels, 4–7 as rhythm-cell vessels, and 8–11 as chord vessels. A vessel remains filled while its object is active and empties only on its actual toggle-off. |

The folio references are visual inspiration, not claims about the manuscript's meaning. Voynichese remains undeciphered; all LIMINAL marks are original symbols.

## 3. Shared physical-control grammar

The four encoders keep their existing roles across all five models. The same values are expressed through different page structures:

- **K1 MATERIE / TIMBRE:** changes ink density, leaf/vessel detail, and spectral texture.
- **K2 LEVEN / MOTION:** changes growth, flow, and movement rate using actual modulation and motion state.
- **K3 PULSE / RHYTHM:** changes rhythmic subdivision, recurrence, and phase marks from actual clock/tempo state.
- **K4 WERELD / SPACE:** changes spatial spread, distance, and depth using actual spatial parameters.

Encoder focus is a temporary visual emphasis on the relevant region of the living composition; it is not a knob graphic or value panel. The display must remain understandable after the focus fades.

The lower 12 keys remain note keys. The 15 upper keys remain the five momentary ROOT/GROW/BLOOM triads. PRESETS, SELECT, ALGORITHM, HOME, GLO, SAVE, MASTER, octave controls, MIDI and update-mode gestures retain their current jobs.

## 4. One live data contract

The renderer must use existing model and event state rather than inventing activity:

- **KEYS:** completed event history from `glyph_read()`; live note/voice state for currently held notes.
- **ORBIT:** the actual `key_note()` mapping for PM_ORBIT and live held-note state; do not substitute the LFO phase.
- **MYCELIUM:** the real delayed-event queue created by `later_note()`, plus live voice envelopes. A branch is drawn only when scheduled/active.
- **FLUX:** `flux_sounding`, `flux_stack`, held-note bookkeeping and the actual glide state exposed by the synth. If glide trajectory is not published, show only the known endpoints; do not fabricate an interpolated path.
- **TOTEM:** `totem_on[]`, `totem_n[]` and `totem_note[][]`; vessel count and chord contents must match actual active objects.

All model-specific state is read in the main loop through a bounded snapshot or safe read-only access. Do not read mutable ISR-owned arrays unsafely. If a data source is not safely available, add a small published snapshot rather than adding locks or waiting in the audio ISR.

## 5. Composition rules

- The active play model owns the primary visual grammar. The active character/acoustic grammar may tint or texture it, but must not replace its identity.
- The four visual lenses (MANUSCRIPT, CONSTELLATION, ORGANISM, TERRAIN) are alternate readings of the same model state; switching lens never changes sound.
- ACTUAL, PREPARED, REMEMBERED and HYPOTHETICAL remain distinct. Do not draw PREPARED or HYPOTHETICAL as sounding.
- FX ORBIT uses actual LFO/FX phase; ECHO uses measured delay and wet-history data. FX overlays may enrich the page but cannot obscure the active play model.
- Preserve the reserved FX layer and all existing status/connection semantics.
- No unverified touch, encoder push, pressure, aftertouch, RGB LED, extra controls, or new hardware capabilities.

## 6. Acceptance tests

For each of the five play models, capture at least:
1. silence / remembered residue only;
2. one held note;
3. a multi-note phrase or chord where supported;
4. release/toggle-off behaviour;
5. the model's characteristic transition (fifths relationship, branch, glide, or persistent object).

Assert that each model produces a distinct full-screen composition and that the composition changes when its real state changes. Assert that lower note keys, upper triads, encoder assignments, octave controls, SAVE, MIDI and GLO behaviour are unchanged. Screenshot tests are not proof of hardware performance; measure draw cost and validate on an FM-1 separately.

## 7. Implementation order

1. Publish safe, compact read-only model snapshots from the audio-owned model state.
2. Implement the five primary compositions in `firmware/src/ui.c` (initial implementation present).
3. Reuse shared drawing primitives and fixed-point geometry; no heap allocation. K1–K4 now read MATERIE, LEVEN, PULSE/BPM and WERELD values into the visual grammar; K2 uses an actual active voice LFO phase.
4. Add five-model screenshot and state-transition tests in `tests/ui_shot.c` (five distinct full-screen model captures present; transition coverage still to expand).
5. Run host tests and firmware builds; report hardware validation separately.

## 8. Implementation status (v1.0.2, host-tested only)

The UI agent's renderer (`ui.c` `play_model_part`, branch `integration/bluetooth-folio-network` up to f4409c5) is the
one in use: on the Morphic page the whole screen is the play model's folio, in every lens, with the FX diagram in its
margin while FX is open. Merged with these fixes (DSP/input agent):

1. `cv_begin(240, 240)` drew only rows 0–123 (the canvas is 240 × 124, `gfx.c` `CV_MAX`): `draw_play_model` now
   draws `play_model_part` twice, top (`cv_oy` 0) and bottom (`cv_oy` −116), at ~15 frames/s.
2. `sine_at` gives ±32767 (Q15): the play-model folio's `>> 23` collapsed the ORBIT circle and the K2 trace to the
   centre; now `>> 15`. The same `>> 23` is in the older lens code (`ui.c` lines with `sine_at(...) * r >> 23`);
   those lenses are no longer reached on the Morphic page — check before using them again.
3. TOTEM reads `fv` (`model_snapshot()`, `models.c`, sequence-counted) instead of `totem_on`/`totem_n` directly.
4. MYCELIUM: the scheduled branches (`fv.b_wait`, from `later[]`) are drawn dotted from the root (PREPARED); the
   sounding voices stay as the UI agent drew them.
5. The one text: the HOME hint or a status message (2 s), at the foot.

`folio.c` (v1.0.1, my own compositions) is removed. Tests: ui_shot 25–29 (the UI agent's) and 31–36 (model snapshot,
play/release, FX round trip); ui_shot's `run_ms` publishes the snapshot as `keys_block` does. Not measured: draw
cost on the FM-1 (UI MAX in DIAG).
