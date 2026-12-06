# LIMINAL — World Interaction Grammar

> Shared folio source of truth: [LIMINAL — Voynich Folio Atlas](../architecture/LIMINAL_VOYNICH_FOLIO_ATLAS.md).
## A shared contract for firmware, UI, DSP, behaviour, memory and SYNAPTIC agents

**Status:** implementation specification, grounded in the current `main` source  
**Owner:** UI / Playable Canvas workstream  
**Core principle:** **The Instrument Is an Unfinished World.**  
**Reciprocal rule:** Everything visual must have musical meaning. Everything musical may leave a visible trace.

This document turns the LIMINAL experience direction into a practical interaction contract. It is intentionally additive: it does not replace the current controls, the four visual-world slots, the Morphic engine, Musical Memory, BLE or SYNAPTIC.

## 1. What is already real

The current source already provides a useful foundation:

- 240 × 240 display, split into a stable upper information strip and a lower 240 × 78 visual field.
- Four selectable visual worlds: CONSTELLATION, ORGANISM, TERRAIN and MANUSCRIPT.
- Live voice rendering from the audio voice state.
- A fixed queue of up to 12 recent note marks, with local / peer / instrument-origin distinctions and a roughly 600 ms lifetime.
- A quiet, deterministic drawing of the remembered motif (up to eight notes).
- LED feedback for held keys, TOTEM objects, octave, navigation, BLE connection, beat and second-core status.
- CPU-pressure degradation that removes visual detail before compromising audio.

The work below builds on those mechanisms. It does not claim that every proposed cross-world behaviour is already in firmware.

## 2. Four layers of one instrument

The screen is not a stack of menus. It is one canvas with four simultaneous layers:

1. **Identity — stable.** Current character/species, play model, mode, world and macro values remain easy to find.
2. **Life — responsive.** Active voices and real musical events shape the main visual field.
3. **Memory — persistent but quiet.** The remembered motif appears as a faint trace in the active world's visual grammar.
4. **Invitation — occasional.** A short status message may reveal a real, immediately usable possibility. Never invent an invitation or require a hidden gesture.

The visual hierarchy is always: what is sounding; what changed; what can I try next?

## 3. Physical control contract

Existing assignments are authoritative. New visual ideas must fit around them, never steal or silently reinterpret them.

| Control | Existing action | Visual response |
|---|---|---|
| PRESETS | Select character/species | Briefly name the selected character; update the stable identity area and its visual seed. |
| SELECT | Select MATRIX / MORPH / ECOSYSTEM | Name the mode; show its behaviour in the canvas, without changing macro meanings. |
| KNOB 1 | TIMBRE | Show a short value label; change material, spectral density or resonant detail only where the DSP actually responds. |
| KNOB 2 | MOTION | Show a short value label; change the movement/gesture response only where the engine actually responds. |
| KNOB 3 | RHYTHM | Show a short value label; change pulse density or articulation only where the engine actually responds. |
| KNOB 4 | SPACE | Show a short value label; change spatial distribution only where the engine actually responds. |
| ALGORITHM | Tempo; HOME + ALGORITHM = coupling | Show BPM or coupling explicitly. A visible orbit/pulse may follow the actual clock, not a decorative timer. |
| HOME + PRESETS | Play model | Name the model; do not create a new page. |
| HOME + SELECT | Visual world | Name the selected world; retain the same note and macro controls. |
| OCT− / OCT+ | Octave | Keep the current register cue. Preserve the five-second update-mode chord exactly. |
| SAVE | Save instrument state and musical memory | Give truthful saved / failed feedback. A seed metaphor is welcome; never imply unsaved data was stored. |
| GLO | NETWORK → SYNAPTIC → DIAG → performance | Keep the existing cycle and context-specific knob meanings. |
| MASTER | Master output level | Remain a dependable output control; no hidden macro. |
| PLAY LED | Existing core / BLE status | Preserve the documented status semantics; do not repurpose it as a new control. |

**No new button combinations, long-presses, hidden pages or encoder modes are introduced by this specification.** Any future addition needs a separate hardware audit, clear on-screen discoverability and regression tests for existing combinations.

## 4. Event-to-visual grammar

