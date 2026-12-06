# LIMINAL — FX source audit (ui/voynich-codex)

**Audited ref:** `ui/voynich-codex` at `f016b32903583aa7fe8b652ed10c4d5f585a6609`  
**Date:** 2026-12-06  
**Scope:** verify the first ORBIT/ECHO handoff against the current firmware source.  
**Status:** source inspection only; no build, hardware test or DSP implementation is claimed.  
**Superseded (6 Dec 2026):** FX entry, routing and the ORBIT/ECHO DSP were built afterwards (`fx.c`, `fx.h`); see `LIMINAL_FX_ORBIT_ECHO_DSP_NOTE.md`. Kept as the record of the source before that.

## Confirmed facts

### Audio path and budget

- `firmware/src/audio.c`: `audio_block()` calls `keys_block()`, then `synth_render(out, n)`, then optional `uac_tap(out, n)`.
- The audio ISR renders each 128-frame half in 32-frame `CTL` blocks.
- `firmware/src/core.h`: nominal `FS=44100`, I2S clock approximately 44,117.6 Hz, `CTL=32`, `HALF_FRAMES=128`, `NVOICE=8`.
- `synth.c` renders interleaved Q15 stereo. The second core renders alternate voices; the host/one-core fallback is explicitly supported.
- The CPU guard in `audio.c` reacts to late halves or load above roughly 90%: it first reduces optional visual/behaviour/wavefolder work and then reduces the voice ceiling to a minimum of four. It recovers gradually below roughly 50%.
- These facts do **not** establish spare CPU or RAM for delay buffers. The ORBIT/ECHO DSP agent must still inspect linker regions and measure worst-case load before allocating state.

### Physical controls and FX entry

- `firmware/src/panel.c` defines `B_FX` as physical button label index 0; its measured matrix button ID is 2.
- `firmware/src/ui.c` builds `pressed` from `fm1_input_edges(0) | rm_btn`, so the general button-edge path is available to the main-loop UI.
- In the audited `ui_input()`, the handled buttons are GLO, OCT−, OCT+, SAVE. There is no `B_FX` branch and no FX context state. Therefore the FX button exists in the panel map, but FX entry/exit is **not implemented** on this ref.
- `firmware/src/keys.c` routes local keys 0–11 to note-on/note-off and keys 12–26 to `model_control_update()`. This routing currently has no FX-mode branch.
- The Morphic gesture engine is already momentary and has its own held/depth state. An FX implementation must keep separate FX gesture state and only route the upper 15 keys differently while FX context is active.
- `ui_leds()` currently lights active physical buttons and the Morphic triads, but has no FX-mode indication beyond the ordinary physical button state.

### UI and parameter ownership

- `sys.h` currently has no FX context, FX organism, or FX parameter fields.
- `ui.c` currently maps SELECT to synth mode (except NETWORK), PRESETS to character, KNOB 1–4 to the four synth levels, and ALGORITHM to tempo/coupling. FX context must explicitly override only the intended controls and restore these meanings on exit.
- The four existing visual worlds are already selected through HOME + SELECT. The FX layer should reinterpret their existing rendering, not add a fifth world.
- The screen reads live voice snapshots and Morphic state. There is no published FX telemetry contract yet; do not draw wet energy, echo tails or modulation measurements until DSP exposes those values safely.

## Integration implications

1. **Input/UI must land before or with DSP integration:** add an explicit FX context state and a verified B_FX edge handler; define entry/exit behaviour and LED acknowledgement.
2. **Preserve note keys:** keep keys 0–11 as notes in all contexts. Route only keys 12–26 to a separate FX gesture handler while FX context is active.
3. **Preserve existing gestures:** leaving FX mode must clear FX-held gestures without disturbing Morphic state outside FX mode. All-off/reset must clear both safely.
4. **Encoder multiplexing:** SELECT and KNOB 1–4 need context-aware dispatch; ALGORITHM remains global tempo unless an explicit later design changes it. Do not silently repurpose SCL/ENV/LFO/EDIT/ARP/SEQ/REC.
5. **Audio integration:** insert a bounded post-synth stage only after DSP reports exact state size, CPU cost and safe snapshot/telemetry semantics. Keep the dry path and one-core fallback.
6. **No speculative hardware assumptions:** the panel map confirms button/encoder IDs, but not additional per-key velocity, pressure, aftertouch, encoder push or per-key PWM.

## Next implementation order

1. Input/UI agent: implement FX context entry/exit and separate upper-key gesture routing, with tests for key preservation, overlap, release, all-off, reset and octave/update chord.
2. DSP agent: publish measured RAM/CPU budget and a minimal ORBIT/ECHO API before adding delay memory.
3. UI agent: display only confirmed FX parameters and telemetry; keep all four visual worlds.
4. Integration: run host tests and firmware build; hardware validation remains a separate explicit gate.
