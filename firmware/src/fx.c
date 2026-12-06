/* SPDX-License-Identifier: GPL-3.0-only */
#include "fx.h"
/* fx.c: the Living Effects (docs/architecture/LIMINAL_LIVING_EFFECTS.md, stages A and B; GLASS and ASH as small first
 * versions). One stereo stage after the voices (core 0, in synth_render, before MASTER), four organisms:
 *
 *   ORBIT  a moving cloud: two taps 6..18 ms, swept by an LFO in opposite phase left and right (chorus / flanger)
 *   ECHO   memory through time: a ping-pong delay on the shared beat (1/16, 1/8, dotted 1/8, 1/4), darkened feedback
 *   GLASS  harmonic reflections: a comb tuned to the last note played (1..4 periods), resonant feedback
 *   ASH    matter breaking: drive into a soft clip, fewer bits, a held sample (decimation)
 *
 * Controls: FX (MORPHIC page) opens the FX layer; there SELECT picks the organism (OFF ORBIT ECHO GLASS ASH), KNOB 1..4
 * are MATTER MOTION TIME SPACE, and the 15 Morphic keys are FX gestures (DRIVE, MODULATION, TIME, SPACE, FEEDBACK),
 * momentary and eased, never saved. FX again closes the layer; the organism keeps sounding. Not saved (first pass).
 *
 * Bounded: fixed buffers in .pool (2 x 16384 x 16 bit, 371 ms), feedback at most ~0.9, every write saturated, a dry path
 * always; off under CPU pressure 3 (with the wavefolder). No allocation, no locks, no I/O. */
enum { FX_OFF, FX_ORBIT, FX_ECHO, FX_GLASS, FX_ASH, NFX };
/* SELECT offers OFF, ORBIT, ECHO (the first milestone of docs/engineering/LIMINAL_FX_ORBIT_ECHO_AGENT_HANDOFF.md);
 * GLASS and ASH stay in the code for later, under FX_LAB */
