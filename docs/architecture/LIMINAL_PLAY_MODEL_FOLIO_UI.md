# LIMINAL — Play-model folio interface contract

**Status:** implementation specification; visual mapping approved, renderer work pending  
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
2. Implement the five primary compositions in `firmware/src/ui.c`.
3. Reuse shared drawing primitives and fixed-point geometry; no heap allocation.
4. Add five-model screenshot and state-transition tests in `tests/ui_shot.c`.
5. Run host tests and firmware builds; report hardware validation separately.

## 8. Implementation status (v1.0.1, host-tested only)

- Step 1: `models.c` `model_publish()` (audio, end of `keys_block`) / `model_snapshot()` (main loop, sequence count):
  model, held keys, FLUX sounding/from/stack/gliding (voice glide really running), MYCELIUM root plus up to 8 branches
  from `later[]` (peer 0xFF: waiting = PREPARED with ms to go, sounding = ACTUAL), TOTEM objects and their notes.
- Step 2–3: `firmware/src/folio.c` (included by `ui.c` before `ui_draw`): the five compositions, fixed point, no heap,
  both canvases at ~15 frames/s, only in MANUSCRIPT on the Morphic page with the FX layer closed. Text: only the
  status message (2 s) or the HOME hint, at the foot. K1 hatching, K2 sway, K3 the rhythm marks, K4 the orbit's reach.
  The acoustic grammar is a seal top left (a tint), so the six grammar pages differ without owning the layout.
- Step 4: `tests/ui_shot.c` 31–36: per model silence vs. a three-key chord (MYCELIUM with a branch pending), distinct
  compositions, snapshot contents, silence after release, FX round trip.
- Not done: KEYS draws held keys plus `glyph_read` (no separate phrase segmentation beyond `phrase`); FLUX shows no
  trajectory between endpoints (none is published); the other lenses keep the persistent register (a compromise with
  the usability spec). Not measured: draw cost on the FM-1 (watch UI MAX in DIAG).
- For the UI agent: `folio.c` is yours to refine (it is screen code); the contract is `model_view_t` /
  `model_snapshot()` in `models.c` (DSP/input side). The hook in `ui.c` is `folio_on()` plus four lines in `ui_draw`.
  Ask for more fields there rather than reading `later[]`, `flux_*` or `totem_*` directly.

## 9. Feedback on branch `integration/bluetooth-folio-network` 7c83558/5fa3352 (not merged)

1. `ui.c` `draw_play_model` — `cv_begin(240, 240)` — the canvas holds 240 × 124 (`gfx.c` `CV_MAX`); `cv_begin`
   clips h to 124, so only rows 0–123 are drawn and rows 124–239 keep stale pixels — fix: draw twice with `cv_oy`
   (as `folio.c` `folio_draw`) — test: ui_shot 31–35 hash the whole 240 × 240.
2. `ui_draw` — every page and lens is replaced, and the FX layer is never drawn — CI fails "FX overlay: each of the
   four lenses renders the live effect state"; the FX layer and the other lenses lose their view — fix: only in
   MANUSCRIPT with the FX layer closed (`folio_on()`) — test: ui_shot 36 (FX round trip) and the FX overlay test.
3. `totem_on`, `totem_n`, `voice[]` read directly — audio-owned state read half-written from the main loop (CLAUDE.md:
   rings or a sequence-counted snapshot) — fix: `model_snapshot()` (`models.c`) — test: ui_shot "the snapshot carries
   the model's real state".
4. MYCELIUM draws every sounding voice as a branch — the spec (§2) wants branches only from the real `later[]` queue,
   PREPARED distinct from ACTUAL — fix: `model_view_t.b_wait/b_sound` — test: ui_shot 33 (a branch pending).

v1.0.1 (main) carries the implementation in §8; refinements of `folio.c` are welcome on top of it.
