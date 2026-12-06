# LIMINAL feature matrix (blueprint §12)

Labels: **PROPOSED** (an idea), **IMPLEMENTED** (code present), **HOST-TESTED** (automated tests pass: `tests/`),
**HARDWARE-TESTED** (on a named FM-1 with commit and conditions), **RELEASE-READY**.

| Feature | State | Evidence / tests | Hardware |
| --- | --- | --- | --- |
| Felucca platform, boot, USB, update entry | HARDWARE-TESTED | HAWK CHUA; LIMINAL v0.1.0 | v0.1.0 on the user's FM-1 (5 Dec 2026) |
| Second core always on, fallback to one | HARDWARE-TESTED (on) | liminal_test: every character x mode bit for bit; core 1 stops | v0.3.0-ble: CORE 2 ON, wait max 18 us (6 Dec) |
| One `.fwsc` for both flash chips | HARDWARE-TESTED (85 60 14) | fl_id_ok; DIAG shows the JEDEC ID | 85 60 14 OK (6 Dec); B3 60 14 to confirm |
| Shared event layer, key DNA | HOST-TESTED | liminal_test | v0.1.0 (notes only) |
| Note lifecycle: per-source holding, repeated ons, stray offs, ALL OFF, panic | HOST-TESTED | liminal_test: lifecycle fuzz (6,000 random steps, all sources) | — |
| Morphic engine: 5 dimensions, coupling, MATRIX / MORPH / ECOSYSTEM | HOST-TESTED | liminal_test, ui_shot | — |
| Characters + Species (HERBARIUM, TESLA, MYCELIUM) | HOST-TESTED | liminal_test (in range, two cores), ui_shot | — |
| Play models KEYS, ORBIT, MYCELIUM, FLUX, TOTEM | HOST-TESTED | liminal_test model_tests, fuzz | — |
| Visual worlds CONSTELLATION, ORGANISM, TERRAIN | HOST-TESTED | ui_shot (drawn, nothing off-screen) | redraw cost: DIAG |
| CPU guard | HOST-TESTED | liminal_test (limit, stealing) | thresholds to measure |
| Saved state LIM3 (CRC, versions, migration from LIM2) | HOST-TESTED | ui_shot: round trip, damaged, cut off, LIM2, longer | — |
| DIAG view (audit numbers) | HARDWARE-TESTED | ui_shot (drawn) | v0.3.0-ble (6 Dec): row 0 of the profile |
| Screen: two canvases remembered (band cache) | HOST-TESTED | ui_shot: a still screen and the DIAG view send < 100 rows in 10 frames | re-measure UI MAX |
| BLE MIDI Device / Host | HARDWARE-TESTED in HAWK CHUA; the LIMINAL BLE build starts and runs | ble_midi_test, ble_scan_test | v0.3.0-ble runs (6 Dec); a link not yet reported |
| SYNAPTIC router (IDs, dedup, TTL, relay, peer expiry) | HOST-TESTED | synaptic_test: chain, ring, 9-chain, drop-out, failover | one BLE link only |
| DUET interactions PLAY, ECHO, CALL, MUTATION, GRAFT, FUSION, COLLECTIVE, CASCADE | HOST-TESTED | liminal_test against a fake peer | — |
| Behaviour Engine REPEAT / ANSWER / VARIATE / BRANCH / REST (ECOSYSTEM; DRIFT = ECOSYSTEM's drift) | HOST-TESTED | liminal_test: proposes after a pause, at most 3, seeded, yields when played over, not in MATRIX, rests under pressure; in the fuzz | — |
| DSP primitive 1: MATTER wavefolder (per species; off on high notes; off first under pressure) | HOST-TESTED | liminal_test: partials added, in range, off at pressure 3; every character x mode bit for bit on two cores | cost to measure (row 4: TESLA) |
| CPU guard levels (visual detail, behaviour, fold, then voices) | HOST-TESTED | liminal_test, ui_shot | — |
| Musical Memory beyond one state (motifs, lineage) | PROPOSED | | — |
| Multiple BLE links, GATT control plane | PROPOSED | | — |
