/* SPDX-License-Identifier: GPL-3.0-only */
/* fx.h: what the screen may know of the Living Effects (fx.c). The firmware is one translation unit (felucca.c
 * includes every .c; synth.c includes fx.c before ui.c), so these are static and ui.c calls them directly; this header
 * is the contract: use only what is here, never fx.c's buffers, indices or audio state.
 *
 *   fx_snapshot(&t)        main loop: a coherent copy of the block just rendered; 0 ok, 1 the audio kept writing
 *                          (keep the last good copy then). Never call it from the audio interrupt.
 *   fx_env[], fx_env_w     the wet's measured peak a block (Q15), a ring of FX_ENV: the newest at (fx_env_w - 1);
 *                          read the newest few after fx_env_w (lossy: an entry may be overwritten while read)
 *   fx_layer, fx_org, fx_lvl[4]   the FX layer, the organism chosen and the four knob values (main loop owns them)
 *   FX_NAME[], FX_KNOB[], FX_SELECTABLE   names and how many organisms SELECT offers */
#ifndef LIMINAL_FX_H
#define LIMINAL_FX_H
typedef struct {
    uint8_t org;                                 /* the organism sounding (after the crossfade): FX_OFF, FX_ORBIT, FX_ECHO */
    uint8_t matter, motion, time, space;         /* the values the DSP uses this block: knob + eased gesture, 0..127 */
    uint8_t fb_q7;                               /* feedback, 0..127 = 0 .. ~1 (a parameter, not measured energy) */
    uint8_t wet_q7;                              /* the wet amount after the crossfade */
    uint8_t pad;
    uint16_t delay_ms10;                         /* the delay read now, ms x 10 (ORBIT: the sweep's centre) */
    uint16_t lfo_phase;                          /* the modulation's phase, 0..65535 */
    uint16_t wet_peak;                           /* MEASURED: the wet signal's peak, Q15, falling 1/16 a block */
    uint16_t pad2;
} fx_snapshot_t;
static int fx_snapshot(fx_snapshot_t *t);
#endif
