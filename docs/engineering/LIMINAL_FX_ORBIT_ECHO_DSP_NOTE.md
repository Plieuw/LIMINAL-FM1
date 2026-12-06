# LIMINAL — ORBIT & ECHO: DSP, input and integration note

**Answers:** `LIMINAL_FX_ORBIT_ECHO_AGENT_HANDOFF.md` §7 (DSP agent, firmware/input agent, integration agent).
**Code:** `firmware/src/fx.c` (DSP and the state the screen may read), `firmware/src/models.c` / `keys.c` (the 15
upper keys in the FX layer), `firmware/src/ui.c` (FX button, SELECT, KNOB 1–4, FX LED: the minimum, no drawing).
**Status:** host-tested (all tests, ASan/UBSan, ThreadSanitizer, CI); **not yet run on an FM-1**. The visual
expression of ORBIT/ECHO in the four lenses is the UI agent's: this note gives it the state to draw from.

## 1. Target configuration (from the source)

- Audio: `synth_render` in the audio interrupt, blocks of `CTL` = 32 frames, I2S at ~44,117.6 Hz (`FS` 44100
  nominal), interleaved Q15 stereo out. The FX run on **core 0, after both cores' voices are summed and before
  MASTER**: the second core and its one-core fallback are untouched (the two-core tests stay bit for bit).
- Memory (`firmware/app.ld`): RAM (.data + .bss) 72 KiB, POOL 360 KiB (69 KiB used before; the linker comment already
  reserves it for "FX lines"). The FX take **64 KiB in .pool** (`fx_buf`: 2 × 16,384 × int16) and ~120 bytes of
  state in .bss. No allocation, no locks, no I/O.
- Maximum delay: ORBIT reads at full rate (~10 ms used). **ECHO runs at a quarter rate (11,025 Hz) since v0.9.5**,
  so its line holds ~1.49 s: every division fits down to ~40 BPM. The screen should still show the real time
  (`delay_ms10`), not the division's ideal.

## 2. Public state and parameters

| Name | Range | Kind | Owner / writer |
|---|---|---|---|
| `fx_org` | 0 OFF, 1 ORBIT, 2 ECHO (3 GLASS, 4 ASH only with `FX_LAB`) | base | main loop (SELECT in the FX layer) |
| `fx_lvl[0..3]` MATTER, MOTION, TIME, SPACE | 0..127, defaults 48 48 64 64 | base (not saved yet) | main loop (KNOB 1–4 in the layer) |
| `fx_layer` | 0 / 1 | UI context | main loop (FX button; closes on another view) |
| `fx_gesture[0..4]` | depth 0..3 (ROOT 1, GROW 2, BLOOM 3) | momentary offset | audio (the 15 keys, only while `fx_layer`) |
| `fx_growth[0..4]` | Q8.8 0..3 | smoothed (an eighth of the way a block) | audio |
| `fx_tel_t` via `fx_snapshot()` | see below | smoothed + measured | audio writes once a block; main loop reads |

The DSP value of each dimension is `knob + curve(growth)`, curve 0 / 12 / 28 / 48 (ROOT / GROW / BLOOM), clamped to
0..127. VERBINDING (the fifth triad) adds 0 / 10 / 22 / 36 to the feedback (Q7).

