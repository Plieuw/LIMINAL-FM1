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

1. **Listen before transforming.** The default BLE-MIDI path plays incoming notes as notes. Transformations are explicit choices in SYNAPTIC or a source profile.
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
