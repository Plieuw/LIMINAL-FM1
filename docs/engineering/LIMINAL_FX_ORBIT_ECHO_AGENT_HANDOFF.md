# LIMINAL — ORBIT & ECHO: cross-agent implementation brief

**Branch:** `ui/voynich-codex`  
**Status:** DSP, input routing and integration answered in `LIMINAL_FX_ORBIT_ECHO_DSP_NOTE.md` (host-tested, not on hardware); the four lenses' drawing is open  
**Design owner:** LIMINAL UI / musical interaction  
**Audience:** DSP, firmware/input, UI/visual, test and integration agents

## 1. Assignment

Build the first playable LIMINAL effects layer around two organisms:

- **ORBIT:** moving identity — chorus-like short modulated delay, restrained vibrato/flange/phase character and optional stereo movement.
- **ECHO:** musical memory — tempo-related delay taps, filtered repeats, controlled feedback and spatially distributed echoes.

Do not build two unrelated effect boxes. They are two musical readings of a shared, bounded TIME × DEPTH × SPACE engine. The interface, gestures and DSP must describe the same state.

This brief is subordinate to:
- `docs/architecture/LIMINAL_LIVING_EFFECTS.md`
- `docs/engineering/LIMINAL_UI_AGENT_CONTRACT.md`
- `docs/engineering/LIMINAL_PHYSICAL_CONTROL_AUDIT.md`
- `docs/architecture/LIMINAL_VOYNICH_SYNTHESIS_GRAMMARS.md`

## 2. Source facts the implementation must respect

The current audio path in `firmware/src/audio.c` is:

`keys_block() → synth_render(out, n) → optional uac_tap(out, n)`

It runs in the audio interrupt, in bounded `CTL` frame blocks, and `synth_render` produces interleaved Q15 stereo. The CPU guard already reacts to late halves and sustained load by reducing optional synthesis work and eventually voice count. Do not assume spare CPU.

The physical interface audit is authoritative:
- 12 local pitch keys remain notes, including in FX mode.
- 15 upper keys are momentary control gestures, currently routed through the Morphic control path.
- FX button currently has no established active FX-layer behaviour in the existing UI input handler; verify before assigning it.
- Seven encoders are rotary inputs; no encoder push is available.
- Do not assume velocity, pressure, aftertouch, touch screen or arbitrary per-key PWM.
- Preserve OCT−/OCT+ octave behaviour and the both-held update-mode gesture.
- Preserve external USB/TRS/BLE/SYNAPTIC MIDI note streams.

The audio path and exact source must be rechecked at the start of implementation. These notes are not permission to assume a particular free RAM budget, audio sample rate, stereo delay size or CPU margin.

## 3. Shared musical model

Three coupled dimensions define the engine:

### TIME
- ORBIT: modulation period, phase trajectory, short-delay offset.
- ECHO: beat division, tap spacing, repeat timing and phrase-scale relationships.

### DEPTH
- ORBIT: modulation excursion, perceived detune/phase intensity and wet/dry relation.
- ECHO: repeat generations, filtered feedback and persistence.

### SPACE
- ORBIT: stereo width and restrained orbit/pan relation.
- ECHO: tap placement, stereo distribution and near/far character.

The dimensions interact, but every interaction must be bounded and reversible. A control's base value is persistent only through an explicit save design; momentary gestures never overwrite it.

## 4. Physical control contract

Only use controls confirmed by the physical audit.

| Control | FX-mode behaviour |
|---|---|
| FX button | Enter/exit FX context; visible LED acknowledgement |
| SELECT encoder | Choose ORBIT / ECHO (later organisms may be added without changing navigation grammar) |
| KNOB 1 — MATERIE | Character / tone / spectral density |
| KNOB 2 — LEVEN | Movement depth / modulation amount |
| KNOB 3 — PULSE | TIME: free period or beat-related division |
| KNOB 4 — WERELD | SPACE: width, tap distribution and near/far relation |
| 15 upper keys | Five momentary triads: ROOT / GROW / BLOOM |
| 12 lower keys | Always play notes |
| ALGORITHM | Retains global tempo; tempo changes update beat-related ECHO timing smoothly |
| OCT− / OCT+ | Retain octave transpose and update gesture |
| MASTER | Retains master level |

