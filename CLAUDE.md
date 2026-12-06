# Rules for working on this firmware (learnt the hard way)

FM1 Open betas 1 and 2 (November 2026) left two FM-1s unable to start: they restarted before USB came up, so no
installer, the Workbench or a UBOOT rescue script could reach them; only the FM-1 Transporter (an RP2040 on the USB
lines) gets them back. Before anything goes onto an FM-1:

- **Never publish a build that changes the platform layer without it having run on hardware first.** Host tests
  passing says nothing about start-up, RAM or flash behaviour on the device. A beta goes to the user as a file to
  try on one FM-1 that has a Transporter at hand, never straight onto an install page.
- **On M-VAVE's FM1 SDK, keep the runtime heap near what M-VAVE's own app leaves (~250 KB), not Build.ps1's
  48 KB minimum.** The SDK's Bluetooth and USB stacks allocate from it at start-up; the betas left ~52 KB.
- **Follow the SDK's rules literally:** everything the audio interrupt runs, in internal SRAM (FM1_AUDIO_CODE); no
  memory regions M-VAVE's app does not use (the D-cache RAM ways); no code executing from the user flash until
  that has been proven on a device.
- **A safety net has to cover the platform's own start-up, not only our code.** A boot counter in our code did not
  help: the crash was before USB, in the SDK's part.
- **Say plainly what is untested and what a failure costs** (here: a Transporter, a few euros and a week) before
  the user installs, and recommend trying on one unit only.
- Recovery tools (in github.com/Plieuw/hawk-chua): `open/rescue/` (UBOOT script, the SDK's update SysEx
  F0 22 24 35 7D F7 helper page), M-VAVE's FM1 Open built unchanged (release `fm1-open-rescue`);
  github.com/kurogedelic/FM-1-transporter.

# LIMINAL

## What binds (in this order)

- The plan: `docs/engineering/LIMINAL_FM1_FEASIBILITY_IMPLEMENTATION_BLUEPRINT.md` (its §10 realtime rules and §14
  decisions bind); keep `docs/engineering/FEATURE_MATRIX.md` true with every change (states: PROPOSED, IMPLEMENTED,
  HOST-TESTED, HARDWARE-TESTED).
- Core concept: `docs/engineering/LIMINAL_CORE_CONCEPT.md`. Keep musical reality, the Voynich-inspired grammars and
  the four visual lenses distinct; the six manuscript families are not six new screens.
- UI work: `docs/engineering/LIMINAL_UI_AGENT_CONTRACT.md`, `LIMINAL_USABILITY_LIVING_FOLIO_SPEC.md` (its rule:
  mystery in the world, clarity in the controls), `LIMINAL_UI_CREATIVE_DIRECTION.md`,
  `LIMINAL_WORLD_INTERACTION_GRAMMAR.md`; the hardware inventory is `LIMINAL_PHYSICAL_CONTROL_AUDIT.md`.
- Effects: `docs/architecture/LIMINAL_LIVING_EFFECTS.md` and the handoff/answer pair
  `LIMINAL_FX_ORBIT_ECHO_AGENT_HANDOFF.md` / `LIMINAL_FX_ORBIT_ECHO_DSP_NOTE.md`; `firmware/src/fx.h` is the only
  contract between the effects and the screen.
- Concept documents marked "proposal" (`docs/architecture/` ALCHEMY, CHRONOMANCY, OPEN INSTRUMENT NETWORK, the
  synthesis grammars beyond what is built) are directions, not tasks: build a piece only as a small, measured, tested
  step, with its budget stated, and say what is left out.
- The concept's origin: `LIMINAL_WORKDOCUMENT_v2.0.md` and `docs/LIMINAL_Morphic_Keyboard_Werkdocument.pdf`; the
  Dutch status log for the user: `docs/VOLGENDE-STAPPEN.md`; BLE: `docs/ble/`. Check what the FM-1 really has before
  assuming it.

## The instrument as it is (v0.9.9)

- Keys 0–11: one chromatic octave (OCT−/OCT+). Keys 12–26: five momentary triads (MATERIE, LEVEN, PULSE, WERELD,
  VERBINDING; ROOT/GROW/BLOOM), eased; two triads at once couple their dimensions (PAIRS); REC records a bar of them
  (KIEM). FX opens the effects layer (SELECT: OFF/ORBIT/ECHO; KNOB 1–4: MATTER MOTION TIME SPACE; the 15 keys are FX
  gestures there). PRESETS ends in HYBRID (bred from the last two species played). Physical controls and combinations
  change only by an explicit, documented decision (§14); SCL, ENV, LFO, EDIT stay unassigned until then.
