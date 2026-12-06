/* SPDX-License-Identifier: GPL-3.0-only */
/* glyph.h: GLYPH musical memory, the screen's view (docs/architecture/LIMINAL_LIVING_MANUSCRIPT_EXPERIENCE.md, pass 3).
 * Written by the audio side (events.c, models.c), read by the main loop (ui.c) only through glyph_read().
 *
 * One descriptor per finished event, written when it ENDS (so its length is known):
 *   GLYPH_NOTE     a note that sounded: its note, velocity, source (SRC_KEY .. SRC_ECHO, events.c), when it began
 *                  (fm1_ms, low 16 bits), how long it lasted (ms, at most 65535), the interval from the note that began
 *                  before it (semitones, -127..127; 0 for the first of a phrase) and its phrase number
 *   GLYPH_GESTURE  a Morphic triad held: the group (0 MATERIE .. 4 VERBINDING), the deepest depth reached (1..3),
 *                  when and how long; interval 0
 * A phrase ends after a beat of silence (no note sounding): the next note starts phrase + 1 (it wraps at 256).
 * Ownership and timing: the audio interrupt writes; nothing is stored in flash; the ring keeps the last GLYPH_N (32)
 * and drops the oldest. ALL OFF and a panic end the sounding notes without a descriptor (they did not end by
 * themselves) and start a new phrase. These are REMEMBERED events: never draw them as sounding. */
#ifndef LIMINAL_GLYPH_H
#define LIMINAL_GLYPH_H
#include <stdint.h>
enum { GLYPH_NOTE = 1, GLYPH_GESTURE = 2 };
typedef struct {
    uint8_t kind, a, b, src;                     /* NOTE: note, velocity, source; GESTURE: group, depth, 0 */
    uint16_t start_ms, dur_ms;
    int8_t interval;
    uint8_t phrase;
    uint16_t pad;
} glyph_ev_t;
#define GLYPH_N 32u
/* main loop: up to max of the newest descriptors into out[], newest first; returns how many (0..max) */
int glyph_read(glyph_ev_t *out, uint32_t max);
#endif