The five gesture roots retain their established physical positions:
- MATERIE: ORBIT tone/detune character; ECHO repeat tone.
- LEVEN: ORBIT movement; ECHO evolving tap movement.
- PULSE: ORBIT modulation rate; ECHO tap subdivision/spacing.
- WERELD: ORBIT width; ECHO tap placement.
- VERBINDING: ORBIT voice/phase cohesion; ECHO bounded feedback and dry/wet continuity.

ROOT/GROW/BLOOM are momentary, smoothly eased offsets around encoder base values. Existing Morphic synth gesture state and FX gesture state must be separate. Priority within each triad is BLOOM > GROW > ROOT. Release reveals a lower held depth or returns to base. All-off, mode exit and reset clear FX gesture state safely.

## 5. Voynich UI contract: an interactive instrument map

No new fifth visual lens and no decorative fake manuscript. The same FX reality is expressed through the four existing lenses. MANUSCRIPT is richest.

- **MANUSCRIPT:** ECHO becomes connected pools, branching return currents and marginal rhythm glyphs. ORBIT becomes a living orbital diagram with moving paths and phase marks. Use ASTROLABE, BALNEA, HERBARIUM, COSMOGRAPH, APOTHECA and GLYPH as generative visual grammars only when tied to real DSP state.
- **CONSTELLATION:** show relationships between dry voice, wet returns, taps and stereo trajectories.
- **ORGANISM:** show envelope-driven growth, modulation and decay.
- **TERRAIN:** show near/far layers, density and accumulated spatial form.

Required interaction feedback:
1. Press: immediate LED acknowledgement and a legible focus change.
2. Turn: visual geometry follows the actual smoothed parameter, not the raw encoder delta.
3. Hold a triad key: corresponding branch/ring/tap grows in parallel with the DSP gesture.
4. Release: gesture and visual structure recede along the same return curve.
5. Play/release notes: visual excitation and decay follow real voice envelope and, when available, measured wet-state data.
6. Change organism: preserve the TIME/DEPTH/SPACE grammar while its interpretation changes.

Never draw a visual echo/tail/feedback energy estimate unless the DSP publishes that value. If only a parameter is known, show the parameter, not an invented signal measurement. UI rendering must read state; it must not own or block the audio process.

## 6. DSP requirements and guardrails

Before allocating any buffer, the DSP agent must report:
- exact target audio format, sample rate and frames per `CTL` block from source;
- linker RAM regions and current static/stack headroom;
- current maximum audio ISR time / CPU guard behaviour;
- proposed state and buffer sizes, in bytes;
- worst-case operation count or measured CPU cost for ORBIT and ECHO;
- behaviour with second core enabled and unavailable.

Implementation requirements:
- fixed, statically bounded memory; no allocation or locks in the audio ISR;
- deterministic fixed-point arithmetic consistent with current synth conventions;
- guaranteed dry path and smooth wet/bypass transitions;
- no unbounded feedback; clamp state and prove decay/stability;
- no discontinuous delay-head jumps; smooth time changes or crossfade bounded heads;
- phase-continuous modulation when tempo/rate changes;
- safe clearing/decay on reset and FX exit; do not unexpectedly erase a musical tail on ordinary mode exit;
- stable mono fold-down and no uncontrolled DC/peak increase;
- no UI, BLE, USB, storage or logging work in the audio ISR;
- retain one-core fallback and CPU-guard degradation behaviour.

First prototype should be deliberately small:
- ORBIT: one short modulated delay structure, with low-cost phase modulation; do not add a high-quality pitch shifter.
- ECHO: a small number of taps on a shared bounded delay memory; start mono-compatible, then add stereo/cross-feedback only if budget and tests allow.
- Share delay memory only if lifetime, indexing and concurrency are proven safe. Do not let ORBIT modulation corrupt ECHO's stored history when switching organisms.
- Keep GLASS, ASH, BALNEA and ASTROLABE out of the first DSP milestone.

## 7. Required agent deliverables

