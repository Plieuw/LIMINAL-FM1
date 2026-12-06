# LIMINAL — The Living Voynich Instrument

> Shared folio source of truth: [LIMINAL — Voynich Folio Atlas](LIMINAL_VOYNICH_FOLIO_ATLAS.md).
## One coherent experience across image, sound and physical control

**Status:** experience architecture and implementation contract. This document consolidates the visual, sonic and control grammar; it does not claim that every described synthesis behaviour is implemented or hardware-validated.  
**Target:** M-VAVE FM-1, 240×240 display, existing 12 note keys, 15 gesture keys, four encoders and verified buttons.  
**North star:** the player does not operate a synthesizer decorated like a manuscript. The player performs inside a living musical manuscript.

> **The manuscript is not a skin. It is the instrument's way of organising musical events.**

## 1. The experience in one sentence

A played note enters as a root; the instrument interprets its material, lets it grow through time, remembers selected traces, and places the resulting sound in a spatial world. The screen shows that same process as a living folio. The physical controls let the player reveal, develop and transform it.

The instrument must remain immediately playable. The mystery belongs to the musical world; the controls remain understandable.

## 2. One shared state, three outputs

Image, sound and controls must be three expressions of one underlying state—not three loosely related systems.

```
                 MUSICAL EVENT / PLAYER GESTURE
                              |
                     SHARED MUSICAL STATE
                              |
             +----------------+----------------+
             |                |                |
          SOUND             IMAGE            CONTROL
       DSP result       manuscript marks   physical action
       audible now      truthful now       clear ownership
```

Every state shown on screen belongs to one of four categories:

- **ACTUAL** — currently sounding or currently active DSP state.
- **PREPARED** — a real candidate prepared by the engine, not yet selected.
- **REMEMBERED** — a bounded record of a past event or phrase.
- **HYPOTHETICAL** — a possible branch or timbral outcome that is not sounding.

These categories must never be visually interchangeable. A hypothetical branch must not glow or move like an active voice. A remembered event must not imply that audio is still playing.

## 3. The manuscript's six musical grammars

Use actual Beinecke MS 408 page structures as visual references. These are design translations of visible forms, not decoded meanings of the manuscript's undeciphered script.

| Folio / grammar | Visual structure | Musical behaviour | What the player perceives |
|---|---|---|---|
| f3r HERBARIUM | roots, stem, leaves | event → development → audible outcome | sound grows from a played note |
| f71r ASTROLABE | radial divisions, rings, recurrence | phase, cyclic modulation, return and deviation | time has an orbit |
| f79r BALNEA | basins, channels, confluences | bounded memory, delay, resonant flow | sound travels and leaves traces |
| f85v–86r COSMOGRAPH | connected roundels and passages | real worlds, recipes and available branches | a map of possible musical states |
| f93r APOTHECA | vessels, plant fragments, ingredients | feature extraction and synthesis recipes | sound is separated and recombined |
| f113r GLYPH | short marked units and paragraph rhythm | notes, gestures, phrase memory | performance becomes a living notation |

### Important visual rule

Do not reproduce a generic fantasy grimoire, generic starfield or sterile sci-fi dashboard. Study the folios' irregular contours, asymmetrical composition, marginal marks, radial structures, connected diagrams and vessel-like forms. Use restrained ink, faded pigment and paper-like warmth, but keep contrast and labels readable on the small display. Never invent translations or present generated glyphs as authentic Voynich text.

## 4. The complete musical lifecycle

The instrument's core grammar is:

```
ROOT EVENT
   ↓
EXTRACT       identify body, edge, air, periodicity, transient and motion
   ↓
TRANSFORM     phase, nonlinear compound, graft, modulation or branch
   ↓
RESONATE      oscillator, resonant body, short memory or feedback network
   ↓
REMEMBER      retain bounded event/feature history where enabled
   ↓
PLACE         position, spread, orbit or distance in the current sound field
```

This is a conceptual pipeline, not a requirement to add a separate heavyweight DSP stage for every word. Reuse existing synthesis, envelope, modulation, voice and FX state wherever possible.

### A note as a living specimen

1. A key press creates the **ROOT** event.
2. The actual envelope and note state determine the visible stem and initial material.
3. The selected synthesis recipe shapes the audible result.
4. Modulation and gestures develop the stem into branches.
5. The release and measured tail determine how the drawing settles.
6. Only explicitly retained event/feature data becomes **REMEMBERED**.

A branch is drawn only when a corresponding DSP or prepared-state relationship exists. No fake growth animation.

## 5. The four lenses are four readings of the same instrument

The four existing visual worlds remain perspectives, not separate engines or hidden presets.

### MANUSCRIPT — what is being written?
Botanical event structure, folio annotations, short glyph-like phrase marks, vessels and marginal notes. This is the richest reading of the complete process.

