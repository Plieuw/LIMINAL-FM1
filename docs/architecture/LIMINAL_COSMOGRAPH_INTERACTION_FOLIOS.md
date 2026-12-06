# LIMINAL — Cosmograph Folio: reference pages and interaction grammar

> Shared folio source of truth: [LIMINAL — Voynich Folio Atlas](LIMINAL_VOYNICH_FOLIO_ATLAS.md).

Status: implementation brief for the next UI slice  
Target: FM-1 240×240 display, existing physical controls only  
Visual world: MANUSCRIPT, reinterpreted through Voynich cosmological folios

## Creative rule

The player should recognize enough of the page to begin interacting, then discover that its relationships have more than one musical reading. The drawing is not a literal control panel and is not a decoded map. It is an original LIMINAL instrument page inspired by the manuscript's visual grammar.

**Recognizable at first glance; reinterpretable the longer you stay.**

Keep physical actions legible and feedback truthful. Do not label every visual element with a fixed parameter name. Do not make up Voynich translations or copy generated glyphs as authentic manuscript writing.

## Primary folios to study

### 1. f85v–86r, the Rosettes foldout — primary composition

This is the strongest layout reference. The original is a single drawing spanning a six-panel foldout: one large central roundel, eight smaller surrounding roundels in a 3×3 arrangement, and pathways / partial tubes / plumes joining them. The circles have distinct internal designs and perimeter writing. It is not a simple nine-button grid.

LIMINAL translation:
- Centre = the present, audible instrument state (the ROOT / NOW world).
- Eight outer roundels = eight voice places / musical relations, populated only from actual voice telemetry.
- Paths = relationships that are active in the current sound or phrase; do not animate a path merely for decoration.
- The circular perimeter becomes a slow, readable orbit / recurrence grammar.
- The corner emblems become quiet folio marks, not controls.

### 2. f85r2 — nested circles, four sectors, corner plumes

Use this page for the secondary interaction reading: a central solar core, concentric barriers, four radial sectors, and four outward plumes. This is a useful model for four encoder dimensions and for the feeling that a simple centre contains multiple readings.

LIMINAL translation:
- K1 MATERIE, K2 LEVEN, K3 PULSE, K4 WERELD remain stable physical roles.
- Their visual emphasis can move around the same radial structure as the player turns them.
- Do not turn the four sectors into four unrelated screens. They are four aspects of one state.

### 3. f86v4 — moon, ring of pods and small blue accents

Use as a reference for quiet state marking: a central body surrounded by small pods, only a few of which are accented. This is ideal for ACTUAL / PREPARED / REMEMBERED / HYPOTHETICAL distinctions without adding a legend-heavy dashboard.

LIMINAL translation:
- ACTUAL: bright, directly tied to current voice / DSP state.
- PREPARED: restrained outline or waiting mark, only when a real prepared action exists.
- REMEMBERED: dim, persistent trace from stored phrase or measured FX history.
- HYPOTHETICAL: distinct but faint, only when an actual branch/preview exists.
- Never show a state class when its underlying data does not exist.

### 4. f86v3 — corner growths and central T-O-like structure

Use its corner-to-centre tension for the page's directional grammar: things emerge from the edges and meet at a shared centre. The T-O-like mark is a historical visual feature, not a decoded world map.

LIMINAL translation:
- Gesture triads ROOT / GROW / BLOOM can be represented as three degrees of unfolding at the edge of a relation.
- Five physical triads remain five groups; do not invent extra switches.
- The 12 lower keys remain the only note keys.

### 5. f71r and the astronomical folios f67–74 — orbital subgrammar

Use concentric rings, radial divisions, recurring arcs and zodiac-like segmentation as the time / phase vocabulary, not as a literal astrological feature. f71r is a secondary reference for a more orderly radial dial when a player needs a stable orientation.

LIMINAL translation:
- TIME is recurrence, phase, pulse and memory age.
- A ring can show cycle position; a marked deviation can show a changed phrase or phase.
- Never make a ring spin just to look alive: its motion must correspond to phase or another real signal.

