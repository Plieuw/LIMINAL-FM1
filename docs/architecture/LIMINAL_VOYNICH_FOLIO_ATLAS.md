# LIMINAL — Voynich Folio Atlas
## One source-grounded page grammar for firmware, DSP, interaction, memory and the living UI

**Status:** shared research and implementation contract  
**Applies to:** firmware, DSP, UI, behaviour, FX, musical memory, MIDI/SYNAPTIC, LED feedback and all related documentation  
**Target:** M-VAVE FM-1, existing 240×240 display and verified physical controls  
**Primary rule:** assign each musical function to the manuscript page whose *visible structure* best supports it. Do not force every feature into the Rosettes foldout.

## 1. Source discipline

The Voynich Manuscript (Beinecke MS 408) is undeciphered. Section names such as herbal, astronomical, balneological, cosmological, pharmaceutical and recipes are descriptive classifications based on illustrations, not labels supplied by the manuscript. LIMINAL uses these pages as visual and structural references. It does not claim to translate Voynichese, reconstruct historical technology or reproduce the original manuscript.

The folio references below are based on the public page catalogue and illustration descriptions in the references at the end. Use high-resolution scans to study composition, line weight, asymmetry, marginal marks and the relation between illustration and text. Draw new LIMINAL forms; do not trace a folio or present invented glyphs as authentic manuscript writing.

## 2. Folio assignments — the correct page for each function

| LIMINAL system / function | Primary folio | Visible page grammar | Firmware / musical source of truth | UI interpretation |
|---|---|---|---|---|
| HERBARIUM synthesis, phase inheritance, growth | **f3r** (herbal; compare f1v–f66v) | One dominant plant specimen, root, stem, leaves and marginal text | Active voice note, envelope, timbre, predecessor phase trace where enabled | One note becomes a specimen. Root = source event; stem = audible development; leaves = timbral detail; fading root trace = predecessor continuity. |
| ASTROLABE synthesis, LFO and beat cycles | **f71r** (astronomical / zodiac; compare f67–74) | Concentric rings, radial divisions, recurring figures and circular sequence | `voice[].lfo_ph`, shared beat phase, BPM, rhythm gate and actual phase ratios | A real phase marker moves on a ring. Recurrence and deviation are shown as angular relationships, never as an idle spinning dial. |
| BALNEA resonator, ORBIT/ECHO memory flow | **f79r** (balneological; compare f75–84) | Pools, basins, channels, junctions and conduits | Voice resonator state, FX snapshot, actual delay time, measured wet envelope history and published coupling | Sound moves through bounded basins and channels. ECHO is a remembered flow; ORBIT is a cyclic disturbance. No flow is drawn without a real route or measured signal. |
| COSMOGRAPH, world relationships and nested form | **f85v–86r** (Rosettes foldout) | One continuous six-panel drawing with nine distinct roundels joined by passages | `cosmo_nodes()`, `cosmo_passage()`, current character, actual available preset/breeding transitions; voice/phrase state where applicable | The main map of connected musical regions. A passage exists only when the firmware can actually reach that destination. The nine roundels are not nine identical buttons and must not imply nine peers or nine voices unless the data really has that cardinality. |
| Four encoder dimensions / macro relationships | **f85r2** | Central solar body, nested circles, four sectors and outward plumes | K1–K4 actual values and focus: TIMBRE/MATERIE, MOTION/LEVEN, RHYTHM/PULSE, SPACE/WERELD | Four aspects of one shared musical state, not four unrelated pages. Focus identifies the encoder currently being changed. |
| ROOT / GROW / BLOOM gesture grammar | **f86v3**, with **f3r** as botanical companion | Corner growths converging toward a central structure; edge-to-centre tension | Actual five triads and their eased depth / priority state | ROOT anchors the object, GROW extends it, BLOOM opens its fuller form. The five physical groups remain five; the 12 note keys remain notes. |
| ACTUAL / PREPARED / REMEMBERED / HYPOTHETICAL | **f86v4** (moon and ring of pods) | Central body with surrounding pods and sparse accents | Active voices; `beh_prepared()`; `glyph_read()`; a real, explicitly created alternative branch | State pods are shown only when the corresponding state exists. ACTUAL is live; PREPARED is outlined; REMEMBERED is a quiet trace; HYPOTHETICAL appears only for a real stored branch. No placeholder pods. |
| APOTHECA extraction, ingredients and synthesis recipes | **f93r** (pharmaceutical; compare f88–102) | Plant fragments, roots and vessel-like containers with short adjacent entries | Actual source/partial/transient/resonator contributions, bounded feature extraction and selected recipe parameters | A vessel contains only measured or configured ingredients. A recipe is a real parameter/primitive combination, not a fictional module list. |
| GLYPH, phrase tokens and event memory | **f113r** (recipes / text with marginal stars; compare f106v–116r) | Short text units, paragraph groupings and star/flower-like marginal markers | `glyph_read()`: completed note and gesture descriptors, interval, duration, phrase and source | Each real completed event leaves a compact mark; related events form a phrase. These are original LIMINAL glyphs, not Voynich transcription. |
| CHRONOMANCY / alternate timelines | **f85v–86r** as map; **f3r**, **f71r**, **f79r**, **f93r**, **f113r** as branch grammars | Connected roundels plus botanical, cyclic, fluid, vessel and inscription substructures | Root performance, bounded parameter-only hypotheses, prepared behaviour state and explicit player selection | ROOT/NOW remains the actual performance. ECHO/COULD HAVE BEEN and ORACLE/MAY BECOME are shown only when actual branch data exists. A proposed branch is never drawn as sounding. |
| SYNAPTIC / BLE MIDI peer relationships | **f85v–86r** | Distinct roundels connected by drawn passages | Live peer table, peer identity, direct/relayed route and actual connection state | A peer appears only while its connection is live. A line means a real direct route; a dotted path means a verified relay. Never infer a mesh from BLE availability alone. |
| Recent note marks and saved motif | **f113r** for inscription; **f3r** for growth; **f79r** for flow | Marginal stars, short units, roots and connected channels | Recent event queue, `beh_mem`, note source and onset/duration | Recent marks fade; saved motif remains quiet and recognisable. A recalled motif is memory, not a currently sounding note. |
| Four visual lenses | Combined page family, not a new folio | Same musical state read through different compositions | Shared voice, event, FX, memory and peer state | MANUSCRIPT combines the folio grammars; CONSTELLATION emphasises f85v–86r relationships; ORGANISM uses f3r/f79r growth and circulation; TERRAIN interprets real pitch/time/space as layered topography. Lens changes never change sound. |

