# LIMINAL — ORBIT/ECHO × Voynich UI integration record

> Shared folio source of truth: [LIMINAL — Voynich Folio Atlas](../architecture/LIMINAL_VOYNICH_FOLIO_ATLAS.md).

> Shared folio source of truth: [LIMINAL — Voynich Folio Atlas](../architecture/LIMINAL_VOYNICH_FOLIO_ATLAS.md).

**Date:** 2026-12-06  
**Integration base:** `main` at `0bd64114a9b82850b56318dfe9ea3c1d6640d2d2`  
**UI design branch:** `ui/voynich-codex` (15 commits behind main, one unique source-audit commit)  
**Status:** integrated in `main`: the DSP/input milestone, the public snapshot (`fx.h`), the four-lens FX rendering and the layout pass (§13) are done and host-tested; no FM-1 hardware validation yet.

## 1. Branch reconciliation

The branches had diverged from common ancestor `f016b329`:

- `main` contained 15 commits not present in `ui/voynich-codex`, including `fx.c`, input routing, tests, and the DSP handoff note.
- `ui/voynich-codex` contained one unique commit, `7fd0a79`, adding `LIMINAL_FX_SOURCE_AUDIT.md`.
- The source-audit commit is documentation-only; the current integration work is therefore based on `main`, without rewriting either branch.

Do not force-push or merge the stale UI branch over main. Rebase/cherry-pick its unique audit document later if it is still needed; the findings are superseded in part by the implementation now on main.

## 2. What the DSP/input agent delivered

Commit `dc477303c9fb9b35d2022a1efc485fa2a6304b36` added the first ORBIT/ECHO milestone:

- `firmware/src/fx.c`: bounded post-voice stereo FX stage; ORBIT short modulated delay; ECHO beat-related ping-pong delay; dry path; feedback limits; transition crossfade; CPU-pressure bypass.
- FX context and encoder/key routing in `ui.c`, `models.c`, `keys.c`.
- `fx_snapshot` telemetry implementation: active organism, effective MATTER/MOTION/TIME/SPACE, feedback, wet level, delay time, LFO phase, measured wet peak.
- Host tests for signal change, bounds, decay, repeats, mono, DC, switching, gesture priority/return and CPU-pressure behaviour.
- GLASS/ASH are deliberately not selectable in the first milestone (unless experimental `FX_LAB` is enabled).

DSP note: `docs/engineering/LIMINAL_FX_ORBIT_ECHO_DSP_NOTE.md`.

**Validation boundary:** the agent reports host tests, ASan/UBSan, ThreadSanitizer and CI. The code has not yet been measured or listened to on a physical FM-1. CPU cost in the DSP note is an estimate, not a hardware measurement.

## 3. Integration issue found and fixed

The FX-specific encoder branch already consumed SELECT and KNOB 1–4, but the normal Morphic encoder handlers later in `ui_input()` still consumed the same deltas. One turn could therefore change both the FX organism/parameter and the synth mode/level.

Commit `0bd64114a9b82850b56318dfe9ea3c1d6640d2d2` fixes the collision:

- HOME + SELECT world changes are ignored while FX is active.
- Normal SELECT mode changes are suppressed while the Morphic page is in FX context.
- Normal KNOB 1–4 synth-level changes are suppressed while FX is active.
- The FX branch remains the owner of SELECT and KNOB 1–4 during the FX context.

This is a source-level correction. It still needs a regression test that injects encoder movement in FX context and proves the synth mode/levels remain unchanged.

## 4. UI telemetry contract — required next API step

The DSP note says the screen must consume a coherent snapshot, not inspect DSP internals or invent audio telemetry. The current implementation defines `fx_tel_t` and `fx_snapshot()` as file-local (`static`) in `fx.c`. That is not a usable cross-translation-unit UI API unless the build deliberately includes the implementation in the UI translation unit.

