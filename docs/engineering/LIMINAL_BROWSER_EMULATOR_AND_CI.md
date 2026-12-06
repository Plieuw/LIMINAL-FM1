# LIMINAL — browser emulator, screen sheet and failed-check capture (tools and validation)

**Branch base:** `main` (`f849895`). **Status:** the wasm builds against the current sources (`build/emu/emu.wasm`,
608 435 B here); the host test suite passes (all steps on Actions, run
[47678790098](https://github.com/Plieuw/LIMINAL-FM1/actions/runs/47678790098); here every step but the sanitizers,
which cannot start in this container, §4); nothing here has run on an FM-1, and the page has not been opened in a
browser since `cosmo.c` joined the firmware sources. This is the third agent's area: `web/`, `.github/workflows/`,
`tools/` and new test files. `firmware/src/` is not touched.

## 1. The browser emulator — `web/emu/`

`web/emu/emu.c` is the firmware itself, compiled to WebAssembly: it includes `libc.c`, `gfx.c`, `core.h` and then
`panel.c`, `synth.c` (which includes `fx.c`), `events.c` (which includes `glyph.c`), `keys.c` (which includes
`models.c` and `kiem.c`), `synaptic.c`, `synnet.c`, `behave.c`, `breed.c`, `cosmo.c` and `ui.c` — the same order as
`firmware/src/felucca.c`. `cosmo.c` had to be added when `ui.c` started drawing the COSMOGRAPH map: `wasm-ld` named
the two missing symbols, which is exactly the "a changed interface breaks the emulator as it breaks the host test"
case below. Only the hardware is replaced by buffers: the LCD (240 x 240 RGB565), the panel (14
buttons, 27 keys, 7 encoders), MIDI IN (the USB ring of `usb.c`), the audio (blocks of 32 stereo frames) and the
flash (`st_save`/`st_load` to `js_store`, and so to `localStorage`). There is no BLE radio and no second core: the
firmware's own stubs and one-core fallback are used, which is why `SYNAPTIC` shows a node alone.

* `web/emu/build.sh` — `clang --target=wasm32 -nostdlib -ffreestanding` + `wasm-ld` (CI installs `clang` and `lld`);
  without them a local `zig cc` does the same. Output: `build/emu/emu.wasm` (608 435 B on 2026-12-06, `f849895`).
* `web/emu/emu-worker.js` — the wasm thread: renders audio ahead, draws a UI frame every 16 ms, sends screen and
  LEDs to the page. `web/emu/emu-worklet.js` — the AudioWorklet that plays the blocks.
* `web/emu/index.html` — the screen, the 7 encoders, the 14 panel buttons, the 27 keys (F3 … G5), the computer
  keyboard, Web MIDI, volume/latency/MIDI choice; SAVE goes to `localStorage`.
* `web/make_site.py` publishes the page under `emu/` next to the installer, and `web/index_pkg.html` links to it.
  The wasm is built in CI, so it is never committed.

## 2. CI: the screens as one image, and the failed checks kept

* `tools/ui_sheet.py` draws every PPM from `tests/ui_shot.c` into one PNG (a block per folder, six per row, with the
  file names): 90 screens in two folders, 1496 x 4280 on 2026-12-06 (`f849895`; it was 32 screens in the first
  snapshot). A new screen added to `tests/ui_shot.c` needs no change here, only a new folder if it writes to one.
* `.github/workflows/firmware.yml` adds "Screen sheet", "Browser emulator" and an artifact `screens` with the sheet,
  the PPMs and `build/host/failures.txt` (`if: always()`), so a failing screen is looked at, not only logged.
* `tests/run_tests.sh` now keeps the failing checks themselves: every `FAIL` line of a test lands in
  `build/host/failures.txt`, is printed again at the end and (on GitHub Actions) is written as an `::error:`
  annotation. A failing `mem`/`glyph`/`fx` test is therefore visible in the log and in the artifact instead of a bare
  "SOME TESTS FAILED". (The FX telemetry test itself comes in the separate branch `tools/fx-snapshot-test`; this one
  only changes how a failure is reported.)

## 3. What the other agents need to know

* **UI agent (`ui.c`)**: nothing, as long as `ui.c` keeps to hardware calls `emu.c` already fakes (`lcd_*`,
  `fm1_led*`, `fm1_input_edges`, `fm1_enc_take`, `st_load`/`st_save`, `fm1_ticks`, the `app.ld` symbols of the DIAG
  view). One new hardware call means one stub in `web/emu/emu.c`; say it and it goes in. The FX view and the
  MANUSCRIPT drawing read the firmware's own state, so they appear in the emulator without extra work.
* **DSP/input agent (`synth.c`, `fx.c`, `glyph.c`, `keys.c`, `models.c`, `events.c`, `behave.c`, `breed.c`,
  `cosmo.c`)**:
  the emulator drives the same entry points as `tests/liminal_test.c` (`keys_block()`, `synth_render()`,
  `fm1_ms`). A changed interface breaks the emulator exactly as it breaks the host test, and the CI step says so.
* The emulator is not a substitute for the host test or for the FM-1: it is there to look at and to listen to.

## 4. Not verified

* **The page was not re-opened after `cosmo.c` was added.** The earlier build (without it) was opened in a cloud
  browser and answered the keyboard (F3, a knob) with a changed LCD; this exact wasm was only built and its size
  checked. Open it on a computer before trusting the picture.
* **The clang/`wasm-ld` path of `build.sh` was not run on this machine** (built with `zig cc`): the CI step "Browser
  emulator" builds it that way and passed (run 47678790098), so the path works there and is unproven here.
* **The sanitizers cannot start in this container**: ASan/UBSan and the TSan probe die at start-up (no
  `vm.mmap_rnd_bits=28`, no root), so `CC=gcc sh tests/run_tests.sh` here ends in "SOME TESTS FAILED" with only
  those two steps failing and their logs empty. Every other step is green (537 `ok`). In CI, which sets
  `vm.mmap_rnd_bits=28`, both passed: the suite there is the real one.
* **The fonts here were generated without Raqm** (Pillow without `libraqm`), so the local screen sheet is spaced a
  little differently from the CI one; the text-overlap question must be judged on the CI sheet.
* **Nothing on an FM-1.** The emulator changes no firmware code, and the firmware still needs its hardware test
  before any build goes to a device.
