/* SPDX-License-Identifier: GPL-3.0-only */
/* LIMINAL Living Effects: read-only, non-blocking UI telemetry.
 *
 * The audio side owns the published values. Call from the main/UI loop only.
 * A non-zero return means the audio writer overlapped all bounded read attempts;
 * keep the last coherent UI snapshot and try again next frame.
 */
#ifndef LIMINAL_FX_H
#define LIMINAL_FX_H

#include <stdint.h>

typedef struct {
    uint8_t org, matter, motion, time, space, fb_q7, wet_q7, pad;
    uint16_t delay_ms10, lfo_phase, wet_peak, pad2;
} fx_snapshot_t;

/* Returns 0 with a coherent snapshot, 1 when no coherent copy was available. */
int fx_snapshot(fx_snapshot_t *out);

#endif
