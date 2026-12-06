# LIMINAL — Living Folio Network & External Bluetooth Sources

Status: architecture / implementation handoff  
Target: FM-1, 240×240 UI, bounded real-time firmware  
Related: `LIMINAL_VOYNICH_FOLIO_ATLAS.md`, `LIMINAL_COSMOGRAPH_INTERACTION_FOLIOS.md`

## Intent

The folios are not independent screens. They are different readings of one evolving musical world. Local keys, USB MIDI, TRS MIDI, BLE MIDI and SYNAPTIC peers all enter the same event ecology. An event may leave traces in several folios, but it must have one identity, one timestamp, and one truthful origin.

The instrument should feel as if it encounters another living system: it listens, remembers, responds and sometimes opens a new passage. It must never pretend that an unconnected device or unsupported Bluetooth profile exists.

## What the current firmware already supports

- BLE MIDI Device / Peripheral mode: the FM-1 advertises and accepts a BLE-MIDI connection.
- BLE MIDI Host / Central mode (when `BLE_CENTRAL` is enabled): scan, select and connect to a BLE-MIDI peripheral; reconnect is managed by the BLE application.
- BLE MIDI packets enter the common MIDI queue as source 3 and become `SRC_BLE` events.
- USB MIDI and TRS MIDI also enter the common event path.
- SYNAPTIC currently transports its network frames as SysEx over BLE MIDI (link 0). Its router already models up to four physical links, but only BLE is currently wired.
- The BLE callbacks use bounded rings; TIMER5 moves a bounded number of events into the MIDI queue. The audio side does not wait for radio work.

This means BLE MIDI instruments and compatible phones/tablets/apps are the first external Bluetooth world to support. It is not generic Bluetooth audio input.

## Bluetooth scope: be precise

### Supported target
**Bluetooth Low Energy MIDI 1.0** in both roles:
- DEVICE: another BLE-MIDI Central connects to LIMINAL.
- HOST: LIMINAL scans for and connects to a BLE-MIDI Peripheral.

A phone, tablet, computer, keyboard or controller is usable only if it exposes the standard BLE-MIDI service and the firmware's central/peripheral role is enabled for that build.

### Future adapters, not assumed capabilities
Other BLE GATT services can be added as explicit adapters when a concrete device/service is selected. Examples might include a sensor stream, a custom expressive controller, or a companion app sending structured control data. Each adapter must document its GATT UUIDs, packet format, permissions, connection lifecycle and rate limits, then translate into the internal event model.

Bluetooth HID, vendor-specific GATT, OSC-over-BLE, and Bluetooth Classic profiles are **not automatically supported** by the current BLE-MIDI adapter. A2DP audio / Bluetooth microphone streaming is a separate audio transport problem and must not be presented as working merely because BLE MIDI connects.

## One event ecology

Use a normalized, source-aware event at the boundary between transports and musical behavior:

- `origin`: KEY / USB / TRS / BLE-MIDI / SYNAPTIC / future adapter.
- `peer_id`: stable connection/session identity when available; never infer identity from a display name alone.
- `channel`, `note`, `value`, `event_type`.
- `timestamp_ms`: source timestamp mapped to the firmware clock; preserve ordering and mark estimated timing where necessary.
- `quality`: valid / late / overflow-recovered / unknown timing.
- `session`: changes on disconnect/reconnect so stale note-offs cannot affect a new session.

Do not collapse all Bluetooth devices into one anonymous source forever. The existing `SRC_BLE` remains a compatibility category for note ownership; a later source registry should retain per-connection provenance alongside it.

## Folio cross-reactions

Every reaction below is driven by actual events or state, not decorative animation.

| Folio | External event reaction | What the player can discover |
|---|---|---|
| GLYPH / f113r | Write completed notes and phrase fragments with their real origin/session | A phrase arriving from outside has a distinct mark, but remains part of the same musical language |
| BALNEA / f79r | A received phrase leaves a measured memory trace; release and decay follow actual note/event history | Which phrases flowed through the instrument and how long their traces remain |
| ASTROLABE / f71r | Plot source timing, pulse phase and timing deviation only when a valid clock/timestamp exists | Stable pulse versus drifting or late arrivals |
| COSMOGRAPH / f85v–86r | A connected SYNAPTIC peer or explicitly connected external source can become a real node; paths appear only while a valid route/session exists | A new world can be entered, lost, or rediscovered |
| HERBARIUM / f3r | External notes can seed ROOT → GROW → BLOOM development using the same musical rules as local notes | The same seed grows differently under different instrument characters |
| APOTHECA / f93r | Store selectable, bounded phrase/feature recipes, with source and age metadata | An external phrase can become material for a later transformation |