- Bluetooth is an influence layer (the user's choice, 6 Dec): incoming BLE channel-voice messages and SYNAPTIC note
  frames are dropped (`ble_influence.h`, `synnet.c`); `influence.c` takes TONE (a CC whitelist), TIME (the BLE clock)
  and PLACE (the selected presence), each opt-in with SELECT on the NETWORK page. Never notes, gates or pitch.
- The screen's data: `fx.h`, `glyph.h`, `cosmo.h`, `beh_prepared()`; what may be drawn from what:
  `docs/engineering/LIMINAL_SCREEN_TRUTH.md`. Lay text out with `text_w()` (AF_S: 15-px line, ink rows 3..11).
- Every note goes through `firmware/src/events.c`; nothing else calls the synth.
- The second core is always on (`sys.cpu2`); its fallback to one core must keep working: the two-core tests in
  `tests/liminal_test.c` compare every character × mode bit for bit and must stay green.
- Audio side: no allocation, locks, I/O, UI, BLE or USB work in the interrupt; bounded loops; fixed buffers (big ones
  in `.pool`, see `firmware/app.ld`); feedback clamped; every new audio-side state reset in `synth_kill()` (tests)
  and on organism/mode changes, so runs are repeatable. Main loop ↔ audio: rings or a sequence-counted snapshot
  (`events.c`, `fx.c`), never a shared struct read half-written.
- Do not touch `firmware/hal/` or `firmware/loader/` without a hardware test; the platform is HAWK CHUA's, which runs.
  Before writing DSP, look at HAWK CHUA (github.com/Plieuw/hawk-chua, `firmware/src/`): its delays, reverb and
  modulation run on this hardware (ECHO's quarter-rate line is taken from its `shimmer.c` `fx_delay`).

## Before every push (learnt in this repo)

1. `CC=gcc sh tests/run_tests.sh` → "all tests passed" (incl. ASan/UBSan and ThreadSanitizer).
2. The firmware's own warnings, which the host tests hide (`-w`): generate `build/gen` once
   (`python3 tools/gen_aa_font.py build/gen/ui_fonts.h --preset inter-tight`,
   `python3 tools/gen_ui_palettes.py build/gen/ui_palettes.h`), then
   `clang --target=i386-unknown-none -ffreestanding -fsyntax-only -Wall -Wno-unused-function -Werror=int-conversion -Werror=incompatible-pointer-types -Werror=implicit-function-declaration -Ifirmware/hal -Ifirmware/src -Ibuild/gen firmware/src/felucca.c`
   (also with `-DFELUCCA_BLE_RUNTIME=0`). A swapped `fmt_int(char *, int32_t)` once compiled with only a warning
   and would have written to a random address on the FM-1; `tools/build.py` now makes these errors.
3. The MMIO check: `python3 -c "import sys; sys.path.insert(0,'tools'); sys.argv=['x']; import build; print(build.mmio_check() or 'mmio clean')"`
   (no hex register-like literals such as `0x10000u` outside `hal/`).
4. Screen changes: look at the PPMs `tests/ui_shot.c` writes (`build/host/ui/`), at 240 × 240, for overlapping text
   and anything off the edge, in every lens and with the FX layer open (`19_fx_manuscript_*`).
5. A test that changes a global (`sys.midi_usb`, `sys.bpm`, `fx_lvl` …) puts it back; one that did not switched USB
   MIDI in off and failed four unrelated tests.

## Working with the other agents (both push to `main`)

- The firmware is one translation unit (`felucca.c` includes every `.c`). Shared contracts live in small headers
  (`fx.h`) or documented globals; never reach into another module's buffers or indices.
- Owners: `ui.c` and the screen — the UI agent; `synth.c`, `fx.c`, `kiem.c`, `models.c`, `keys.c`, `events.c`,
  `synnet.c` — the DSP/input agent; `web/` (installer, the browser emulator `web/emu/`), `.github/workflows/`,
  `tools/` (except `build.py`'s flags) and new test files for validation — the tools/validation agent. A small hook
  in another's file is fine when it is minimal and said in the commit and the note. `tests/liminal_test.c` and
  `tests/ui_shot.c` are shared: add a test at the end of a function or as a new function, do not reorder.
- `git fetch` right before committing and again before pushing; merge (never force-push, never rewrite history); if
  both sides changed one file, keep both intents and say so in the commit. Re-run steps 1–2 after every merge.
- Feedback goes into the repository, numbered and concrete: file/symbol — observed — consequence — fix — test
  (e.g. §12 of `LIMINAL_FX_VOYNICH_INTEGRATION.md`). Each note says what it needs, what it changed for others, what
  it could not verify.

## Releases

- Betas: `gh api -X POST repos/Plieuw/LIMINAL-FM1/actions/workflows/firmware.yml/dispatches -f ref=main
  -f 'inputs[release]=X.Y.Z' -f 'inputs[tested]=false'` → a pre-release with one `liminal.fwsc` (BLE MIDI built in).
  One digit per part (`0.9.9`, then `1.0.0`; never `0.10.0`). `tested=true` (the install page's full release) only after the user
  confirms on hardware.
- Dispatch only when that exact head is tested; a newer push to `main` cancels a running dispatch on `main`
  (concurrency per ref). When the other agents are pushing, put the tested head on its own branch and dispatch from
  there: `git push origin HEAD:refs/heads/release/X.Y.Z`, then the dispatch with `-f ref=release/X.Y.Z`. Check the
  release really exists before reporting it.
- Hardware facts so far: only v0.3.0-ble was measured (`docs/engineering/FM1_HARDWARE_PROFILE.md`, row 0). Everything
  since is host-tested; say so, and name what to watch in DIAG (HALF MAX, LATE, UI MAX, CPU).

## The user

- Writes short Dutch messages; answer in Dutch, briefly, with what is untested on hardware.
- The user wants routine checks (test runs, verification) done with a lighter model.
