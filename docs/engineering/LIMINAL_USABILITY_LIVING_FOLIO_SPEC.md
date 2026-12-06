# LIMINAL — Usability & Living Folio UI Specification

> Shared folio source of truth: [LIMINAL — Voynich Folio Atlas](../architecture/LIMINAL_VOYNICH_FOLIO_ATLAS.md).

> Shared folio source of truth: [LIMINAL — Voynich Folio Atlas](../architecture/LIMINAL_VOYNICH_FOLIO_ATLAS.md).

**Status:** design specification for the next UI implementation pass. This is not a claim that all described behaviours are implemented or hardware-validated.  
**Target:** M-VAVE FM-1, 240×240 display, physical Morphic Keyboard, existing encoder/button/LED inputs.  
**Design goal:** make LIMINAL immediately playable and progressively discoverable while deriving its visual language from actual Voynich MS 408 folios.

## 1. Product rule

**Mystery belongs in the world; clarity belongs in the controls.**

The player should be able to make music immediately without decoding the manuscript. Every important action must have:
1. a stable physical control;
2. a concise visible explanation;
3. an audible consequence when applicable;
4. a truthful visual response;
5. a predictable way back.

The UI must never make the player choose between an immersive display and understanding what the instrument is doing.

## 2. Three experience layers — not three new menus

These are information priorities, not additional navigation screens or new button assignments.

### PLAY — always the primary activity
- Keep the 27-key field and current play model legible.
- Show held notes and current register from actual key state and octave offset.
- Show the four encoder roles in a persistent, compact control strip.
- Keep essential performance feedback visible while the player is making sound.
- Do not require entering a special page to play notes or reach the core sound controls.

### SHAPE — contextual parameter editing
- Existing physical controls change the current musical object in their established context.
- K1–K4 retain the physical roles MATERIE/TIMBRE, LEVEN/MOTION, PULSE/RHYTHM and WERELD/SPACE in the performance context.
- In a genuinely different context, display the contextual role before or as the control is moved.
- Encoder feedback is transient and local: parameter name, value, and a short semantic description (e.g. “WIDE”, “PHRASE”, “BODY”), then it settles back into the folio.
- Do not create virtual knobs or imply touch interaction.

### EXPLORE — progressive discovery
- Use the existing world selection and preset/navigation mechanisms; do not add a new hidden gesture or repurpose an unassigned button without a separate approved control audit.
- Present alternate timelines, recipes and remembered motifs as discoverable objects within the existing visual lenses.
- Distinguish what is sounding from what is only prepared or hypothetical.
- Always preserve a clear route back to PLAY and the current sound.

## 3. Persistent screen composition (240×240)

Use a stable layout grammar so the player does not have to relearn the screen in every world.

| Region | Approximate area | Purpose |
|---|---:|---|
| Header | y=0–25 | Current world/lens, play model or selected organism, concise context indicator |
| Main folio | y=27–183 | Main Voynich-derived composition and live musical relationships |
| Keyboard strip | y=185–211 | Compact 27-key field, current octave/register and held-key state |
| Control footer | y=213–239 | K1–K4 roles and short-lived parameter/action feedback |

These are layout targets, not pixel-perfect commitments. The implementation must inspect the current renderer, font metrics and safe areas before assigning exact coordinates.

### Persistent information
- Current lens/world and play model.
- Current focus/selection.
- K1–K4 role labels.
- Keyboard state and octave/register.
- A concise context indicator when a modifier or special layer is active.

### Transient information
- Encoder parameter/value feedback.
- Gesture ROOT/GROW/BLOOM feedback.
- Short confirmation of selection, save or mode change.
- A brief explanation when the player enters a context for the first time, if space permits.

Transient feedback must time out without hiding persistent state. No timer or animation may run in a way that blocks audio or input.

## 4. The three priority improvements

### Priority 1 — Living Voynich navigation

Use the f85v–86r rosettes foldout as the structural reference for navigation, not as a decorative background.

- A small number of connected roundels represent real available musical worlds, recipes or timeline groups.
- A connecting passage is drawn only when the transition is actually available.
- The selected roundel is unmistakable through outline/ink emphasis and a concise label.
- Unavailable destinations are visually quieter and must not look selectable.
- The current sounding state remains distinct from a candidate destination.
- Returning to the performance state must be direct and predictable through the existing control workflow.
- Avoid nested page trees. The map is a spatial overview, not a replacement for existing preset and world selection.

**Reference grammar:** f85v–86r COSMOGRAPH; f71r ASTROLABE for cyclic sub-navigation; f3r HERBARIUM for branching options.