A disconnect closes the live path immediately, releases notes owned by that session, and leaves only a dim remembered trace if the memory subsystem has actually retained one. A reconnect creates a new live session; it must not resurrect old held notes.

## Musical interaction rules

1. **Listen before transforming.** *(Superseded by "The network is an expressive influence layer" below and by the implementation since v0.9.9: incoming BLE channel-voice messages and SYNAPTIC note frames are dropped; see the status section. Kept here as the earlier rule.)* The default BLE-MIDI path plays incoming notes as notes. Transformations are explicit choices in SYNAPTIC or a source profile.
2. **No hidden takeover.** A Bluetooth source cannot silently replace the current character, levels, tempo or local playing state.
3. **Per-source ownership.** Note-on/off accounting must be session-aware. Disconnect releases only notes owned by that source/session.
4. **No accidental MIDI feedback loop.** Distinguish received, locally generated, relayed and echoed events. A relayed event must not be re-sent to its ingress link; deduplicate network frames and bound hop count.
5. **CC mapping is opt-in.** Future CC/NRPN mappings may address MATERIE, LEVEN, PULSE and WERELD, but defaults must not unexpectedly move the four encoders' current values. Show the source and destination when a mapping is active.
6. **Clock is capability-gated.** BLE MIDI realtime clock is currently dropped in `ble_app.c`; do not draw an external tempo or claim sync until clock parsing, source selection, timeout and start/stop behavior are implemented and tested.
7. **Source priority is not authority.** A peer can contribute notes or mapped modulation, but local keys always remain responsive. Collective clock leadership, if enabled, is a separate explicit mode.

## Physical UI: discovery without new controls

Keep the existing contract:
- GLO opens NETWORK; GLO again returns.
- In BLE page, K1 chooses OFF / DEVICE / HOST; K2 scans in HOST; PRESETS chooses a discovered device; K4 connects/disconnects.
- SYNAPTIC remains the network relationship page: choose a peer with PRESETS; K1 mode; K2 send; K3 receive; K4 influence.
- The active folio shows source presence and activity; do not add virtual buttons or assume a touchscreen, encoder push, pressure or extra LEDs.
- A short status line should identify the current action: scanning, found, connecting, connected, lost, or unsupported.
- The folio can reveal a new passage when a real connection is made. It must not make a decorative connection while disconnected.

## Implementation sequence

### Phase A — truthful source identity (safe, minimal)
- Add a main-loop source/session registry around existing USB / TRS / BLE-MIDI / SYNAPTIC paths.
- Keep audio event ownership bounded and deterministic; no allocation, locks, UI calls or radio calls in audio ISR.
- Record source-aware completed events for GLYPH and visual telemetry.
- Add disconnect cleanup tests for note ownership, including reconnect with a new session.

### Phase B — inter-folio event bus
- Publish compact event summaries from the existing event path to the main loop (lossy visual queue is acceptable; musical note queue is not).
- GLYPH completion may update BALNEA memory; a real peer/session may update COSMOGRAPH; timing telemetry may update ASTROLABE.
- Keep all folios as read-only views of shared state. No renderer may mutate audio or network state.

### Phase C — external control and clock
- Specify opt-in CC/NRPN profiles and source-specific mappings.
- Implement BLE realtime clock only after timestamp and clock-source policy is agreed and tested.
- Expose clock lock/loss visibly; fall back safely to internal tempo.

### Phase D — other Bluetooth profiles
- Select one concrete device/service at a time.
- Implement a separate adapter for its documented BLE GATT profile.
- Do not route arbitrary BLE payloads into MIDI or DSP.
- Keep BLE MIDI and SYNAPTIC working when an optional adapter is absent or disconnects.

## Acceptance tests

