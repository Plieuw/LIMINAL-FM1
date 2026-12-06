# LIMINAL — Living Light Grammar

## Intent

The FM-1's physical lights are part of the same living manuscript as the 240×240 display, keybed and sound. They are not decorative status noise: each light state must have one learnable meaning, and the screen may reveal the deeper folio interpretation.

## Hardware facts established in this repository

- The key/button LED matrix is scanned by TIMER5 at 10 kHz through the existing 595 chain. It supports dark, dim and lit states, plus bounded breathing and mid-level patterns in the existing HAL.
- The PLAY control has distinct red and green indicators in the current firmware map.
- Current LIMINAL meanings are deliberately stable: PLAY red = a BLE-MIDI peer is connected; PLAY green = CPU core 2 is active.
- The main loop reads a battery ADC value into `sys.batt_raw`, but the checked-in firmware does not expose a charger-present, charging, charge-complete or battery-temperature signal.
- No separate firmware-controllable red/green charge indicator or charger-status GPIO is identified by the current HAL and hardware profile.

Therefore **do not repurpose the PLAY red/green indicators as a charging lamp**, and do not infer charging from a noisy battery-voltage trend. A battery voltage increase is not a reliable charger-state signal. The hardware charging LED may be controlled directly by the charge IC and outside firmware control; this needs board-level confirmation.

## Light vocabulary

| Light / behaviour | Meaning | Rule |
|---|---|---|
| PLAY red, steady | BLE-MIDI peer connected | Preserve existing status meaning |
| PLAY green, steady | Second core active | Preserve existing status meaning |
| Key/button dim glow | Resting instrument / landmark | Existing HAL glow |
| Key/button lit | Pressed or active object | Existing input meaning |
| Gentle breath | A persistent world/state is alive | Use only on an otherwise unambiguous indicator |
| Short pulse | A discrete event was acknowledged | No rapid note-by-note flashing |
| Fade to rest | A transient presence or clock observation became stale | Never imply a live connection |

## Voynich mapping

- **EMBER / MATERIA:** power and physical energy; red is a conceptual colour reference, not permission to drive the charge LED.
- **VIVUM / LIFE:** active instrument state; green is a conceptual reference, not permission to override PLAY's core indicator.
- **GLYPH:** a short, bounded acknowledgement pulse for an intentional UI event.
- **ORBIT:** selected PLACE peer may receive a slow visual breathing accent on a key/button landmark, while the screen carries its identity and confidence.
- **PULSE:** a selected external clock may animate a non-note landmark at the chosen division. It must never create or suppress note/gate events.

## Charging integration — hardware gate

Before adding firmware control for charging, verify on the actual FM-1 revision:
1. Whether the red/green charging indicator is a separate LED driven by the charger IC, a GPIO, or part of the PLAY indicator.
2. Whether the charger exposes a documented STAT/CHG/DONE signal to the AC79.
3. Whether that signal is electrically safe to read and is present on every supported board revision.
4. Whether charging and full-charge states can be distinguished without loading or interfering with the charger circuit.

Only after that audit may firmware expose a read-only `charge_state` with explicit states `UNKNOWN`, `CHARGING`, `CHARGED`, and optionally `FAULT`. UNKNOWN must be the fallback. No GPIO probing or drive mode changes without a verified schematic/pin map.

If the charge LED is charger-owned, preserve its autonomous red/green behaviour. LIMINAL can still harmonize with it visually on-screen, but must not fight the charger or claim control.

## Implementation stages

1. **Now — preserve and document:** keep PLAY red/green semantics untouched; record the existing HAL light capabilities and charging uncertainty.
2. **Next — safe UI accents:** use existing key/button matrix breathing and short pulses for selected PLACE, clock observation and folio acknowledgements. Never change note/gate behaviour or the meaning of a lit key.
3. **Hardware audit:** inspect schematic/board revision and trace charger status before adding any charging API.
4. **After verified signal:** add read-only charging telemetry and let the display/ambient keybed express charging progress while the physical charger LED remains authoritative.
5. **Validation:** test charging, unplugged operation, full charge, low battery, BLE connected, CPU2 on/off, and boot/update states on hardware. Check that the existing PLAY meanings remain legible.

## Battery indicator as a second instrument light — proposed

The physical battery indicator may become a dual-purpose LIMINAL light **only while external power is positively known to be absent**. This lets the instrument's own energy become part of the living manuscript without competing with normal charging feedback.

### State contract

| Power state | Battery indicator | Firmware behaviour |
|---|---|---|
| External power present | Original battery/charging indication | Do not override; charger remains authoritative |
| External power positively absent | LIMINAL MATERIA / energy-state language may be shown | Only after the board exposes a verified, read-only power-present signal and the indicator is confirmed firmware-controllable |
| Power state unknown / signal invalid | Original hardware behaviour, or leave indicator untouched | Never guess from battery voltage, USB enumeration alone, or a changing ADC value |

When safely available, the no-external-power mode can use a restrained pulse/breath to express **available energy as a slow ambient state**, not as a precise percentage unless battery calibration is verified. Low-energy warning remains distinct and must not be confused with BLE, CPU, clock or note activity. It must not flash in response to individual notes.

### Hardware gate — still required

The checked-in HAL currently samples PB1 as FM1_ADC_BATT only; it does not define a VBUS/external-power input or a firmware API for the physical battery LED. Therefore this is a design decision, **not an implemented GPIO feature**. Before implementation, identify the exact FM-1 board revision and verify from its schematic/continuity measurements: (1) the charger IC status outputs and whether the LED is charger-owned, (2) a documented AC79-safe external-power-present signal, and (3) whether the indicator can be switched without electrically fighting the charger. USB connected/enumerated is not a universal substitute for external power detection.

Until those facts are verified, preserve the battery indicator's existing autonomous behaviour. Do not probe undocumented pins, change their direction, or infer unplugged state from sys.batt_raw.

## Acceptance criteria

- No unverified charger pin or GPIO output is added.
- PLAY red and green retain their existing meanings.
- No battery-voltage heuristic is presented as charging state.
- Any future light animation is bounded, main-loop-owned, and uses the existing scanned LED API; no extra timing work is added to the 10 kHz ISR.
- Notes, gates, MIDI routing, and audio timing are unaffected.
- When charging state is unavailable, the UI says or shows UNKNOWN rather than guessing.
