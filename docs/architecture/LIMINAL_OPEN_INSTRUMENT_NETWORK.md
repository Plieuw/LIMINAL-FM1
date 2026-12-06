# LIMINAL — The Open Instrument Network
## A transport-independent musical instrument architecture for FM-1

**Status:** concept and engineering direction  
**Repository:** `Plieuw/LIMINAL-FM1`  
**Branch:** `ui/voynich-codex`  
**Scope:** local performance, USB-MIDI device, USB-MIDI host/OTG, BLE-MIDI, multi-instrument collaboration  
**Hardware rule:** the unmodified FM-1 TRS-MIDI connector is treated as input-only. No TRS-MIDI output is promised.

---

## 1. The central idea

**LIMINAL is not a MIDI controller with a synthesizer attached. It is an instrument that can enter into musical relationships.**

The FM-1 remains a complete instrument when disconnected. Its own sound engine, keyboard, character, musical memory and visual world must never depend on an external host, BLE peer or USB peripheral.

When a connection is available, LIMINAL can extend its musical gestures into the connected world. A note, a morph, a phrase or a shared pulse can become an invitation to another instrument.

The network is optional. The instrument is not.

Design statement:

> One instrument. Many possible connections. No connection required to make music.

## 2. Four principles

1. **Local-first:** audio generation and local play always work without a connection.
2. **Transport-independent:** musical events are created once and routed through separate transport adapters.
3. **Reciprocal:** a connected peer may contribute musical material, not merely receive commands.
4. **Graceful absence:** disconnects, unavailable transports and missing peers never stop local sound or strand a parameter in an active state.

## 3. The connection topology

LIMINAL supports different network sizes and roles. It must not assume that every player owns four FM-1 units.

- **Solo:** one FM-1, no network. All Morphic Keyboard gestures shape its internal engine.
- **Duo:** two instruments can exchange notes, clock/phase information and selected expressive gestures.
- **Ensemble:** three or more instruments form a flexible group. Each device can contribute a role, a musical layer or a shared pulse.
- **External rig:** one FM-1 connects to a computer or external MIDI instrument over USB or BLE.
- **Hybrid:** a local FM-1 can receive external MIDI while sending its own selected events to another available transport, subject to the actual USB role and routing configuration.

A network is a set of available peers, not a fixed-size orchestra. Any device can participate alone or join later.

### 3.1 Roles are musical, not permanent device identities

A device may temporarily contribute one or more roles:

- **VOICE:** notes and melodic material.
- **PULSE:** rhythmic or clock contribution.
- **TEXTURE:** timbral or modulation gestures.
- **SPACE:** spatial and movement-related expression.
- **MEMORY:** selected phrase/character exchange, only when explicitly enabled.

Roles are assignments for a session, not a permanent identity. A device can change role without changing its local instrument character.

## 4. One event model, multiple transports

The architecture separates musical intent from physical transport.

```text
Physical keys / encoders / local engine / incoming MIDI
                         |
                         v
                LIMINAL Event Layer
                         |
            +------------+------------+
            |            |            |
         Local DSP    Event Router   Musical Memory
                         |
            +------------+------------+
            |            |            |
       USB device     USB host      BLE-MIDI
       to computer    OTG device    wireless peer
```

The event layer should represent intent in a transport-neutral form:

- Note on / note off
- Control expression (root, depth, value)
- Clock / pulse / transport state
- Selected musical character or role (future, opt-in)
- Peer/session state (internal network event, not MIDI)

The router decides which enabled destinations receive an event. The local DSP consumes relevant local events independently of routing.

### 4.1 Routing policy

Each event type has explicit routing policy:

- Local notes always reach the local engine.
- External MIDI input can reach the local engine according to the existing MIDI input configuration.
- Outgoing notes and CCs are sent only to enabled output destinations.
- Incoming events are not automatically echoed back to their source.
- A per-destination source/echo guard prevents MIDI feedback loops.
- A transport failure marks that destination unavailable; it does not block or retry synchronously in the audio path.

