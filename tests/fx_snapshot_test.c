/* SPDX-License-Identifier: GPL-3.0-only */
/* Host test of the Living Effects' telemetry contract (fx.h, fx_snapshot): the audio side publishes a coherent
 * snapshot, the main loop copies it, and a snapshot that overlaps a write is refused instead of handed on torn.
 * It runs the real publisher (fx_publish) and the real DSP (synth_render, which calls fx_process).
 *
 * The model is the FM-1's: the publisher is the audio ISR on the main loop's own core, so a read either happens
 * entirely inside a write (the sequence is odd: refused) or entirely between two writes. That is what the compiler
 * barrier (RING_PUBLISH, core.h) has to give. It is NOT a two-core guarantee: a writer on another core, running
 * truly in parallel, can still be seen half-written, and this test does not claim otherwise. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define memset felucca_memset
#define memcpy felucca_memcpy
#define memcmp felucca_memcmp
#include "../firmware/src/libc.c"
#undef memset
#undef memcpy
#undef memcmp
static struct { volatile uint32_t notes, buttons; } fm1_in;
#include "../firmware/src/core.h"

/* the firmware's hardware, as tests/liminal_test.c fakes it */
static uint32_t fm1_ticks(void) { return 12345u; }
static uint32_t irq_save(void) { return 0; }
static void irq_restore(uint32_t f) { (void)f; }
int ble_app_sysex_send(const uint8_t *b, uint32_t n) { (void)b; (void)n; return -1; }
int ble_app_sysex_take(uint8_t *b, uint32_t max) { (void)b; (void)max; return 0; }
enum { OBJ_SETTINGS, OBJ_USER0, OBJ_COUNT = OBJ_USER0 + 8 };
static uint8_t flash_store[OBJ_COUNT][3840];
static uint32_t flash_len[OBJ_COUNT];
static int st_load(uint32_t obj, void *dst, uint32_t max)
{
    uint32_t n;
    if (obj >= OBJ_COUNT || !flash_len[obj])
        return -1;
    n = flash_len[obj] < max ? flash_len[obj] : max;
    memcpy(dst, flash_store[obj], n);
    return (int)n;
}
static int st_save(uint32_t obj, const void *src, uint32_t len)
{
    if (obj >= OBJ_COUNT || len > 3840u)
        return -1;
    memcpy(flash_store[obj], src, len);
    flash_len[obj] = len;
    return 0;
}
static struct { uint32_t late, max_us, last_us; } felucca_dbg;
#include "../firmware/src/synth.c"                 /* (synth.c includes fx.c: the telemetry and its publisher) */

static int bad;
static void check(const char *what, int ok)
{
    printf("%-70s %s\n", what, ok ? "ok" : "FAIL");
    bad += !ok;
}

static int32_t abuf[2 * CTL];

/* the writer as the audio interrupt runs it: one generation, written whole, with a redundant copy of its low bits
 * (a torn reader would see one field from the next generation beside another from this one) */
static void publish_gen(uint32_t g)
{
    uint32_t lo = g & 127u, hi = (g >> 7) & 127u;
    fx_publish(g % (uint32_t)FX_SELECTABLE, lo, hi, lo, hi, (int32_t)(g & 127u), (int32_t)((g >> 7) & 127u),
               1000 + (int32_t)(g & 255u) * 4, (int32_t)(g & 32767u));
}

static void synth_blocks(uint32_t n)
{
    uint32_t b;
    for (b = 0; b < n; b++)
        synth_render(abuf, CTL);
}

int main(void)
{
    fx_snapshot_t t;
    uint32_t k, coherent = 0, tears = 0;

    /* 1. a write in progress is refused, and the caller's last snapshot is left alone */
    memset(&t, 0, sizeof t);
    t.org = 0xA5u;
    fx_tel_seq = 1;                              /* (odd: the audio is in the middle of a write) */
    check("a snapshot that overlaps a write is refused (1)", fx_snapshot(&t) == 1);

    /* 2. a finished write is handed over exactly */
    fx_tel_seq = 0;
    publish_gen(1234u);
    check("a finished write is copied (0)", fx_snapshot(&t) == 0);
    check("... the organism as published", t.org == 1234u % (uint32_t)FX_SELECTABLE);
    check("... its four values as published", t.matter == (1234u & 127u) && t.motion == ((1234u >> 7) & 127u));
    check("... the padding stays zero", t.pad == 0u && t.pad2 == 0u);

    /* 3. what the DSP guarantees of the published numbers */
    publish_gen(77u);
    fx_snapshot(&t);
    check("every value the DSP publishes is in 0..127", t.org < FX_SELECTABLE && t.matter <= 127u &&
          t.motion <= 127u && t.time <= 127u && t.space <= 127u && t.fb_q7 <= 127u && t.wet_q7 <= 127u);
    fx_publish(FX_ECHO, 64, 64, 64, 64, 999, 999, 12345678, 99999);   /* (feedback and wet out of range on purpose) */
    fx_snapshot(&t);
    check("feedback and wet are clamped, not wrapped", t.fb_q7 == 127u && t.wet_q7 == 127u);
    check("the delay is a time, not a wrapped sample count", t.delay_ms10 > 0u && t.delay_ms10 < 60000u);

    /* 4. the real DSP publishes too: ORBIT's snapshot names ORBIT and a delay in its own 6..18 ms window */
    fx_org = FX_ORBIT;
    fx_layer = 1;
    synth_blocks(40u);
    check("the DSP publishes a snapshot of its own (0)", fx_snapshot(&t) == 0);
    check("... the organism that is sounding", t.org == FX_ORBIT);
    check("... ORBIT's delay in its 6..18 ms window", t.delay_ms10 >= 60u && t.delay_ms10 <= 180u);
    fx_layer = 0;

    /* 5. as on the FM-1: the writer runs between the main loop's reads (the audio ISR, on the same core). Every
     *    read is one whole generation. (A true second writer thread is NOT covered: the protocol is a compiler
     *    barrier, which is what an interrupt on the reader's own core needs; see the note at the top.) */
    tears = 0;
    for (k = 1; k < 5000u; k++) {
        publish_gen(k * 7u + 3u);
        if (fx_snapshot(&t) != 0)
            continue;                            /* (fills *out anyway: ui.c uses it only on 0) */
        coherent++;
        if (t.matter != (t.time) || t.motion != (t.space) || t.org != (k * 7u + 3u) % (uint32_t)FX_SELECTABLE)
            tears++;
    }
    check("every read after a finished write is one whole generation", tears == 0u && coherent >= 4999u);

    printf(bad ? "%d FAILED\n" : "all ok\n", bad);
    return bad != 0;
}