## 3. Secondary cosmological folios

The following pages enrich COSMOGRAPH and CHRONOMANCY. They are not interchangeable with the Rosettes foldout:

- **f67v2 and f68v3:** unusual geometric / circular cosmological designs. Useful for nested cycles, concentric temporal regions and non-linear phase relationships.
- **f69r and f69v:** radial and circular structures. Useful for layered cycles, radial subdivisions and repeated temporal bands.
- **f70r1 and f70r2:** concentric circular writing and central/segmented structures. Useful for nested musical scales and a central event surrounded by related possibilities.
- **f85r2:** solar centre, four divisions and outward forms; the best folio-level reference for the four stable performance encoders.
- **f86v4 and f86v3:** quiet pods and edge-to-centre structure; useful for state distinctions and gesture depth.

Use the actual geometry as inspiration, not as evidence that the manuscript describes clocks, planets, timelines or musical theory.

## 4. FX folio grammar

The FX engine keeps the same four visual lenses. The selected FX organism changes the folio grammar, not the underlying truth:

| FX organism | Folio | Visual grammar | Data rule |
|---|---|---|---|
| ORBIT | f67–74, especially f71r | Paired rings, orbital phase, radial intersections | Phase follows the published LFO phase; radius/separation follows effective SPACE/MOTION. |
| ECHO | f79r | Pools, channels and time-spaced remembered marks | Spacing uses actual delay time; signal ink uses measured wet peak/history. Feedback parameter is not measured repeat energy. |
| GLASS | f93r | Vessel, extracted ingredient and spectral layers | Experimental / FX_LAB only until implemented and validated; draw no active ingredient that has no DSP source. |
| ASH | f113r | Faint marginal residue and star-marked event fragments | Experimental / FX_LAB only until implemented and validated; residue must come from real measured history. |

The normal selectable milestone is ORBIT + ECHO. GLASS and ASH remain proposals behind the experimental gate unless the source and build say otherwise.

## 5. Physical interaction — the manuscript must fit the actual FM-1

- The existing 12 lower keys remain note keys in every supported context.
- The 15 upper keys retain their five momentary triads. ROOT/GROW/BLOOM priority and release fallback must match the input/DSP state.
- K1–K4 retain their stable performance roles. The four-sector f85r2 reference changes their *drawing*, not their ownership.
- PRESETS, SELECT, ALGORITHM, HOME, GLO, SAVE, MASTER, octave controls and the update-mode chord retain their existing jobs.
- No touchscreen, encoder push, pressure, aftertouch, per-key velocity, RGB LED or unverified hardware output is implied.
- The unmodified TRS-MIDI connector remains input-only. USB and BLE are the supported output paths where enabled.
- Key LEDs use only verified single-colour levels and existing meanings. The manuscript may inspire the rhythm of LED feedback, but must not create new hardware capabilities.

