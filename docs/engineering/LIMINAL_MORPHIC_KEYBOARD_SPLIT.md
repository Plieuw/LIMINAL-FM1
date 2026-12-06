# LIMINAL — Morphic Keyboard Split: One Octave + Living Control Field

**Branch:** `ui/voynich-codex`  
**Status:** implemented in `main` (v0.9.1 on); the firmware builds in CI and is host-tested; hardware validation is pending. The acceptance checks below remain the verification contract.  
**Decision:** the 27 physical keys become a 12-key chromatic instrument plus a 15-key organic parameter field.

## 1. The new instrument

The keyboard is no longer treated as 27 consecutive note keys.

- **Keys 0–11 — PITCH / one octave.** These are the only local physical keys that start pitched notes. OCT− / OCT+ transpose this octave one octave at a time. The player gets a stable, familiar one-octave musical home.
- **Keys 12–26 — MORPHIC FIELD / 15 parameter keys.** These do not start notes. They shape the sound and the relationships around the notes being played.
- OCT− and OCT+ are dedicated octave controls; they never become parameter keys. The existing five-second OCT− + OCT+ update-mode gesture is preserved.
- The physical keyboard remains the primary surface. The display explains the field; it does not replace it with touch controls.

The one-octave range is chromatic and follows the existing base-note convention: `KEY_BASE_NOTE + 12 * sys.octave` through the next eleven semitones. Octave is clamped to the existing `OCT_MIN..OCT_MAX` range.

## 2. Five living parameter roots

The 15-key field is five adjacent triads. Each triad is one existing musical dimension, with three discrete *gesture depths*:

| Physical keys | Root | Existing parameter | Gesture depths |
|---|---|---|---|
| 12–14 | MATERIE | TIMBRE | ROOT / GROW / BLOOM |
| 15–17 | LEVEN | MOTION | ROOT / GROW / BLOOM |
| 18–20 | PULSE | RHYTHM | ROOT / GROW / BLOOM |
| 21–23 | WERELD | SPACE | ROOT / GROW / BLOOM |
| 24–26 | VERBINDING | Morphic Coupling | ROOT / GROW / BLOOM |

The labels describe the musical dimensions, not extra hardware. The existing KNOB 1–4 remain the continuous base-value controls for TIMBRE, MOTION, RHYTHM and SPACE. ALGORITHM with HOME held remains the established coupling-strength control.

## 3. Gesture behaviour

The field is a **momentary modulation layer**, not a second preset system.

- Key-down activates the chosen root at its chosen depth.
- Key-up releases that influence and returns smoothly toward the current encoder-defined base value.
- The base values in `sys.lvl[]` and `sys.coupling` are not overwritten by a momentary gesture.
- Several different roots may be held together: this creates a composite morph.
- Within one root, the strongest currently held depth wins (BLOOM over GROW over ROOT); releasing it reveals the next still-held depth, if any.
- Use bounded, smoothed modulation. Never jump a parameter abruptly or perform expensive work in the audio interrupt.
- A control key never emits a MIDI note, never enters the Behaviour Engine's note motif, and never becomes a TOTEM object.
- SAVE continues to save the base character/settings and the existing musical memory. It must not accidentally save a key that is merely being held as a temporary modulation.

This uses only the FM-1's real key-down/key-up events. There is no velocity, pressure, aftertouch, touch sensing or inferred gesture speed.

## 4. How the five play models fit

The first octave remains the note-playing surface in every model. The five existing models continue to change the musical meaning of those twelve pitch keys:

- KEYS: direct chromatic notes.
- ORBIT: fifth-cycle mapping, folded into the octave.
- MYCELIUM: note events can grow their documented delayed branches.
- FLUX: one continuous voice glides between held pitch keys.
- TOTEM: pitch keys create and remove persistent note objects.

The 15 parameter keys are model-independent in their *parameter identity*. The active model and character may influence how a modulation is expressed musically, but must not change which root a physical key controls. This preserves muscle memory and makes the instrument learnable.

## 5. LED language — discrete levels with meaning

The FM-1 key matrix does not provide arbitrary per-key 0–127 PWM. The HAL exposes a small set of real, timing-safe visual levels: off, dim glow, steady mid-level, breath and fully lit. Use those actual levels rather than pretending every key can be assigned a continuous brightness value.

The player-facing convention is:

