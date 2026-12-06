# LIMINAL — Alchemy, Extraction & Recovered Synthesis

> Shared folio source of truth: [LIMINAL — Voynich Folio Atlas](LIMINAL_VOYNICH_FOLIO_ATLAS.md).

> Shared folio source of truth: [LIMINAL — Voynich Folio Atlas](LIMINAL_VOYNICH_FOLIO_ATLAS.md).
## A non-linear synthesis atlas for the Morphic Keyboard

**Status:** design proposal for staged DSP experiments; not a claim that these algorithms are implemented or hardware-validated.  
**Purpose:** extend the Voynich synthesis grammars with hybrid algorithms that combine recovered synthesis forms, signal extraction, growth and alchemical transformation.  
**Relationship:** extends `LIMINAL_VOYNICH_SYNTHESIS_GRAMMARS.md`, `LIMINAL_WORLD_SYNTHESIS_UNIVERSE.md` and the existing Morphic voice.

---

## 1. The premise: no historical period, no future period

LIMINAL should not present synthesis as a museum of named techniques, nor as a prediction of some imagined future technology. Its sound world is deliberately out of time.

Old techniques are treated as **reusable acoustic organs**:
- additive synthesis becomes a way to grow a partial family;
- FM/PM becomes a way to make one oscillator remember or disturb another;
- ring modulation becomes a way to reveal hidden difference tones;
- wavefolding becomes a way to turn excess energy into new spectral structure;
- phase distortion becomes a way to bend the internal geometry of a cycle;
- waveguides become memory-bearing strings, tubes and cavities;
- modal synthesis becomes a collection of resonant objects;
- granular synthesis becomes the reassembly of tiny temporal residues;
- formant synthesis becomes a set of moving resonant vowels/shapes;
- vector synthesis becomes navigation between interacting acoustic materials.

None of these must remain a conventional standalone engine. They can be split into small primitives, recombined, and made responsive to the same musical event.

**Design law: reuse the old form, change its relationship, let a new instrument emerge.**

The Voynich manuscript is an artistic grammar and visual inspiration, not a decoded technical source or a claim about historical instruments.

## 2. Five synthesis operations

These are the verbs of the new instrument. They should be understandable through sound and gesture rather than a menu of DSP jargon.

| Operation | Meaning | Player's intuition |
|---|---|---|
| **RELIQUARY** | preserve and reactivate a trace | uncover / remember |
| **EXTRACTION** | measure useful qualities from a sound and separate them | reveal / distil |
| **GERMINATION** | let a small seed develop into a richer structure | grow / branch |
| **ALCHEMY** | combine unlike materials so they transform one another | mix / transmute |
| **ORACLE** | let musical history shape a possible next state | anticipate / return |

These are not five independent synth engines. They are composable operations over a shared pool of oscillators, phase, envelopes, resonators, bounded delays and musical event state.

## 3. New algorithm proposals

### A. PALIMPSEST — phase-residue oscillator

**Idea:** an oscillator does not simply restart as a clean periodic waveform. It retains a small, bounded residue of its previous cycle or previous note and lets the new note overwrite it.

**DSP sketch**
- Keep the existing phase accumulator as the stable pitch reference.
- Derive a secondary phase trajectory from the difference between current and previous increments.
- Use that difference to bend a small phase-distortion curve or select between a few precomputed cycle shapes.
- On note change, retain only a bounded low-level residue state; decay it with the existing envelope/release.
- No sample-history buffer is required for the first version.

**Sound:** tones with a sense of overwritten inscription, unstable edges, remembered attacks and spectral continuity between notes.

**Old forms reused:** phase distortion, oscillator sync, wavetable morphing and hard-sync residue — reinterpreted as memory, not as a conventional sync effect.

**Morphic mapping:** MATERIE = residue amount; LEVEN = overwrite/decay; PULSE = when a new inscription occurs; WERELD = distribute residue between voices; VERBINDING = share a small amount of residue between related notes.

**Cost:** low if implemented as fixed-point phase shaping and a few per-voice state values. First candidate for a safe experiment.

### B. RELIQUARY — modal fossil bank

**Idea:** every note can excite a small number of resonant traces. They persist after the excitation, like a material remembering its shape.

