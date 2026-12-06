# LIMINAL — Morphic Keyboard Split: One Octave + Living Control Field

**Branch:** `ui/voynich-codex`  
**Status:** interaction specification; implementation must follow the staged acceptance checks below.  
**Decision:** the 27 physical keys become a 12-key chromatic instrument plus a 15-key organic parameter field.

## 1. The new instrument

The keyboard is no longer treated as 27 consecutive note keys.

- **Keys 0–11 — PITCH / one octave.** These are the only local physical keys that start pitched notes. OCT− / OCT+ transpose this octave as they do today. The player gets a stable, familiar one-octave musical home.
- **Keys 12–26 — MORPHIC FIELD / 15 parameter keys.** These do not start notes. They shape the sound and the relationships around the notes being played.
- The physical keyboard remains the primary surface. The display explains the field; it does not replace it with touch controls.

The one-octave range is chromatic and follows the existing base-note convention: `KEY_BASE_NOTE + 12 * sys.octave` through the next eleven semitones. Do not silently reinterpret octave shift or the HOME + OCT−/OCT+ five-second update gesture.

## 2. Five living parameter roots

The 15-key field is five adjacent triads. Each triad is one existing musical dimension, with three discrete *gesture depths*:

| Physical keys | Root | Existing parameter | Gesture depths |
|---|---|---|---|
| 12–14 | MATERIE | TIMBRE | ROOT / GROW / BLOOM |
| 15–17 | LEVEN | MOTION | ROOT / GROW / BLOOM |
| 18–20 | PULSE | RHYTHM | ROOT / GROW / BLOOM |
| 21–23 | WERELD | SPACE | ROOT / GROW / BLOOM |
| 24–26 | VERBINDING | Morphic Coupling | ROOT / GROW / BLOOM |

The labels describe the musical dimensions, not extra hardware. The existing KNOB 1–4 remain the continuous base-value controls for TIMBRE, MOTION, RHYTHM and SPACE. ALGORITHM with HOME held remains the established coupling-strength control.

## 3. Gesture behaviour

The field is a **momentary modulation layer**, not a second preset system.

- Key-down activates the chosen root at its chosen depth.
- Key-up releases that influence and returns smoothly toward the current encoder-defined base value.
- The base values in `sys.lvl[]` and `sys.coupling` are not overwritten by a momentary gesture.
- Several different roots may be held together: this creates a composite morph.
- Within one root, the strongest currently held depth wins (BLOOM over GROW over ROOT); releasing it reveals the next still-held depth, if any.
- Use bounded, smoothed modulation. Never jump a parameter abruptly or perform expensive work in the audio interrupt.
- A control key never emits a MIDI note, never enters the Behaviour Engine's note motif, and never becomes a TOTEM object.
- SAVE continues to save the base character/settings and the existing musical memory. It must not accidentally save a key that is merely being held as a temporary modulation.

This uses only the FM-1's real key-down/key-up events. There is no velocity, pressure, aftertouch, touch sensing or inferred gesture speed.

## 4. How the five play models fit

The first octave remains the note-playing surface in every model. The five existing models continue to change the musical meaning of those twelve pitch keys:

- KEYS: direct chromatic notes.
- ORBIT: fifth-cycle mapping, folded into the octave.
- MYCELIUM: note events can grow their documented delayed branches.
- FLUX: one continuous voice glides between held pitch keys.
- TOTEM: pitch keys create and remove persistent note objects.

The 15 parameter keys are model-independent in their *parameter identity*. The active model and character may influence how a modulation is expressed musically, but must not change which root a physical key controls. This preserves muscle memory and makes the instrument learnable.

## 5. LED and visual language

- The twelve pitch keys are drawn as one clear octave, with the current octave label and real held-note state.
- The fifteen control keys are drawn as five organic roots, each with three nodes: ROOT, GROW, BLOOM.
- A lit control-key LED means that exact modulation depth is active; it must not be confused with a sounding note.
- The display should show the resulting parameter movement as a living change in the current world grammar (growth, current, orbit, density, spatial bloom), not as a fake virtual knob.
- The same physical mapping is legible in CONSTELLATION, ORGANISM, TERRAIN and MANUSCRIPT. MANUSCRIPT may give the richest botanical/codex rendering.
- Keep the 12-note octave visually distinct from the 15-key field. Do not continue drawing all 27 keys as one 27-note register.

## 6. Implementation boundaries and migration

This is a real interaction change, not a graphics-only relabel.

1. Refactor `models.c` so only physical keys 0–11 enter the five note play models.
2. Add a bounded control-key event path for keys 12–26, preserving key-down/up semantics and keeping it separate from note events, MIDI note bookkeeping, MYCELIUM scheduling and TOTEM state.
3. Define smoothed runtime modulation values consumed by the existing parameter/zone system. Keep base settings separate from momentary offsets.
4. Ensure USB/TRS/BLE/SYNAPTIC MIDI notes are unaffected: external MIDI remains a full MIDI note stream and is not restricted to the local one-octave keybed.
5. Update key LEDs and the shared keyboard folio to distinguish pitch from parameter roots.
6. Test overlapping roots, depth priority, release/fallback, model changes while held, octave changes, SAVE while held, MIDI input, all-off, and the update-mode chord.
7. Only then update the player-facing quick-start and claim the new split is implemented.

No new hardware, no unassigned-button functions, no encoder push events, no note velocity/aftertouch assumptions. Audio remains the priority; control modulation must be bounded and must not block or allocate in the audio path.

## 7. Source audit that motivated the split

The current branch has 27 physical key events and the five play models currently interpret the full key range as notes. `events.c` already contains a legacy `LAYOUT_SPLIT` DNA pattern, but every key still carries `ZONE_PITCH`; it is not the requested 12-note / 15-control architecture. Therefore the new split must be implemented in the actual event/model path, not merely painted in the UI.

Relevant source: `firmware/src/keys.c`, `firmware/src/models.c`, `firmware/src/events.c`, `firmware/src/ui.c`, `firmware/src/synth.c`, and `firmware/src/panel.c`.