A destination may receive notes, CC, clock or a subset. Avoid a single global “MIDI everything everywhere” switch.

## 5. Physical output reality

The FM-1 has one USB connector and a BLE radio. Its TRS-MIDI jack is treated as an input in the unmodified hardware design.

| Route | Direction | Intended use | Constraints |
|---|---|---|---|
| USB-MIDI device | Out and in | Connect FM-1 to computer/USB host | FM-1 operates as USB device; host controls the session |
| BLE-MIDI | Out and in | Wireless instruments, apps and computers | Connection state and radio scheduling must remain outside audio-critical work |
| USB-MIDI host / OTG | Out and in | Directly connect a class-compliant USB-MIDI controller or sound module | Requires USB host stack, OTG adapter/cable and suitable power; mutually exclusive with USB-device mode on the single port |
| TRS-MIDI | Input only | Receive external MIDI | No verified unmodified TX path; do not expose TRS output in firmware UI |

### 5.1 USB device mode

This is the primary wired computer connection. The FM-1 presents itself as a USB-MIDI device. LIMINAL may send notes and assignable CCs through the existing USB MIDI output queue.

### 5.2 USB host mode

USB host mode is a separate operating role. It allows a compatible USB-MIDI peripheral to connect directly to the FM-1 through an appropriate OTG arrangement.

Requirements before calling this production-ready:

- Verify the exact FM-1 hardware revision and USB controller capabilities.
- Implement and test USB host enumeration and class-compliant MIDI support.
- Define power requirements and recommend a powered hub where needed.
- Make the selected USB role explicit in the UI.
- Do not silently switch between USB device and host modes.
- Preserve local play if enumeration fails or a peripheral is unplugged.

USB host mode cannot be described as simultaneous with the FM-1's normal USB-device connection to a computer on the same single port.

### 5.3 TRS-MIDI boundary

The unmodified TRS connector remains input-only in this design. A SoC UART TX pin existing in silicon does not prove that the jack is wired to it. Any future TRS output modification requires a separate hardware investigation: board revision identification, continuity checks, safe pin-mux analysis, and a proper MIDI current-loop output circuit. Do not repurpose undocumented pins or claim a firmware-only solution.

## 6. Morphic Keyboard becomes a shared expressive vocabulary

The 27-key Morphic Keyboard split remains:

- Keys 0–11: one chromatic octave for local pitched performance.
- Keys 12–26: five three-key expressive roots.
- OCT− / OCT+: transpose the local octave; preserve the existing update-mode chord.

The five roots are stable across characters and play models:

| Root | Internal dimension | Default CC | Gesture values |
|---|---|---:|---|
| MATERIE | TIMBRE | 16 | ROOT 32 / GROW 80 / BLOOM 127 |
| LEVEN | MOTION | 17 | ROOT 32 / GROW 80 / BLOOM 127 |
| PULSE | RHYTHM | 18 | ROOT 32 / GROW 80 / BLOOM 127 |
| WERELD | SPACE | 19 | ROOT 32 / GROW 80 / BLOOM 127 |
| VERBINDING | Morphic Coupling | 20 | ROOT 32 / GROW 80 / BLOOM 127 |

These are default assignable CCs, not universal Yamaha mappings. CC 16–19 are general-purpose controller assignments; CC 20 is not universally reserved for this purpose. All five numbers must be remappable per profile to avoid conflicts.

The discrete gesture sends the winning depth for that root. If BLOOM is released while GROW remains held, the outgoing value returns to 80. Releasing the last key sends 0. LED brightness is independent: the active physical step remains fully lit even when its MIDI value is 32 or 80.

The internal engine must always respond to these gestures, whether or not MIDI output is enabled. External CC output is an additional expression path, never a prerequisite for local modulation.

### 6.1 Continuous encoder expression — future profile