**DSP sketch**
- Reuse the current oscillator as the exciter.
- Feed it into 2–4 carefully bounded resonant modes, preferably shared or selectively enabled rather than multiplying every voice's cost.
- Set modal frequencies from harmonic, inharmonic or seeded ratios.
- Use independent damping and a strict decay ceiling; clamp state and test DC/denorm-like behaviour.
- A low-cost first pass can use one or two resonant biquad/state-variable modes, not a large physical model.

**Sound:** struck glass, strings, hollow wood, metal, ceramic, ancient machine-like decays.

**Old forms reused:** modal synthesis, resonant filters, comb filters and physical resonators.

**Morphic mapping:** MATERIE = mode spacing/inharmonicity; LEVEN = damping and excitation; PULSE = retrigger density; WERELD = modal spread; VERBINDING = bounded coupling between modes/voices.

**Cost:** medium. Profile at full polyphony; prefer shared modes or an optional reduced-voice mode if required.

### C. EXTRACTA — spectral ingredient extraction without a full FFT

**Idea:** do not analyse an entire spectrum if the instrument only needs a few musically useful facts. Extract a compact signature from the live signal and use it to create a second layer.

**DSP sketch**
- Track envelope, transient slope, zero-crossing density and a few fixed resonator/band-energy probes.
- These probes are not presented as a complete or accurate FFT spectrum; they are a deliberately small feature set.
- Convert the signature into a few control values: BODY, EDGE, AIR, PERIODICITY.
- Use these to weight existing oscillator partials, excitation noise, resonator levels or wavefolder drive.
- Smooth feature values at control rate; do not make the audio thread wait for UI or analysis.

**Sound:** a note can reveal a hidden bright edge, breath-like layer, resonant body or roughness that becomes a new ingredient.

**Old forms reused:** envelope followers, filter banks, vocoder analysis, transient detection and additive resynthesis.

**Morphic mapping:** MATERIE = which ingredients are retained; LEVEN = extraction response; PULSE = transient sensitivity; WERELD = distribute extracted traits; VERBINDING = let one voice's signature tint another within a strict limit.

**Cost:** low-to-medium depending on probe count. Begin with envelope + transient + two fixed probes. No FFT in the first implementation.

### D. GRAFT — cross-domain synthesis graft

**Idea:** one sound source contributes its motion, another contributes its material, and a third may contribute its spatial or temporal behaviour. The result is not simply two layers mixed together.

**DSP sketch**
- Choose two existing sources or primitive outputs A and B.
- Extract a compact feature vector from A (envelope, phase movement, edge or resonant energy).
- Use that feature vector to modulate B's phase, resonator damping, partial weights or excitation.
- Keep audio signal cross-modulation and control-feature modulation distinct and bounded.
- Add a third source only after the two-source version is stable.

**Sound:** a wooden body animated by an electrical oscillator; a metallic spectrum breathing with a reed-like envelope; a voice whose rhythm is inherited from another voice.

**Old forms reused:** cross-modulation, ring modulation, AM/FM, vocoder control, vector synthesis and cross-feedback.

**Morphic mapping:** MATERIE = source B's material; LEVEN = source A's motion; PULSE = graft timing; WERELD = spatial separation; VERBINDING = graft depth and direction.

**Cost:** medium. Start with one-way feature coupling, not unrestricted audio-rate cross-feedback.

### E. MYCELIAL GRAPH — sparse voice-to-voice coupling

**Idea:** voices are nodes in a small musical ecology. Each voice can pass a little motion, resonance or phrase tendency to selected neighbours.

**DSP sketch**
- Use a fixed sparse graph over active voices; never a dynamically allocated graph.
- Each edge carries one small control value or one carefully bounded audio-derived feature.
- Update relationships at block/control rate, not per-sample for every voice pair.
- Use deterministic edge selection from the species seed and note identity.
- Limit total incoming influence per voice to prevent runaway feedback.

**Sound:** a chord that behaves like a connected organism; one note's bloom can gently open another note's spectrum or move its orbit.

**Old forms reused:** coupled oscillators, modulation matrices, cellular automata and network synthesis.

**Morphic mapping:** MATERIE = edge influence; LEVEN = propagation speed; PULSE = when relationships update; WERELD = graph topology / stereo grouping; VERBINDING = edge density.

