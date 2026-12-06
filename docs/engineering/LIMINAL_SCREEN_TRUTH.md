# LIMINAL — What the screen may draw, and from where

> Shared folio source of truth: [LIMINAL — Voynich Folio Atlas](../architecture/LIMINAL_VOYNICH_FOLIO_ATLAS.md).

**Answers:** `docs/architecture/LIMINAL_LIVING_MANUSCRIPT_EXPERIENCE.md` §2 (ACTUAL / PREPARED / REMEMBERED /
HYPOTHETICAL), §10 passes 2 and 5, §12 acceptance. **For:** the UI agent (and any lens).
**Rule:** draw a mark only from a source in this table; if a mark has no source, it is not drawn. All reads are in
the main loop (ui.c), never in the audio interrupt.

## The four kinds of state, and their sources

| Kind | What | Source (read how) | Notes |
|---|---|---|---|
| ACTUAL | the voices sounding | `voice[k]`: `stage` (≠ ST_OFF), `note`, `env` (0..ENV_ONE), `dim[ND]` (0..127 per dimension), `lfo_ph` (its modulation phase: ASTROLABE's orbit), `gate_g` (RHYTHM's gate) | a byte-level snapshot per frame is fine (as the lenses do now) |
| ACTUAL | PHASE ARCHAEOLOGY's trace | `voice[k].arch_from` (the predecessor's note, 0xFF none), `voice[k].arch_amt` (Q15, falls to 0) | the ROOT → branch line; gone when 0 |
| ACTUAL | the Morphic field | `morphic_depth[5]` (live depth per triad), `fm1_in.notes` (keys down), `kiem_state` (KIEM seed) | FX layer open: `fx_gesture[5]` instead |
| ACTUAL | the effects | `fx_snapshot()` (fx.h): organism, values used, delay, LFO phase, **measured** `wet_peak`; trail `fx_env[]` | measured vs parameter: see fx.h |
| ACTUAL | the world sounding | `cosmo_nodes()` (cosmo.h): `COSMO_CURRENT` | |
| PREPARED | the instrument's next proposal (ECOSYSTEM) | `beh_prepared(&p)` (behave.c): what (REPEAT … REST), in how many ms, the motif's size; 0 when none | a candidate until it plays; it disappears when the player plays |
| PREPARED | the reachable worlds | `cosmo_passage(cur, k)` (cosmo.h): by PRESETS (one turn) or by breeding (parent → HYBRID) | further worlds are only AVAILABLE: quieter, not candidates |
| REMEMBERED | finished notes and gestures | `glyph_read()` (glyph.h): interval, length, phrase, source | never as sounding |
| REMEMBERED | the saved motif | `beh_mem` (`n`, `note[]`, `at[]`, `len[]`): what one note + a beat of silence calls up in ECOSYSTEM; SAVE keeps it | |
| REMEMBERED | HYBRID's lineage | `hyb_pair[2]` (breed.c), `hyb_name()` | |
| HYPOTHETICAL | — | **none exists yet** | no engine computes alternatives; draw no hypothetical branch until one does (CHRONOMANCY is a proposal) |

## The acceptance list (§12) against these sources

1. Play without leaving the folio — the keys always play (keys.c); nothing to draw.
2. Truthful encoder meaning — `sys.lvl[]`, `fx_lvl[]` / `fx_snapshot()` values (what the DSP uses), `fx_layer`.
3. A note's growth = its sound — `voice[].env`, `dim[]`, `arch_*`.
4. ASTROLABE motion = real phase — `voice[].lfo_ph` (and in the ASTROLABE grammar the ratio orbit follows it).
5. BALNEA channels = real memory — `fx_env[]` (measured), `fx_snapshot().delay_ms10`, `fb_q7`.
6. COSMOGRAPH passages = real transitions — `cosmo_passage()`.
7. GLYPH marks = real events — `glyph_read()`.
8. Prepared never as sounding — `beh_prepared()` is the only PREPARED musical state; draw it open/dashed.
9. Switching lens does not change the sound — tested (lenses only read).
10. Stable at full polyphony and one core — the two-core tests; DIAG on the FM-1.
11. CPU pressure simplifies visuals first — `synth_pressure` ≥ 1: drop decoration (the canvas marks already do).
12. Basic controls understandable without the manuscript — the control strip (UI agent).

**Not verified:** anything on the FM-1. **Changed for the UI agent:** `cosmo.h` / `cosmo.c` (new, included before
`ui.c`), `beh_prepared()` in behave.c. **Needed from the UI agent:** the COSMOGRAPH map and PREPARED marks from these
sources only; report any mark that needs a source not in this table, and I will add it or say what it costs.
