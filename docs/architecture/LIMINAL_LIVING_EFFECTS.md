# LIMINAL — The Living Effects
## Ensoniq-inspired FX architecture and Morphic keyboard interaction

**Branch:** `ui/voynich-codex`  
**Status:** stages A and B implemented in `firmware/src/fx.c` (with first, small GLASS and ASH); host-tested, not yet hardware-validated  
**Purpose:** define an expressive effects instrument that belongs to LIMINAL's living musical world rather than adding a conventional pedalboard.

## 1. Design intention

LIMINAL's effects should feel like transformations of the instrument's acoustic world. The inspiration is the exploratory, performative character of classic Ensoniq multi-effects: combinations of modulation, delay, pitch movement, resonant filtering, saturation and space that can become an instrument in their own right.

This is an aesthetic and interaction reference, not an attempt to reproduce a particular Ensoniq algorithm or copy proprietary implementation.

The FX layer follows the existing LIMINAL principles:

- The player and instrument have equal initiative; effects never take control away from the player.
- Effects respond to musical events and gestures, not only static parameter values.
- One shared, bounded DSP architecture; not four independent heavyweight engines.
- The sound remains playable and intelligible at extreme settings.
- Audio always has priority over UI.
- No new hardware assumptions: only existing buttons, encoders, key-down/up events and available musical state.

## 2. Four effect organisms

The FX selector (physical SELECT encoder while the FX layer is active) chooses one of four related organisms. They share common controls and modulation sources.

| Organism | Character | Core processes |
|---|---|---|
| ORBIT | A moving cloud around the voice | chorus, short modulated delay, restrained micro-pitch spread, stereo motion |
| ECHO | Memory that branches through time | tempo-related multi-tap delay, cross-feedback, evolving tap levels |
| GLASS | Harmonic reflections and metallic light | resonant comb modes, tuned feedback, gentle spectral emphasis |
| ASH | Matter breaking into new grains | waveshaping, controlled saturation, sample/bit character, transient emphasis |

The first implementation should favour one or two high-quality bounded primitives per organism. Do not build a large delay network, pitch-shifter bank or convolution reverb before profiling proves that the FM-1 can support it.

### Shared architecture

A single post-voice stereo FX stage receives the summed dry signal and produces a wet signal. It owns a fixed, statically allocated memory budget, bounded feedback, fixed-point state and deterministic processing. The dry path must remain available at all times.

The first DSP milestone should compare:
- a short modulated delay / all-pass structure for ORBIT;
- a small tempo-related delay line with controlled cross-feedback for ECHO;
- one or a few stable resonant modes for GLASS;
- a bounded nonlinear shaper for ASH.

Choose delay length, memory footprint, feedback limits and maximum CPU cost only after checking the actual linker memory map and measuring the worst-case audio load on both-core and one-core operation. No speculative large buffers.

## 3. Physical interaction: FX button opens a different reading of the same keyboard

The physical **FX** button is the explicit entry/exit for the FX layer. It does not create another screen or replace the four visual lenses. The same canvas changes its emphasis and labels to show the active FX organism and its live response.

The 12 pitch keys remain exactly as they are: they play notes and are never repurposed by FX mode.

The 15 Morphic keys (physical keys 12–26) remain the FX gesture surface while FX mode is active. The five adjacent triads keep their physical positions and ROOT / GROW / BLOOM hierarchy, but take on effect-specific meanings:

| Existing triad | FX role | ROOT | GROW | BLOOM |
|---|---|---|---|---|
| MATERIE | DRIVE / TONE | soften or brighten | add harmonic density | open stronger saturation / shaping |
| LEVEN | MODULATION | introduce movement | deepen movement | combine envelope and LFO influence |
| PULSE | TIME | establish rhythmic echo / motion | add related taps or subdivisions | extend rhythmic memory and bounded feedback |
| WERELD | SPACE | widen the image | increase diffusion / movement | unfold a larger spatial field |
| VERBINDING | FEEDBACK / BLEND | connect dry and wet | increase interaction between repeats / modes | approach a controlled hold or freeze-like sustain |

These are momentary gestures, not five permanently latched switches. A held key guides a bounded eased curve outward; release lets it return organically. Multiple triads may be held together. Within each triad, BLOOM has priority over GROW, which has priority over ROOT, exactly as in the existing Morphic key logic.

FX mode must not overwrite the saved base values of TIMBRE, MOTION, RHYTHM, SPACE or Morphic Coupling. FX gesture state is separate from the current five Morphic synth gestures, and must be cleared safely when FX mode exits, on all-keys-off, and on panic/reset.

## 4. Four encoders and obvious musical modulation

While FX mode is active, the four performance encoders receive concise contextual labels. Their normal meanings return unchanged when FX mode exits.

| Encoder | FX label | Primary role |
|---|---|---|
| KNOB 1 | MATTER | drive / tone / spectral density |
| KNOB 2 | MOTION | modulation depth and movement character |
| KNOB 3 | TIME | delay time or tempo division; sync to the existing BPM |
| KNOB 4 | SPACE | wet width / diffusion / spatial balance |

