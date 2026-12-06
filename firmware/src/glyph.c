/* SPDX-License-Identifier: GPL-3.0-only */
/* glyph.c: GLYPH musical memory, the audio side (see glyph.h). Included by events.c after the event layer. Fixed
 * state (~1 KB), no allocation; a sequence count makes the main loop's copy coherent. */
#include "glyph.h"
static glyph_ev_t glyph_ring[GLYPH_N];
static volatile uint32_t glyph_w, glyph_seq;     /* (seq odd while a descriptor is written) */
static struct {                                  /* a sounding note, as it began */
    uint16_t start;
    int8_t iv;
    uint8_t phrase, vel, src, on;
} glyph_n[128];
static uint8_t glyph_phrase, glyph_last_note = 0xFFu, glyph_sounding;
static uint32_t glyph_quiet_since;               /* when the last sounding note ended (ms) */
static uint16_t glyph_g_start[5];
static uint8_t glyph_g_max[5];

static void glyph_push(const glyph_ev_t *e)      /* audio side */
{
    glyph_seq++;
    RING_PUBLISH();
    glyph_ring[glyph_w % GLYPH_N] = *e;
    RING_PUBLISH();
    glyph_w++;
    glyph_seq++;
}

static void glyph_note_on(uint32_t note, uint32_t vel, uint32_t src)
{
    uint32_t now = fm1_ms, beat = 60000u / (sys.bpm ? sys.bpm : 120u);
    note &= 127u;
    if (glyph_n[note].on)
        return;                                  /* (already sounding: one descriptor for it) */
    if (!glyph_sounding && (glyph_last_note == 0xFFu || now - glyph_quiet_since > beat)) {
        glyph_phrase++;                          /* (a beat of silence: a new phrase) */
        glyph_last_note = 0xFFu;
    }
    glyph_n[note].on = 1;
    glyph_n[note].start = (uint16_t)now;
    glyph_n[note].iv = (int8_t)(glyph_last_note == 0xFFu ? 0 : clamp((int32_t)note - glyph_last_note, -127, 127));
    glyph_n[note].phrase = glyph_phrase;
    glyph_n[note].vel = (uint8_t)(vel & 127u);
    glyph_n[note].src = (uint8_t)src;
    glyph_last_note = (uint8_t)note;
    glyph_sounding++;
}

static void glyph_note_off(uint32_t note)
{
    glyph_ev_t e;
    note &= 127u;
    if (!glyph_n[note].on)
        return;
    glyph_n[note].on = 0;
    e.kind = GLYPH_NOTE;
    e.a = (uint8_t)note;
    e.b = glyph_n[note].vel;
    e.src = glyph_n[note].src;
    e.start_ms = glyph_n[note].start;
    e.dur_ms = (uint16_t)((uint16_t)fm1_ms - glyph_n[note].start);
    e.interval = glyph_n[note].iv;
    e.phrase = glyph_n[note].phrase;
    e.pad = 0;
    glyph_push(&e);
    if (glyph_sounding && !--glyph_sounding)
        glyph_quiet_since = fm1_ms;
}

static void glyph_all_off(void)                  /* (ended by ALL OFF / panic: no descriptors, a new phrase next) */
{
    uint32_t k;
    for (k = 0; k < 128u; k++)
        glyph_n[k].on = 0;
    glyph_sounding = 0;
    glyph_last_note = 0xFFu;
    glyph_quiet_since = fm1_ms - 600000u;
}

static void glyph_gesture(uint32_t g, uint32_t depth)   /* a triad's live depth changed (models.c) */
{
    if (g >= 5u)
        return;
    if (depth && !glyph_g_max[g]) {
        glyph_g_start[g] = (uint16_t)fm1_ms;
        glyph_g_max[g] = (uint8_t)depth;
    } else if (depth > glyph_g_max[g]) {
        glyph_g_max[g] = (uint8_t)depth;
    } else if (!depth && glyph_g_max[g]) {
        glyph_ev_t e;
        e.kind = GLYPH_GESTURE;
        e.a = (uint8_t)g;
        e.b = glyph_g_max[g];
        e.src = SRC_KEY;
        e.start_ms = glyph_g_start[g];
        e.dur_ms = (uint16_t)((uint16_t)fm1_ms - glyph_g_start[g]);
        e.interval = 0;
        e.phrase = glyph_phrase;
        e.pad = 0;
        glyph_push(&e);
        glyph_g_max[g] = 0;
    }
}

int glyph_read(glyph_ev_t *out, uint32_t max)   /* main loop: the newest first */
{
    uint32_t t, k, w, s, n;
    for (t = 0; t < 4u; t++) {
        s = glyph_seq;
        RING_PUBLISH();
        w = glyph_w;
        n = w < GLYPH_N ? w : GLYPH_N;
        n = n < max ? n : max;
        for (k = 0; k < n; k++)
            out[k] = glyph_ring[(w - 1u - k) % GLYPH_N];
        RING_PUBLISH();
        if (!(s & 1u) && s == glyph_seq)
            return (int)n;
    }
    return 0;
}