### CONSTELLATION — what is connected?
Voices, notes, resonant relationships and active couplings become an irregular connected diagram. A connection is drawn only when a real relationship exists.

### ORGANISM — what is alive and changing?
Envelope, modulation, voice activity and selected memory become growth, circulation and breathing. Motion must follow real state and must settle when that state settles.

### TERRAIN — where does sound exist?
Pitch, register, stereo placement, density and memory become topography, distance and channels. The drawing must not imply spatial movement when the sound is static.

Switching lens must not change sound, preset, branch, parameter or note state. Every lens must distinguish ACTUAL, PREPARED, REMEMBERED and HYPOTHETICAL.

## 6. Sound should feel like the manuscript

The manuscript identity must be audible, not just visible. It should come from the interaction of a small number of distinctive, playable synthesis behaviours.

### First sonic vocabulary

- **HERBARIUM / growth:** phase residue, evolving harmonic balance and envelope-shaped development. A note can carry a bounded trace of its predecessor.
- **ASTROLABE / recurrence:** cyclic modulation with meaningful phase, controlled deviation and return. Avoid arbitrary random wobble.
- **BALNEA / flow:** short bounded delay, resonant channels, filtered repeats and controlled feedback. Memory is a flow, not a generic wash.
- **APOTHECA / extraction:** lightweight analysis of envelope, transient slope and a few fixed probes; use extracted features to shape another source.
- **COSMOGRAPH / alternatives:** two compact parameter hypotheses around the played root. Only the selected branch becomes the sounding present.
- **GLYPH / phrase:** deterministic, bounded event descriptors preserve intervals, durations, articulations and contour—not audio recordings.

### First playable recipe: ROOT / PHASE ARCHAEOLOGY

This is the recommended first new synthesis experiment.

- The player plays a note.
- The engine retains a very small, bounded per-voice phase/material residue.
- The next note can inherit a controlled trace, creating continuity without simply repeating the previous pitch.
- ROOT establishes the material; GROW increases the influence of the residue; BLOOM exposes a more transformed outcome.
- The original note remains the audible reference. Any alternate outcome remains PREPARED or HYPOTHETICAL until the player selects it.

Implement behind a feature flag. Compare against the existing sound at full polyphony and in one-core fallback. Measure CPU, RAM, fixed-point range, DC, aliasing and transition clicks before enabling by default.

### Second playable recipe: BALNEA / MEMORY CHANNELS

Start with the existing ORBIT/ECHO FX path and its measured telemetry. Make TIME, DEPTH and SPACE feel like flow, persistence and placement. Do not add a large convolution or long delay engine before memory and CPU headroom are measured.

## 7. Physical control is the manuscript's grammar

Preserve the verified hardware. No assumed touchscreen, encoder push, pressure, aftertouch, per-key velocity, RGB LEDs or new buttons.

### Four encoders — stable roles

| Control | Performance role | Musical question |
|---|---|---|
| K1 — MATERIE | TIMBRE / material | What is this sound made of? |
| K2 — LEVEN | MOTION | How does it change? |
| K3 — PULSE | RHYTHM / TIME | How does it unfold and recur? |
| K4 — WERELD | SPACE | Where does it exist? |

When the player enters a genuine context such as FX, labels and values must change to that context's real ownership (MATTER, MOTION, TIME, SPACE). The displayed value must come from the same authoritative state that controls the DSP.

### Five gesture triads — verbs, not menu shortcuts

The 15 upper keys retain their five verified groups. Each group uses ROOT / GROW / BLOOM as a momentary three-stage influence:

- **MATERIE:** reveal → add → transform.
- **LEVEN:** begin → develop → branch.
- **PULSE:** establish → repeat → unfold.
- **WERELD:** place → distribute → expand.
- **VERBINDING:** link → exchange → graft.

The gesture is an eased offset around the encoder's base value. Priority remains BLOOM > GROW > ROOT. Releasing a key returns to the next held level or the base value. Clear gesture state safely on all-off, reset and relevant context exit. Do not save momentary gesture state as a preset.

### Twelve lower keys

The 12 lower keys remain note keys in every mode. They are the player's direct connection to the instrument, not navigation buttons.

### LEDs and feedback

Use existing LED capabilities and semantics. Distinguish inactive, available and active states through the supported brightness/state levels. Keep the current step/active-state convention. Never imply a capability the hardware does not have.

## 8. The 240×240 folio must breathe without becoming busy

Keep a stable visual hierarchy across all lenses:

- **Header:** current lens, selected species/recipe/context.
- **Main folio:** the living musical process and its relationships.
- **Keyboard register:** 12 note keys, 15 gesture keys, octave and held state.
- **Control footer:** K1–K4 roles, values and transient focus feedback.

