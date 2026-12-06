# LIMINAL — UI & Playable Canvas: creative direction and implementation plan

**Owner:** UI / visual experience workstream  
**Status:** source-audited design and implementation plan; proposed work is not yet implemented unless stated otherwise.  
**Principle:** *The canvas is not a display of the instrument. It is the visible surface of the same musical life.*

## 1. What the current code already gives us

This plan is based on the current `main` source, especially `firmware/src/ui.c`, `firmware/src/gfx.c` and `firmware/src/sys.h`.

- The display is 240 × 240. The main view is drawn as two bounded strips: a 240 × 116 upper region and a 240 × 124 lower region.
- The upper region already presents the character, play model, mode, five dimensions and their couplings.
- The lower region has three visual grammars: CONSTELLATION, ORGANISM and TERRAIN.
- Active voices are visualised from the live voice state. A separate bounded queue adds up to 12 short-lived note-on marks. These currently fade after about 600 ms and distinguish local, peer and later/instrument events.
- The renderer uses a small off-screen strip and remembers hashes for two canvas positions, avoiding repeated full-screen transfers when a region has not changed.
- The UI is paced at about 30 frames per second. The DIAG view measures UI draw time; the CPU guard can remove visual detail.
- LEDs currently reflect held keys, TOTEM objects, octave, page/navigation, BLE connection and beat-related status. A low idle glow is already present.

This is a good foundation. The next step is not to add more decoration, but to make the existing visual grammar more expressive and more musically truthful.

## 2. Creative direction

LIMINAL should feel like an instrument with a living visual identity: organic, mysterious, eccentric, botanical, geometric, cosmic and occasionally alchemical. It must not look like a conventional synth dashboard with a decorative skin.

The player is not navigating a set of screens. The player is entering and shaping one continuous environment.

**Keep the mystery. Increase the joy.**  
**Reward curiosity, not expertise.**  
**Never make the player work hard to have fun.**

The ocean / captain metaphor is about agency, trust, discovery and choosing a course. Do not depict literal ships, waves or nautical interfaces unless a world deliberately interprets that metaphor in an abstract way.

## 3. Experience architecture

Treat the screen as three simultaneous layers, not three separate modes:

1. **Instrument identity (upper region):** stable, quickly readable information about Species/character, play model, mode and the four physical macros.
2. **Living world (main visual field):** a composition that evolves from active voices, musical events, world grammar and remembered material.
3. **Performance trace (small status region):** concise feedback about the last meaningful action, a behaviour proposal, peer activity or system state.

The hierarchy must remain obvious at a glance:
- First: what is sounding / what world am I in?
- Second: what changed because I played?
- Third: what can I explore next?

Keep essential control values and status stable. Let composition, texture, density and motion adapt.

## 4. Evolve the three existing worlds

Do not replace the three existing worlds. Deepen their grammars and make them feel like related species in one universe.

### CONSTELLATION — relationships become visible
- Active voices are bodies with position, size and a timbral halo.
- Intervals and repeated motifs may create arcs, paired stars, orbital paths or temporary constellations.
- A note-on begins a point of light/ink; note-off changes its state instead of simply erasing it.
- A remembered motif can appear as a faint, repeatable constellation or a small motif glyph.
- Peer notes should be recognisable as visitors, not merely a different colour.

### ORGANISM — a responsive body, not an idle screensaver
- Keep the membrane / contour, but let its lobes respond to active voice envelopes and relationships.
- Motion should be driven by musical state where possible; idle breathing is a quiet fallback, not the main event.
- Repeated notes can form buds, stems or veins. Chords can create shared structures.
- A note release should relax or fold the corresponding lobe.
- Distinguish the player's gesture from a behaviour-engine response through shape and motion, not colour alone.

### TERRAIN — a place shaped by sound
- Keep the note landscape, but allow contours to persist and slowly erode after a voice ends.
- Repeated pitches can deepen a place; intervals can form ridges or passes; rhythmic patterns can create terraces.
- The landscape should not become a dense waveform or generic spectrum analyser.
- Leave negative space. A sparse phrase should produce a sparse, beautiful terrain.

## 5. New visual grammar: the Musical Memory Garden

The remembered motif should become a visible artefact, not just hidden state.

Proposed behaviour:
- When a motif is learned, create a small, distinctive motif mark in the current world.
- When recalled, briefly illuminate or trace the same mark so the player recognises continuity.
- When varied or branched, show a related offspring mark; keep the parent/child relationship legible.
- SAVE should feel like keeping a specimen or seed, not performing a file operation.
- Do not show personal information or build a user profile. This is musical memory only.