#ifndef FX_LAB
#define FX_LAB 0
#endif
#define FX_SELECTABLE (FX_LAB ? NFX : FX_GLASS)
static const char *const FX_NAME[NFX] = {"OFF", "ORBIT", "ECHO", "GLASS", "ASH"};
static const char *const FX_KNOB[4] = {"MATTER", "MOTION", "TIME", "SPACE"};
#define FXN 16384u                               /* (a power of two: the index wraps with a mask) */
static int16_t fx_buf[2][FXN] __attribute__((section(".pool")));
static uint32_t fx_w, fx_fill;                   /* write index; samples written since the organism started */
static volatile uint8_t fx_org, fx_lvl[4] = {48, 48, 64, 64};   /* main loop -> audio */
static volatile uint8_t fx_layer;                /* main loop: the FX layer is open (the Morphic keys are FX's) */
static volatile uint8_t fx_gesture[5];           /* audio (keys): the FX gestures' depth, 0..3 */
static uint16_t fx_growth[5];                    /* their eased response, Q8.8 0..3 (as synth.c's morph_growth) */
static uint8_t fx_was;                           /* (the organism last block: a change starts afresh) */
static uint32_t fx_lfo, fx_hold;
static int32_t fx_lp[2], fx_held[2], fx_d_q8;    /* feedback low-pass; ASH's held sample; the smoothed delay (Q8) */
static int32_t fx_xf;                            /* the wet's crossfade, 0..256: an organism fades out before the next */
static int32_t fx_wet0;                          /* the wet at the last block's end: this block's glides from it */
static int32_t fx_acc, fx_hp[2], fx_prev[2], fx_out[2], fx_sm[2];   /* ECHO: quarter rate in, high-pass, back up */
#define FX_ENV 128u                              /* the wet's level, 16 blocks (~11.6 ms) an entry, ~1.49 s in all
                                                  * (ECHO's longest): the screen may draw its real trail */
#define FX_ENV_BLOCKS 16u
static uint16_t fx_env[FX_ENV];
static volatile uint32_t fx_env_w;
static uint32_t fx_env_n, fx_env_pk;

/* what the screen may read (audio writes once a block; read it with fx_snapshot): the organism sounding, its four
 * values as the DSP uses them now (knob + eased gesture, 0..127), the feedback and wet (Q7, after the crossfade), the
 * delay it reads at (ms x 10), the LFO's phase (0..65535) and the wet signal's measured level (peak, decaying, Q15) */
typedef fx_snapshot_t fx_tel_t;
static fx_tel_t fx_tel_buf;
static volatile uint32_t fx_tel_seq;             /* odd while being written */

int fx_snapshot(fx_snapshot_t *t)              /* main loop: a coherent copy (0), or 1 if the audio kept writing */
{
    uint32_t k, s;
    for (k = 0; k < 4u; k++) {
        s = fx_tel_seq;
        RING_PUBLISH();
        *t = fx_tel_buf;
        RING_PUBLISH();
        if (!(s & 1u) && s == fx_tel_seq)
            return 0;
    }
    return 1;
}

static void fx_publish(uint32_t org, int32_t m, int32_t mo, int32_t tm, int32_t sp, int32_t fbq, int32_t wet,
                       int32_t d_q8, int32_t pk)
{
    fx_tel_seq++;
    RING_PUBLISH();
    fx_tel_buf.org = (uint8_t)org;
    fx_tel_buf.matter = (uint8_t)m;
    fx_tel_buf.motion = (uint8_t)mo;
    fx_tel_buf.time = (uint8_t)tm;
    fx_tel_buf.space = (uint8_t)sp;
    fx_tel_buf.fb_q7 = (uint8_t)clamp(fbq, 0, 127);
    fx_tel_buf.wet_q7 = (uint8_t)clamp(wet, 0, 127);
    fx_tel_buf.delay_ms10 = (uint16_t)clamp((d_q8 >> 8) * 10 / 44, 0, 65535);   /* (44.1 samples a ms) */
    fx_tel_buf.lfo_phase = (uint16_t)(fx_lfo >> 16);
    pk = clamp(pk >> 2, 0, 32767);               /* (the wet's level, a quarter of the voices' scale = Q15) */
    fx_tel_buf.wet_peak = (uint16_t)(pk > fx_tel_buf.wet_peak ? pk : fx_tel_buf.wet_peak * 15u / 16u);
    RING_PUBLISH();
    fx_tel_seq++;
    if ((uint32_t)pk > fx_env_pk)                /* (the trail: the highest of 16 blocks an entry, oldest overwritten) */
        fx_env_pk = (uint32_t)pk;
    if (++fx_env_n >= FX_ENV_BLOCKS) {
        fx_env[fx_env_w % FX_ENV] = (uint16_t)fx_env_pk;
        RING_PUBLISH();
        fx_env_w++;
        fx_env_n = fx_env_pk = 0;
    }
}

static void fx_reset(void)                       /* (silence at once: tests, synth_kill) */
{
    fx_was = FX_OFF;
    fx_xf = 0;
    fx_fill = 0;
    fx_wet0 = 0;
    fx_tel_buf.wet_peak = 0;
}

static int32_t fx_param(uint32_t k)              /* knob k (0..3) plus its gesture, 0..127 */
{
    static const uint8_t add[4] = {0, 12, 28, 48};
    uint32_t x = fx_growth[k], w = x >> 8, f = x & 255u;
    int32_t a = w >= 3u ? add[3] : add[w] + (((int32_t)add[w + 1u] - add[w]) * (int32_t)f) / 256;
    return clamp((int32_t)fx_lvl[k] + a, 0, 127);
}

static inline int32_t fx_read(uint32_t ch, int32_t d_q8)   /* d_q8 samples back (Q8), linear between two */
{
    uint32_t d = (uint32_t)d_q8 >> 8, f = (uint32_t)d_q8 & 255u;
    int32_t a, b;
    if (d + 1u >= fx_fill)                       /* (not yet written since this organism began: silence) */
        return 0;
    a = fx_buf[ch][(fx_w - d) & (FXN - 1u)];
    b = fx_buf[ch][(fx_w - d - 1u) & (FXN - 1u)];
    return (a + (((b - a) * (int32_t)f) >> 8)) * 4;
}

static inline void fx_write(uint32_t ch, int32_t x) { fx_buf[ch][fx_w & (FXN - 1u)] = (int16_t)clamp(x >> 2, -32767, 32767); }

static void fx_controls_reset(void)              /* (the layer closed, a panic: the FX gestures end) */
{
    uint32_t g;
    for (g = 0; g < 5u; g++)
        fx_gesture[g] = 0;
}

static void fx_process(int32_t *l, int32_t *r, uint32_t n)   /* audio ISR, core 0: l, r in place */
{
    uint32_t want = fx_org < NFX ? fx_org : FX_OFF, org, i, g;
    int32_t matter, motion, tm, space, fb, wet, dtarget, pk = 0, wstep;
    for (g = 0; g < 5u; g++) {                   /* the gestures' easing, one step a block (as morph_growth_step) */
        int32_t d = (int32_t)fx_gesture[g] * 256 - fx_growth[g];
        if (d)
            fx_growth[g] = (uint16_t)(fx_growth[g] + (d / 8 ? d / 8 : d > 0 ? 1 : -1));
    }
    if (synth_pressure >= 3u)                    /* (CPU pressure: the FX go first, with the wavefolder) */
        want = FX_OFF;
    if (want != fx_was) {                        /* another organism (or none): the wet fades out in ~23 ms first */
        if (fx_xf > 8)
            fx_xf -= 8;
        else {                                   /* then the new one, with no old memory: ORBIT never plays ECHO's */
            fx_xf = 0;
            fx_was = (uint8_t)want;
            fx_fill = 0;
            fx_lfo = fx_hold = 0;                /* (from the same phase each time: repeatable) */
            fx_lp[0] = fx_lp[1] = fx_held[0] = fx_held[1] = 0;
            fx_acc = fx_hp[0] = fx_hp[1] = fx_prev[0] = fx_prev[1] = fx_out[0] = fx_out[1] = fx_sm[0] = fx_sm[1] = 0;
            fx_d_q8 = 0;
        }
    } else if (fx_xf < 256)
        fx_xf += 8;                              /* (and fades in) */
    org = fx_was;
    if (org == FX_OFF || org >= NFX) {
        fx_wet0 = 0;
        fx_publish(FX_OFF, 0, 0, 0, 0, 0, 0, 0, 0);
        return;
    }
    matter = fx_param(0);
    motion = fx_param(1);
    tm = fx_param(2);
    space = fx_param(3);
    {   /* VERBINDING (gesture 4): more feedback / blend */
        static const uint8_t add[4] = {0, 10, 22, 36};
        uint32_t x = fx_growth[4], w = x >> 8;
        fb = w >= 3u ? add[3] : add[w] + (((int32_t)add[w + 1u] - add[w]) * (int32_t)(x & 255u)) / 256;
    }
    wet = (24 + space * 3 / 4) * fx_xf / 256;    /* wet, Q7: ~0.2 .. 0.95, through the crossfade */
    wstep = ((wet - fx_wet0) * 256) / (int32_t)(n ? n : 1u);   /* (the wet glides across the block, Q8: no steps) */
    if (org == FX_ORBIT) {
        uint32_t rate = 200000u + (uint32_t)motion * 60000u;   /* ~0.1 .. 2 Hz */
        int32_t depth = 20 + motion * 2;         /* sweep, samples (at most 274: always behind the base) */
        int32_t fbq = clamp((matter * 3) / 2 + fb, 0, 100);    /* Q7: up to ~0.8 */
        for (i = 0; i < n; i++) {
            int32_t s = sine_at(fx_lfo) * depth >> 15, base = 300 + tm;   /* ~6.8 .. 9.7 ms, the sweep round it */
            int32_t a = fx_read(0, (base + s) * 256), b = fx_read(1, (base - s) * 256);
            fx_lfo += rate;
            fx_write(0, l[i] + ((a * fbq) >> 7));
            fx_write(1, r[i] + ((b * fbq) >> 7));
            fx_w++;
            if (fx_fill < FXN) fx_fill++;
            {
                int32_t wi = (fx_wet0 * 256 + wstep * (int32_t)(i + 1u)) >> 8;
                l[i] += (a * wi) >> 7;
                r[i] += (b * wi) >> 7;
            }
            pk = (a < 0 ? -a : a) > pk ? (a < 0 ? -a : a) : pk;
        }
        fx_wet0 = wet;
        fx_publish(org, matter, motion, tm, space, fbq, wet, (300 + tm) * 256, pk * wet >> 7);
        return;
    }
    if (org == FX_ECHO) {
        /* At a quarter rate (11,025 Hz), as HAWK CHUA's tempo delays (shimmer.c fx_delay, run on the FM-1): the line
         * then holds ~1.49 s (a 1/4 note down to ~40 BPM), the loop costs a quarter, and the repeats are dark and
         * soft like tape. In: the mean of four (/ 2: headroom); out: linear between the last two quarter samples,
         * smoothed a little. In the loop: a low-pass (~2.6 kHz) and a high-pass (~120 Hz: nothing builds at the
         * bottom, no DC). TIME: 1/16, 1/8, dotted 1/8 or 1/4 of the beat, glided in (a tape's bend, no click). */
        static const uint8_t div16[4] = {4, 8, 12, 16};   /* (in 64ths of a beat: 1/16, 1/8, 3/16, 1/4 note) */
        uint32_t beat = blk.beat_inc ? (uint32_t)(0xFFFFFFFFu / blk.beat_inc) : 22059u;   /* samples a beat */
        int32_t fbq = clamp(56 + matter * 9 / 20 + fb, 0, 116);   /* Q7: ~0.45 .. 0.9 */
        dtarget = (int32_t)(beat / 4u * div16[tm >> 5] / 16u);    /* (quarter-rate samples) */
        dtarget = clamp(dtarget, 16, (int32_t)FXN - 4) << 8;
        if (!fx_d_q8)
            fx_d_q8 = dtarget;
        fx_d_q8 += (dtarget - fx_d_q8) / 16;
        for (i = 0; i < n; i++) {
            int32_t wi = (fx_wet0 * 256 + wstep * (int32_t)(i + 1u)) >> 8, v, y;
            fx_acc += (l[i] + r[i]) >> 1;
            if (++fx_hold >= 4u) {               /* a quarter-rate sample: in, the loop, the two taps */
                int32_t wob = motion ? (sine_at(fx_lfo) * motion) >> 17 : 0;   /* a little wow, up to ~32 samples */
                int32_t a = fx_read(0, fx_d_q8 + wob * 256), b = fx_read(1, fx_d_q8 + wob * 256);
                fx_hold = 0;
                fx_lfo += 360000u;
                fx_lp[0] += ((b - fx_lp[0]) * 13000) >> 15;   /* (~2.6 kHz) */
                fx_hp[0] += ((fx_lp[0] - fx_hp[0]) * 2200) >> 15;   /* (~120 Hz) */
                fx_lp[1] += ((a - fx_lp[1]) * 13000) >> 15;
                fx_hp[1] += ((fx_lp[1] - fx_hp[1]) * 2200) >> 15;
                fx_write(0, fx_acc / 8 + (((fx_lp[0] - fx_hp[0]) * fbq) >> 7));   /* ping-pong: in on the left */
                fx_write(1, ((fx_lp[1] - fx_hp[1]) * fbq) >> 7);
                fx_acc = 0;
                fx_w++;
                if (fx_fill < FXN) fx_fill++;
                fx_prev[0] = fx_out[0];
                fx_prev[1] = fx_out[1];
                fx_out[0] = a * 2;               /* (x 2: the headroom back) */
                fx_out[1] = b * 2;
            }
            v = fx_prev[0] + (fx_out[0] - fx_prev[0]) * (int32_t)(fx_hold + 1u) / 4;   /* (back to the full rate) */
            y = fx_prev[1] + (fx_out[1] - fx_prev[1]) * (int32_t)(fx_hold + 1u) / 4;
            fx_sm[0] += (v - fx_sm[0]) / 2;
            fx_sm[1] += (y - fx_sm[1]) / 2;
            l[i] += (fx_sm[0] * wi) >> 7;
            r[i] += (fx_sm[1] * wi) >> 7;
            pk = (fx_sm[0] < 0 ? -fx_sm[0] : fx_sm[0]) > pk ? (fx_sm[0] < 0 ? -fx_sm[0] : fx_sm[0]) : pk;
            pk = (fx_sm[1] < 0 ? -fx_sm[1] : fx_sm[1]) > pk ? (fx_sm[1] < 0 ? -fx_sm[1] : fx_sm[1]) : pk;
        }
        fx_wet0 = wet;
        fx_publish(org, matter, motion, tm, space, fbq, wet, fx_d_q8 * 4, pk * wet >> 7);
        return;
    }
    if (org == FX_GLASS) {                       /* a comb on the last note's period */
        uint32_t note = sys.last_note < 128u ? sys.last_note : 60u, per;
        int32_t fbq = clamp(80 + matter / 4 + fb, 0, 118);    /* Q7: ~0.62 .. 0.92 */
        per = (uint32_t)(((uint64_t)1 << 40) / NOTE_INC[note]);   /* samples a period, Q8 */
        dtarget = (int32_t)(per * (1u + (uint32_t)tm / 43u));
        dtarget = clamp(dtarget, 16 << 8, ((int32_t)FXN - 4) << 8);
        if (!fx_d_q8)
            fx_d_q8 = dtarget;
        fx_d_q8 += (dtarget - fx_d_q8) / 8;
        for (i = 0; i < n; i++) {
            int32_t s = motion ? (sine_at(fx_lfo) * motion) >> 14 : 0;   /* (a slow shimmer of the tuning) */
            int32_t a = fx_read(0, fx_d_q8 + s), b = fx_read(1, fx_d_q8 - s);
            fx_lfo += 30000u;
            fx_lp[0] += (a - fx_lp[0]) >> 1;
            fx_lp[1] += (b - fx_lp[1]) >> 1;
            fx_write(0, (l[i] >> 1) + ((fx_lp[0] * fbq) >> 7));
            fx_write(1, (r[i] >> 1) + ((fx_lp[1] * fbq) >> 7));
            fx_w++;
            if (fx_fill < FXN) fx_fill++;
            l[i] += (a * wet) >> 8;
            r[i] += (b * wet) >> 8;
            pk = (a < 0 ? -a : a) > pk ? (a < 0 ? -a : a) : pk;
        }
        fx_wet0 = wet;
        fx_publish(org, matter, motion, tm, space, fbq, wet, fx_d_q8, pk * wet >> 8);
        return;
    }
    {   /* ASH: drive, a soft clip, fewer bits, a held sample */
        int32_t gain = 16 + matter + fb;         /* Q4: x1 .. x11 */
        uint32_t bits = 16u - (uint32_t)motion / 16u;      /* 16 .. 9 bits */
        uint32_t hold = 1u + (uint32_t)tm / 24u;           /* every 1 .. 6 samples */
        for (i = 0; i < n; i++) {
            if (++fx_hold >= hold) {
                int32_t x[2], c;
                fx_hold = 0;
                x[0] = l[i];
                x[1] = r[i];
                for (c = 0; c < 2; c++) {
                    int32_t v = clamp((x[c] * gain) >> 4, -98301, 98301);   /* (3 x full scale at most) */
                    v = v - (int32_t)(((int64_t)v * v / 98301 * v) / (3LL * 98301));   /* soft clip: x - x^3/3 */
                    v &= ~(int32_t)((1u << (16u - bits + 1u)) - 1u);   /* (fewer bits: the low ones cleared) */
                    fx_held[c] = v;
                }
            }
            {
                int32_t e = fx_held[0] - l[i];
                pk = (e < 0 ? -e : e) > pk ? (e < 0 ? -e : e) : pk;
            }
            l[i] += (((fx_held[0] - l[i]) * wet) >> 7);
            r[i] += (((fx_held[1] - r[i]) * wet) >> 7);
        }
        fx_wet0 = wet;
        fx_publish(org, matter, motion, tm, space, 0, wet, (int32_t)hold << 8, pk * wet >> 7);
    }
}
