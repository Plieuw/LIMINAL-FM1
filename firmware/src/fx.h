/* SPDX-License-Identifier: GPL-3.0-only */
/* LIMINAL Living Effects: read-only, non-blocking UI telemetry (fx.c owns and writes it).
 *
 * The audio side owns the published values. Call from the main/UI loop only, never from the audio interrupt.
 * A non-zero return means the audio writer overlapped all bounded read attempts;
 * keep the last coherent UI snapshot and try again next frame.
 *
 * Also readable from the main loop (the firmware is one translation unit: felucca.c includes every .c, and synth.c
 * includes fx.c before ui.c):
 *   fx_env[FX_ENV], fx_env_w   the wet's measured peak (Q15), one entry per 16 blocks (~11.6 ms), a ring of 128
 *                              (~1.49 s: ECHO's longest delay); the newest at fx_env_w - 1. Lossy: read the newest
 *                              few; an entry may be overwritten while read.
 *   fx_layer, fx_org, fx_lvl[4], FX_NAME[], FX_KNOB[], FX_SELECTABLE   the layer, the organism chosen, the knob values
 * Never touch fx.c's buffers, indices or other audio state.
 */
#ifndef LIMINAL_FX_H
#define LIMINAL_FX_H

#include <stdint.h>

typedef struct {
    uint8_t org, matter, motion, time, space, fb_q7, wet_q7, pad;   /* org after the crossfade; the four values the
                                                                      * DSP uses (knob + eased gesture, 0..127);
                                                                      * feedback and wet, Q7 (parameters) */
    uint16_t delay_ms10, lfo_phase, wet_peak, pad2;                 /* the delay read (ms x 10), the LFO's phase,
                                                                      * MEASURED wet peak (Q15, falling 1/16 a block) */
} fx_snapshot_t;

/* Returns 0 with a coherent snapshot, 1 when no coherent copy was available. */
int fx_snapshot(fx_snapshot_t *out);

#endif