The folio itself should be irregular and organic; the control information should be stable and easy to scan. Use the actual 240×240 renderer's font metrics and drawing bounds. Never sacrifice key-state clarity for decoration.

### Visual state grammar

- ACTUAL: solid, clear ink contour.
- PREPARED: lighter or incomplete contour with a clear label.
- REMEMBERED: marginal inscription or vessel mark.
- HYPOTHETICAL: open/dashed branch, visually quieter than the sounding root.

Use line style, shape and position as well as brightness so meaning does not depend on colour alone.

### Motion grammar

- Envelope changes the plant's tension or breathing.
- A real modulation phase moves along a radial orbit.
- Measured wet history fills a channel or vessel.
- A selected branch becomes solid only when selected.
- A phrase mark appears only after a real note/gesture event.
- Static state produces static drawing.

No independent animation clock may pretend that DSP is moving. Redraw only when relevant state changes; simplify visuals before audio when CPU pressure rises.

## 9. Play, shape and explore — one instrument, not three menus

- **PLAY:** keys always work; current sound and core roles remain visible.
- **SHAPE:** encoders and momentary gestures alter the current musical object in the existing context.
- **EXPLORE:** existing world, preset and context navigation reveal recipes, memories and alternate branches.

These are priorities of information, not new pages or new button assignments. The player must always have a predictable way back to the current playable sound.

## 10. Progressive implementation — keep it real

### Pass 1 — complete the living folio UI
- Finish the persistent header, folio, keybed and K1–K4 hierarchy.
- Validate Morphic and FX ownership and value feedback.
- Verify all four lenses and ORBIT/ECHO geometry in the emulator.
- Preserve every existing control and key route.

### Pass 2 — COSMOGRAPH as a truthful map
- Show only existing selectable worlds/species/recipes and real transitions.
- Reuse existing navigation controls; do not invent a new selection gesture.
- Distinguish selected, available, unavailable and hypothetical destinations.
- Keep a direct route back to PLAY.

### Pass 3 — GLYPH musical memory
- Agree a fixed-size event descriptor with input/DSP owners.
- Define event ownership, update timing, overflow, reset and all-off semantics.
- Group motifs deterministically from actual note and gesture events.
- Keep remembered motifs separate from saved presets.
- Audition or select only through verified existing controls; never autonomously play or silently overwrite.

### Pass 4 — first new sonic specimen
- Prototype PHASE ARCHAEOLOGY behind a feature flag.
- Compare with the existing oscillator and envelope.
- Measure full-polyphony CPU/RAM, one-core fallback, DC, peak, aliasing, mono fold-down and transition clicks.
- Expose only real telemetry to the UI.

### Pass 5 — connect image, sound and gesture
- Make ROOT/GROW/BLOOM influence the same meaningful relationships in the sound and drawing.
- Map each lens to the same selected recipe and active state.
- Add no new visual mark until its source state is defined.
- Tune the experience by playing it, not by screenshot aesthetics alone.

## 11. Engineering invariants

- Fixed-size state; no dynamic allocation in audio processing.
- No locks, UI calls, logging or waiting in the audio interrupt.
- Audio processing never waits for UI.
- Preserve dry/bypass route and safe feedback bounds.
- Preserve 12 note keys, 15 gesture keys, octave, SAVE, GLO, MASTER, ALGORITHM, SELECT, MIDI and update-mode chord.
- Preserve second-core operation and one-core fallback.
- No autonomous note generation in the first CHRONOMANCY implementation.
- No fake telemetry, invented Voynich translations or hypothetical state drawn as audible.
- Feature-gate experimental DSP until measured.
- Hardware validation is separate from host tests and emulator captures.

## 12. Acceptance: does it feel like one living manuscript?

A release candidate is not accepted merely because it compiles.

1. A player can immediately play notes without navigating away from the folio.
2. Every encoder and gesture has a clear, truthful, context-correct meaning.
3. A note's visual growth corresponds to its actual sound and envelope.
4. ASTROLABE motion corresponds to real modulation phase and recurrence.
5. BALNEA channels correspond to actual stored or measured memory.
6. COSMOGRAPH passages correspond to real available transitions.
7. GLYPH marks correspond to real bounded events.
8. Prepared and hypothetical branches never masquerade as sounding voices.
9. Switching lens does not change the sound.
10. The instrument remains stable at full polyphony and in one-core fallback.
11. CPU pressure simplifies visual detail before compromising audio.
12. The player can understand the basic controls without understanding the manuscript.

**Final design test:** close your eyes and play. The instrument should have a recognisable sonic grammar. Open your eyes: the folio should show why the sound is behaving that way. Touch a control: the sound and folio should respond as one instrument.
