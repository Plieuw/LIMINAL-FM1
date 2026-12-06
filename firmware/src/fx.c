/* SPDX-License-Identifier: GPL-3.0-only */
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
    uint32_t org = fx_org < NFX ? fx_org : FX_OFF, i, g;
    int32_t matter, motion, tm, space, fb, wet, dtarget;
    for (g = 0; g < 5u; g++) {                   /* the gestures' easing, one step a block (as morph_growth_step) */
        int32_t d = (int32_t)fx_gesture[g] * 256 - fx_growth[g];
        if (d)
            fx_growth[g] = (uint16_t)(fx_growth[g] + (d / 8 ? d / 8 : d > 0 ? 1 : -1));
    }
    if (synth_pressure >= 3u)                    /* (CPU pressure: the FX go first, with the wavefolder) */
        org = FX_OFF;
    if (org != fx_was) {                         /* a new organism: no old memory comes back */
        fx_was = (uint8_t)org;
        fx_fill = 0;
        fx_lfo = fx_hold = 0;                    /* (from the same phase each time: repeatable) */
        fx_lp[0] = fx_lp[1] = fx_held[0] = fx_held[1] = 0;
        fx_d_q8 = 0;
    }
    if (org == FX_OFF)
        return;
    matter = fx_param(0);
    motion = fx_param(1);
    tm = fx_param(2);
    space = fx_param(3);
    {   /* VERBINDING (gesture 4): more feedback / blend */
        static const uint8_t add[4] = {0, 10, 22, 36};
        uint32_t x = fx_growth[4], w = x >> 8;
        fb = w >= 3u ? add[3] : add[w] + (((int32_t)add[w + 1u] - add[w]) * (int32_t)(x & 255u)) / 256;
    }
    wet = 24 + space * 3 / 4;                    /* wet, Q7: ~0.2 .. 0.95 */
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
            l[i] += (a * wet) >> 7;
            r[i] += (b * wet) >> 7;
        }
        return;
    }
    if (org == FX_ECHO) {                        /* a division of the beat (2^32 a beat, blk.beat_inc a sample) */
        static const uint8_t div16[4] = {4, 8, 12, 16};   /* (in 64ths of a beat: 1/16, 1/8, 3/16, 1/4 note) */
        uint32_t beat = blk.beat_inc ? (uint32_t)(0xFFFFFFFFu / blk.beat_inc) : 22059u;   /* samples a beat */
        int32_t fbq = clamp(56 + matter * 9 / 20 + fb, 0, 116);   /* Q7: ~0.45 .. 0.9 */
        dtarget = (int32_t)(beat * div16[tm >> 5] / 16u);
        dtarget = clamp(dtarget, 64, (int32_t)FXN - 4) << 8;
        if (!fx_d_q8)
            fx_d_q8 = dtarget;
        fx_d_q8 += (dtarget - fx_d_q8) / 16;     /* (a new time glides in: a tape's pitch bend, no click) */
        for (i = 0; i < n; i++) {
            int32_t wob = motion ? (sine_at(fx_lfo) * motion) >> 15 : 0;   /* a little wow, up to ~127 samples */
            int32_t a = fx_read(0, fx_d_q8 + wob * 256), b = fx_read(1, fx_d_q8 + wob * 256);
            fx_lfo += 90000u;
            fx_lp[0] += (b - fx_lp[0]) >> 1;     /* (the repeats darken: a one-pole low-pass in the loop) */
            fx_lp[1] += (a - fx_lp[1]) >> 1;
            fx_write(0, ((l[i] + r[i]) >> 1) + ((fx_lp[0] * fbq) >> 7));   /* ping-pong: in on the left, across */
            fx_write(1, (fx_lp[1] * fbq) >> 7);
            fx_w++;
            if (fx_fill < FXN) fx_fill++;
            l[i] += (a * wet) >> 7;
            r[i] += (b * wet) >> 7;
        }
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
        }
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
            l[i] += (((fx_held[0] - l[i]) * wet) >> 7);
            r[i] += (((fx_held[1] - r[i]) * wet) >> 7);
        }
    }
}
