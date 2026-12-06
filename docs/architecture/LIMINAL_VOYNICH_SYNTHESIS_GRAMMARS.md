# LIMINAL — Voynich Synthesis Grammars
**Status:** first acoustic-grammar implementation in `main` (`synth.c`, `AC_*`; PHASE ARCHAEOLOGY in HERBARIUM since v0.9.6); host-tested, not hardware-validated.

## 1. The manuscript has no date

The Voynich reference is not a medieval sound preset, a historical reconstruction, or a claim that the manuscript can be decoded. It is a design language for an instrument whose origin remains deliberately unresolved.

LIMINAL should feel as though its sound carries several times at once:

- **Fossil time:** resonances, traces and partials that seem to have survived from an unknown earlier world.
- **Living time:** the immediate physical response to a key, knob, phrase or another instrument.
- **Unborn time:** tendencies that appear to anticipate where a phrase or timbre may develop.

These are simultaneous musical behaviours, not selectable historical eras. A sound may be ancient in its resonance, alive in its articulation and futuristic in its spectral motion.

The guiding thought:

> The instrument does not imitate an ancient object or a futuristic machine. It behaves like an unknown musical organism discovered in both directions of time.

## 2. Keep the three identities separate

The code and UI must distinguish three independent dimensions:

1. **Play model — how the player addresses notes.** Existing KEYS, ORBIT, MYCELIUM, FLUX and TOTEM remain the physical playing grammars.
2. **Acoustic grammar — how a note becomes sound.** This is the new synthesis-family layer described here.
3. **Visual lens — how the same musical state is seen.** Existing CONSTELLATION, ORGANISM, TERRAIN and MANUSCRIPT remain views, not sound engines.

A change of visual lens must never change the sound. A play-model change must not silently replace the acoustic grammar. An acoustic grammar may react to the same five Morphic dimensions, but it must not take ownership of the physical key mapping.

The existing code has model_p1 and world_p1 species fields. Before adding the new acoustic layer, audit every use of world_p1: do not overload a visual-world identifier as a synthesis-family identifier. Introduce a separately versioned acoustic-grammar field and preserve old saved-state interpretation.

## 3. Six acoustic grammars

These are not six new screens, menus or unrelated synthesizers. They are six ways of organising the same voice resources. The first implementation should reuse the existing phase-modulation voice, envelope, LFO, wavefolder, rhythm gate, coupling matrix and stereo field. New resonant structures are added incrementally and only when CPU headroom allows.

### HERBARIUM — growth, branching and living partials

- **Core image:** a tone grows like a plant; partials behave like stems, leaves and branching veins.
- **Sound behaviour:** a stable fundamental with a small set of related partials whose levels and detuning evolve through the envelope. Timbre opens gradually; release lets upper partials recede before the root.
- **Morphic relationships:** MATERIE changes spectral density; LEVEN changes growth and decay; PULSE changes branching rhythm; WERELD changes the spread of partials in stereo; VERBINDING changes how notes share growth.
- **Temporal character:** fossil root, living growth, anticipatory branching.
- **First DSP step:** derive a bounded partial-weight mask from the existing two-operator phase-modulation output. Avoid adding a full additive oscillator bank in the first pass.

### ASTROLABE — orbital ratios and cyclic phase

- **Core image:** pitch and modulation move through nested cycles, like a mechanical-astronomical instrument whose periods almost—but not always—meet.
- **Sound behaviour:** phase relationships, operator ratios and modulation cycles form audible beating, rotating sidebands and periodic returns. The cycles need not be locked to BPM; tempo sync is an optional relationship, not the grammar's identity.
- **Morphic relationships:** MATERIE changes spectral ratio; LEVEN changes orbital inertia; PULSE introduces or releases rhythmic alignment; WERELD moves the perceived orbit; VERBINDING couples the phase cycles of simultaneous voices.
- **Temporal character:** ancient cycle, present orbit, future convergence.
- **First DSP step:** use a small curated ratio/phase table and bounded phase modulation. Keep the current frequency table and pitch accuracy as the stable reference.

### BALNEA — pools, resonant cavities and fluid coupling

- **Core image:** a note enters a connected pool; energy circulates, reflects and gently excites neighbouring cavities.
- **Sound behaviour:** resonant modes with different decay times, subtle inharmonicity and controlled cross-coupling. A note can leave a tail that feels like a space remembering it.
- **Morphic relationships:** MATERIE changes damping and resonance; LEVEN changes excitation and decay; PULSE changes how energy is replenished; WERELD changes the relation between cavities and stereo placement; VERBINDING changes coupling between voices.
- **Temporal character:** buried chamber, present ripple, anticipated reflection.
- **First DSP step:** add one or two low-cost, bounded resonant states per voice or per shared bus, selected by profiling. Do not begin with a large delay network or unbounded feedback matrix.

### COSMOGRAPH — nested spectra and scale