**Acceptance:** a first-time player can identify current location, selected object and available next actions without interpreting invented Voynich text.

### Priority 2 — One feedback language across screen, keys and LEDs

Screen marks, physical key LEDs and encoder feedback must describe the same state.

#### ROOT / GROW / BLOOM
- ROOT: anchor or select the underlying object.
- GROW: extend/develop the selected object.
- BLOOM: reveal or apply the stronger transformation.
- Respect the existing momentary gesture priority and release semantics in the firmware.
- On release, show the return to the underlying/base state; do not leave a misleading persistent highlight.

#### LED semantics
Use only hardware-supported single-colour levels and behaviours. Do not invent RGB colours or pressure-sensitive brightness.

| LED state | Meaning |
|---|---|
| Off | inactive / not selected |
| Dim | available or contextual |
| Lit | currently active / held / selected |
| Existing bounded breath behaviour | only where the firmware already supports it and where it has a documented semantic meaning |

The 27 key LEDs must distinguish note-key activity from the 15 gesture-key roles without implying velocity. Existing PLAY, ARP/SEQ, OCT, HOME/GLO and other status meanings must remain intact. Do not assign new meanings to unassigned physical buttons as part of this UI-only pass.

#### Encoder feedback
When K1–K4 moves:
1. identify the physical encoder (K1–K4);
2. show its stable musical name;
3. show the current value or a truthful semantic range;
4. briefly indicate the affected visual object;
5. return to the persistent folio without changing focus.

Never display a numerical value that is not available from the source state. If only a quantised or smoothed value exists, show that value and document its meaning.

**Acceptance:** the player can correlate a physical action, its LED response, the on-screen mark and the audible change without guessing.

### Priority 3 — Musical memory as a personal manuscript

Build a compact, bounded visual history of actual player events.

- A played note/phrase can leave a small GLYPH mark.
- Repeated or related events may form a motif only when the underlying event-history algorithm confirms the relationship.
- The page may retain a short recent history, but must distinguish recent live events from persistent saved material.
- A remembered motif can become a candidate for CHRONOMANCY, but it is not automatically played.
- The player explicitly selects or auditions a prepared alternative.
- Saving remains an explicit action; experimental history must never silently overwrite a preset or saved character.
- Provide a clear way to clear transient history, using an already-supported action or a separately approved control mapping.

**Reference grammar:** f113r recipe units and paragraph markers for event inscription; f3r roots for motif branching; f93r APOTHECA for extracting and recombining features.

**Acceptance:** the visual history is deterministic and traceable to real note/gesture events; reset/all-off and power-cycle behaviour are documented; no false claim of long-term memory is made if the data is only volatile.

## 5. Voynich visual grammar — operational mapping

| Folio family | UI structure | Musical meaning | Interaction |
|---|---|---|---|
| f3r HERBARIUM | root, stem, leaves | source event and possible developments | select / grow / bloom |
| f71r ASTROLABE | radial divisions and rings | phase, cycle, recurrence, deviation | move through cyclic time |
| f79r BALNEA | channels, basins, confluences | memory, feedback, transfer | follow a real stored/active flow |
| f85v–86r COSMOGRAPH | connected roundels | available worlds and temporal regions | select an available region |
| f93r APOTHECA | vessels and ingredients | extracted features and recipes | combine/reveal bounded traits |
| f113r GLYPH | short marked units | note events and phrase motifs | inspect or select a remembered motif |

The manuscript is undeciphered. Use original LIMINAL marks inspired by page structure and rhythm; never invent translations or label generated marks as authentic Voynich text.

## 6. Four lenses — different questions, same state

- **MANUSCRIPT:** “What is being written and transformed?” Show folio, roots, vessels, marginal marks and event history.
- **CONSTELLATION:** “What is connected?” Show actual relationships, intervals, branch links and available transitions.
- **ORGANISM:** “What is growing or circulating?” Show voice activity, envelope, modulation and bounded memory.
- **TERRAIN:** “Where are we in time and space?” Show phrase strata, contours, position and temporal distance.

All four lenses must use the same underlying musical state and selection. Switching lenses must not change sound, preset, branch selection or parameter values.

## 7. Context and navigation rules

- Preserve established HOME + SELECT world selection and HOME + PRESETS play-model selection where those mappings are active in the current source.
- Preserve direct preset selection and the existing SAVE, GLO, MASTER, octave, MIDI and update-mode workflows.
- Never assume encoder push, key pressure, velocity or aftertouch.
- Do not assign functions to physically present but source-unassigned buttons in this UI specification.
- Any proposed new action must include an explicit physical mapping, conflict analysis, LED feedback and a rollback path before implementation.
- When a context changes, show a concise label of the active context and contextual K1–K4 roles.
- Do not let a transient overlay obscure note keys, octave state, or the current sound identity.