- BLE MIDI HOST can discover and connect to a standard BLE-MIDI peripheral; DEVICE can accept a standard BLE-MIDI central.
- Incoming BLE notes appear in GLYPH with BLE provenance and can leave a BALNEA trace.
- USB, TRS, local keys and BLE can play together without premature note-offs.
- Disconnect releases only that source/session's held notes; reconnect does not inherit stale holds.
- A SYNAPTIC peer creates a live COSMOGRAPH relationship; peer expiry removes the live path but may preserve a genuine remembered trace.
- BLE realtime clock is shown as unsupported/not locked until implemented; no false external tempo.
- Audio rendering remains independent of BLE scan/connect/visualization work; all queues and per-poll budgets remain bounded.
- Builds without BLE show the feature as unavailable and retain the same UI/API safety.

## Open engineering questions for the implementation agent

1. Does the target build enable `BLE_CENTRAL` on both supported FM-1 chipsets, or only on one?
2. Can the BLE stack expose the connected peer's stable address/identity to the application without changing the vendor stack?
3. Which concrete non-MIDI Bluetooth device/profile should be the first adapter? Do not implement a speculative generic profile.
4. Should incoming MIDI CC be ignored by default (recommended) or exposed as a user-selected profile?
5. When external MIDI clock is eventually supported, should it be selected per source or follow the first valid clock?

The manuscript remains an artistic grammar, not a decoded translation. The source labels, timing marks and pathways are LIMINAL's own visual language.


## Research update — proximity as a musical dimension (GitHub review)

### Findings from the actual FM-1 transport

The existing LIMINAL BLE host scan already receives a signal-strength value for every advertisement:
- `ble_app_service()` drains `ble_ll_scan_take(pdu, &rssi)`.
- Each sample is passed to `ble_scan_add(&ba_scan, pdu, n, rssi, fm1_ms)`.
- The current UI-facing `ble_app_scan_device()` reduces this to coarse bars using `ble_scan_bars()`; it does not expose a continuous per-device signal value.

This is the best first implementation point: retain a bounded, per-device filtered signal estimate from the scan table while the radio is already scanning. Do not start a second scanner or add a new radio loop.

A second promising route exists in public Taixin TXW82x SDK headers: `BLE_IOCTL_GET_RSSI = 16` and `ble_ll_get_rssi(ops)` are exposed by the low-level controller interface. That suggests the chipset can report link RSSI for an active connection. However, the current LIMINAL `ble_app.c` does not expose the controller ops pointer, and the precise return semantics / role coverage have not been verified against the FM-1's shipped SDK binary. Treat this as a research lead, not a proven callable API. Do not reach into vendor internals until the exact SDK version and call context are confirmed.

### Recommended two-layer proximity model

**Layer 1 — passive discovery (first, low risk):**
- In BLE HOST scanning mode, maintain a small fixed table (e.g. 4–8 entries) of explicitly selected/allowed devices from the existing scan results.
- Keep the existing scan parser and timestamp. Store raw RSSI, filtered RSSI, last-seen time, address type and a session-local identity.
- Use RSSI only as a *relative proximity signal*. Do not display metres or imply direction.
- The user explicitly selects which discovered sources may influence the instrument. Unselected advertisements are ignored after discovery; no background tracking of arbitrary nearby devices.
- Rotating/private addresses may change. Treat a changed address as a new encounter unless the user reselects/re-identifies it. Avoid persistent address logging.

**Layer 2 — connected-source signal (after SDK verification):**
- When a BLE-MIDI link is active, sample its link RSSI from the controller only in a bounded main-loop service at a low rate (e.g. 2–4 Hz), never in audio or radio interrupt context.
- Associate it with the current connection generation/session.
- On disconnect, mark signal unavailable immediately and release that source's held notes. Preserve only a genuine musical memory, not a live proximity value.
- Current firmware appears to maintain one active BLE connection, not a set of concurrent independent BLE links. Do not promise multi-connection RSSI until the controller/host stack is proven to support it. Several *advertising* devices can still be compared while scanning.

### Filtering and confidence

RSSI is not a tape measure. Orientation, transmitter power, antenna placement, walls, reflections and body absorption can change it substantially. Use it as a stable gesture, not a literal distance.