### DSP agent → UI / firmware / integration agents
Return a concise implementation note containing:
1. Public state/parameter contract: names, ranges, units and defaults.
2. Which values are base values, momentary offsets, smoothed values and measured signal values.
3. Which values are safe for the main-loop UI to read, and how snapshots are made coherent.
4. ORBIT/ECHO state diagrams and transition rules.
5. Buffer/RAM/CPU measurements and exact target configuration.
6. Failure/degradation behaviour when CPU headroom is low or core 1 is unavailable.
7. Test list and results, including stability, peak, DC, feedback decay, mode switch and reset.
8. Known limitations and any requested UI changes.

### UI / interaction agent → DSP / firmware agents
Return a concise implementation note containing:
1. Exact physical controls and event IDs used; no assumed hardware features.
2. Mapping from every encoder/triad gesture to DSP parameters.
3. Visual state contract: what is parameter state versus measured audio state.
4. LED states and precedence, including active step = 127 where applicable.
5. Entry/exit, overlapping gesture, release, all-off and octave/update gesture behaviour.
6. UI frame-cost estimate and any display constraints.
7. Any missing DSP telemetry needed for honest visual feedback.
8. Tests and screenshots/screen captures where available.

### Firmware/input agent → DSP / UI agents
Return:
1. Verified button/encoder/key event routing and ownership.
2. Whether FX button currently has a usable event path; if not, exact minimal addition.
3. Safe FX context state ownership and transition timing.
4. How upper 15 keys can route to FX gestures without disturbing Morphic gestures outside FX.
5. MIDI, panic/all-off, boot-splash and update-chord interaction results.
6. Tests and source files changed.

### Integration agent → all agents
Return a handoff summary:
1. Commit and branch; files changed.
2. API changes and ownership of shared files.
3. Build/test/CI result with exact run or command.
4. Unresolved conflicts and assumptions.
5. CPU/RAM evidence and hardware-validation status.
6. Next owner and a small, explicit next task.

## 8. Collaboration protocol — feedback both ways

No agent should silently guess another agent's API or redesign another agent's responsibility.

- Work on a separate branch from the latest agreed branch head. Suggested branches: `fx/orbit-dsp`, `fx/echo-dsp`, `fx/ui-interaction`, `fx/input-routing`, `fx/integration`.
- One owner per shared file at a time. Coordinate before touching `synth.c`, `audio.c`, `ui.c`, `keys.c` or `models.c`.
- Before coding against another agent's work, fetch the branch/commit and read its interface note. Do not code against a proposed API as if it already exists.
- If an assumption is missing, ask the owning agent in a PR comment or handoff note; do not fabricate a field, event or DSP metric.
- If implementation constraints invalidate a design requirement, report the exact constraint and offer the nearest playable alternative. Do not silently drop the feature.
- If UI asks for telemetry DSP cannot afford, DSP must explain the cost and propose a cheaper truthful signal. UI must then adapt the drawing rather than inventing telemetry.
- If DSP changes ranges, smoothing or semantics, it must tell UI and input agents before integration.
- If UI changes gesture semantics, it must tell DSP and input agents before integration.
- If input routing cannot safely distinguish FX mode, the input agent must propose a tested event/state boundary before UI or DSP proceeds.
- Every PR must state: **what I need from other agents**, **what I changed for other agents**, **what I could not verify**, and **what feedback I need**.
- Review feedback must be actionable: file/symbol, observed issue, consequence, suggested fix and test. Avoid vague approval or aesthetic preference without a concrete reason.
- Do not merge PR #1 or rewrite shared history as part of this task.

## 9. Definition of done for ORBIT/ECHO

ORBIT/ECHO are ready for integration only when all are true:
- physical FX entry/exit and SELECT behaviour work;
- 12 pitch keys remain notes and 15 upper keys perform the documented FX gestures only in FX context;
- four encoder mappings and return to normal mappings are tested;
- ROOT/GROW/BLOOM priority, overlap, release and smooth return pass tests;
- TIME/DEPTH/SPACE visuals are driven by actual state in all four lenses;
- MANUSCRIPT expresses ORBIT/ECHO using the Voynich grammars without fake transcription or invented telemetry;
- audio remains dry/bypass-safe, bounded, stable and mono-compatible;
- RAM/CPU budget is measured for dual-core and one-core operation;
- build, automated tests and CI pass for the integration head;
- hardware validation is clearly marked as done or outstanding.

**North star:** one physical gesture should be audible, visible and understandable as the same musical event. Agents should make that loop more coherent, not add independent features around it.