## 8. Accessibility and learnability

- Prefer short familiar words alongside poetic names: “MATERIE / TIMBRE”, not an unexplained invented term alone.
- Use shape, position and line pattern as well as brightness; the display and LEDs are single-colour.
- Maintain readable contrast and avoid tiny pseudo-script as functional text.
- Keep the most important state in consistent screen locations.
- Use a small, consistent set of interaction verbs: select, grow, bloom, return, save, audition.
- Make the first action in every context safe and reversible.
- Do not punish exploration: provide preview/audition and explicit commit where a change is persistent.

## 9. Engineering constraints

- Target the actual 240×240 renderer and existing drawing primitives.
- Bound drawing loops and state sizes; fixed-size memory only.
- Rendering reads state; it does not mutate DSP or MIDI state.
- Audio processing never waits for UI, display, BLE, MIDI or storage.
- Prefer event-driven/coarsened redraw keys over free-running animation.
- Every animation must be driven by a real event, measured signal, or published parameter.
- CPU pressure should simplify visuals before compromising audio.
- Keep fallback rendering legible when telemetry is unavailable.
- Do not claim a visual is live if the source only provides a static or stale snapshot.

## 10. Implementation sequence

### Pass A — usability skeleton
1. Audit current screen coordinates, fonts, draw helpers and redraw invalidation.
2. Establish persistent header, keyboard strip and K1–K4 footer without removing existing information.
3. Add a consistent transient encoder feedback panel.
4. Verify all existing navigation and performance controls remain unchanged.

### Pass B — Voynich navigation and LED language
5. Build a minimal COSMOGRAPH map from real selectable objects only.
6. Connect key gesture marks and supported LED states to the same ROOT/GROW/BLOOM state.
7. Test held-key transitions, release, mode changes, reset and octave changes.

### Pass C — musical memory
8. Add a small fixed-size event history with deterministic event marks.
9. Add motif grouping only when a defined event comparison supports it.
10. Add explicit audition/selection of a prepared branch; no autonomous notes.
11. Add save/clear semantics only after storage and physical mapping review.

## 11. Test and review checklist

- [ ] 240×240 bounds: no clipping, overlap or unreadable footer/header.
- [ ] 27-key field accurately follows key down/up and octave offset.
- [ ] 12 note keys remain notes; 15 gesture keys keep their documented roles.
- [ ] ROOT/GROW/BLOOM priority and release fallback are consistent in UI and input state.
- [ ] K1–K4 labels match actual context and current parameter ownership.
- [ ] Encoder feedback does not steal focus or hide performance state.
- [ ] World/lens switching changes representation only, not sound state.
- [ ] COSMOGRAPH connections correspond only to available transitions.
- [ ] ACTUAL / PREPARED / REMEMBERED / HYPOTHETICAL are never conflated.
- [ ] LED meanings do not conflict with existing PLAY, ARP/SEQ, octave or status meanings.
- [ ] No fake velocity, pressure, aftertouch, RGB or encoder-push affordance.
- [ ] Note-off, all-off, reset, mode exit and MIDI input remain correct.
- [ ] UI remains responsive under CPU pressure and one-core fallback.
- [ ] Host tests/build results and hardware status are reported separately.

## 12. Agent handoff

**UI/Voynich agent:** implement Pass A first. Return a screenshot or render capture for the 240×240 composition, exact source files changed, redraw cost, and any missing telemetry. Then propose the COSMOGRAPH navigation geometry.

**Input/firmware agent:** confirm the exact existing ROOT/GROW/BLOOM event state and LED APIs; do not invent new button assignments. Report conflicts with existing key, octave, SAVE, GLO, update and MIDI paths.

**DSP/behaviour agent:** propose a bounded event-history descriptor and explain which values are truly available. Do not send full audio buffers to UI. Distinguish volatile recent history from saved memory.

**Integration/test agent:** add or identify tests for encoder feedback ownership, gesture priority/release, view switching invariance, note-key integrity, history bounds and deterministic motif grouping. Report exact build/test run IDs.

Every contribution must state: what it needs, what it provides, source files touched, tests run, unverified assumptions and hardware checks still required.

## 13. Design north star

**The player should understand the instrument by playing it. The manuscript should reveal the music, never hide the controls.**