The first implementation can be modest: a fixed-size motif visual derived from the existing saved motif notes and timing. It must not require storing screenshots or audio.

## 6. LED language: meaningful, causal, restrained

The LEDs are part of the instrument's visual language, not an independent light show.

Use a small vocabulary:
- **Touch:** the key or control that was actually touched responds.
- **Sounding:** keys / held objects remain visibly active.
- **Release:** a short, graceful transition back to idle.
- **Pulse:** ARP / SEQ / beat feedback only when the corresponding event actually occurs.
- **Connection:** existing peer / BLE status indication remains clear.
- **Invitation:** a subtle cue may suggest a possible interaction only when the firmware has a real, actionable invitation.

Rules:
- Preserve existing status meanings and physical mappings.
- Never imply a note, connection, event or invitation that did not happen.
- Avoid arbitrary travelling light patterns, random blinking or constant attention-seeking animation.
- Confirm the exact addressability and timing of the LED hardware before designing per-key fades or independent animations. If the hardware only supports the existing scan model, work within that model.
- The current dim idle glow is a useful baseline; changes should be measured and tested for flicker.

## 7. Musical causality and event data

The current visual mark queue carries a note and source kind. It does not yet carry a complete expressive gesture. Extend it only when the source event data is available and the extra state is justified.

Recommended event vocabulary:
- NOTE_ON: create / activate a visual element.
- NOTE_OFF: release / transform the corresponding element.
- VELOCITY: influence initial energy or scale, if reliably available.
- ENVELOPE: shape the visual lifetime and relaxation.
- PITCH / INTERVAL: position and geometric relationship.
- RHYTHM: repetition, spacing and pattern.
- TIMBRE: material / edge / halo.
- MOTION: drift, growth or deformation.
- SPACE: spread and placement.
- PEER / LATER: provenance and relationship.

Do not infer unavailable velocity, envelope or note-off data from arbitrary animation. Add bounded event fields and explicit source identity only after auditing the event queue and note lifecycle. Rendering consumes snapshots / bounded queues outside the audio-critical path.

## 8. Technical rules for every UI change

- No allocations, file I/O, BLE calls, blocking locks or display work in the audio callback.
- Fixed-size arrays and bounded event queues; define overflow behaviour.
- Use deterministic seeds for repeatable Species and visual recall.
- Keep the 240 × 240 layout legible at real device viewing distance.
- Respect the two-strip renderer and its cache; do not invalidate the entire screen for a small change.
- Use dirty-region / changed-band redraw where possible.
- Keep the existing 30 fps ceiling unless measurement justifies a different rate.
- Under pressure, remove decorative traces, then reduce visual complexity. Never sacrifice audio stability, note-off or direct controls for visuals.
- Keep the DIAG UI timing measurement and add tests for any new visual state.
- A static screen must remain beautiful and readable. Animation is not a substitute for composition.

## 9. Staged UI work

### UI-1 — Make the current canvas feel intentional
- Refine spacing, hierarchy and typography in the upper region without changing physical control mappings.
- Give the active Species / world a stronger identity.
- Improve the relationship between the stable instrument information and the expressive lower canvas.
- Review all labels for fit, clipping and small-screen legibility.

### UI-2 — Make musical gestures visible
- Audit note-on / note-off / source event data.
- Add a bounded visual lifecycle: born → active → released → faded.
- Keep local, peer and instrument-generated events recognisable by both form and colour.
- Add tests for overflow, source separation and deterministic rendering.

### UI-3 — Make memory visible
- Render the remembered motif as a small world-native artefact.
- Show recall and variation as continuity, not a generic notification.
- Test old and new save records; visual memory must never break musical memory compatibility.

### UI-4 — Deepen world grammars
- Add one expressive, low-cost generative structure to each world.
- Ensure the three worlds remain distinct at a glance.
- Test static, sparse, dense and sustained musical cases.

### UI-5 — LED interaction language
- Audit the LED scan / panel hardware first.
- Add only cues that can be delivered reliably without flicker or ambiguous status.
- Preserve all current meanings and verify on physical hardware.

### UI-6 — Performance and release polish
- Capture screenshots for all worlds, modes and important states.
- Measure draw-time peaks and changed-band traffic.
- Verify pressure degradation and ensure audio is unaffected.
- Label each result PROPOSED, IMPLEMENTED, HOST-TESTED or HARDWARE-TESTED.

## 10. Review checklist

