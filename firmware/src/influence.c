/* SPDX-License-Identifier: GPL-3.0-only */
/* influence.c: Bluetooth as an influence layer (docs/architecture/LIMINAL_LIVING_FOLIO_BLUETOOTH_NETWORK.md, "ORBITAL
 * NETWORK (time + place)", checkpoints 1–3). Bluetooth never plays, holds, retriggers or transposes a note (ble_app.c
 * drops BLE channel-voice notes; synnet.c drops SYNAPTIC note frames). What it may do, each opt-in on the NETWORK
 * page (SELECT: OFF, TONE, TIME, PLACE, ALL; not saved):
 *
 *   TONE   a whitelist of CCs from the connected BLE-MIDI peer, smoothed, bounded offsets around the knobs:
 *          CC 74 (brightness) TIMBRE ±32; CC 1 (modulation) MOTION +0..40; CC 10 (pan) SPACE ±32;
 *          CC 16..19 (LIMINAL's own Morphic CCs: another LIMINAL's held triads) the same depths as our keys
 *          (+8 / +20 / +36 on TIMBRE .. SPACE); CC 20 (VERBINDING) coupling +8 / +24 / +48. Other CCs: ignored.
 *   TIME   BLE MIDI clock (24 a beat) from the connected peer: the tempo follows it once locked (two steady beats),
 *          the shared beat's phase is pulled to its beat (as COLLECTIVE does); START begins a beat. Outliers are
 *          rejected; no clock for 2 s: unlocked, the tempo stays where it was (holdover) and the internal time goes
 *          on. The clock makes no note and no gate.
 *   PLACE  the selected presence (NETWORK, PRESETS): its filtered strength x confidence widens the stereo field
 *          (pan spread up to x2), stale (> 3 s) or uncertain: back to neutral.
 * A disconnect, or the class turned off, returns its influence to neutral over ~0.2 s (the audio side's smoothing).
 *
 * Contexts: inf_rx() in the TIMER5 interrupt (ble_app_poll): single-byte stores and a ring; inf_service() in the
 * main loop: the clock estimate, PLACE, the targets; the audio side (synth_settle) only reads the targets. */
#include "influence.h"
enum { INF_TONE = 1, INF_TIME = 2, INF_PLACE = 4, INF_ALL = 7 };
static const uint8_t INF_CYCLE[5] = {0, INF_TONE, INF_TIME, INF_PLACE, INF_ALL};
static const char *const INF_NAME[5] = {"OFF", "TONE", "TIME", "PLACE", "ALL"};
static volatile uint8_t inf_enable;              /* main loop (NETWORK, SELECT) */
static uint8_t inf_sel;                          /* (its place in INF_CYCLE) */

/* TIMER5 -> main: the last value of each whitelisted CC (0xFF: none yet), the clock's pulses */
enum { IC_74, IC_1, IC_10, IC_16, IC_17, IC_18, IC_19, IC_20, NIC };
static volatile uint8_t inf_cc[NIC] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
#define INF_CLKQ 64u
static volatile uint32_t inf_clk_ms[INF_CLKQ];   /* a pulse's time (ms); bit 0 set: a START came just before it */
static volatile uint32_t inf_clk_w;
static volatile uint8_t inf_start;

/* main -> audio: the targets (the audio side glides to them) */
static volatile int8_t inf_lvl_tgt[4];           /* TIMBRE MOTION RHYTHM SPACE offsets */
static volatile uint8_t inf_cpl_tgt, inf_place_tgt;
static int32_t inf_lvl_q8[4], inf_cpl_q8, inf_place_q8;   /* (audio: smoothed, Q8) */

/* the clock's estimate (main loop) */
static struct {
    uint32_t r, n, last_ms, beat_ms_q8, beat_at;  /* pulses read, counted since START/lock, last pulse, a beat (Q8) */
    uint32_t prev24[24];                          /* (the last 24 pulse times: a beat's span) */
    uint8_t locked, steady, rejects;
    uint8_t event;                                /* (for the screen's status line: 1 locked, 2 lost) */
} inf_clk;

static void inf_rx(uint32_t pkt)                 /* TIMER5: one USB-MIDI packet from BLE (not a note: those are dropped) */
{
    uint32_t cin = pkt & 15u, st = (pkt >> 8) & 255u, d1 = (pkt >> 16) & 127u, d2 = (pkt >> 24) & 127u;
    if (cin == 0xFu && st == 0xF8u) {            /* clock */
        inf_clk_ms[inf_clk_w % INF_CLKQ] = (fm1_ms & ~1u) | (inf_start ? 1u : 0u);
        inf_start = 0;
        RING_PUBLISH();
        inf_clk_w++;
    } else if (cin == 0xFu && (st == 0xFAu || st == 0xFBu)) {
        inf_start = st == 0xFAu;                 /* (START: the next pulse begins a beat; CONTINUE: as it was) */
    } else if (cin == 0xBu && (st >> 4) == 0xBu) {   /* a CC: the whitelist only */
        int k = d1 == 74u ? IC_74 : d1 == 1u ? IC_1 : d1 == 10u ? IC_10 : d1 >= 16u && d1 <= 20u ?
                (int)(IC_16 + (d1 - 16u)) : -1;
        if (k >= 0)
            inf_cc[k] = (uint8_t)d2;
    }
}

static void inf_reset(void)                      /* (a disconnect: the peer's states go; the audio glides back) */
{
    uint32_t k;
    for (k = 0; k < NIC; k++)
        inf_cc[k] = 0xFF;
    inf_clk.locked = inf_clk.steady = 0;
    inf_clk.n = 0;
}

static uint32_t inf_depth(uint8_t v) { return v == 0xFFu || v < 16u ? 0u : v < 56u ? 1u : v < 104u ? 2u : 3u; }