The four encoders are continuous base-value controls. The 15 keyboard keys are momentary gestures around those values.

### Musical modulation sources

Use existing information already present in the instrument; do not invent sensors or require extra controls.

1. **Envelope follower:** each voice's real envelope can open or close modulation and spectral brightness. A short note produces a different response from a sustained note.
2. **LFO:** a bounded phase-continuous modulation source supplies slow cyclic movement. Its rate can be free-running or derived from the current BPM.
3. **Tempo and beat phase:** ECHO and tempo-related ORBIT movement can follow the existing beat accumulator and rhythmic divisions.
4. **Pitch tracking:** note pitch can select or gently bias resonant modes and delay modulation intervals. Keep this musically bounded; do not turn every note into an uncontrolled pitch shifter.
5. **Morphic coupling:** the current character's coupling and the five Morphic gestures can influence effect relationships at a reduced, bounded depth. FX must not create a feedback loop that changes the synth's own saved base parameters.
6. **Musical memory:** a later phase may let the last phrase's contour influence the next FX movement. This should be deterministic, subtle and opt-in; do not add randomness that obscures a player's timing.

A modulation source is a relationship, not an additional user-facing menu. The player should hear the result and see a small indication of the active source in the current visual lens.

## 5. UI and LED language

The FX button LED indicates that the FX layer is active. It must not be confused with the FX amount or wet level.

The 15 key LEDs keep the existing physical grammar:
- dim = available control position;
- mid = ROOT landmark / held lower depth;
- full = winning active depth;
- bounded breath = an evolving or returning gesture, only where the existing LED driver supports it.

The screen should show:
- active organism name and a small distinctive signature;
- four encoder labels and their current values;
- five gesture roots and their ROOT / GROW / BLOOM state;
- actual modulation sources currently contributing (ENV, LFO, BEAT, PITCH, MORPH);
- a compact dry/wet indication derived from real DSP state.

Do not draw virtual knobs, touch controls or a new fifth visual world. CONSTELLATION, ORGANISM, TERRAIN and MANUSCRIPT remain the four lenses. MANUSCRIPT may render the FX organism as a living vessel, ripple, orbit, glass seal or ash/glyph trace; the other lenses show a quieter signature.

## 5A. The FX world is interactive, not an illustration

Time, depth and space are not decorative graphics behind a conventional effects panel. They are the live, manipulable model of the FX signal.

The display is a responsive instrument surface. It must continuously reflect real DSP state and react to the player's physical input. The player can read the sound's current condition at a glance, then change it directly with the existing controls.

### Three coupled dimensions

- **TIME — the path through memory:** delay interval, rhythmic subdivision, repeat spacing, modulation phase and the relation between current sound and its echoes.
- **DEPTH — how far sound enters the world:** feedback amount, resonant intensity, spectral transformation, diffusion density and the balance between immediate and remembered sound.
- **SPACE — where sound unfolds:** stereo position/width, orbit, diffusion, reflections and the relationship between near and distant layers.

These are not three independent effect knobs. They form a coupled coordinate system. For example, increasing DEPTH can make a short ECHO become a denser memory; increasing SPACE can distribute those memories; changing TIME can alter how their paths overlap. Coupling is bounded and always reversible.

### Direct manipulation with the real controls

The player should be able to affect the representation, not merely watch it:

- **KNOB 3 / TIME** moves the temporal structure: the displayed orbit/tap spacing changes as the real delay or modulation timing changes.
- **KNOB 4 / SPACE** expands or contracts the spatial field: the visual width and layer separation follow the actual DSP parameter.
- **KNOB 2 / MOTION** changes the rate and character of movement: paths visibly accelerate, slow down or become more fluid.
- **KNOB 1 / MATTER** changes the density and texture of the traces: the display responds to drive, resonance or spectral emphasis.
- **Morphic triads** act directly on the selected FX organism. ROOT establishes a relation, GROW develops it, BLOOM unfolds it further. Their visual traces grow while held and recede on release, matching the eased DSP response.
- **SELECT** changes the active organism. The same TIME / DEPTH / SPACE world is reinterpreted, not replaced by an unrelated page.

The 12 note keys remain playable throughout. Note-on events may seed or excite the visual field; note-off and envelope release should visibly and audibly let those traces decay. The 15 non-note keys remain the expressive FX gesture field in FX mode.

### Voynich as a living spatial grammar

MANUSCRIPT should be the richest view of this interaction, not a static fake transcription. It combines six grammars as visual behaviours:

- HERBARIUM: traces branch and grow as modulation unfolds.
- ASTROLABE: cycles and temporal relationships become rotating or nested paths.
- BALNEA: delay and feedback appear as connected pools, ripples and return currents.
- COSMOGRAPH: near/far layers and nested spatial relationships.
- APOTHECA: resonant and spectral energy appears as contained ingredients or vessels.
- GLYPH: repeatable, seed-derived marks encode phrase and modulation relationships.