Every UI change must answer:
1. Does it make the instrument more joyful or more understandable?
2. Is the visual behaviour caused by a real musical event or state?
3. Does it preserve the identity of the active world?
4. Is it legible on the actual 240 × 240 display?
5. Does it remain calm when the player is not asking for activity?
6. Is its CPU, memory and redraw cost bounded?
7. Does it preserve physical controls, audio timing and note-off behaviour?
8. Can another agent understand the visual grammar and extend it without inventing a conflicting style?

**North star:** the player should feel that their music leaves a world a little different from how they found it.

## 11. First implementation — remembered motif on the canvas

**Status:** IMPLEMENTED in source; CI verification pending.

The first UI feature is now in `firmware/src/ui.c`:

- `canvas_memory()` renders the saved `beh_mem` phrase as a quiet visual trace.
- It uses the actual remembered note values and onset offsets. It does not invent notes or animate an unrelated pattern.
- CONSTELLATION renders a connected sequence of small note-stars.
- ORGANISM renders the same phrase as a small family of buds around the central body.
- TERRAIN renders it as a faint contour across pitch and time.
- The trace is deliberately restrained, fixed to the existing maximum of eight remembered notes, and skipped under synth pressure.
- It is drawn behind the live voice picture and fresh note marks, so the current performance remains visually dominant.
- The UI screenshot harness now captures all three memory interpretations in addition to the existing world and event screenshots.

This is the first step toward a Musical Memory Garden: the instrument can retain a musical idea and let the player see that it belongs to the continuing life of the current world.

**Verification boundary:** the source and screenshot harness have been committed. The firmware CI run is the next check; this is not yet a claim of hardware-tested rendering or LED behaviour.

## 12. Memory becomes musical gesture — note duration

**Status:** IMPLEMENTED in source; CI for this follow-up pending.

The canvas now carries note length as well as pitch and onset:

- **CONSTELLATION:** longer notes receive a larger orbit/frame around their note-star; the phrase remains connected in temporal order.
- **ORGANISM:** longer notes become larger buds. The buds are connected in phrase order as well as to the central body.
- **TERRAIN:** note length becomes a small ridge rising from each note's position.

The screenshot harness now uses deliberately different note lengths, so the three worlds are exercised with varied articulation rather than a uniform placeholder motif.

The mapping is intentionally coarse and bounded: it communicates articulation at 240×240 without pretending to be a detailed piano roll. No new audio-thread work, dynamic allocation, or hardware LED behaviour was added.


## 13. Intervals become visible relationships

**Status:** IMPLEMENTED in source; CI verification pending.

CONSTELLATION now interprets the pitch relationship between consecutive remembered notes:

- An ascending interval bends its bridge upward; a descending interval bends it downward.
- Larger intervals create a slightly wider visual arch, within a small fixed bound.
- Repeated pitches remain a flat connection and receive a quiet centre marker.
- The phrase remains in chronological order, and note duration still controls each note-star's orbit.

This is a visual reading of melodic movement, not a claim that the firmware has inferred harmony. ORGANISM and TERRAIN keep their own existing grammars. The screenshot fixture now includes ascending, descending, repeated and wider-leap motion, alongside varied note lengths.

The work is bounded to the existing maximum of eight remembered notes. It adds no audio-thread work, allocation, BLE activity or LED behaviour.


## 14. MANUSCRIPT — the Unreadable Garden

**Status:** IMPLEMENTED in source; CI verification pending; hardware rendering not yet checked.

MANUSCRIPT is now a fourth selectable canvas world, inspired by the visual atmosphere explored in the Voynich conversations. It is an original interpretation, not a reproduction or a claim to decipher the manuscript.

The 240 × 78 field is treated as a tiny illuminated folio:

- **HERBARIUM:** each active voice grows a botanical specimen: stem, paired leaves and a note-shaped bud. Pitch determines its place; the live envelope determines its height.
- **ASTROLABE:** a compact orbit diagram sits in the margin, giving the page a second, celestial reading.
- **GLYPH:** invented marginal marks and remembered-note glyphs make the phrase feel like an unknown notation. Their shapes are deterministic and derived from musical memory, not random filler.
- **Folio structure:** restrained rulings, a narrow illuminated margin and small labels create the feeling of a page from a larger, strange book.

The wider Voynich family remains the creative source for future development: BALNEA (fluid vessels), COSMOGRAPH (nested maps and scales) and APOTHECA (spectral recipes) can become additional page grammars or hybrid layers. MANUSCRIPT is not a literal historical facsimile; it aims for the peculiar combination of botanical observation, alchemical diagram, unfamiliar writing and playful scientific curiosity.

The world is selectable with the existing HOME + SELECT control. Existing saved world values 0–2 retain their meaning; new saves can store MANUSCRIPT as value 3. Screenshot coverage now includes all four worlds, transient marks and remembered motifs.