static void inf_clock(void)                      /* main loop: the pulses since last time */
{
    uint32_t w = inf_clk_w, now = fm1_ms;
    if (w - inf_clk.r > INF_CLKQ)
        inf_clk.r = w - INF_CLKQ;
    while (inf_clk.r != w) {
        uint32_t t = inf_clk_ms[inf_clk.r % INF_CLKQ], start = t & 1u, span;
        inf_clk.r++;
        t &= ~1u;
        if (start || (inf_clk.n && t - inf_clk.last_ms > 1000u))
            inf_clk.n = 0;                       /* (START, or a long gap: count afresh) */
        span = t - inf_clk.prev24[inf_clk.n % 24u];          /* (the pulse 24 back: one beat; read before it goes) */
        inf_clk.prev24[inf_clk.n % 24u] = t;
        inf_clk.last_ms = t;
        inf_clk.n++;
        if (inf_clk.n % 24u == 1u || start)
            inf_clk.beat_at = t;                 /* (a beat's first pulse: the phase reference) */
        if (inf_clk.n < 25u)
            continue;
        span = span ? span : 1u;
        if (span < 250u || span > 1500u) {      /* (outside 40 .. 240 BPM: not a beat) */
            inf_clk.rejects++;
            continue;
        }
        if (inf_clk.beat_ms_q8) {
            uint32_t est = inf_clk.beat_ms_q8 >> 8, d = span > est ? span - est : est - span;
            if (d * 8u > est && inf_clk.rejects < 3u) {   /* (more than 12 % off: an outlier, unless it persists) */
                inf_clk.rejects++;
                continue;
            }
        }
        inf_clk.rejects = 0;
        inf_clk.beat_ms_q8 = inf_clk.beat_ms_q8 ? inf_clk.beat_ms_q8 + (int32_t)((span << 8) - inf_clk.beat_ms_q8) / 8
                                                : span << 8;
        if (inf_clk.n % 24u == 0u && inf_clk.steady < 255u)
            inf_clk.steady++;
        if (!inf_clk.locked && inf_clk.steady >= 2u) {
            inf_clk.locked = 1;
            inf_clk.event = 1;
        }
    }
    if (inf_clk.locked && now - inf_clk.last_ms > 2000u) {   /* (lost: holdover, the internal time goes on) */
        inf_clk.locked = inf_clk.steady = 0;
        inf_clk.n = 0;
        inf_clk.event = 2;
    }
    if (inf_clk.locked && (inf_enable & INF_TIME)) {
        uint32_t bpm = (60000u * 256u + inf_clk.beat_ms_q8 / 2u) / inf_clk.beat_ms_q8;
        static uint32_t phased;
        sys.bpm = (uint8_t)clamp((int32_t)bpm, 40, 240);
        if (inf_clk.beat_at != phased) {         /* a new beat: pull the shared beat's phase to it, as COLLECTIVE */
            uint32_t beat = inf_clk.beat_ms_q8 >> 8, since = now - inf_clk.beat_at;
            uint32_t theirs = (uint32_t)(((uint64_t)(since % (beat ? beat : 1u)) << 32) / (beat ? beat : 1u));
            phased = inf_clk.beat_at;
            beat_req = (int32_t)(theirs - synth_beat);
            RING_PUBLISH();
            beat_req_n++;
        }
    }
}

static void inf_service(void)                    /* main loop: the targets from what came in */
{
    static const int8_t dlt[4] = {0, 8, 20, 36};
    static const uint8_t cdl[4] = {0, 8, 24, 48};
    uint32_t en = inf_enable, j;
    int32_t l[4] = {0, 0, 0, 0}, cpl = 0, place = 0;
    inf_clock();
    if (en & INF_TONE) {
        if (inf_cc[IC_74] != 0xFFu) l[0] += ((int32_t)inf_cc[IC_74] - 64) / 2;
        if (inf_cc[IC_1] != 0xFFu) l[1] += (int32_t)inf_cc[IC_1] * 40 / 127;
        if (inf_cc[IC_10] != 0xFFu) l[3] += ((int32_t)inf_cc[IC_10] - 64) / 2;
        for (j = 0; j < 4u; j++)
            l[j] += dlt[inf_depth(inf_cc[IC_16 + j])];
        cpl = cdl[inf_depth(inf_cc[IC_20])];
    }
    if (en & INF_PLACE) {                        /* the selected presence: strength x confidence, fresh only */
        uint32_t n = ble_app_presence_count(), k;
        for (k = 0; k < n; k++) {
            char name[24];
            uint8_t s = 0, c = 0;
            uint32_t age = 0;
            int sel = 0;
            if (ble_app_presence_device((uint8_t)k, name, &s, &c, &age, &sel) == 0 && sel) {
                if (age < 3000u)
                    place = (int32_t)s * c / 255 * 127 / 255;
                break;
            }
        }
    }
    for (j = 0; j < 4u; j++)
        inf_lvl_tgt[j] = (int8_t)clamp(l[j], -40, 40);
    inf_cpl_tgt = (uint8_t)clamp(cpl, 0, 48);
    inf_place_tgt = (uint8_t)clamp(place, 0, 127);
}

static void inf_settle(void)                     /* audio, core 0 (synth_settle): glide to the targets, ~0.2 s */
{
    uint32_t j;
    for (j = 0; j < 4u; j++)
        inf_lvl_q8[j] += ((int32_t)inf_lvl_tgt[j] * 256 - inf_lvl_q8[j]) / 16;
    inf_cpl_q8 += ((int32_t)inf_cpl_tgt * 256 - inf_cpl_q8) / 16;
    inf_place_q8 += ((int32_t)inf_place_tgt * 256 - inf_place_q8) / 16;
}