**Cost:** low-to-medium if sparse and control-rate. Avoid all-to-all coupling.

### F. ALCHEMIA — nonlinear compound synthesis

**Idea:** two materials are not merely blended. Their interaction creates a third material.

**DSP sketch**
- Use two bounded sources A and B.
- Choose one transform per recipe: ring product, rectified sum/difference, asymmetric waveshaping, phase displacement or a small saturating cross-term.
- Normalize levels before the nonlinear stage and DC-block after asymmetric operations.
- Keep dry source contribution available so the result remains playable.
- Change recipes through smooth crossfades; do not abruptly replace nonlinear state.

**Sound:** sum becomes metal, difference becomes hollow beating, rectification becomes octave-rich brightness, phase displacement becomes vocal or reed-like edges.

**Old forms reused:** ring modulation, diode-style waveshaping, rectification, phase distortion, sync and analog cross-modulation.

**Morphic mapping:** MATERIE = ingredients; LEVEN = reaction intensity; PULSE = reaction gating; WERELD = stereo separation of ingredients; VERBINDING = reaction/coupling.

**Cost:** low-to-medium for simple transforms. This is a strong early musical prototype because it can reuse existing oscillator outputs and wavefolder code.

### G. ORACLE — phrase-conditioned timbral premonition

**Idea:** the instrument remembers a small amount of recent musical behaviour and prepares a possible timbral direction. It does not predict or play notes without permission.

**DSP sketch**
- Retain a tiny rolling history of pitch intervals, gate lengths, accent and Morphic motion.
- Derive a bounded tendency: rising/falling, dense/sparse, repeated/varied, short/long.
- Use it to prepare slow timbral or resonant changes on the next player-triggered note.
- Any generated note remains under the existing Behaviour Engine's explicit enable and interruption rules.
- Seed and history must be reproducible and resettable.

**Sound:** the instrument seems to recognise a phrase's direction and subtly changes its material before the next note, without stealing the player's timing.

**Old forms reused:** motif memory, Markov/finite-state grammars, adaptive envelopes, sequencer probability and slow modulation.

**Morphic mapping:** MATERIE = what aspect of the phrase is remembered; LEVEN = memory decay; PULSE = phrase boundary; WERELD = distribute tendency across voices; VERBINDING = allow or prevent shared memory.

**Cost:** low if history is tiny and updated outside the per-sample loop. This is primarily a musical-control algorithm, not a new oscillator.

### H. STRATA GRAIN — temporal residue recombination

**Idea:** a note leaves a few short fragments. Later notes can re-excite or re-order those fragments, producing a granular character without a large sampler.

**DSP sketch**
- Reuse a small fixed ring buffer or the existing delay memory where possible.
- Capture only short, bounded windows or envelope-weighted residues.
- Read a few deterministic taps with interpolation; no unbounded grain cloud.
- Pitch/phase-shift only through simple resampling if cost and aliasing are acceptable.
- Clear or fade memory on mode changes and maintain a guaranteed dry route.

**Sound:** fractured attacks, old sounds emerging inside new ones, rhythmic grains and time-folded textures.

**Old forms reused:** granular synthesis, tape splice, delay taps, sample-and-hold and loop playback.

**Morphic mapping:** MATERIE = fragment density; LEVEN = grain envelope; PULSE = fragment spacing; WERELD = tap placement; VERBINDING = cross-voice residue sharing.

**Cost:** medium-to-high depending on buffer and interpolation. Reuse existing memory; do not add a second large buffer before linker/RAM and CPU measurements.

---

## 4. Alchemical recipes — combinations, not preset stacks

A recipe is a small graph of primitives and relationships. Initial examples:

| Recipe | Source / operation | Emergent identity |
|---|---|---|
| **BLACK HERBARIUM** | PM voice → EXTRACTA edge/body → HERBARIUM partial growth | living tone with a dark, breathing root |
| **GLASS ROOT** | transient exciter → RELIQUARY modes → slow damping graft | struck material that grows a sustained body |
| **TIDAL METAL** | two phase-related sources → ALCHEMIA rectified difference → modal fossil | metallic beating that blooms into a resonant object |
| **PALIMPSEST REED** | PALIMPSEST phase residue → APOTHECA breath/edge → bounded formant probes | reed-like tone with memory between notes |
| **MYCELIUM ORACLE** | sparse voice graph → phrase tendency → player-triggered timbral premonition | chords whose voices seem to anticipate each other |
| **STRATA BLOOM** | short residue capture → STRATA GRAIN → GERMINATION envelope | an attack that unfolds into temporal layers |
| **ASTROLABE GRAFT** | coupled phase cycles → GRAFT feature transfer → rhythmic alignment | cycles that exchange motion without losing their identities |
| **VOYNICH MACHINE** | GLYPH rule seed → EXTRACTA features → ALCHEMIA recipe choice | a repeatable, evolving unknown grammar |

Each recipe must state:
1. which source signals it uses;
2. which features it extracts;
3. which transform it applies;
4. what state it stores;
5. how it is bounded/reset;
6. which Morphic controls influence it;
7. what the player can hear that proves the process is active.

No recipe may be only a name and a preset parameter list.

## 5. Recovered forms: old techniques with new jobs

| Recovered technique | Traditional job | LIMINAL reinterpretation |
|---|---|---|
| Additive | build a tone from partials | grow, prune and crossbreed spectral branches |
| FM / PM | create sidebands | exchange phase identity and leave phase residue |
| Ring modulation | metallic sum/difference | alchemical extraction of hidden intervals |
| Wavefolding | add harmonics | convert excess energy into new material |
| Phase distortion | bend a cycle | overwrite the shape of a remembered cycle |
| Waveguide | model a string/tube | store a physical trace and let it respond to new excitation |
| Modal synthesis | excite resonant modes | preserve the fossil identity of a note |
| Granular | rearrange sample grains | recombine tiny live residues, not a sample library |
| Formant filtering | shape vocal resonances | extract and move material cavities |
| Vector synthesis | mix multiple sources | navigate a changing relationship between source identities |
| Feedback delay | repeat sound | let time itself become a resonant ingredient |
| Cellular / rule systems | generate event patterns | let a musical grammar grow from a few player-authored rules |

A traditional technique is not discarded; its job is changed.

## 6. One common architecture

All recipes use the same staged path:

`EXCITE → EXTRACT → TRANSFORM → RESONATE → REMEMBER → PLACE`

- **EXCITE:** existing phase-modulation oscillator, transient, noise, note event or another voice.
- **EXTRACT:** envelope, transient slope, phase delta, sparse resonator probes or tiny phrase history.
- **TRANSFORM:** PM, ring product, rectification, wavefold, phase distortion, feature graft.
- **RESONATE:** existing voice body, bounded modal states or a small resonant network.
- **REMEMBER:** envelope state, phase residue, short delay, seed or phrase summary.
- **PLACE:** current SPACE/stereo path and the four visual lenses.

Not every recipe uses every stage. A recipe is a small directed graph, not a large universal modular patch.

### State ownership
- Per-voice state: phase residue, envelope, local modal energy, deterministic seed.
- Shared synth state: sparse voice graph, phrase summary, shared resonator only when explicitly justified.
- FX state: post-voice time/spatial transformations remain in the FX layer.
- UI state: read-only snapshots and visual interpretation; never own DSP state.

Do not let UI rendering or BLE/MIDI work enter the audio interrupt.

## 7. Make the physical keyboard feel like one alchemical instrument

Keep the existing 5 triads and ROOT / GROW / BLOOM hierarchy. Their role should flow consistently across synth and FX contexts:

| Triad | ROOT | GROW | BLOOM |
|---|---|---|---|
| MATERIE | choose or reveal a material | add an ingredient | transform the compound |
| LEVEN | start a process | deepen its development | let it branch or breathe |
| PULSE | establish a cycle | introduce related events | unfold temporal layers |
| WERELD | define a local space | connect spaces | distribute the process |
| VERBINDING | link two sources | exchange a property | allow a bounded mutual transformation |

A held gesture should be audible and visible. Its return should ease back to the encoder's base value. The gesture is a temporary influence, not a saved preset mutation.

**One gesture, three consequences:** sound changes, the relevant LEDs respond, and the current visual lens redraws the same underlying state. The four lenses remain different readings of one truth.

## 8. Four visual lenses as algorithm maps