| Visual value (conceptual 0–127) | Hardware rendering | Meaning |
|---:|---|---|
| 0 | off | unavailable / no current signal |
| 16 | dim glow | quiet idle presence; a control key is available |
| 40 | steady mid-level | group/root context or octave landmark |
| 72 | breath | a live but secondary/returning influence |
| **127** | **fully lit** | **the current active step, or a physically held pitch key** |

**The current active step is always 127.** This is the invariant: whichever parameter depth is currently winning within a triad is shown fully lit. Do not dim the selected step to encode its depth; depth is communicated by the neighbouring levels and the screen's label.

### 5.1 Fifteen-key morphic field

- Each triad has a low, steady root marker (40) so its three-key group can be found by touch and sight.
- Available but inactive depth keys retain the quiet idle glow (16), not full brightness.
- The currently winning depth key is fully lit (127).
- If a higher depth is pressed while a lower one remains held, the higher key becomes 127 and the previous key falls to its contextual level. On release, the lower held key returns to 127 immediately at the next LED refresh.
- If a triad is active but temporarily returning to base after release, use breath (72) as a short-lived visual tail; do not leave it looking like an active held gesture.
- If several roots are active, each winning key is 127. The display identifies the corresponding roots; no global single-selection assumption.

### 5.2 Twelve pitch keys and octave controls

- A physically held pitch key is always 127, regardless of play model.
- Unheld pitch keys use the idle glow (16); selected octave landmarks use the steady mid-level (40).
- OCT− and OCT+ indicate the available direction with mid-level (40), and the most recent octave change gets a brief breath (72) acknowledgement. At `OCT_MIN` or `OCT_MAX`, the unavailable direction is dark rather than falsely suggesting another octave exists.
- The screen always prints the actual low and high note names for the current 12-note octave. The keybed's twelve-note strip is separate from the fifteen-key parameter field.

### 5.3 Display hierarchy

The shared keyboard folio is the same in CONSTELLATION, ORGANISM, TERRAIN and MANUSCRIPT:

1. Top row: current octave and its twelve actual note names / pitch positions.
2. Lower row: five clearly separated organic triads, labelled MATERIE, LEVEN, PULSE, WERELD and VERBINDING.
3. Within each triad, ROOT / GROW / BLOOM are legible, with the winning depth emphasized.
4. A held pitch key and an active parameter key must never use the same visual grammar.
5. MANUSCRIPT may add the richest botanical/codex ornament, but must not obscure the physical mapping.

The screen must not draw fake touch controls or imply velocity, pressure, aftertouch, encoder clicks or a touch surface. It is an explanatory map of the real keybed.

## 6. Implementation boundaries and migration

This is a real interaction change, not a graphics-only relabel.

1. Refactor `models.c` so only physical keys 0–11 enter the five note play models.
2. Add a bounded control-key event path for keys 12–26, preserving key-down/up semantics and keeping it separate from note events, MIDI note bookkeeping, MYCELIUM scheduling and TOTEM state.
3. Define smoothed runtime modulation values consumed by the existing parameter/zone system. Keep base settings separate from momentary offsets.
4. Ensure USB/TRS/BLE/SYNAPTIC MIDI notes are unaffected: external MIDI remains a full MIDI note stream and is not restricted to the local one-octave keybed.
5. Update key LEDs and the shared keyboard folio to distinguish pitch from parameter roots, using only the actual HAL brightness modes.
6. Test overlapping roots, depth priority, release/fallback, model changes while held, octave changes at both limits, SAVE while held, MIDI input, all-off, and the update-mode chord.
7. Only then update the player-facing quick-start and claim the new split is implemented.

No new hardware, no unassigned-button functions, no encoder push events, no note velocity/aftertouch assumptions. Audio remains the priority; control modulation must be bounded and must not block or allocate in the audio path.

## 7. Source audit that motivated the split

The source audit originally found 27 physical key events interpreted as notes. The first 12+15 split is now implemented in `keys.c` and `models.c`: physical keys 0–11 enter the play models, while 12–26 use the separate momentary-control path. External MIDI notes remain full-range. The remaining work is regression repair, profile/configuration work and physical hardware validation.

The LED writer now composes the held pitch and parameter states using the existing dim, mid and full-on hardware layers. The conceptual breath value remains a design target only where the current HAL can represent it; do not imply arbitrary per-key PWM.