- **Core image:** a sound contains smaller sound-worlds; each layer is related to the whole but not merely a louder copy.
- **Sound behaviour:** a small number of nested spectral layers, using octave, fifth, subharmonic or inharmonic relationships. Layers may drift slowly relative to each other, creating scale and depth.
- **Morphic relationships:** MATERIE changes layer density; LEVEN controls their motion; PULSE controls when layers become audible; WERELD controls spatial scale; VERBINDING relates the layers between notes.
- **Temporal character:** deep-time strata, the audible present, a horizon that keeps receding.
- **First DSP step:** use two or three bounded derived components from existing oscillator phases; avoid multiplying the number of full voices.

### APOTHECA — spectral ingredients and transformation

- **Core image:** sound is assembled from ingredients: breath-like noise, bright edges, resonant bands and a body tone.
- **Sound behaviour:** a controlled mixture of tonal excitation, transient/noise energy and spectral shaping. It can move from organic and breathy to metallic or crystalline without becoming a sample player.
- **Morphic relationships:** MATERIE selects ingredient balance; LEVEN shapes transient-to-body evolution; PULSE gates ingredients; WERELD distributes them spatially; VERBINDING lets one voice colour another.
- **Temporal character:** ancient residue, fresh reaction, a not-yet-heard compound.
- **First DSP step:** begin with a deterministic, low-level noise/transient component and existing wavefolding. Add filters only after fixed-point cost and stability are measured.

### GLYPH — generative sound grammar

- **Core image:** a mark is not a note but a rule for how a note may transform.
- **Sound behaviour:** seeded, bounded choices over ratios, envelope accents, spectral mutations and note-to-note relationships. The same seed and gesture sequence should reproduce the same result; randomness must be musical and testable, not arbitrary.
- **Morphic relationships:** MATERIE changes the mutation vocabulary; LEVEN changes how long a rule remains active; PULSE controls when transformations occur; WERELD changes how rules distribute across voices; VERBINDING lets voices exchange small amounts of rule-state.
- **Temporal character:** a recovered fragment, a living act of interpretation, a future grammar still forming.
- **First DSP step:** deterministic parameter/phrase transformations first. Do not add a large stochastic DSP engine or hide unpredictable behaviour behind the UI.

## 4. A common voice path

All six grammars should share one conceptual signal path:

EXCITATION → RESONANT BODY → SPECTRAL TRANSFORMATION → TEMPORAL BEHAVIOUR → SPATIAL FIELD

- **Excitation:** existing phase-modulation oscillator, with optional transient/noise excitation.
- **Resonant body:** existing voice state initially; later optional modal or short resonant structures.
- **Spectral transformation:** current modulation index and wavefolder, extended by bounded partial/ratio shaping.
- **Temporal behaviour:** current envelope, LFO, rhythm gate, glide and deterministic seeded movement.
- **Spatial field:** current SPACE dimension and stereo renderer.

A grammar is a compact parameterisation of this path, not a second copy of the complete synth. All grammar parameters are bounded, fixed-point friendly and safe to read from the audio side.

## 5. The three times are synthesis behaviours

The temporal idea should be heard, not shown as a time-period selector.

- **Fossil / sediment:** stable resonant traces, long or asymmetric decays, persistent partial relationships.
- **Living / articulation:** immediate key response, envelope, gesture and note interaction.
- **Unborn / premonition:** slow bounded drift, anticipatory spectral opening, or a deterministic response to the direction of a phrase.

Premonition must never delay the attack or steal control from the player. It can prepare a timbral tendency, but the played note remains immediate. No predictive system may create an unsolicited note unless the existing Behaviour Engine is explicitly enabled.

## 6. Relationship to the Morphic Keyboard

The five roots remain the universal expressive vocabulary:

| Root | Synthesis meaning |
|---|---|
| MATERIE | what the sound is made of: spectrum, excitation and density |
| LEVEN | how it grows, breathes, moves and decays |
| PULSE | how energy is articulated in time |
| WERELD | how the sound occupies space and scale |
| VERBINDING | how voices and resonant structures affect one another |

The five roots should have grammar-specific responses, but their physical meaning remains learnable. ROOT / GROW / BLOOM remain discrete gestures. Encoders remain the continuous base values. Momentary keyboard gestures must never overwrite saved base parameters.

## 7. CPU, memory and voice safety

The FM-1 is a constrained embedded instrument. The design must be progressive:

1. Reuse existing DSP and implement grammar-specific parameter maps first.
2. Profile each added operation at maximum polyphony and under both-core rendering.
3. Add one resonant feature at a time; measure worst-case block cost and memory.
4. Degrade visual detail and optional acoustic layers before compromising note-on latency or audio continuity.
5. Keep all audio-side work bounded: no allocation, locks, blocking I/O, BLE/USB work or unbounded loops.
6. Keep deterministic seeds per voice/species so tests can reproduce failures.
7. Keep a clean bypass path so every grammar can be compared against the existing base engine.