## FM-1 screen composition

The screen is 240×240. Preserve the existing layout regions and all controls:
- Header / upper folio: y=0–115.
- Live visual field: y=116–183 (78 px).
- Physical keyboard register: y=184–211.
- Control / gesture footer: y=212–239.

### Main MANUSCRIPT live field (78 px high)

Build a compact nine-rosette composition inspired by f85v–86r:
- Centre roundel around (120, 39), with radius about 8–10 px.
- Eight outer roundels on an elliptical orbit around the centre, radius about 25–30 px; keep all marks inside x=5..235 and y=3..75.
- Draw pathways before roundels so the nodes sit above their connections.
- Each outer place maps deterministically to a voice slot. Inactive slots remain faint; active slots gain measured envelope-dependent emphasis.
- The centre represents the aggregate present: active voice count / mean pitch / current phrase anchor, using only existing telemetry.
- Use small internal differences (rings, spokes, seed marks) to make the roundels feel like distinct worlds, not identical UI buttons.
- Current note marks and remembered motif remain overlays, but must not obscure the roundel topology.
- When FX is open, preserve the existing FX margin and truthful overlay; do not draw under or over the reserved FX area in a way that hides it.

### Upper folio interaction field

The upper folio should read like f85r2's nested cosmological plate:
- Keep the species / mode / play-model identity visible.
- Keep K1–K4 role names and live values explicit enough to operate without a manual.
- Treat the four encoder dimensions as four sectors or outward plumes from a shared centre, not four conventional cards.
- Coupling lines should feel like manuscript pathways, but only draw links supported by the actual character coupling matrix.
- The player should be able to infer which dimension they are affecting from the active focus mark; do not rely on colour alone.

### Physical control grammar

No new hardware assumptions:
- K1 MATERIE / TIMBRE
- K2 LEVEN / MOTION
- K3 PULSE / RHYTHM / TIME
- K4 WERELD / SPACE
- Five existing momentary gesture triads: MATERIE, LEVEN, PULSE, WERELD, VERBINDING.
- ROOT / GROW / BLOOM remain momentary depths, with BLOOM > GROW > ROOT priority.
- 12 lower keys remain note keys in every view.
- No touchscreen, encoder push, pressure, aftertouch, RGB LED or per-key velocity assumptions.

The visual grammar may invite interpretation, but each physical control keeps a stable role. Switching visual lens must never change sound or preset.

## First implementation slice

1. Rework the MANUSCRIPT lower live field into the nine-rosette network, using only current voice and phrase telemetry.
2. Keep the existing acoustic signature / upper folio identity and K1–K4 feedback truthful.
3. Add deterministic host screenshot coverage for:
   - silence (all nine places quiet);
   - one active voice;
   - a spread chord / several active voices;
   - release tails;
   - remembered motif;
   - FX open (reserved overlay still visible).
4. Compare the four states ACTUAL / PREPARED / REMEMBERED / HYPOTHETICAL against real data availability. Do not render PREPARED or HYPOTHETICAL until a real source exists.
5. Check the image at native 240×240, not only a scaled emulator screenshot.

## Acceptance test

A new player should see a central world and connected places, understand where to start, and be able to play immediately. After exploring, the same page should support a richer interpretation without changing the physical control contract. Every bright mark and moving relation must have a real source in instrument state.

## Reference material

- René Zandbergen, Quire 14 / f85v–86r foldout description: https://voynich.nu/q14/index.html
- Voynich Lab cosmological section: https://voynichlab.com/en/section/cosmological.html
- VoynichLabs, f85v–86r foldout viewer: https://voynichlabs.org/voynich-manuscript/book/f85v-86r
- Voynich MS illustration taxonomy and cosmological folios: https://voynich.nu/illustr.html
- Voynich astronomical folio index (f67–74): https://voynichlabs.org/voynich-manuscript/book

The manuscript is undeciphered. These are structural and visual references, not claims about its meaning.