The marks must be generated from actual parameter and signal state. They must not imply hidden measurements or invented controls. The other three lenses remain useful, quieter readings of the same state:
- CONSTELLATION emphasizes relationships and trajectories.
- ORGANISM emphasizes envelope, growth and living modulation.
- TERRAIN emphasizes distance, density and spatial topology.

### Interaction feedback loop

Every physical gesture follows one coherent cycle:

1. **Touch/press:** immediate LED acknowledgement and a visible focus/selection change.
2. **Move/hold:** the relevant time/depth/space structure evolves in step with the eased parameter value.
3. **Release:** the temporary influence recedes; the visual trace follows the same return curve.
4. **Musical response:** the actual sound changes in parallel, with no UI dependency in the audio path.
5. **Memory:** only deliberate musical developments may leave a subtle trace in MANUSCRIPT; momentary FX gestures are not silently saved as permanent settings.

No touchscreen, encoder push, pressure sensing, velocity sensing or virtual controls may be assumed. Interaction uses the verified physical controls and their existing event paths. The UI is observational and responsive; the DSP remains authoritative.

## 6. Button and navigation behaviour

- FX press toggles the FX layer on/off.
- SELECT rotation chooses ORBIT → ECHO → GLASS → ASH, wrapping in both directions.
- KNOB 1–4 control the four FX base values while active.
- ALGORITHM retains its global tempo function. Tempo changes therefore continue to affect tempo-synchronised FX.
- HOME combinations retain their current documented meanings outside FX mode. No new HOME combination is required for the first FX pass.
- The 12 pitch keys, octave controls, MIDI note streams, SAVE, GLO and update-mode gesture remain unchanged.
- FX state is not silently persisted in the first implementation. A later versioned settings change may save the selected organism and base values after backward-compatibility tests.

## 7. Real-time and safety constraints

- The FX stage runs in the audio path with a strict, measured worst-case budget.
- No allocation, locks, blocking calls, UI work, BLE work or USB work in the audio ISR.
- Fixed-size buffers only; every feedback path is mathematically bounded and state is clamped.
- No NaN/float dependency; prefer tested fixed-point arithmetic.
- Keep a dry bypass path and a safe reset path.
- If the second core is unavailable, the one-core path must remain stable. FX complexity must be reduced or disabled gracefully if the measured CPU guard requires it.
- Voice stealing, all-off, reset and FX-layer exit must not leave a delay/feedback state that can grow without bound.
- Avoid abrupt parameter discontinuities; smooth changes and prevent clicks on mode changes.
- Test peak level, DC offset, feedback stability, worst-case CPU, memory, one-core fallback and eight-voice operation.

## 8. Implementation stages

### Stage A — input and UI contract
- Add FX layer state in the main-loop/UI domain.
- Assign the physical FX button to enter/exit.
- Contextualise SELECT and KNOB 1–4 only while FX is active.
- Route the 15 non-note keys to a separate FX gesture state, preserving the existing Morphic synth gesture state.
- Add clear LEDs and labels; ensure 12 pitch keys remain untouched.
- Add input-path tests for press/release, overlapping triads, mode exit, all-off and octave/update gesture coexistence.

### Stage B — first DSP primitive
- Audit linker RAM and current CPU headroom.
- Implement a small bounded shared stereo FX stage with a guaranteed dry path.
- Start with ORBIT and ECHO only; measure before adding more.
- Test deterministic output, clipping, feedback decay, reset, all-off and one-core fallback.

### Stage C — expand organisms
- Add GLASS resonant modes and ASH nonlinear shaping as measured increments.
- Match loudness across organisms and keep a useful range at conservative settings.
- Add envelope, LFO, beat and pitch modulation in independently testable steps.

### Stage D — living visual response
- Render only actual FX state and modulation contributions.
- Add small family-specific signatures to the four existing visual lenses.
- Validate readability and frame cost on the 240×240 display.

### Stage E — hardware validation
- Listen on a physical FM-1 at low and high voice counts.
- Measure CPU and memory on both-core and fallback operation.
- Validate all four organisms, key gesture combinations, MIDI input, BLE/SYNAPTIC operation and sustained feedback.
- Do not call the FX engine release-ready before these checks.

## 9. Acceptance criteria

1. FX button enters and exits a clearly indicated FX layer.
2. The 12 pitch keys continue to play the same notes in FX mode.
3. The 15 non-note keys control FX gestures with ROOT / GROW / BLOOM priority and organic easing.
4. Four encoders control FX base values only while FX mode is active; their original roles return immediately on exit.
5. Tempo, envelope, LFO, pitch and Morphic sources influence FX only within documented bounds.
6. No FX gesture overwrites the existing synth parameter bases.
7. No stuck gestures, stuck notes, unstable feedback or abrupt output discontinuities.
8. Tests cover overlapping gestures, release, mode exit, all-off, reset, MIDI, eight voices and one-core fallback.
9. All four visual lenses show the same active FX reality without adding a new lens.
10. Physical FM-1 listening and CPU/memory profiling are recorded before release claims.

---

**Core idea:** the player does not merely switch an effect on. The player opens a different way for the instrument to remember, move, resonate and transform its own sound.
