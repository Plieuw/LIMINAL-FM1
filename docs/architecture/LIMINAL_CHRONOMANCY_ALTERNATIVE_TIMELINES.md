# LIMINAL — CHRONOMANCY
## Alternative timelines, counterfactual sound and embedded generative intelligence

**Status:** architecture proposal and staged research brief. Not implemented DSP, not a trained neural network, and not hardware-validated.  
**Purpose:** add AI-derived ways of thinking to LIMINAL as compact, deterministic, playable processes that can run within FM-1 constraints.  
**Relationship:** extends `LIMINAL_ALCHEMY_EXTRACTION_RELIC_SYNTHESIS.md`, the Voynich synthesis grammars and the four visual lenses.

---

## 1. The central idea: a note can have more than one future

CHRONOMANCY treats a played event as a branching point. The original event remains the reference timeline. A few bounded alternatives can be explored in parallel as *counterfactual musical states*:

- what if its material became more resonant?
- what if its phase drifted instead of stabilising?
- what if its transient became a long remembered texture?
- what if two voices exchanged their timbral roles?
- what if the phrase repeated, but its spectral identity evolved?

These are not necessarily alternate audio streams. On the FM-1, most branches should be **compact parameter/state hypotheses**, not duplicated full synthesizers.

The player hears the chosen branch through the real voice engine and can move between possibilities with the physical controls. No autonomous note stealing and no hidden replacement of the player's performance.

**Design law:** preserve the event; branch its possible interpretation; let the player choose what becomes real.

## 2. AI concepts translated into embedded musical processes

| AI / computational idea | LIMINAL translation | Musical role |
|---|---|---|
| Counterfactual reasoning | alternate parameter trajectories | hear what a note might have become |
| Beam search | keep a few promising branches | explore several timbral futures without exhaustive search |
| Bayesian updating | update branch likelihood from new notes/gestures | the instrument learns the player's current direction |
| Evolutionary search | mutate and select bounded recipe parameters | evolve timbral organisms |
| Latent-space interpolation | interpolate compact feature vectors | move between identities without a traditional preset jump |
| Reservoir computing | small recurrent state with fixed weights | phrase-sensitive behaviour without expensive training |
| Markov / variable-order grammar | context-dependent event tendencies | musical memory and expectation |
| Attention | allocate limited DSP/visual focus to salient events | make attacks, held notes and gesture moments matter |
| Predictive coding | compare expected and actual phrase features | surprise becomes a controllable timbral force |
| Diffusion-inspired refinement | repeated low-cost bounded refinement steps | gradually transform a seed into a coherent texture |
| Associative memory | retrieve a nearby stored feature/recipe state | bring back a related sound rather than a fixed preset |
| Multi-agent / swarm systems | small interacting voice roles | chord voices develop complementary identities |

Do not market a fixed rule system as a neural network. These are AI-inspired embedded algorithms, and should be named honestly in code and documentation.

## 3. The timeline model

Each event produces a compact descriptor:

`E = {pitch interval, gate duration, attack slope, envelope phase, material features, gesture, world}`

The event descriptor feeds a tiny bounded timeline state:

`T = {root event, branch[0..2], confidence, age, seed}`

Each branch stores only what differs from the reference:
- recipe/primitive selection;
- a few bounded material and motion parameters;
- one or two memory values;
- confidence/novelty score;
- deterministic seed.

The reference event is never mutated. Branches are derived from it and remain reversible.

### Three simultaneous timelines

1. **ROOT / NOW** — the actual played instrument state.
2. **ECHO / COULD HAVE BEEN** — one or two nearby alternatives, usually subtle.
3. **ORACLE / MAY BECOME** — a more adventurous but bounded future.

These are not three complete audio engines. They are small parameter proposals evaluated against the current engine budget. Only the active or selected branch receives full audio rendering.

## 4. New CHRONOMANCY algorithms

### A. COUNTERFACTUAL VOICE
Create a few alternate parameter interpretations from the same note.

- Fork a compact feature vector, not a voice buffer.
- Branch A preserves material but changes motion.
- Branch B preserves motion but changes resonance.
- Branch C changes the relationship between two existing sources.
- Branches can be auditioned by crossfading a small number of parameters over a short safe interval.

**Musical result:** the player can discover the other life a note could have had.

**Cost:** low if branches are control-state only. Avoid rendering three complete voices.

### B. ORACLE MEMORY — variable-order phrase memory
Keep a small rolling history of intervals, gate lengths, accent/transient class and gesture family.