A visual mark is allowed only when it can be tied to a real event or state. The same event can be interpreted differently by each world.

| Musical event / state | CONSTELLATION | ORGANISM | TERRAIN | MANUSCRIPT |
|---|---|---|---|---|
| Local note-on | Point / expanding interval mark | New bud or branch | Local rise in the note landscape | New marginal glyph / specimen |
| Local note-off | Point settles; relationship remains briefly | Lobe relaxes | Hill recedes with envelope | Specimen folds or dims |
| Velocity change | Size / intensity changes | Growth energy changes | Height changes | Ink weight / bud size changes |
| Pitch interval | Geometric relation / bridge | Branch angle or neighbour relation | Ridge between note locations | Glyph relation / folio connection |
| Repeated motif | Recognisable constellation | Related buds on a shared stem | Repeated terraces | Repeated glyph sequence |
| Behaviour-engine note | Instrument-origin trace, distinct from player | A new offshoot, not a fake player gesture | A new terrain mark | A marginal annotation |
| Peer note | Visitor point / distinct source marker | Grafted lobe | Foreign contour entering the terrain | Visitor glyph in the margin |
| Saved motif | Faint repeatable constellation | Quiet root/branch trace | Low-contrast contour | Faint phrase-script |
| Actual beat / sequencer event | Pulse at the event | Membrane impulse | Short ground ripple | Small folio tick |
| Actual BLE/SYNAPTIC change | Topology/status cue in its own page | No fake voice growth | No fake terrain event | No fake glyph event |

A release is a change of state, not an instruction to erase history instantly. Persistent memory remains visually quieter than the live performance.

## 5. The four experiential realms

These are creative interaction identities, not additional hardware pages or a replacement for the four visual-world slots. They may be expressed through characters/species, synthesis seeds, bounded DSP combinations and the current canvas grammar.

### HERBARIUM — growth
- A voice is a living specimen; its pitch locates it, its envelope determines its visible vitality, and its timbre can affect the detail of its leaves.
- A real repeated phrase may form a branch. A branch must correspond to an actual note, behaviour event or DSP relationship.
- Growth is bounded by the current voice count and fixed event queues. No visual branch implies an extra sounding voice.

### COSMOGRAPH — cycles and nested time
- Use actual beat, phase, phrase and modulation relationships when those values exist.
- A cycle alignment may create a visible junction; drift may move a real phase marker.
- Do not simulate a clock in the UI when the audio engine has no corresponding clock or phase state.

### BALNEA — circulation
- Represent real signal paths, resonator coupling, modulation routing or measured envelope exchange as pools and channels.
- Flow intensity maps to actual level/coupling values. No animated flow is shown for an unimplemented DSP route.
- Keep feedback stable and audio headroom independent from the visual metaphor.

### APOTHECA — ingredients and recipes
- Ingredients represent real oscillator, partial, resonator, noise, transient, filter or FX contributions.
- A vessel's size/intensity maps to a real normalized contribution.
- A recipe is a synthesis seed or saved parameter set, not a decorative list of imaginary modules.

The four realms may crossbreed, but crossbreeding must be a real, bounded parameter or event relationship. Keep parent identities inspectable and preserve a safe, playable base state.

## 6. Cross-world interaction rules

A cross-world interaction is a shared musical relationship that can be drawn in the currently selected visual world. It is not a reason to add another navigation layer.

Examples:
- A Herbarium branch may be drawn as a Cosmograph orbit segment if its timing is driven by an actual cycle.
- A Balnea pool may appear as a Terrain basin if its height follows a real resonator envelope.
- An Apotheca ingredient may become a Manuscript glyph if the glyph identifies the actual DSP ingredient.
- A motif learned in one world remains the same musical motif when viewed in another; only its visual grammar changes.

Rules:
1. One musical fact has one source of truth. UI reads state; it does not invent parallel DSP state.
2. Every visual relation names or implies a real source: voice, note, envelope, event, phase, route, saved motif or peer.
3. Crossbreeding is bounded, deterministic from the active seed and interruptible by the player.
4. The player always retains direct control. Any autonomous behaviour is brief, legible and immediately interrupted by new player input, consistent with the Behaviour Engine contract.
5. The visual world never changes the sound merely because the player selected a different way to look at it.

