# LIMINAL — THE LIVING VOYNICH CODEX

> Shared folio source of truth: [LIMINAL — Voynich Folio Atlas](../architecture/LIMINAL_VOYNICH_FOLIO_ATLAS.md).

> Shared folio source of truth: [LIMINAL — Voynich Folio Atlas](../architecture/LIMINAL_VOYNICH_FOLIO_ATLAS.md).
## Core concept and shared design architecture

**Status:** Shared conceptual baseline for firmware, DSP, UI, sequencing, memory and creative agents  
**Applies to:** `ui/living-manuscript-world` and successor work  
**Source of truth for the Voynich-inspired world family:** [LIMINAL — VOYNICH: THE UNREADABLE GARDEN](../LIMINAL_VOYNICH_WORLD_FAMILY.md)

---

## 1. The central idea

**LIMINAL is a musical instrument that behaves like a living, unfinished manuscript.**

It does not present a collection of presets and settings as its primary identity. It reveals a strange, coherent musical world through playing. Notes, gestures, rhythms, resonances and remembered phrases become the living material of that world. The player is not merely operating a machine: the player is annotating, growing, connecting and changing a musical codex.

The Voynich Manuscript is the strongest artistic and structural reference for this identity: an illustrated codex whose pages combine unfamiliar botanical forms, circular diagrams, connected pools, cosmological compositions, vessels and repeated undeciphered glyph-like writing.

LIMINAL takes inspiration from that *visual and structural character*, not from claims about what the manuscript means. Its text remains undeciphered. LIMINAL invents its own musical grammar and visual symbols; it does not reproduce pages, imitate a supposed translation, or claim to reveal hidden historical knowledge.

**The unknown is not a puzzle the instrument promises to solve. It is room for the musician to discover something.**

## 2. The experience

The instrument and player have equal creative initiative.

- The player can always lead, interrupt, constrain, reshape or silence the instrument.
- LIMINAL may offer a musical continuation, answer, variation or new relationship, but must make clear what it proposes and what it actually plays.
- Musical memory belongs to the instrument's musical life: motifs may return, transform, branch and become related. It is not personal profiling.
- A single physical gesture may influence several musical dimensions when the active character and context make that relationship meaningful.
- Every visual event must arise from a real musical event, state or deliberate interaction. The canvas must never imply a note, voice, connection or action that did not happen.

The desired feeling is curious, playful, immersive, surprising and joyful. Mystery should invite play, never make basic operation obscure.

## 3. The three-layer architecture

Keep three layers distinct. They describe the same instrument from different perspectives; they are not three separate menu systems.

### Layer A — Musical reality

The actual state and behaviour of the instrument:

- notes, voices, articulation and envelopes;
- pitch, intervals, harmony and rhythm;
- timbre, spectral components, resonance and modulation;
- spatial relationships and signal flow;
- musical memory, phrase lineage and player/instrument provenance;
- MIDI and peer interactions where they are genuinely active.

This layer is authoritative. Audio and event state are the source of truth for both generative behaviour and visual representation.

### Layer B — Voynich-inspired musical grammars

The six families in [THE UNREADABLE GARDEN](../LIMINAL_VOYNICH_WORLD_FAMILY.md) describe ways musical structures can grow and relate:

| Grammar | Manuscript inspiration | Musical role |
|---|---|---|
| **HERBARIUM** | Strange botanical plates | Growth, branching, phrase and spectral morphogenesis |
| **ASTROLABE** | Astronomical and circular diagrams | Cycles, phase, ratios and temporal alignment |
| **BALNEA** | Pools, channels and bathing diagrams | Circulation, coupled resonances and fluid interaction |
| **COSMOGRAPH** | Nested cosmological medallions and foldouts | Hierarchy, nested time and large-scale musical form |
| **APOTHECA** | Roots, herbs and vessels | Spectral ingredients, timbral mixtures and transformations |
| **GLYPH** | Repeated undeciphered writing and star-marked paragraphs | Musical tokens, motif grammar and bounded sequence generation |

These are generative grammars, not six mandatory screens, six independent synthesizers or six new physical control layouts. They may cooperate, crossbreed or remain quiet according to the musical context and available hardware resources.

The original twelve-world synthesis universe remains a separate, compatible vocabulary of synthesis principles and reusable DSP primitives. The Voynich family extends it; it does not erase or rename it. Avoid duplicating world names for the same algorithm.

### Layer C — Visual lenses and the living folio

The existing canvas lenses are ways of seeing the same musical reality:

- **CONSTELLATION** — relationships, intervals, trajectories and encounters.
- **ORGANISM** — bodies, voices, growth, membranes and interdependence.
- **TERRAIN** — accumulated musical form, contours, erosion and place.
- **MANUSCRIPT** — the overarching illuminated-folio interpretation: botanical plates, marginal notation, circular diagrams, vessels, connected structures and original musical glyphs.

MANUSCRIPT is the strongest direct expression of the Voynich identity. Its folio can combine motifs from all six grammars. For example, a phrase may grow as a HERBARIUM specimen, be timed by ASTROLABE cycles, leave a GLYPH marginal trace and appear inside a COSMOGRAPH-like foldout. This is one musical event seen through related grammars—not four separate modes or four independent engines.

The other three lenses remain valuable: they show the same notes, memory and relationships through different visual compositions. Do not remove them or turn every grammar into another selectable screen.