- Use a compact context table or bounded variable-order Markov model.
- Update counts at note events, not per sample.
- Generate tendencies, not autonomous notes: likely motion, density, articulation or timbral direction.
- The player triggers every note; ORACLE only prepares a timbral response.

**Musical result:** a phrase can develop a recognisable character without becoming a rigid sequencer.

**Cost:** low; fixed-size history and counters.

### C. SURPRISE / PREDICTION ERROR
Compare a simple expected feature with the actual new event.

- Expected features may be interval direction, gate class, attack class or selected timbral feature.
- Compute a bounded difference.
- Use surprise to open a transient, expose a partial branch, increase extraction, or alter a resonator's damping.
- Smooth the result and apply a ceiling.

**Musical result:** an unexpected note can bloom differently from a repeated or anticipated note.

**Cost:** very low; integer comparisons and small state.

### D. EVOLUTIONARY RECIPE GARDEN
Allow a small set of recipes to mutate in bounded ways.

- Mutations alter one parameter or one graph connection at a time.
- Score candidates using explicit musical heuristics: playable range, stable output, contrast, smooth transition, and user-selected character.
- Retain only a few candidates.
- Mutation is deterministic from a seed and can be frozen or undone.
- No unbounded search and no automatic saving over the user's presets.

**Musical result:** a timbral family develops variations like related species.

**Cost:** low when run at UI/control rate and with a tiny candidate set.

### E. LATENT MORPH — compact identity space
Represent a sound recipe with a small feature vector such as:

`Z = [body, edge, air, periodicity, motion, memory, spatiality]`

These are interpretable control dimensions, not a claim of a learned neural latent space.

- Interpolate between two recipe vectors.
- Use curved or piecewise paths to avoid bland linear fades.
- Let the same vector drive multiple primitives: partial weights, resonator damping, PM index and FX send.
- Keep endpoints reproducible and store the seed/recipe identity.

**Musical result:** travel between sound identities as if moving through an unknown map.

**Cost:** low-to-medium depending on mapped DSP.

### F. RESERVOIR GARDEN — tiny recurrent musical memory
Use a very small fixed recurrent state to make the instrument's response depend on recent gestures.

- Fixed, bounded weights; no training on the FM-1.
- Input: gesture triad, interval direction, transient class and envelope state.
- State update only at control/event rate.
- Output: a few smoothed material/motion tendencies.
- Compare with a simpler rule-based baseline; keep only if it adds audible musical value.

**Musical result:** the instrument develops a subtle behavioural character from a sequence of gestures.

**Cost:** medium; strictly cap state size and operations. Optional research branch.

### G. DIFFUSION LANTERN — iterative texture refinement
Borrow the idea of gradual denoising/refinement without using a large generative model.

- Begin with a seeded coarse spectral/parameter pattern.
- Apply a small fixed number of deterministic refinement passes.
- Each pass reduces rough discontinuities and introduces structured variation.
- Use no unbounded random noise and no large neural weights.
- Refinement happens in the background/control domain; the audio thread reads a completed snapshot.

**Musical result:** a rough sonic seed gradually acquires a more coherent identity.

**Cost:** medium-to-high relative to simpler methods. Research-only until CPU/RAM measurements justify it.

### H. TIMELINE GRAFT — merge two possible futures
Take two branch descriptors and combine selected traits.

- Preserve one branch's material, another's motion.
- Resolve conflicts with a deterministic recipe rule.
- Crossfade only changed parameters.
- The result becomes a new branch, not an irreversible overwrite.

**Musical result:** a future neither branch contained by itself.

**Cost:** low if it remains feature-vector/parameter-level.

## 5. How it connects to existing synthesis families

CHRONOMANCY does not replace ALCHEMIA, PALIMPSEST, EXTRACTA, RELIQUARY, GRAFT, MYCELIAL GRAPH, ORACLE or STRATA GRAIN.

It gives them temporal alternatives:

- **ALCHEMIA:** branch different reaction recipes from the same ingredients.
- **PALIMPSEST:** branch different amounts and decay rates of phase residue.
- **EXTRACTA:** branch which features are retained and amplified.
- **RELIQUARY:** branch resonant mode relationships and damping.
- **GRAFT:** branch which source donates motion and which donates material.
- **MYCELIAL GRAPH:** branch sparse voice relationships.
- **STRATA GRAIN:** branch which short residues are revisited.
- **ORACLE:** use phrase memory to rank or prepare branches.