## 6. One state model, no invented illustration

Every mark belongs to one of four classes:

1. **ACTUAL** — sounding voice, held key, real phase, live FX signal or connected peer.
2. **PREPARED** — a real candidate exposed by the Behaviour Engine; visually outlined and never shown as sounding.
3. **REMEMBERED** — a completed event, saved motif or measured FX history; visually quiet and distinct from live sound.
4. **HYPOTHETICAL** — an explicitly created, bounded alternative branch. If no branch data exists, draw none.

Specific source contracts:
- `voice[].stage`, `note`, `env`, `dim[]`, `lfo_ph`, `gate_g` are the live voice facts.
- `beh_prepared()` is the source for a prepared behaviour proposal.
- `glyph_read()` is the source for completed note and gesture descriptors.
- `cosmo_nodes()` and `cosmo_passage()` are the source for real world-map nodes and passages.
- `fx_snapshot()` and measured `fx_env[]` history are the source for FX parameters and measured wet activity.
- A UI cache may retain the last coherent snapshot, but must never imply that stale data is newly measured.

The renderer reads shared state; it does not create musical state, alter DSP, select a branch or send MIDI. Audio never waits for UI. All drawing remains bounded, fixed-memory and reduced under CPU pressure.

## 7. Implementation order and acceptance

**Current source alignment:** `firmware/src/ui.c` now names the MANUSCRIPT folio from the selected character's `acoustic` grammar and emphasizes the matching visual family (HERBARIUM, GLYPH, BALNEA, ASTROLABE/COSMOGRAPH or APOTHECA). This is an initial emphasis pass; the full folio-specific compositions, live Rosettes topology and screenshot assertions remain open until implemented and tested.

### Pass 1 — Folio-correct identity
- Add the folio atlas as the shared reference for all agents.
- Make the MANUSCRIPT title and highlighted motif follow the selected acoustic grammar: f3r, f71r, f79r, f85v–86r, f93r or f113r.
- Keep secondary page motifs quiet, so the active grammar reads first without erasing the wider codex.

### Pass 2 — Correct live data
- Use the existing source APIs above; remove seed-only marks if they are mistaken for live musical events.
- Use f85v–86r for actual selectable world/peer topology, not decorative nine-button navigation.
- Distinguish ACTUAL, PREPARED, REMEMBERED and HYPOTHETICAL by state and shape, not colour alone.

### Pass 3 — All four lenses and FX
- Map the same folio/data grammar into CONSTELLATION, ORGANISM and TERRAIN without changing sound.
- Use f71r for ORBIT and f79r for ECHO across the four lenses.
- Keep GLASS/ASH hidden until their implementation and telemetry are real.

### Pass 4 — physical controls, LEDs and memory
- Confirm encoder focus, triad priority/release, note-key integrity, octave state, LED meanings and MIDI routing.
- Add screenshot coverage for silence, one voice, chord, release tails, prepared behaviour, remembered motif, live peer and FX open.
- Compare host tests, firmware build, UI draw cost and hardware validation separately.

A pass is complete only when firmware, tests and documentation agree. A research map is not proof of implementation, and a passing host test is not FM-1 hardware validation.

## 8. Play-model interface contract

The five playable keyboard models each have a distinct full-screen, source-driven Voynich composition. See [LIMINAL Play-model Folio UI](LIMINAL_PLAY_MODEL_FOLIO_UI.md) for the model-to-folio mapping, shared encoder grammar, safe state contract and acceptance tests. The folio atlas remains the source of truth for page selection; the play-model document defines how those pages become a practical FM-1 interface.

## 9. Primary references

- [The Voynich Manuscript — folio index and section overview](https://thevoynich.org/manuscript)
- [René Zandbergen — illustration descriptions](https://voynich.nu/illustr.html)
- [René Zandbergen — Quire 14 / Rosettes foldout](https://voynich.nu/q14/index.html)
- [VoynichLabs — complete page-by-page manuscript](https://voynichlabs.org/voynich-manuscript/book)
- [VoynichLabs — f85v–86r foldout viewer](https://voynichlabs.org/voynich-manuscript/book/f85v-86r)
- [IVTFF format description — foldout page structure](https://voynich.nu/software/ivtt/IVTFF_format.pdf)

