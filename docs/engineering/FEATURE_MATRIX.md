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
| BLE MIDI Device / Host, in the one firmware file since v0.5 | HARDWARE-TESTED (v0.3.0); **incoming BLE notes OFF since v0.9.9** | ble_midi_test, ble_scan_test; `be4ebbe`/`7f23e1d` drop BLE channel-voice packets (ble_influence.h) | v0.3.0-ble: BLE MIDI works (the user, 6 Dec); v0.9.9 not tested |
| SYNAPTIC router (IDs, dedup, TTL, relay, peer expiry) | HOST-TESTED | synaptic_test: chain, ring, 9-chain, drop-out, failover | one BLE link only |
| DUET interactions PLAY, ECHO, CALL, MUTATION, GRAFT, FUSION, COLLECTIVE, CASCADE | HOST-TESTED; **peer notes OFF since v0.9.9** (`e0f3722`): PLAY/ECHO/CALL/FUSION/CASCADE only send; MUTATION, GRAFT, COLLECTIVE work | liminal_test against a fake peer (rewritten for isolation) | — |
| DUET note lifecycle over a lossy link: HELD (type 8) twice a second, a note missing twice ends; local ALL OFF sent | HOST-TESTED (sent; received HELD ignored since v0.9.9 with the peer notes) | liminal_test held_tests: lost offs end, held notes stay, a fifth of offs lost (400 events) leaves nothing hanging | phase 6 gate: two FM-1s |
| Behaviour Engine REPEAT / ANSWER / VARIATE / BRANCH / REST (ECOSYSTEM; DRIFT = ECOSYSTEM's drift) | HOST-TESTED | liminal_test: proposes after a pause, at most 3, seeded, yields when played over, not in MATRIX, rests under pressure; in the fuzz | — |
| DSP primitive 1: MATTER wavefolder (per species; off on high notes; off first under pressure) | HOST-TESTED | liminal_test: partials added, in range, off at pressure 3; every character x mode bit for bit on two cores | cost to measure (row 4: TESLA) |
| CPU guard levels (visual detail, behaviour, fold, then voices) | HOST-TESTED | liminal_test, ui_shot | — |
| Playable Canvas MVP: every note start leaves a fading mark in the world's grammar, coloured by its source (player / peer / the instrument); off under CPU pressure | HOST-TESTED | ui_shot: 13-15_canvas_* (three sources, three worlds); lossy 32-entry audio->main ring, at most 12 marks | redraw cost: UI MAX in DIAG |
| Musical Memory: the last motif kept and saved (LIM3 v0.5, v0.4 records still read); one note + a beat's silence in ECOSYSTEM calls it up, transposed | HOST-TESTED | liminal_test memory_tests; ui_shot: saved, v0.4 record | — |
| Crossbreeding (phase 7): HYBRID under PRESETS, bred from the last two species played (genes: coupling rows whole, envelope/levels halfway, the rest from one parent); parents saved (LIM3 v0.7) | HOST-TESTED | liminal_test breed_tests (deterministic, genes, all 90 pairs in range, two cores bit for bit); ui_shot (parents, PRESETS, SAVE) | no new DSP: costs what its parents cost |
| Musical Memory beyond one motif (lineage garden, crossbreeding with a peer) | PROPOSED | | — |
| Multiple BLE links, GATT control plane | PROPOSED | | — |
| Morphic Keyboard split (UI agent, branch ui/voynich-codex): 12 pitch keys + 15 momentary gesture keys (5 dimensions x ROOT/GROW/BLOOM), CC 16..20 out | HOST-TESTED | liminal_test: gesture priority, CC values, offsets glide back, models in one octave | to play on the FM-1 (a change of the physical layout) |
| KIEM: REC records a bar of Morphic gestures (16 sixteenths on the shared beat) that plays round under the live keys | HOST-TESTED | liminal_test kiem_tests: arms, records, plays, live over it, cleared by REC and panic | to play |
| PAIRS: two dimension groups held couple those dimensions (strength 16 x the smaller depth), independent of COUPLING | HOST-TESTED | liminal_test kiem_tests | cost: a 4 x 4 term per voice block when active |
| Living Effects, first milestone (fx.c; handoff docs/engineering/LIMINAL_FX_ORBIT_ECHO_AGENT_HANDOFF.md, answer LIMINAL_FX_ORBIT_ECHO_DSP_NOTE.md): FX layer (FX button; SELECT OFF/ORBIT/ECHO; KNOB 1..4 MATTER MOTION TIME SPACE; the 15 keys as eased FX gestures), ~23 ms crossfade on every switch, the wet glided per sample, a coherent snapshot (fx.h) and a measured wet-peak trail for the screen; GLASS/ASH under FX_LAB; 64 KiB in .pool; off at CPU pressure 3 | HOST-TESTED | liminal_test fx_tests (sound, range, decay, ECHO repeats, two cores, pressure, snapshot, no click, DC, mono, gesture priority and return); ASan/UBSan | CPU and sound to measure on the FM-1; drawing: UI agent |
| GLYPH memory (glyph.h / glyph.c): finished notes and gestures as 32 descriptors (interval, length, phrase, source) for the screen; not saved | HOST-TESTED | liminal_test glyph_tests (intervals, lengths, phrases, gestures, panic) | drawing: UI agent |
| PHASE ARCHAEOLOGY (synth.c, PHASE_ARCH, HERBARIUM grammar only): a note inherits a fading trace of its predecessor; MATERIE BLOOM transforms it (a fifth up) | HOST-TESTED | liminal_test arch_tests; two cores bit for bit; other grammars unchanged | cost and sound to judge on the FM-1 |
| COSMOGRAPH truth (cosmo.h / cosmo.c): every world with flags (sounding, PRESETS neighbours, HYBRID, its parents, species) and the real passages (PRESETS step, breeding) | HOST-TESTED | ui_shot COSMOGRAPH checks | drawing: UI agent |
| PREPARED (behave.c beh_prepared): the Behaviour Engine's next proposal and when, only while it really would come | HOST-TESTED | liminal_test prepared_tests | drawing: UI agent |
| The screen's sources by kind (ACTUAL / PREPARED / REMEMBERED / HYPOTHETICAL): docs/engineering/LIMINAL_SCREEN_TRUTH.md | DOCUMENTED | — | — |
| BLE presence (PLACE): scanner keeps non-MIDI advertisers apart, filtered strength and confidence, ageing, one RAM-only selection; NETWORK orbit (PRESETS selects, HOME+PRESETS clears); no sound mapping yet | HOST-TESTED | ble_scan_test, ble_influence_test, ui_shot BLE | radio behaviour on the FM-1 |
| Screen layout by measured font widths (register one row, status lines inside, K-cells, MANUSCRIPT columns, captions, NETWORK rows) | HOST-TESTED | ui_shot screenshots | readability on the FM-1 |
| Play-model folios (LIMINAL_PLAY_MODEL_FOLIO_UI.md): MANUSCRIPT full screen, one composition a play model from model_snapshot (models.c, seqlock), acoustic grammar as a seal | HOST-TESTED | ui_shot 31-36 (five models, play/release, FX round trip) | draw cost (UI MAX) and legibility on the FM-1 |
| Browser emulator (web/emu, wasm) and the CI screen sheet | IMPLEMENTED | docs/engineering/LIMINAL_BROWSER_EMULATOR_AND_CI.md | not the FM-1 |
| fx_snapshot coherence test | HOST-TESTED | tests/fx_snapshot_test.c | — |
| Living light grammar (LEDs, battery indicator) | PROPOSED | docs/architecture/LIMINAL_LIVING_LIGHT_GRAMMAR.md | needs the board's schematic first |
| Bluetooth influence (influence.c), opt-in by SELECT on NETWORK: TONE (CC 74/1/10/16-20 whitelist, ±40, glided), TIME (BLE clock: lock after two steady beats, outlier rejection, tempo + beat phase, 2-s holdover), PLACE (selected presence widens the stereo field); never notes or gates | HOST-TESTED | liminal_test influence_tests (off, TONE, bound, ignored CC, link loss, no notes, clock with jitter and a lost pulse, holdover, TIME not chosen, PLACE, stale) | with a BLE MIDI device and a clock source on the FM-1 |