The audio engine must always prefer a simpler, stable voice over a richer voice that causes dropouts.

## 8. Implementation sequence

### Phase A — audit and separation
- Audit character_t, model_p1, world_p1, saved-state serialization and preset loading.
- Define a versioned acoustic_grammar identifier separate from play model and visual lens.
- Add compile-time bounds and default mapping to the existing engine; no new DSP yet.

### Phase B — audible identity with existing DSP
- Give each grammar a distinct, measured combination of operator ratio, modulation index, envelope, LFO, wavefolder, rhythm and coupling.
- Add tests that verify each grammar changes sound parameters without changing key routing, note allocation or visual lens.
- Make all six families recognisably different at matched perceived loudness.

### Phase C — one new resonant primitive
- Prototype BALNEA's small resonant state first because it provides a clear physical difference from phase modulation.
- Compare CPU, RAM, fixed-point stability, release behaviour and polyphony against the bypass.
- Keep it optional under the CPU guard until validated.

### Phase D — grammar-specific primitives
- HERBARIUM partial masks.
- ASTROLABE ratio/phase cycles.
- COSMOGRAPH nested spectral layers.
- APOTHECA transient/noise ingredients.
- GLYPH deterministic transformations.

Each primitive gets an independent test and a bypass. No all-at-once DSP rewrite.

### Phase E — performance and visual correspondence
- The four existing visual lenses show live acoustic state using the same source values the audio engine uses.
- MANUSCRIPT combines all six grammar motifs in one living codex page; it does not become a seventh synth mode or a menu of historical eras.
- The display may reveal a grammar's current behaviour, but must not claim to visualise hidden DSP state that is not actually exposed.

## 9. Acceptance criteria

- Play model, acoustic grammar and visual lens are independently selectable/stateful.
- Changing the visual lens never changes audio.
- Existing MIDI input, USB/BLE output, note-off, octave split and Morphic Keyboard behaviour remain intact.
- All six grammars are audibly distinct at comparable loudness and do not rely only on names or graphics.
- The three temporal strata are audible as stable trace, immediate articulation and bounded future tendency—not as dated presets.
- No grammar introduces unbounded CPU cost, blocking audio work or non-deterministic test behaviour.
- Existing presets and saved states load with a documented default acoustic grammar.
- The full firmware build, host tests, audio regression tests and FM-1 hardware tests pass before a release claim.

## 10. First firmware implementation

The first implementation now adds an acoustic-grammar field to each character/species, independent of play model and visual lens. The PRESETS encoder selects the species and therefore its acoustic DNA; HOME+PRESETS still selects the play model, and HOME+SELECT still selects the visual lens. HYBRID inherits the acoustic field through the same deterministic gene-selection mechanism as its other traits. The active grammar is identified in every visual lens by a small family-specific mark. A free-standing acoustic override is deliberately not yet added, so preset identity and saved-state compatibility remain clear.

The shared phase-modulation voice now has bounded, grammar-specific behaviour:

- **HERBARIUM:** modulation depth opens with the envelope, making spectral growth part of the note's articulation.
- **ASTROLABE:** the modulator ratio breathes by a small amount against a slow independent phase cycle.
- **BALNEA:** one fixed-point complex resonant mode is excited by the voice, with bounded internal state and a natural decay tail.
- **COSMOGRAPH:** a quiet subharmonic layer is derived from the same carrier phase; no extra oscillator voice is allocated.
- **APOTHECA:** a deterministic short noise/transient ingredient is seeded per note.
- **GLYPH:** note identity and species seed select a repeatable, bounded modulation-ratio mutation.

The legacy BASIS and MATRIX species retain the original signal path. These are acoustic primitives and mappings inside the existing voice, not six independent synthesizers. The implementation adds no large oscillator bank, delay network, dynamic allocation or audio-thread blocking.

Host tests now compare all six grammars from the same base voice, check that their output hashes differ, verify the BALNEA resonator is actually excited, and check the Q15 output bound. Firmware CI and physical FM-1 listening/CPU validation are still required before treating the new DSP as release-ready.

## 11. Remaining acoustic work

- Profile worst-case BALNEA CPU and memory at the maximum voice count, including second-core fallback.
- Listen and measure loudness matching; the current grammar differences are functional first passes, not final voicing.
- Add a small, bounded resonant-mode bank only if profiling supports it.
- Expand HERBARIUM's partial shaping, COSMOGRAPH's nested ratios, APOTHECA's spectral ingredients and GLYPH's phrase-level grammar in independently testable increments.
- Add an optional independent acoustic override and versioned save-state support without repurposing the visual-world selector or breaking old saved states.
- Validate the sound on physical FM-1 hardware, including simultaneous notes, note-off tails and Morphic gestures.