Recommended fixed-point pipeline:
1. Reject invalid / stale samples and clamp to a plausible RSSI range.
2. Apply a small median-of-3 (or trimmed sample) to reject single-packet spikes.
3. Apply a time-aware one-pole IIR; update only when a new sample arrives.
4. Add hysteresis to the proximity bands so the UI and sound do not chatter at boundaries.
5. Track confidence from sample age and variance. If confidence falls, reduce modulation depth rather than inventing a position.
6. Reinitialize the filter on a new session; never carry an old device's filter state into a new peer.

Start with qualitative bands (NEAR / MID / FAR / FAINT / LOST), not metres. Allow optional per-device calibration later. Relative ranking among currently selected sources is more honest than a generic distance estimate because different devices transmit at different powers.

### Creative mapping — the ORBITAL FIELD

Each selected source becomes a small orbiting presence in the COSMOGRAPH:
- The source's *identity* gives it a stable visual glyph and orbit lane for the current session.
- The *filtered proximity* changes its orbit radius / ring: close sources approach the central instrument; distant sources remain at the outer edge.
- The *signal confidence* controls how sharply the node is drawn. A stale or uncertain node becomes diffuse, then fades to a remembered mark.
- The orbit angle is a deterministic identity-derived placement for visual separation only. It is **not** a measured physical direction; one antenna cannot infer bearing.
- Multiple sources can occupy separate lanes and be compared. A live SYNAPTIC route remains visually distinct from a passive advertisement.

Musical influence should be continuous but bounded and musical:
- Near: stronger *influence depth* or more direct coupling.
- Far: slower, softer, more diffuse influence; more memory than direct control.
- Crossing a band can trigger one restrained event (e.g. a single growth/decay gesture), not repeated triggers from RSSI jitter.
- Map proximity to a dedicated influence amount, not directly to pitch or master volume by default. Good targets: modulation depth, resonator send, delay feedback within safe bounds, spectral blend, pan *width* or the rate of a slow LFO.
- Give each source a user-selectable role (SEED / TIDE / ORBIT / MEMORY). A source can contribute MIDI notes and/or proximity influence, independently. Default proximity influence is OFF until explicitly enabled.
- Preserve the four encoder roles. The selected source's influence can be inspected/adjusted through the existing SYNAPTIC page and PRESETS navigation; no new controls.

### Why not simply estimate metres?

Open GitHub proximity projects use RSSI filtering, calibration and hysteresis, but also acknowledge multipath and orientation errors. Some use a Kalman filter and path-loss model; that is useful when a user truly needs a coarse range estimate, but it adds calibration assumptions and lag. For LIMINAL, a time-aware IIR plus hysteretic musical zones is simpler, smaller and more expressive. We should only add a Kalman filter if FM-1 measurements demonstrate a clear benefit.

### Other BLE devices: a practical compatibility ladder

1. **BLE-MIDI device:** receives and sends actual MIDI events through the existing standard service.
2. **Ordinary BLE advertiser:** can provide presence/proximity only, if explicitly selected and identifiable during the current scan. It cannot provide arbitrary musical controls unless it broadcasts a documented data format.
3. **Known custom GATT device:** add a dedicated adapter for that exact service and documented characteristic; translate its values into the normalized LIMINAL source model.
4. **Phone companion / sensor bridge:** a small companion app can translate phone sensors or app state into a documented custom BLE service. This is the most flexible route for expressive non-MIDI data without pretending every BLE gadget speaks the same language.

No Bluetooth audio input is implied by any of these layers.

### Acceptance additions

- In HOST scan mode, show at least 4 selected advertisements with independent filtered signal and last-seen age, if the existing scan table supplies them.
- Verify that signal values actually vary on the FM-1 hardware; test stationary, rotating, obstructed and moving cases.
- A source's orbit radius follows filtered signal, while its angle remains clearly a visual identity lane, not bearing.
- Low confidence / stale data fades and stops influencing DSP.
- Band transitions use hysteresis and cannot chatter.
- A selected source can be excluded immediately; no persistent passive tracking.
- Connected-link RSSI remains disabled until the exact TXW82x SDK call path is verified on both FM-1 chipsets / builds.