## 7. Musical memory and generative identity

- Musical memory means motifs and explicitly saved musical state only; it is not a personal profile.
- Use the existing saved motif (maximum eight notes in the current format) as the first stable memory object.
- A remembered motif must remain recognisable across all visual worlds: same note order, onset relationships and durations; only its rendering changes.
- Generate invented glyphs from musical data and the saved species seed. Do not copy or claim to decode Voynichese.
- Determinism is preferred for recall: the same seed and musical input should recreate the same bounded visual identity.
- Do not allocate memory dynamically in the render path. Keep fixed-size state and avoid storing screenshots or audio.

## 8. LED grammar

The current LED matrix and scan model are authoritative. The firmware already uses LEDs for held keys, TOTEM, octave, navigation, BLE readiness, beat and core status.

Use these meanings:
- **Touch:** the physically pressed key/control is lit by the existing input state.
- **Sounding:** held keys and persistent TOTEM objects remain lit according to their real state.
- **Pulse:** ARP/SEQ indicator responds only to the actual beat event.
- **Connection:** PLAY status retains its documented BLE/core meaning.
- **Navigation:** GLO/HOME indication retains its existing page/context meaning.

Do not add per-key fades, travelling patterns, colour assumptions or independent animation until the hardware's addressability, scan timing and LED electrical limits are confirmed. The current low idle glow remains the baseline. LEDs are confirmation, not decoration or a substitute for the screen.

## 9. Display and realtime budget

Hard constraints:
- 240 × 240 pixels; preserve the current 116-pixel upper strip and 124-pixel lower strip unless a measured redesign proves better.
- Main world field remains 240 × 78 inside the lower strip.
- Fixed-size arrays only; no heap allocation in UI or audio paths.
- Keep recent event marks bounded (current capacity: 12) and motif drawing bounded (current capacity: 8 notes).
- Prefer integer/fixed-point arithmetic and existing drawing primitives.
- UI remains paced independently from audio. Never wait for rendering in the audio callback.
- CPU pressure removes ornament first: marginal glyph detail, secondary lines, then nonessential memory traces. Never sacrifice audio stability for visual richness.
- The DIAG view must continue to expose measured UI/audio load.

## 10. Implementation sequence and acceptance gates

### Phase A — truthful event grammar
1. Audit each visual mark against its source event and source kind.
2. Confirm note-off/release state is represented without extending the lifetime of stale voices.
3. Verify local, peer and instrument-origin marks remain distinguishable in all four worlds.
4. Add screenshot assertions for all four worlds, sparse notes, dense chords and note release.

### Phase B — shared musical memory
1. Verify the same saved motif is rendered in all four grammars.
2. Test empty, two-note and maximum-length motifs.
3. Confirm save/load compatibility and that the UI never writes memory itself.

### Phase C — realm materials
1. Map HERBARIUM / COSMOGRAPH / BALNEA / APOTHECA to actual DSP and event data that exists.
2. Implement one realm interaction at a time; each must have an audible counterpart and a visual counterpart.
3. If the DSP source is not implemented, show no false visual representation.

### Phase D — expressive feedback
1. Improve status traces and meaningful transitions without moving existing control assignments.
2. Keep LED changes within verified matrix capabilities.
3. Compare UI draw time and audio timing before/after; run the host tests and screenshot suite.

A phase is complete only when its code, tests and documentation agree. A design document is not evidence that a firmware feature is implemented or hardware-verified.

## 11. Agent hand-off checklist

Before changing UI, DSP or behaviour code, an agent must answer:

- Which existing event/state is the source of truth?
- Which physical control already owns this action?
- What does the player hear when this visual change happens?
- What does the player see when the corresponding musical event happens?
- Does the same motif remain recognisable in every world?
- Is the implementation bounded in CPU, RAM, event count and draw calls?
- Does it preserve the GLO cycle, HOME modifiers, SAVE semantics and update-mode chord?
- Are sparse and dense screenshots, event-source tests and audio/resource tests updated?
- Is the result clearly labelled as proposed, implemented, tested or hardware-verified?

**Final rule:** The world may be mysterious; the instrument must never be confusing.