- **MANUSCRIPT:** shows the recipe as a marginal inscription — source marks, extracted features, transformations and residue.
- **CONSTELLATION:** shows sources as nodes and real modulation/coupling as edges.
- **ORGANISM:** shows excitation, growth, damping and energy exchange as circulation.
- **TERRAIN:** shows resonant depth, temporal strata and spatial placement.

Only show actual nodes, active edges, measured signal energy and stored state. A parameter setting is not the same as measured output. No invented spectral peaks, grain clouds or energy trails.

The UI should reveal progressively: a simple active mark at first, richer topology when the player explores or holds a gesture. It should not become an oscilloscope or a dense patch editor.

## 9. Development order for the FM-1

The current engine already has a two-operator PM voice, envelope, LFO, wavefolder, Morphic coupling, seeded behaviour and a small set of Voynich acoustic grammars. Preserve these as the reference and build outward.

### Phase 0 — keep the present instrument stable
- Audit actual main-branch implementation and saved-state versioning.
- Keep play model, acoustic grammar and visual lens separate.
- Keep the current sound as a reproducible bypass/reference.

### Phase 1 — musical prototypes using existing state
1. **ALCHEMIA:** two existing oscillator/voice-derived sources through a bounded nonlinear transform.
2. **PALIMPSEST:** phase-residue shaping with a tiny per-voice state.
3. **EXTRACTA-lite:** envelope + transient slope + two fixed probes.
4. **MYCELIAL GRAPH-lite:** sparse control-rate coupling, no audio-rate all-to-all graph.

These have the best ratio of audible novelty to implementation risk.

### Phase 2 — bounded acoustic memory
5. **RELIQUARY:** one or two modes first; measure full-polyphony CPU.
6. **ORACLE:** phrase-conditioned timbral tendencies, no autonomous note generation.
7. **STRATA GRAIN:** reuse existing FX memory only after memory ownership and CPU are proven.

### Phase 3 — crossbreeding
- Combine two primitives into named recipes.
- Crossbreed recipes by combining bounded parameters and topology, not by cloning whole engines.
- Keep the same seed reproducible.
- Reject any crossbreed that exceeds the measured budget or loses a clear musical identity.

### Hardware constraints and acceptance
- FM-1 is a fixed-point embedded target. Keep the current sample format and block schedule.
- No dynamic allocation, locks, blocking calls, UI, BLE or MIDI inside audio processing.
- All loops and graph edges have compile-time bounds.
- Preserve immediate note-on, note-off, all-off, dry path, mono fold-down and one-core fallback.
- Profile at maximum active voices, both-core and one-core; do not infer spare CPU from a nominal voice count.
- Test DC, peak, clipping, aliasing, feedback decay, mode transitions and worst-case block time.
- CPU pressure must remove optional complexity before compromising the dry voice path.
- New buffer memory is not approved until linker RAM headroom is measured.

## 10. Agent contract

**DSP agent**
- First deliver ALCHEMIA and PALIMPSEST as isolated, compile-time-selectable experiments.
- Report exact primitive, state bytes per voice/shared, worst-case operations per sample/block, smoothing and bounds.
- Do not silently add FFT, large buffers, high-order filters or audio-rate graph networks.

**Synthesis/architecture agent**
- Keep the algorithm vocabulary separate from worlds, recipes and visual lenses.
- Define recipes as inspectable graphs over shared primitives.
- Preserve deterministic seeds and legacy preset interpretation.

**UI/Voynich agent**
- Let the same recipe appear in all four visual lenses with different visual grammar.
- Show actual source/feature/transform relationships; distinguish configured amount from measured response.
- Map ROOT/GROW/BLOOM to reveal, develop and transform.

**Integration/test agent**
- Add host tests for deterministic output, bounds, silence/DC, note transitions, reset, mono, one-core fallback and maximum voice count.
- Report CI IDs and hardware status separately.
- Keep optional algorithms feature-gated until their cost is known.

**Feedback loop:** every algorithm proposal must name what it needs from other agents, what it exposes, what remains unverified and what feedback it requests.

---

## 11. Guiding sentence

**LIMINAL does not choose between past and future. It extracts what still resonates, grows what is not yet formed, and lets unlike materials become something neither could make alone.**