Relevant source: `firmware/src/keys.c`, `firmware/src/models.c`, `firmware/src/events.c`, `firmware/src/ui.c`, `firmware/src/panel.c`, and `firmware/hal/fm1_input.h`.


## 8. MIDI CC expression — Yamaha-inspired assignable controller layer

The Morphic Field should be useful beyond the FM-1's internal engine. Its five roots therefore expose a MIDI Control Change layer, inspired by the assignable-controller approach found on Yamaha instruments. This is a compatibility-oriented design, not a claim that every Yamaha instrument assigns the same meaning to these CC numbers.

### 8.1 Five root CCs

Default assignable map (user-configurable later):

| Root | CC | ROOT | GROW | BLOOM | Key release |
|---|---:|---:|---:|---:|---:|
| MATERIE | 16 | 32 | 80 | 127 | 0 |
| LEVEN | 17 | 32 | 80 | 127 | 0 |
| PULSE | 18 | 32 | 80 | 127 | 0 |
| WERELD | 19 | 32 | 80 | 127 | 0 |
| VERBINDING | 20 | 32 | 80 | 127 | 0 |

CC 16–19 are General Purpose Controller MSB assignments in the MIDI convention; CC 20 is not universally assigned, so the fifth root must be remappable and must not be described as universally Yamaha-compatible. A preset/profile should be able to change all five CC numbers to avoid conflicts with a connected instrument.

The three gesture depths are discrete values, not three different CCs. Key-down sends the winning depth's value. If a higher depth is pressed while another depth in the same root is held, send the new winning value. When the highest depth is released, send the next still-held depth's value. When the final key in that root is released, send 0. The active LED remains 127 for the winning physical step; it is not dimmed to mirror the outgoing CC value.

### 8.2 Routing and safety

- CC output is optional and must obey the existing MIDI transmit enable/channel settings; it must never be fed back into the local synth as incoming CC.
- USB-MIDI and BLE-MIDI are the existing outbound transports in this firmware path. The current TRS MIDI implementation is input-only; do not claim CC output over TRS until a hardware TX path is implemented and tested.
- CC packets must use the existing bounded MIDI output queue/transport path. Never write USB endpoints or call BLE radio code directly from the keyboard scan or audio ISR.
- Coalesce repeated values per root; send only on winning-depth changes and release transitions. This keeps the event rate bounded.
- On all-off, disconnect, transport disable, or a mode change that clears held parameter keys, send release value 0 for each root previously sent as active, where the transport is still available.
- External MIDI note streams remain full-range and unaffected by the local 12-key note octave.
- Do not use MIDI CC 0–31/32–63 pairs as if the keyboard's discrete 0/32/80/127 steps were 14-bit data. A future continuous encoder-output profile may optionally use standard MSB/LSB pairs, but only with explicit mapping and rate limiting.

### 8.4 FM-1 hardware output routes — verified boundary

The output design must distinguish the FM-1's physical connector directions and USB roles:

| Route | MIDI output | Hardware reality | LIMINAL policy |
|---|---|---|---|
| USB connected to a computer (USB device mode) | Yes | Class-compliant USB-MIDI device; the computer is the host | Primary wired output |
| BLE-MIDI | Yes | Bluetooth stack exposes MIDI in/out | Primary wireless output |
| USB host / OTG peripheral | Yes, with host support | The FM-1 can run USB host with external power; a USB-MIDI device can be connected through a suitable OTG adapter or powered hub. USB host and USB device modes are mutually exclusive on the single port | Optional direct-hardware output route; do not imply simultaneous computer-device connection |
| TRS MIDI jack | Not established | The board routes the jack to UART1 RX (PH8) through an input circuit. Open firmware bases configure receive only; no verified TX path to the jack is established | MIDI input only; no TRS output claim |

**Important distinction:** USB-host MIDI is a real alternative route to an external MIDI instrument, but it is not the same connection mode as plugging the FM-1 into a computer. It requires host-mode firmware support, an OTG arrangement and suitable external power for the attached device. LIMINAL should make the selected USB role explicit and must not silently switch modes while a computer session is active.