## 4. The page is a world, not a skin

The MANUSCRIPT lens should feel like encountering a page from a larger unknown codex.

Its visual vocabulary may include:
- asymmetric folio layouts, margins, annotations and small folio marks;
- unfamiliar composite plants, roots, stems, leaves and specimens;
- concentric diagrams, radial markers, orbits and nested medallions;
- pools, conduits, vessels and flowing connections;
- invented glyphs, repeated token groups and star-like phrase markers;
- ink-like linework, restrained pigment, parchment warmth and occasional luminous accents;
- deliberate blank space, uneven density and small discoveries in the margins.

Do not simply place a parchment texture behind a conventional synth dashboard. The page composition itself must be generated from musical relationships. It should have the feeling of an illustrated field notebook whose contents are still unfolding.

Use the actual Voynich folios as visual research, not as a template to trace. Preserve their peculiar balance of botanical drawing, diagram, writing and unexplained structure while creating original LIMINAL compositions.

## 5. The four binding qualities

### Reciprocal

The instrument may contribute musical ideas, but the player remains in control. A proposal is not the same as a played note. Generated events must be identifiable as instrument-originated, and player input must always be able to interrupt or redirect them.

### Morphic

A control or gesture may influence several connected musical dimensions. Those couplings must remain musically coherent, bounded and understandable through play and feedback.

### Remembering

Musical memory preserves selected material and its relationships. A motif can recur, mutate, branch or be revisited. Keep lineage understandable and recall deterministic where required. Do not infer personal identity or build a personal profile.

### Generative

A small set of clear world grammars should create a wide range of compositions. The system should generate within recognizable constraints rather than rely on random decoration. Seeds and bounds make results repeatable and resource-safe.

## 6. The chosen UI style is binding

All UI work must remain within the established choices:

- **Organic base look:** forms feel grown, drawn, assembled and materially connected; precision and geometry may coexist with irregularity.
- **Adaptive information density:** the page is calm when little is happening and reveals more structure when the music gives it a reason. Essential status and control information remain stable and legible.
- **Hybrid motion:** physical input receives immediate, predictable feedback; musical structures evolve more slowly and organically. Motion is bounded, causal and never competes with playing.

Do not reopen these choices or introduce a competing global visual style. New visual ideas should deepen the same language.

## 7. Physical interaction and playability

The FM1 remains a physical instrument first.

- Preserve the established buttons, encoders, LED meanings and performance workflow.
- Do not require touch input, virtual knobs or new hardware.
- Keep essential functions reachable without deep menu exploration.
- Let the physical controls shape the musical world; the screen explains relationships and offers visual discovery, not a replacement control surface.
- LEDs are meaningful cues for actual touch, sound, focus, transitions or musical events—not decorative light shows.
- The player must be able to understand the current focus and the consequence of an action.

The canvas may be expressive and surprising, but the instrument must remain immediately playable.

## 8. Technical and resource boundaries

The FM1 is the real target, not an imaginary unlimited platform.

- Audio stability, note-off, input responsiveness and existing functionality always take priority over visuals and generative complexity.
- No blocking UI work, dynamic allocation or heavy rendering in the audio-critical path.
- Keep graph size, recursion, event rate, memory, feedback and animation bounds explicit.
- Prefer fixed-size structures, deterministic seeds and graceful degradation.
- A world grammar must have a simple playable fallback.
- UI rendering must reflect real engine state and must never mutate synthesis state as a side effect.
- Measure before increasing complexity; do not claim hardware support or successful validation without evidence.

## 9. Agent decision test

Before adding a feature, world, screen or visual effect, ask:

1. Does it strengthen the living-codex identity?
2. Which real musical event, parameter, relationship or memory does it represent?
3. Is it part of a Voynich-inspired grammar, a synthesis primitive or a visual lens—and have those roles been kept distinct?
4. Does it deepen an existing grammar rather than create an unnecessary new menu?
5. Does it preserve the selected organic, adaptive and hybrid UI style?
6. Can the player understand and control it through the existing physical interface?
7. Is its CPU, memory, event and rendering cost bounded on the FM1?
8. Is it clearly labelled as proposed, implemented, tested or hardware-verified?

If a feature is visually beautiful but has no musical cause, it does not belong. If it is musically interesting but makes the instrument harder to play, it needs redesign.

## 10. North star

**LIMINAL is a living Voynich-inspired musical codex: the player writes with sound, the instrument answers with music, and the page remembers what they discover together.**

**The manuscript remains unread. The music keeps unfolding.**

## 11. Reference and source discipline

The historical reference is the Voynich Manuscript, Beinecke MS 408, held by Yale University's Beinecke Rare Book & Manuscript Library. Yale describes its unidentified script and six conventional illustration groupings: botanical, astronomical/astrological, balneological, cosmological, pharmaceutical and star-marked text sections.

- Yale Beinecke Library — [The Beinecke Cipher (Voynich) Manuscript](https://beinecke.library.yale.edu/beinecke/collections/beinecke-cipher-voynich-manuscript)
- LIMINAL design translation — [LIMINAL — VOYNICH: THE UNREADABLE GARDEN](../LIMINAL_VOYNICH_WORLD_FAMILY.md)

Use historical sources for factual description only. All LIMINAL synthesis grammars, mappings, glyphs and visual compositions are original design proposals, not decipherments or historical claims.
