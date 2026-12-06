# LIMINAL — Living Manuscript: DSP / input answer (passes 3 and 4)

**Answers:** `docs/architecture/LIMINAL_LIVING_MANUSCRIPT_EXPERIENCE.md` §10 pass 3 (GLYPH musical memory, the
input/DSP side) and pass 4 (PHASE ARCHAEOLOGY, the first new sonic specimen).
**Status:** host-tested (all tests, ASan/UBSan, ThreadSanitizer); **not run on an FM-1**. Drawing is the UI agent's.

## 1. GLYPH memory — `firmware/src/glyph.h` (contract), `glyph.c` (audio side)

- **Descriptor** (`glyph_ev_t`, 12 bytes): `kind` NOTE / GESTURE; NOTE: `a` note, `b` velocity, `src` (SRC_KEY,
  USB, TRS, BLE, NET, ECHO); GESTURE: `a` group (0 MATERIE … 4 VERBINDING), `b` deepest depth (1..3);
  `start_ms` (fm1_ms, 16 bits), `dur_ms`, `interval` (semitones from the note begun before, 0 at a phrase's start),
  `phrase` (wraps at 256).
- **Ownership / timing:** written in the audio interrupt when the event **ends** (its length is then known): a note
  when the last hold of it ends (events.c), a gesture when its triad is let go (models.c, outside the FX layer).
  Read only by `glyph_read(out, max)` in the main loop: the newest first, coherent (sequence count).
- **Overflow:** a ring of 32; the oldest go. **Phrases:** a new phrase after a beat of silence (no note sounding).
- **Reset / ALL OFF / panic:** sounding notes end **without** a descriptor (they did not end musically) and the next
  note starts a phrase. Nothing is saved; this is separate from the Behaviour Engine's saved motif (`beh_mem`).
- **Truth:** these are REMEMBERED events. Sounding notes are in `voice[]` / `ev_held[]`; never draw a descriptor as
  sounding. Repeat a remembered motif only through an existing control (none is assigned for this yet).

## 2. PHASE ARCHAEOLOGY — `synth.c`

- **What:** a new note inherits a fading trace of the note before it: the predecessor's modulator phase carries on
  in the new voice's modulator as a second component at the predecessor's frequency, fading (~0.2 s to a third,
  gone in ~1 s). The played note stays the reference; only its modulation is coloured.
- **Where:** compile flag `PHASE_ARCH` (default 1) and only in the HERBARIUM acoustic grammar (ORGANISM, the
  HERBARIUM species, a HYBRID that inherits it). Every other grammar sounds exactly as before (tested).
- **Gestures:** MATERIE's triad at the new note's start: none 0.2, ROOT 0.35, GROW 0.5 of the modulator; BLOOM 0.7
  and *transformed*: the predecessor a fifth up.
- **For the screen (truthful, per voice in `voice[]`):** `arch_from` (the predecessor's note, 0xFF none) and
  `arch_amt` (the trace's depth now, Q15, falling to 0): a ROOT → branch line from `arch_from` to the voice, its
  weight `arch_amt`, gone when it is 0.
- **Cost:** one more sine a sample in a voice while its trace lasts (at most ~1 s after each note); 13 bytes a voice.
  Two cores bit for bit (each voice's state is its own). To measure on the FM-1: HALF MAX with 8 voices in ORGANISM
  played legato.
- **Not done (pass 4's list):** an aliasing and click comparison by ear on the device; the "alternate outcome
  PREPARED" part — nothing is prepared or hypothetical yet, so the UI must not draw branches beyond `arch_from`.

## 3. What I need / changed / could not verify

- **Need from the UI agent:** GLYPH marks from `glyph_read` (REMEMBERED style), and the ROOT → branch line from
  `arch_from` / `arch_amt` in MANUSCRIPT (and the ORGANISM lens), nothing invented between them.
- **Changed for others:** `events.c` includes `glyph.c`; `models.c` calls `glyph_gesture`; `synth.c` has three new
  voice fields and resets them in `synth_kill`.
- **Not verified:** anything on the FM-1; the sound of the trace by ear.
