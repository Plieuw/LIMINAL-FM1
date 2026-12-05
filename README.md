# LIMINAL

**An experimental instrument firmware for the M-VAVE FM-1**, by **plieuwski**. LIMINAL turns the keyboard into a
*Morphic Keyboard*: one key press can drive pitch, timbre, motion, rhythm and space at once
(the concept: [docs/LIMINAL_Morphic_Keyboard_Werkdocument.pdf](docs/LIMINAL_Morphic_Keyboard_Werkdocument.pdf)).

It is [Felucca](https://github.com/hugelton/Felucca)'s platform (by Leo Kuroshita /
Hügelton Instruments, via HAWK CHUA, where it runs on hardware) with everything of HAWK CHUA's instrument taken out, and
this put in:

- **Both cores on.** The AC79's second core is started at power-on and renders every other sounding voice; the output
  is bit for bit what one core makes (`tests/liminal_test.c`). If core 1 ever misreads or stops answering (some FM-1s,
  fm1-x0x#10), core 0 takes its voices back and the screen says CORE 2 OFF; the next power-on tries again.
- **One file for both flash chips.** The FM-1 ships with one of two SPI flash chips (JEDEC 85 60 14 or B3 60 14);
  the same `.fwsc` finds whichever is fitted (`firmware/hal/fm1_flash.h`) for its settings and updates.
- **A shared event layer** (`firmware/src/events.c`): every note from the keys, USB MIDI and TRS MIDI goes through one
  event structure with the key's DNA (the dimensions it drives).
- **The Morphic engine** (`firmware/src/synth.c`): five dimensions per note, couplings, three modes, seven characters.

## What it does now

Every note has a value in five dimensions: **PITCH** (the note), **TIMBRE** (a two-operator phase-modulation voice),
**MOTION** (vibrato, or a random walk), **RHYTHM** (the note pulses at a division of the tempo) and **SPACE** (stereo
place). A **character** sets the levels, the operator ratio, the envelope, the mode, which keys drive which dimensions,
and the **couplings** between dimensions (how pitch colours timbre, timbre moves space, ...): Morphic Coupling.

| Control | |
| --- | --- |
| PRESETS | the character: BASIS, MATRIX (split keyboard: low keys tone, middle motion and place, top rhythm), ORGANISM, PULSE, DREAM, CHAOS, RESONANCE |
| SELECT | the mode: **MATRIX** (a note's values fixed at its start), **MORPH** (sounding notes follow the knobs, gliding), **ECOSYSTEM** (notes act on each other; the levels drift by themselves) |
| KNOB 1..4 | the levels of TIMBRE, MOTION, RHYTHM, SPACE |
| ALGORITHM | the tempo (RHYTHM); with HOME held: the couplings' strength |
| Keys, OCT- / OCT+ | 27 keys at the octave set; out on USB MIDI channel 1 |
| MIDI in | USB and TRS: note on / off (any channel), CC 120 / 123 all off; MIDI notes drive all dimensions |
| SAVE | keeps octave, character, mode, levels, tempo, coupling |
| OCT- + OCT+ 5 s | update mode (UBOOT) |
| Screen | the character, the mode, the five zones and their couplings (arcs); the constellation: every sounding voice where it is (across SPACE, up PITCH, a ring for TIMBRE) |
| PLAY green | lit while the second core works |

Both cores render: every other sounding voice is on core 1, bit for bit what one core makes. One `.fwsc` for both
flash chips the FM-1 ships with.

## Install

**https://plieuw.github.io/LIMINAL-FM1/** in Chrome or Edge, FM-1 on USB. The page installs the latest full release
(v0.1.0, the basis, confirmed on an FM-1). A newer build that has not yet run on an FM-1 is a beta: open the page with
`?beta`, unzip a run's artifact from GitHub Actions and pick its `liminal.fwsc`.

## Build, test

See [BUILDING.md](BUILDING.md): `./build.sh` makes `build/liminal.fwsc`, `tests/run_tests.sh` runs the host tests,
`python3 tools/fm1_install.py build/liminal.fwsc` installs. GitHub Actions builds every push; the `.fwsc` is the run's
artifact.

**Before installing a beta, read [CLAUDE.md](CLAUDE.md).** Try it on one unit, with an
[FM-1 Transporter](https://github.com/kurogedelic/FM-1-transporter) at hand in case it does not start.

## Layout

The whole firmware is one compilation unit, [`firmware/src/felucca.c`](firmware/src/felucca.c), which includes the
others in order. Platform, Felucca's as HAWK CHUA runs it, unchanged except for the names on its screens and the package
identity: `firmware/hal/`, `firmware/loader/`, `lcd.c`, `gfx.c`, `usb.c`, `midi_uart.c`, `storage*.c`, `ota*.c`,
`panel.c`, `libc.c`. Trimmed to the bare app (the boot order and the safety nets as they were): `main.c`, `audio.c`.
LIMINAL's own: `sys.h`, `synth.c`, `events.c`, `keys.c`, `ui.c`.

## Licence

GPL-3.0-only, like Felucca; see [LICENSING.md](LICENSING.md) and [CREDITS.md](CREDITS.md).