A possible TRS-out hardware modification has been mentioned in community reverse-engineering notes, including speculative UART1 TX / pin-mux routes. The available pin map and jack-circuit evidence do not establish a safe, verified, unmodified TRS output. Some proposed pin assignments conflict with other known board functions. Therefore:
- Do not route MIDI CC or notes to TRS in the standard firmware.
- Do not repurpose USB D+ or an undocumented GPIO as a TX pin.
- Treat a future TRS-out mod as a separate hardware-revision project requiring board-level continuity checks, electrical design (including the MIDI output current-loop interface), and validation on the actual FM-1 revision.
- Never assume that because the SoC has UART1 TX, the TRS jack is electrically connected to it.

For the Morphic Field, the same assignable CC events may be sent to USB device, BLE-MIDI, or an explicitly enabled USB-host peripheral. Transport availability is independent of local sound generation: the five parameter roots must always modulate the internal synth even when no MIDI output transport is connected.

Hardware reference: the community FM-1 wiki's Hardware Overview, MIDI and USB, and Pinout pages. These are community reverse-engineering notes, not an official M-VAVE schematic.

### 8.3 LED / MIDI distinction

The LED and CC layers share a clear concept of "active step", but not a numeric brightness API:

- The winning physical control key: LED fully lit (conceptual 127).
- Its outgoing MIDI CC: 32 / 80 / 127 according to ROOT / GROW / BLOOM.
- A released root: outgoing CC 0; its LED returns to the idle/returning visual state.
- The display may show both the gesture name and transmitted CC/value, but should remain musical and compact.

The present source has a shared USB-MIDI output event path that fans packets to USB and BLE-MIDI. It does not expose a public high-level CC helper in the audited files, and TRS is currently an input path. Implementation must add a small, bounded MIDI-CC enqueue API at the shared output layer and test USB/BLE delivery, queue saturation, release ordering, and no MIDI feedback loop before describing the feature as active.


## 9. Network architecture

The Morphic Keyboard's external expression and multi-device collaboration are developed in the separate architecture concept:

- [LIMINAL — The Open Instrument Network](../architecture/LIMINAL_OPEN_INSTRUMENT_NETWORK.md)

That document defines the transport-independent event layer, USB-device / USB-host / BLE-MIDI routes, the input-only TRS boundary, peer collaboration, musical memory rules, and implementation phases. The Morphic Keyboard remains fully functional locally when no output transport is connected.

## 10. Graphical implementation blueprint

The display and LED expression of the 12+15 Morphic Keyboard is specified in [LIMINAL_MORPHIC_KEYBOARD_VISUAL_BLUEPRINT.md](LIMINAL_MORPHIC_KEYBOARD_VISUAL_BLUEPRINT.md). This blueprint is the visual implementation contract for all four worlds. The first 12+15 event, model, UI and LED implementation is present on `ui/voynich-codex`; CI regression repair and physical FM-1 validation remain outstanding.


## 10. Firmware implementation progress

The first implementation slice is present on `ui/voynich-codex` (with CI regression repair and hardware validation still pending):

- `keys.c` routes physical keys 0–11 through the selected play model and keys 12–26 through a separate momentary-control path.
- `models.c` tracks all fifteen control keys, resolves ROOT / GROW / BLOOM priority independently per triad, and restores a lower held depth when a higher one is released.
- `synth.c` applies bounded momentary offsets to TIMBRE, MOTION, RHYTHM, SPACE and MORPHIC COUPLING without writing to the saved `sys.lvl[]` or `sys.coupling` base values. The requested ROOT / GROW / BLOOM depth is eased through a deterministic Q8.8 growth curve once per audio block; holding guides the influence outward and release lets it recede. Existing voices glide toward the evolving values.
- The response is deliberately not velocity- or pressure-sensitive: the FM-1 keybed exposes only key-down/key-up. Gesture depth is selected by the physical triad position; time held simply gives the bounded curve time to unfold.
- The five roots emit assignable MIDI CC gestures through the existing USB/BLE output packet path: CC16–20, values 32 / 80 / 127 and release 0. The output remains gated by the existing MIDI TX setting. TRS remains input-only.
- `ui.c` now renders a 12-note pitch register and five three-step groups, and uses the existing discrete LED layers for dim idle, mid-level root/superseded markers and fully lit winning steps.

This is an initial implementation, not a release claim. Host tests now check the gradual growth, bounded peak and smooth return of a held/released BLOOM gesture. The Actions firmware build and tests must pass, followed by physical FM-1 validation of key order, LED correspondence, simultaneous groups, release priority, octave limits and USB/BLE CC reception. The current commit does not establish USB-host MIDI output or TRS MIDI output.