A timeline branch may combine more than one family, but the number of active DSP operations remains bounded.

## 6. Five triads become timeline controls

The physical keyboard stays the interface. Do not add a complex AI menu.

| Triad | ROOT | GROW | BLOOM |
|---|---|---|---|
| MATERIE | select current material | evolve one property | transmute the branch |
| LEVEN | anchor the event | let a branch develop | reveal its alternate future |
| PULSE | establish timeline origin | compare temporal paths | fold or unfold memory |
| WERELD | choose local perspective | distribute branch traits | let timelines coexist spatially |
| VERBINDING | link two branches | exchange selected traits | graft a new future |

Gesture priority and momentary release semantics remain unchanged. The UI should show which branch is being influenced, and LEDs should provide clear confirmation without pretending to show an unmeasured confidence value.

## 7. The four lenses visualise the same timelines

- **MANUSCRIPT:** branching marginal annotations, crossed-out possibilities and retained inscriptions.
- **CONSTELLATION:** the root event as a central star, possible futures as connected nodes; only active/available branches are shown.
- **ORGANISM:** a trunk with a few growing branches; measured energy and stored state are distinguished.
- **TERRAIN:** overlapping temporal strata, with the selected path shown as a traversable contour.

Visual grammar must distinguish:
- **actual:** the current audio path;
- **prepared:** a parameter branch ready to audition;
- **remembered:** stored compact history;
- **hypothetical:** a candidate not currently sounding.

Never display a hypothetical branch as though it is audible. Never turn confidence into a fake DSP meter.

## 8. Playability and safety of the musical system

- The player owns note timing and note choice.
- No autonomous note generation by default.
- All branches are reversible and bounded.
- Branches do not write over saved presets.
- A deterministic seed makes a timeline reproducible.
- Clear/reset/all-notes-off safely clears transient branch state.
- UI and BLE/MIDI remain outside the audio interrupt.
- Audio rendering uses only the selected branch plus the original dry/reference route.
- CPU pressure discards optional branches before compromising the reference voice.
- Fixed-size tables and state only; no dynamic allocation.
- No cloud connection or external AI service is required.

## 9. Development plan

### Stage 1 — tiny and immediately musical
1. COUNTERFACTUAL VOICE: two parameter-only alternatives.
2. SURPRISE: bounded prediction error to transient/timbre response.
3. ORACLE MEMORY: tiny interval/gate/gesture history.
4. LATENT MORPH: compact feature-vector interpolation.

### Stage 2 — interaction and authorship
5. TIMELINE GRAFT: exchange material/motion traits.
6. EVOLUTIONARY RECIPE GARDEN: deterministic one-step mutations with explicit accept/reject.
7. Save/recall timeline seeds and recipe identity without altering old preset compatibility.

### Stage 3 — experimental intelligence
8. RESERVOIR GARDEN, benchmarked against rule-based memory.
9. DIFFUSION LANTERN only if CPU/RAM headroom is demonstrated.

### Acceptance tests
- identical event stream + seed gives identical branch states;
- branch count and state bytes remain fixed;
- root timeline remains unchanged when branches mutate;
- branch selection crossfades without clicks;
- note-off, all-off, reset and mode exit clear transient state safely;
- mono fold-down, peak/DC and worst-case CPU remain within bounds;
- one-core fallback retains the reference voice;
- no UI/USB/BLE work in the audio interrupt;
- host tests cover branch ranking, tie-breaking, history overflow and reproducibility.

## 10. Agent handoff

**DSP agent:** prototype COUNTERFACTUAL VOICE and SURPRISE as parameter-only state. Report state bytes and worst-case block cost. Do not clone full voices.

**AI/behaviour agent:** prototype ORACLE MEMORY and LATENT MORPH with deterministic bounded state. Compare against a simple rule baseline. Explain what is genuinely learned versus hand-authored.

**UI/Voynich agent:** visualise root / prepared / remembered / hypothetical as distinct states in all four lenses. Never draw hypothetical sound as actual output.

**Integration/test agent:** implement deterministic replay tests, branch immutability, fixed memory, overflow handling, transition smoothing, mono and one-core fallback. Keep all experimental features disabled until measured.

Every agent should return: existing source code to reuse, new API required, resource cost, dependencies, conflicts, tests and unresolved assumptions.

---

## 11. Guiding sentence

**The FM-1 does not predict what the player will play. It reveals what the music could become, and lets the player choose which possibility enters the present.**