## User-approved direction — ORBITAL NETWORK (time + place)

The network is an expressive influence layer, not a second keyboard.

### Hard musical boundary

External Bluetooth peers may influence:
- **TONE:** explicitly mapped timbral controls only (for example spectral balance, resonator character, modulation depth, or FX send). The mapping must be opt-in, bounded, smoothed, and visible.
- **TIME:** external MIDI Clock and Start/Continue/Stop only when an explicit clock source is selected. Derive musical divisions and phase relationships from the selected clock.
- **PLACE:** relative proximity and a user-assigned musical orbit position may influence stereo placement, width, diffusion, reflection balance, and spatial FX.

External Bluetooth peers must **never** generate, suppress, replace, transpose, retrigger, or hold a note; generate or suppress a gate; change pitch, note identity, duration, velocity or voice allocation; or take over the local keyboard/sequencer note stream.

This rule applies even when the connected device is a BLE-MIDI keyboard. Its permitted CC/clock data is separated from note data at the BLE ingress boundary. The local FM-1 note/gate path remains authoritative. Do not silently pass incoming BLE note messages into the common note queue under this mode.

### TIME — clock constellation

Each selected peer can have a role: **MASTER** (the one explicitly selected external clock authority), **DIVIDER** (derives a selected division/multiplication), **PHASE** (contributes a bounded phase offset or slow phase drift, never a new note trigger), or **OBSERVER** (displays clock presence/quality without musical influence).

Suggested divisions are musical ratios: 1/2, 1/3, 1/4, 2/3, 3/2, 2/1 and dotted/triplet variants. A divider changes modulation-cycle timing, sequencer clock subdivisions or FX motion timing only where those destinations explicitly opt in. It does not create note/gate events. Clock loss enters brief HOLDOVER, then returns smoothly to internal time; it never freezes the local instrument.

### PLACE — orbital field

Each explicitly selected advertising peer gets a session-local orbit identity: orbit lane/angle is deterministic visual placement, not physical bearing; radius is filtered relative RSSI, not metres; clarity reflects confidence and freshness; optional slow orbit motion follows clock phase, not radio packet timing; remembered traces expire after a bounded interval.

The first version uses the existing Central scan path and its ble_ll_scan_take() → ble_scan_add() flow. It must not start another scanner. Keep a fixed small set (4–8) of selected peers, median/trimmed filtering, a time-aware low-pass filter, hysteresis and stale timeout. Unselected advertisements are not retained as influence sources. Do not persist addresses or infer direction.

### Multi-connectivity: honest capability model

The current ble_app.c refuses a second ble_app_connect() while ble_connected() is true and stores one ba_peer. Therefore current firmware supports **many discovered advertisements but only one active BLE-MIDI connection** in HOST mode. Do not label this multi-connection.

Implement in layers:
1. **Multi-presence:** several selected advertisers tracked simultaneously during the existing scan. This can drive PLACE without opening multiple GATT connections.
2. **Single connected BLE-MIDI peer + multi-presence:** one connected MIDI peer supplies allowed TONE/TIME data while other selected advertisers supply PLACE only.
3. **True concurrent connections:** only after the WL82 controller/host stack is proven to support multiple connection handles, notification routing, MTU/buffer budgets, reconnect ownership and disconnect cleanup. Add a connection table keyed by controller handle/session; never fake concurrency by repeatedly switching peers.
4. **Cross-transport network:** USB/TRS remain independent; SYNAPTIC routing is source-aware and loop-protected. Each transport may contribute only explicitly enabled influence classes.

### Ingress and scheduling contract

- Parse BLE-MIDI realtime bytes separately from channel voice messages.
- Drop BLE Note On/Off, poly-aftertouch, channel pressure, pitch-bend and program-change from the influence path. They must not reach note/gate or pitch controls.
- Accept only an explicit CC whitelist for TONE/PLACE mappings. Unknown CCs are ignored. No generic all-CCs-control-the-synth mode.
- Clock is accepted only from the selected MASTER peer. Ignore competing clocks and show them as observers until selected.
- Convert incoming clock to a bounded clock estimator in the main loop; use a fixed-point period/phase estimate, outlier rejection, timeout and lock confidence. ISR callbacks only enqueue fixed-size packets.
- A clock divider produces control ticks/modulation phase updates, not MIDI note or gate events.
- Apply TONE/PLACE destinations through bounded smoothing and clamps. A disconnected or stale peer releases its influence to neutral over a short ramp.
- RSSI, scan parsing, GATT notifications and UI rendering must never block audio rendering.