**DSP/integration action:** expose a small public declaration in a dedicated `fx.h` (or the project's established shared header):

- a public, stable `fx_snapshot_t` structure;
- `int fx_snapshot(fx_snapshot_t *out)`, returning success only for a coherent read;
- no public access to delay buffers, write indices or mutable audio-owned state.

Keep the sequence-counter implementation private. The UI should tolerate a failed snapshot read by retaining the last coherent display state. Never block or retry indefinitely in the audio path.

Telemetry semantics must remain explicit:

| UI element | Source | Truthful interpretation |
|---|---|---|
| Organism glyph | `org` | current organism after transition state |
| Four dimensional traces | `matter/motion/time/space` | effective smoothed DSP parameters (not raw knob positions) |
| Echo interval / orbit centre | `delay_ms10` | actual delay read by the DSP, not ideal beat division |
| Cyclic motion | `lfo_phase` | actual modulation phase |
| Feedback depth | `fb_q7` | parameter, not measured repeat energy |
| Wet/dry presence | `wet_q7` + `wet_peak` | amount plus measured wet peak; only `wet_peak` is signal measurement |

No UI may infer individual tap amplitudes, exact repeat count, phrase memory, or spatial energy from fields that are not published.

## 5. Voynich visual translation — first pass

Keep the same four visual lenses. FX changes the interpretation of the existing canvas; it does not add a fifth page or fake touch controls.

### MANUSCRIPT (primary)

- **ORBIT:** two interleaved marginal rings / orbit paths. Their separation follows SPACE; angular drift follows `lfo_phase`; trace density follows effective MOTION/MATTER. Keep it legible at the 240×240 display scale.
- **ECHO:** a chain of manuscript marks along TIME. Spacing follows `delay_ms10`; the persistence/weight of the chain follows `fb_q7`; overall ink/illumination follows measured `wet_peak` and `wet_q7`. Do not draw independent tap levels.
- **Gestures:** the five triads are five glyph families. ROOT is the seed mark, GROW adds a second contour, BLOOM opens the full glyph. The visual easing must track the audio-side eased parameter, not a separate arbitrary animation timer.
- **Release:** the glyph contracts toward the base parameter, matching the audio-side return.

### CONSTELLATION

Show ORBIT as moving relationships between existing voice points; show ECHO as temporal after-marks. Preserve pitch and pan encodings.

### ORGANISM

Show ORBIT as a slow circulation around the existing body; show ECHO as remembered folds/layers. Signal strength must fade from `wet_peak`, not a decorative pulse.

### TERRAIN

Show ORBIT as a shifting contour/current; show ECHO as spaced ridges or strata. Geometry must remain bounded and low-cost.

Across all lenses, no animation may claim new sound energy while `wet_peak` is decaying or zero. Parameter geometry can remain visible at zero signal, but distinguish potential/setting from audible energy.

## 6. Input and LED acceptance

- Keys 0–11 remain notes in FX mode.
- Keys 12–26 are momentary FX gestures only while FX context is active; outside it they retain Morphic behaviour.
- Within each triad: BLOOM > GROW > ROOT; releasing the winner reveals a still-held lower gesture.
- FX LED indicates context, not wet amount.
- Key LEDs show the active gesture depth without implying DSP telemetry they do not have.
- Closing FX clears momentary FX gestures and restores Morphic routing; it must not erase the echo tail.
- Verify octave, SAVE, GLO, MASTER, REC/KIEM, update chord and MIDI paths remain unaffected.

## 7. Required tests before calling integration complete

1. **Encoder isolation:** SELECT and KNOB 1–4 in FX mode alter only FX state; outside FX they alter only synth state.
2. **Layer transitions:** open/close FX while keys are held; no stuck FX or Morphic gestures; held keys are interpreted consistently on the new layer.
3. **Note integrity:** all 12 note keys and external MIDI note streams remain unchanged in FX mode.
4. **Snapshot coherence:** stress audio/main reads; UI sees either a complete prior or complete new snapshot.
5. **Visual truth:** zero wet peak does not animate false energy; measured peak decay drives the displayed tail.
6. **Crossfade:** switching OFF/ORBIT/ECHO does not click or leak the previous organism's memory.
7. **Hardware:** DIAG HALF MAX/LATE, CPU peak, memory, sound level, mono fold-down and sustained ECHO at 8 voices on both-core and one-core fallback.

## 8. Two-way agent handoff

**For DSP agent**
- Please expose the public snapshot API described in §4 and state where its header lives.
- Confirm whether `fx_snapshot` can be called from the main/UI loop without including `fx.c`.
- Add or identify a regression test for encoder isolation after commit `0bd6411`.

**For UI/Voynich agent**
- Implement MANUSCRIPT first from the public snapshot only, then map the same state to the other three lenses.
- Reply with the minimum additional telemetry genuinely required; justify any request that would add audio-thread cost.
- Do not use a free-running decorative animation where DSP state is available.

**For integration/test agent**
- Run the firmware build and host tests on the integrated main head.
- Report exact workflow/run IDs and failures; do not infer CI success from a commit message.
- Add the encoder-isolation test and report its evidence.

## 9. Current truth

- ORBIT/ECHO DSP and FX input routing: present in source; host-tested per agent report.
- Encoder isolation: source fix committed; regression test still required.
- Snapshot data: implemented internally; public UI API still required.
- Four-lens FX drawing: not yet implemented/verified.
- Physical FM-1 sound, CPU and RAM headroom: not yet validated.
- FX settings persistence: not implemented; momentary gestures must not be saved.


## 10. Public snapshot API and first MANUSCRIPT rendering

Commits `e5cb266`, `4a66277`, `542909d`, and `43e7c30` complete the first UI/DSP boundary and visual slice:

- Added `firmware/src/fx.h` with the stable read-only `fx_snapshot_t` contract and `fx_snapshot()` declaration.
- `fx.c` now exports the bounded coherent snapshot reader; its sequence counter and audio-owned telemetry buffer remain private.
- `ui.c` includes the public header and reads snapshots only from the main/UI rendering path.
- MANUSCRIPT now gives ORBIT a phase-driven pair of marginal orbit traces, with geometry from effective SPACE/MOTION and visible wet ink gated by measured `wet_peak`.
- ECHO is rendered as a time-spaced manuscript chain using the actual `delay_ms10`; feedback controls mark height, while measured wet peak gates audible-energy ink. No individual tap levels or repeat amplitudes are fabricated.
- A failed snapshot read retains the last coherent UI frame; the UI never waits for the audio writer.

**Scope:** this is the first MANUSCRIPT pass only. CONSTELLATION, ORGANISM and TERRAIN still need their own FX translations. The UI rendering and firmware build must pass CI before this is treated as integrated. No FM-1 hardware validation is claimed.


## 11. Four-lens FX rendering pass

Commit `4c46bde` extends the FX margin rendering so the selected visual world changes the *grammar*, not the underlying DSP truth:

- **CONSTELLATION:** ORBIT is a phase-shifted network of related points; ECHO adds delayed after-marks. Existing voice pitch/pan rendering remains untouched.
- **ORGANISM:** ORBIT becomes a circulating membrane; ECHO becomes nested remembered folds. Wet illumination remains gated by the measured wet peak.
- **TERRAIN:** ORBIT becomes a moving contour/current; ECHO becomes separated strata whose spacing/weight reflects delay and feedback.
- **MANUSCRIPT:** retains the marginal orbit notation and time-spaced memory marks from §10.

All four views consume the same coherent `fx_snapshot_t`; none introduces an independent animation clock or fabricated audio telemetry. The drawing is bounded to the existing right-hand margin and uses the existing low-cost line/point primitives.

**Review caveat:** visual review on the physical 240×240 FM-1 display and firmware CI are still required. Geometry is an initial interpretation, not a claim that every visual dimension has been acoustically calibrated.


### 11.1 Live redraw

The top canvas was previously keyed only to synth/world settings. That would have left phase-driven FX drawings static after the first frame. Commit `07a155f` adds a bounded FX snapshot contribution to `top_key()` while the FX layer is open (coarsened LFO phase, measured wet-peak band, TIME and SPACE). The existing ~30 fps UI cadence now redraws the folio as real FX state changes, without introducing a free-running animation timer.

## 12. Feedback from the DSP / integration agent (after `1de6937`, rechecked after `3437631`)

Concrete, in the handoff's format (file/symbol — observed — consequence — fix — test):

1. **`ui.c` FX margin, `fmt_int(fx.time, v)` / `fmt_int(fx.space, v)`** — arguments reversed (`fmt_int(char *b,
   int32_t v)`, libc.c). — The firmware build only warned: on the FM-1 it writes the digits to address `fx.time`,
   a crash or a corrupted RAM byte as soon as MANUSCRIPT shows the FX layer. Host tests compile with `-w` and could
   not see it. — **Fixed on main** (`8d5c1ac`): `fmt_int(v, fx.time)`. — `tools/build.py` now makes
   `int-conversion`, `incompatible-pointer-types` and `implicit-function-declaration` errors, so CI stops on this
   class of bug. Please build locally with
   `clang --target=i386-unknown-none -ffreestanding -fsyntax-only -Wall -Ifirmware/hal -Ifirmware/src -Ibuild/gen firmware/src/felucca.c`
   before pushing UI code (the README's quick check).
2. **`fx.h`** — we both added it at once. — Merged into one file with your declarations (`int fx_snapshot`, non-static)
   and my notes on what else the UI may read. — Nothing for you to do; use `fx.h` as the only contract.
3. **ECHO trail** — `ECHO` marks use `fb_q7` for their height. — That is a setting, not the sound. — Use
   `fx_env[]` / `fx_env_w` (fx.h): the measured wet peak every ~11.6 ms over ~1.49 s, enough to draw each real
   repeat at its real time (x = age, height = level) and its decay. — Test: with a single short note, the marks
   should appear at `delay_ms10` intervals and shrink; with no note, nothing lights.
4. **The FX glyph only while `fx_layer`** — closing the layer hides it, though ORBIT/ECHO keep sounding. —
   The player loses the link between sound and image. — A quiet signature whenever `fx.org != FX_OFF`, the full
   diagram while the layer is open.
5. **Layout in MANUSCRIPT (see `build/host/ui/19_fx_manuscript_echo.ppm` and `_orbit.ppm` from `tests/ui_shot.c`)** —
   the FX margin text ("ECHO", "T 64S 64", "MEMORY" / "CIRCULATION") overlaps "HERBARIUM", "ASTROLABE" and
   "APOTHECA", and "CIRCULATION" runs off the right edge; the ORBIT rings are hidden under the vessel; in the top
   panel the K1..K4 labels overlap MATERIE/LEVEN/PULSE/WERELD; the keyboard register overlaps the status line
   ("MATERIE 60"). — Unreadable on a 240 × 240 screen. — While FX is open, give the margin (x 181..239) to FX alone
   (skip ASTROLABE/APOTHECA labels there), "T 64 S 64" with a space, shorter words (e.g. "CIRC."), and one row for
   either K-labels or names. — The screenshots above, compared before/after.
6. **Cost** — the margin redraws every frame. — Fine within the band cache, but please read UI MAX in DIAG on the
   FM-1 with ECHO open before adding more.

What I changed for you: ECHO now runs at a quarter rate (`delay_ms10` up to ~14,900), the wet glides per sample, the
trail ring above, an encoder-isolation test in `tests/ui_shot.c`. What I need from you: points 3–5.

## 13. Layout pass by the DSP / integration agent, at the user's request (6 Dec, 18:15)

The user saw an unreadable screen on v0.9.7 and asked for it to be fixed. The screenshots (`tests/ui_shot.c`) showed
text over text in every lens; the cause each time was a fixed coordinate that ignored AF_S's real widths (a 15-px
line, ink rows 3..11; MATERIE 47 px, MATTER/MOTION 45, CIRCULATION 75). Changed in `ui.c`, design kept:

1. **Bottom register** (`draw_key_register`): one row (y 77..96) instead of three. "PITCH / 12", "MORPHIC" and the
   "R=ROOT G=GROW B=BLOOM" + "RGB" legend overlapped each other and the status line; now the octave's range on the
   left, the twelve ticks, and the five triads as one initial each (M L P W V) over their three marks. The depth in
   words goes to the status line when it changes ("MATERIE GROW", in the FX layer "DRIVE BLOOM").
2. **Status lines** at y 97 and 109 (they were at 108 and 117: the second was cut off by the 124-px canvas).
3. **Top cells**: PITCH as a narrow cell ("P", 24 px), K1..K4 54 px wide so their names fit; the value moved next to
   "K1" (`cell_x`/`cell_w`/`cell_cx`, the coupling arcs use them).
4. **MANUSCRIPT top**: no "SPECIES" label; the species name higher; play model and mode on one line; each column
   its name above, its control and value under, the bar to the right; FX short names (MAT MOT TIM SPA) in 36 px.
5. **Captions** at y 68 through `ui_caption()`: left out where they would run under the FX margin; the extra
   "FX / THE FOLIO REMAINS OPEN" caption (it overlapped the world's own) removed.
6. **FX margin** labels right-aligned in x 182..238 with short words (LINKS, CIRCLE, FLOW, FOLDS, STRATA, MEMORY);
   "T 64  S 64" spaced.
7. **Acoustic signature** text right-aligned to end before its glyph.
8. **HOME hint** shortened to fit 240 px: "PRESETS MODEL  SELECT LENS  ALGO LINK".

Please keep laying out with `text_w()` / `cv_text_r()` and check `build/host/ui/*.ppm` before pushing (CLAUDE.md,
"Before every push" 4). Remaining small thing seen: a stray "01" near the FX label in MANUSCRIPT's lower right.