A later profile may transmit the four continuous encoder dimensions as CC. It must be separately configurable, rate-limited and coalesced. Optional 14-bit MSB/LSB pairs may be supported only where the receiving instrument expects them. Do not reinterpret the discrete 0/32/80/127 keyboard gestures as 14-bit data.

## 7. Musical collaboration between devices

The network should support collaboration without requiring all devices to run the same firmware or own the same hardware.

### 7.1 Compatibility layers

- **MIDI 1.0 interoperability:** notes, CC, clock and transport where supported. This is the baseline for external instruments.
- **LIMINAL peer layer (future):** optional session messages for peer identity, role, shared pulse, selected expression and musical-memory exchange.
- **Graceful fallback:** if a peer does not understand LIMINAL-specific messages, ordinary MIDI performance remains useful.

Do not encode private LIMINAL session metadata into arbitrary CC numbers. Keep the peer protocol distinct from standard MIDI 1.0 messages.

### 7.2 Shared pulse, not forced synchrony

A group may share tempo or pulse while retaining local expressive timing. The session should support:

- One selected pulse source, or a deliberate free-running mode.
- Clear indication of the current pulse source.
- Phase-aware joining where feasible.
- Local timing stability when the source disappears.
- No sudden tempo jump when a peer reconnects.

Clock leadership should be explicit and visible, not inferred from whichever device happens to connect first.

### 7.3 Musical memory

Memory exchange is opt-in. A device may share a phrase seed, character descriptor or selected musical state, but it must not silently overwrite another device's local character or saved settings.

A received idea is an invitation to transform, not a remote preset replacement. Local SAVE remains under the player's control.

## 8. Connection experience — make the network feel alive, not technical

The UI should express connection state through the existing four visual lenses: CONSTELLATION, ORGANISM, TERRAIN and MANUSCRIPT. These are different views of the same network and musical state, not separate network apps.

- A peer appears as a living node or motif.
- A route is shown as a relationship, not a cable diagram.
- Active exchange is indicated by a restrained pulse or travelling mark.
- A lost peer fades into a remembered outline; it does not trigger panic or stop the local instrument.
- The player can see which destination receives notes, expression and pulse.
- USB device / USB host / BLE roles are explicitly labelled in compact status language.

The display must never imply that the FM-1 has a touchscreen, encoder push, velocity or aftertouch. All actions must map to existing physical controls or clearly documented future hardware support.

## 9. Reliability and real-time boundaries

Audio is always the highest priority.

- No USB enumeration, BLE connection work, heap allocation, blocking waits or UI rendering in the audio ISR.
- The audio/key event path may enqueue only bounded, fixed-size events or update lock-free/atomic state.
- USB and BLE workers consume events outside the audio-critical path.
- Coalesce repeated CC values per root and destination.
- Bound queue depth and define deterministic overflow behaviour.
- On transport loss, clear that destination's held-note and held-expression state where possible.
- On local all-notes-off or mode reset, release active outbound notes and send CC zero for roots that were previously active, if the transport is still available.
- Never let a disconnected destination retain a logically held note when it reconnects.
- A transport reconnect starts from a known neutral state; do not replay stale key-down events.

## 10. Configuration model

Keep the first implementation small and understandable.

Per destination:
- Enabled / disabled
- Destination type (USB device, USB host, BLE)
- Notes enabled
- Morphic CC enabled
- Clock enabled
- MIDI channel
- Per-root CC assignment profile

Global:
- Local engine always enabled
- Explicit USB role
- Session pulse source (local / selected peer / free)
- Peer exchange opt-in

No automatic channel reassignment or silent CC remapping. Profiles should be inspectable and resettable.

## 11. Implementation phases

### Phase A — document and verify current transports
- Audit actual USB device MIDI output queue and BLE fan-out.
- Verify transport enable flags, channel handling, connection lifecycle and all-off behaviour.
- Confirm TRS input-only in the supported hardware revisions.
- Record USB host feasibility separately from the current USB device path.