### Implementation checkpoints and tests

**Checkpoint 1 — ingress safety:** prove BLE Note On/Off, pitch-bend and program-change cannot reach the local note/gate queue; allowed CC mappings cannot affect pitch, note identity, gate, velocity or voice allocation; BLE Clock is ignored unless its peer/session is selected MASTER; USB/TRS/local-key note behavior remains unchanged.

**Checkpoint 2 — clock and divisions:** test clock estimation with jitter, missing pulses, outliers, tempo changes and wraparound; test divisions and phase continuity; test clock loss/reacquisition while internal time continues; assert divider output never creates note/gate events.

**Checkpoint 3 — multi-presence and place:** track at least four selected advertisers with independent filtered RSSI, confidence and last-seen age; test noisy RSSI, address rotation, stale expiry, selection changes and disconnect; label orbit as musical layout, not physical bearing or measured distance.

**Checkpoint 4 — real concurrent GATT:** verify controller connection capacity and API support against the exact FM-1 SDK/build; only then implement multi-handle connection management and test simultaneous notifications, per-peer clock identity, reconnect, resource exhaustion and disconnect isolation.

### Current implementation status

**Implemented on the integration branch:**
- BLE-MIDI channel-voice packets are dropped before the shared MIDI note/control queue.
- Incoming SYNAPTIC NOTE_ON, NOTE_OFF, ALL_OFF and HELD frames are blocked before local audio-event delivery.
- The scanner now accepts ADV_IND, ADV_SCAN_IND and ADV_NONCONN_IND reports into a bounded presence view, while the existing BLE-MIDI pairing list remains restricted to connectable ADV_IND devices carrying the BLE-MIDI service UUID.
- Presence entries expose an oldest-first list; the existing six-entry scanner RAM budget is shared with the BLE-MIDI pairing list.
- RSSI is converted to a relative strength value and smoothed with a bounded one-pole filter. A confidence byte rises with reports and decays during the once-per-second age pass.
- Presence-only entries age out after 10 seconds. No address is persisted.
- The main-loop API exposes name, filtered strength, confidence and age, and allows one explicit RAM-only PLACE selection keyed by the observed address/type tuple.
- The NETWORK folio now renders six orbit positions. Filtered strength changes the orbit radius; confidence changes visual emphasis. The orbit is a musical visualization, not physical direction or measured distance.
- PRESETS selects the PLACE orbit; HOME+PRESETS clears it. K3 continues to select the separate BLE-MIDI connection peer.

**Implemented in `main` since v1.0.0 (`firmware/src/influence.c`, host-tested):** checkpoint 1 (ingress: notes, gates, pitch never enter; a CC whitelist for TONE), checkpoint 2 for one connected peer (clock estimate with outlier rejection, lock, tempo and beat phase, holdover; divisions beyond the beat not yet), and PLACE's first sound mapping (the selected presence widens the stereo field). The influence classes are opt-in with SELECT on the NETWORK page (OFF / TONE / TIME / PLACE / ALL), not saved.

**Not implemented / not yet validated:**
- No RSSI calibration to metres, physical bearing, or stable identity across BLE private-address rotation.
- Clock divisions / PHASE / DIVIDER roles not yet (the clock sets tempo and beat phase only); Stop is ignored.
- No concurrent GATT peer support; the current Host still supports one active connection.
- Host regression coverage was extended for scanner filtering and presence-only advertisers. The prior CI firmware build completed, while the integrated tests exposed legacy SYNAPTIC note-relay expectations that conflicted with the no-remote-note contract; those assertions have now been rewritten to verify remote note/HELD isolation and preservation of local keyboard notes. The revised test suite is awaiting a fresh CI result. No FM-1 hardware validation is claimed.

The presence list is a discovery substrate, not a distance meter: RSSI is noisy and only relative signal strength is exposed. It does not imply physical metres or bearing.