**What the screen may read** — only through `fx_snapshot(&t)` (a sequence counter: a coherent copy, never half a
block's values):

| Field | Meaning | Measured or parameter |
|---|---|---|
| `org` | the organism sounding now (after the crossfade; OFF while switching through) | state |
| `matter motion time space` | the four values the DSP uses this block (knob + eased gesture) | smoothed parameter |
| `fb_q7` | feedback, Q7 (0..127 = 0..~1) | parameter |
| `wet_q7` | wet amount after the crossfade | parameter |
| `delay_ms10` | the delay the taps read at, ms × 10 (ORBIT: the centre of the sweep; ECHO: the smoothed time) | smoothed parameter |
| `lfo_phase` | ORBIT/ECHO modulation phase, 0..65535 | state |
| `wet_peak` | the wet signal's peak, Q15, falling by 1/16 a block | **measured** |

Only `wet_peak` is a measurement. Echo "energy", tap levels or repeat counts are not published: the UI should draw
repeats from `delay_ms10`, `fb_q7` and `wet_peak`, not invent a per-tap level.

## 3. The organisms (first milestone)

- **ORBIT** — one short modulated delay per side: centre 300 + TIME samples (~6.8–9.7 ms), swept ±(20 + 2 × MOTION)
  samples by a sine LFO (~0.1–2 Hz from MOTION), left and right in opposite phase (width, mono-compatible: the mono
  sum is a chorus). MATTER sets a little feedback (flange colour, ≤ ~0.8). SPACE sets the wet.
- **ECHO** — a ping-pong delay on the shared beat: TIME picks 1/16, 1/8, dotted 1/8 or 1/4 of the current BPM
  (ALGORITHM's tempo), glided in at a sixteenth of the way a block (a tape-like bend, no jump). In on the left, across
  to the right and back; in the loop a low-pass (~2.6 kHz) and a high-pass (~120 Hz: no rumble, no DC building);
  feedback 0.45–0.9 from MATTER (+ VERBINDING); MOTION adds a little wow. SPACE sets the wet. At a quarter rate,
  in and out as HAWK CHUA's tempo delays (`shimmer.c` `fx_delay`, already run on the FM-1): the mean of four in,
  linear between quarter samples out, smoothed a little.
- **Both:** the wet glides across each block (per-sample interpolation, as HAWK CHUA's MIX), so turning SPACE or a
  gesture never steps the level at a block edge.

GLASS (a comb tuned to the last note) and ASH (drive, bits, a held sample) are in the code but not offered by SELECT
(handoff §6: out of the first milestone). Build with `FX_LAB=1` to try them.

## 4. Transitions

```
OFF --SELECT--> ORBIT --SELECT--> ECHO --SELECT--> OFF
any change: the old wet fades out over ~23 ms (32 blocks), then the new organism starts with an empty memory
            (ORBIT never plays ECHO's history) and fades in over ~23 ms
FX button:  opens / closes the layer only; the organism keeps sounding (its tail is not erased)
CPU pressure 3 (the guard's last step before voices): as SELECT to OFF (with the wavefolder), back when it eases
panic / ALL OFF: the FX gestures end; the organism keeps its tail
```

The 15 upper keys: in the layer they set `fx_gesture` (BLOOM > GROW > ROOT within a triad, release reveals a lower
held depth), outside it the Morphic synth gestures, as before. Opening or closing the layer ends whatever the field
was doing in the other layer, and keys still held count as pressed again in the new one. A KIEM seed keeps playing.

## 4a. Reply to `LIMINAL_FX_VOYNICH_INTEGRATION.md` (§8, "For DSP agent")

- **Public snapshot API:** `firmware/src/fx.h` now holds `fx_snapshot_t` and `fx_snapshot()`, with the rules. The
  firmware is one translation unit (`felucca.c` includes every `.c`; `synth.c` includes `fx.c` before `ui.c`), so the
  functions stay `static` and ui.c calls them directly; the header is the contract of what the UI may touch.
- **Trail for drawing:** `fx_env[FX_ENV]` with `fx_env_w`: the measured wet peak, one entry per 16 blocks (~11.6 ms),
  128 entries (~1.49 s, ECHO's longest delay), so ECHO's repeats and their decay can be drawn from real values
  instead of `fb_q7` heights or an animation. Lossy ring, main-loop read.
- **Encoder isolation:** the guards of commit `0bd6411` are kept. For the record: `panel_enc()` consumes the
  detents it returns, so the FX branch (which runs first) already left nothing for the synth handlers; the guard
  makes that explicit and also keeps HOME + SELECT from changing the world in the layer. Regression test added in
  `tests/ui_shot.c` ("FX layer: SELECT and KNOB 1 change the FX only ...", and the reverse once closed).

## 5. Budget

- RAM: 64 KiB .pool + ~120 B .bss (above).
- CPU, estimated from the code (not measured on the FM-1): ORBIT ~60 integer operations a sample (two interpolated
  reads, one sine, two saturated writes); ECHO since v0.9.5 the loop a quarter of the samples plus ~12 operations
  each to bring it back to full rate. Host comparison (x86, -O2, one 32-frame block): ORBIT ~240 ns, ECHO 343 →
  250 ns (−27 %). Relative only; the FM-1 numbers come from DIAG. To measure on
  the FM-1: DIAG's HALF MAX and LATE with 8 voices and ECHO at full feedback, both cores on and core 2 off.
- Degradation: the CPU guard's level 3 turns the FX off before any voice is taken; levels 1–2 do not touch them.

## 6. Tests (`tests/liminal_test.c`, `fx_tests`)

Each organism changes the sound; stays in range at full settings; dies away after the notes (bounded feedback);
ECHO repeats after the note; two cores the same as one; off under CPU pressure 3; snapshot reads what the DSP uses
with a measured wet level; ORBIT → OFF has no step larger than steady play (the crossfade; the same test fails
without it); no DC (mean < 1 % over 1 s) and the mono sum in range; BLOOM over ROOT and release reveals ROOT; growth
returns to the knob; layer gestures leave the synth's alone and end when the layer closes. ASan/UBSan clean.

## 7. What I need / what I changed / what I could not verify

- **Need from the UI agent:** the ORBIT/ECHO drawing in the four lenses from `fx_snapshot` only (no invented tap
  levels); an FX-layer view of the four values and the five triads (the code now only uses the status line).
- **Changed for others:** `fx.c` is new and included by `synth.c` (before `synth_kill`); `model_control_update`
  routes the field to `fx_gesture` while `fx_layer`; `ui.c` gained the FX button, SELECT/KNOB handling inside the
  layer and the FX LED (no drawing changes).
- **Not verified:** anything on the FM-1 (CPU, sound, LEDs); FX settings are not saved yet.
- **Next owner / task:** UI agent — draw ORBIT/ECHO from the snapshot in MANUSCRIPT first; then the user's
  hardware check of DIAG with ECHO on.