### Phase B — shared MIDI output API
- Add a small, bounded MIDI CC enqueue API using the existing output event route.
- Ensure it fans out only to enabled USB-device and BLE transports.
- Keep TRS excluded.
- Add source/echo protection and tests for queue saturation and release ordering.

### Phase C — Morphic Keyboard event integration
- Implement actual 12-note / 15-control split in physical key event/model handling.
- Track five roots and three depths independently.
- Emit CC only when the winning value changes.
- Preserve external MIDI full note range.
- Keep momentary modulation separate from saved base parameters.

### Phase D — UI and LEDs
- Show local pitch octave and five parameter triads in all four visual lenses.
- Show active output destinations and per-destination event categories.
- Use only real LED states supported by the key matrix.
- Active key step remains fully lit.

### Phase E — BLE peer collaboration
- Validate BLE-MIDI input/output independently.
- Add explicit peer state and role assignment.
- Add shared pulse with disconnect fallback.
- Test two-device collaboration before expanding to ensemble sessions.

### Phase F — USB host / OTG
- Verify hardware and controller support on actual FM-1 revisions.
- Implement host enumeration and USB-MIDI class support.
- Test powered and unpowered peripheral cases.
- Add explicit USB role selection and failure recovery.
- Do not claim completion until tested on hardware.

### Phase G — optional LIMINAL peer protocol
- Specify versioned peer messages.
- Keep standard MIDI interoperability intact.
- Add opt-in musical-memory and role exchange.
- Test mixed firmware versions and graceful fallback.

## 12. Acceptance criteria

The architecture is not complete until all relevant checks pass:

1. Local sound and physical performance work with all transports disconnected.
2. USB-device MIDI sends notes and configured Morphic CCs to a computer.
3. BLE-MIDI sends the same configured events without duplicate echo.
4. If USB-host mode is implemented, a supported external USB-MIDI device can receive notes/CC directly through OTG and the UI clearly identifies host mode.
5. The same USB port never claims simultaneous USB-device and USB-host operation.
6. TRS remains documented and displayed as input-only unless a separately validated hardware revision proves otherwise.
7. Parameter-key gestures never become local or outbound MIDI notes.
8. Overlapping depth presses and releases produce the correct winning CC value and final zero.
9. External MIDI notes remain full-range and are not constrained by the local one-octave keybed.
10. A disconnect cannot freeze local audio or leave stale held notes/CC state at reconnect.
11. One, two, three or more devices can participate; no four-device assumption exists.
12. Musical memory is never overwritten by a peer without explicit player action.

## 13. Explicit non-goals

- No claim of unmodified TRS-MIDI output.
- No simultaneous USB host and device mode on the single connector.
- No assumption that every player owns four FM-1 units.
- No requirement for every peer to run LIMINAL.
- No forced master/slave identity.
- No automatic remote preset replacement.
- No MIDI networking work in the audio ISR.
- No invented physical controls or unsupported LED brightness levels.

## 14. Hardware and source references

Implementation must be checked against the exact repository revision and FM-1 board revision before code changes. Community reverse-engineering material is useful evidence but is not an official schematic:

- FM-1 community wiki: https://github.com/fm1-dev/wiki
- Current Morphic Keyboard specification: `docs/engineering/LIMINAL_MORPHIC_KEYBOARD_SPLIT.md`
- Physical control audit: `docs/engineering/LIMINAL_PHYSICAL_CONTROL_AUDIT.md`
- Firmware areas to audit: `firmware/src/usb.c`, `firmware/src/ble_app.c`, `firmware/src/keys.c`, `firmware/src/models.c`, `firmware/src/events.c`, `firmware/src/ui.c`, and the HAL input/panel definitions.

---

**The Open Instrument Network is an extension of the instrument, not a condition for its existence.**
