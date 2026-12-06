/* SPDX-License-Identifier: GPL-3.0-only */
/* LIMINAL: the Musical Behaviour Engine (blueprint §5, phase 3). Small, bounded autonomy: it listens to what the
 * player plays, and when the player pauses it proposes something: never audio itself, never in the audio interrupt,
 * only note events through the bounded queue to the audio side (events.c, peer 0xFE).
 *
 * When: in ECOSYSTEM mode only (the mode that means "the instrument acts by itself"), and not under CPU pressure
 * (synth_pressure >= 2: it rests first, blueprint §9). Nothing new to press: SELECT -> ECOSYSTEM turns it on.
 *
 *   listen    the player's notes (keys, USB, TRS, BLE) make a motif: up to 8 notes, the phrase ends when nothing is
 *             held and a beat has passed in silence
 *   propose   then one behaviour from the species' profile, softer than the player:
 *               REPEAT   the motif again
 *               ANSWER   mirrored round its first note, kept to the motif's own pitch classes
 *               VARIATE  its rhythm varied (durations swapped in pairs, seeded) and one note left out
 *               BRANCH   moved one step up through the motif's pitch classes (each branch one more, at most 3)
 *               REST     nothing, for two beats
 *   yield     at most three proposals a motif; any note the player plays stops the proposal at once (what it holds
 *             ends) and starts listening again. The player can always ignore it or play over it.
 * Deterministic: the species' seed and the step decide every choice (blueprint §5 Determinism).
 *
 * Memory (blueprint §6, after the MVP): the last motif of two or more notes is kept (beh_mem) and SAVE stores it
 * (ui.c). In ECOSYSTEM a single note, then a beat of silence, calls it up: the remembered motif, moved to start on
 * that note, is what the next proposals work on. One touch evokes a memory; it never starts by itself. */
enum { BH_REPEAT, BH_ANSWER, BH_VARIATE, BH_BRANCH, BH_REST, NBH };
static const char *const BH_NAME[NBH] = {"REPEAT", "ANSWER", "VARIATE", "BRANCH", "REST"};
static const uint8_t BH_PROFILE[4][3] = {        /* character_t.behave: what follows a motif, in order */
    {BH_REPEAT, BH_ANSWER, BH_VARIATE},          /* 0 the default (ECOSYSTEM characters without a profile) */
    {BH_REPEAT, BH_BRANCH, BH_BRANCH},           /* 1 HERBARIUM: growth */
    {BH_VARIATE, BH_ANSWER, BH_VARIATE},         /* 2 TESLA: sparks */
    {BH_ANSWER, BH_VARIATE, BH_BRANCH},          /* 3 MYCELIUM: a web */
};
#define BH_MOTIF 8u
#define BH_MAX_PROPOSALS 3u

static struct {
    uint8_t n, note[BH_MOTIF], len_open;
    uint16_t at[BH_MOTIF], len[BH_MOTIF];        /* ms from the motif's start; how long each sounded */
    uint32_t t0, last_ms;
    uint8_t step, branch;                        /* proposals made for this motif; BRANCH's depth */
    uint32_t busy_until;                         /* a proposal sounds until then */
    uint32_t next_ms;                            /* when the next may come */
    uint8_t acting;                              /* the last behaviour, for the screen (NBH: none) */
    uint32_t act_until;
    uint32_t proposals, cancels;                 /* (counters: the tests, DIAG) */
    uint32_t trace;                              /* (a hash of what was proposed: the tests check it repeats) */
    uint32_t recalls;                            /* (memories called up) */
} beh = {.acting = NBH};

static int beh_player_holds(void)               /* keys down, or a MIDI source holding a note (a byte snapshot) */
{
    uint32_t k;
    if (fm1_in.notes)
        return 1;
    for (k = 0; k < 48u; k++)
        if (src_on[k / 16u][k % 16u])
            return 1;
    return 0;
}

static uint32_t beh_beat_ms(void) { return 60000u / (sys.bpm ? sys.bpm : 120u); }

static struct {                                  /* the remembered motif (SAVE keeps it) */
    uint8_t n, note[BH_MOTIF];
    uint16_t at[BH_MOTIF], len[BH_MOTIF];
} beh_mem;

static void beh_remember(void)                   /* the motif heard so far, as the memory */
{
    uint32_t i;
    if (beh.n < 2u)
        return;
    beh_mem.n = beh.n;
    for (i = 0; i < beh.n; i++) {
        beh_mem.note[i] = beh.note[i];
        beh_mem.at[i] = beh.at[i];
        beh_mem.len[i] = beh.len[i] ? beh.len[i] : 200u;
    }
}

static int beh_recall(void)                      /* one note heard: the memory, moved to start on it */
{
    uint32_t i;
    int32_t shift;
    if (beh.n != 1u || beh_mem.n < 2u)
        return 0;
    shift = (int32_t)beh.note[0] - beh_mem.note[0];
    beh.n = beh_mem.n;
    for (i = 0; i < beh_mem.n; i++) {
        beh.note[i] = (uint8_t)clamp(beh_mem.note[i] + shift, 24, 108);
        beh.at[i] = beh_mem.at[i];
        beh.len[i] = beh_mem.len[i];
    }
    beh.recalls++;
    return 1;
}

static uint32_t beh_rand(uint32_t salt)          /* deterministic: the species' seed, the motif, the step */
{
    uint32_t x = sys.seed ^ (uint32_t)beh.note[0] * 0x9E3779B9u ^ (beh.step + salt) * 0x85EBCA6Bu;
    x ^= x >> 15;
    x *= 0x2C1B3C6Du;
    x ^= x >> 12;
    return x;
}

static int32_t beh_snap(int32_t n)               /* the nearest note in the motif's pitch classes */
{
    uint32_t pcs = 0, i;
    int32_t d;
    for (i = 0; i < beh.n; i++)
        pcs |= 1u << (beh.note[i] % 12u);
    for (d = 0; d <= 6; d++) {
        if (n + d <= 127 && pcs >> ((n + d) % 12) & 1u)
            return n + d;
        if (n - d >= 0 && pcs >> ((n - d) % 12) & 1u)
            return n - d;
    }
    return n;
}

static int32_t beh_step_up(int32_t n, uint32_t steps)   /* steps up through the motif's pitch classes */
{
    while (steps--) {
        int32_t m = n + 1;
        while (m <= n + 12 && beh_snap(m) != m)
            m++;
        n = m;
    }
    return n;
}

static void beh_note(uint32_t note, uint32_t vel, uint32_t at_ms, uint32_t len_ms)
{
    net_ev_t on = {EV_NOTE_ON, (uint8_t)clamp((int32_t)note, 24, 108), (uint8_t)vel, ZONE_ALL, 0xFEu, 0, 0};
    net_ev_t off = on;
    on.delay_ms = (uint16_t)(1u + at_ms);
    off.type = EV_NOTE_OFF;
    off.vel = 0;
    off.delay_ms = (uint16_t)(1u + at_ms + (len_ms > 30u ? len_ms : 30u));
    if (net_push(net_in_q, &ni_w, &ni_r, &on) == 0)
        (void)net_push(net_in_q, &ni_w, &ni_r, &off);   /* (an off goes in even when the ring is nearly full) */
}

static void beh_propose(uint32_t now)
{
    const character_t *c = &CHARACTERS[sys.character % NCHAR];
    uint32_t what = BH_PROFILE[c->behave & 3u][beh.step % 3u], i, end = 0, skip = 0xFFu;
    uint32_t vel = 70u;
    if (beh.step >= BH_MAX_PROPOSALS)
        return;
    if (what == BH_VARIATE && beh.n > 2u)
        skip = 1u + beh_rand(7) % (beh.n - 1u);  /* (one note left out, never the first) */
    if (what == BH_BRANCH)
        beh.branch = (uint8_t)(beh.branch < 3u ? beh.branch + 1u : 3u);
    for (i = 0; i < beh.n && what != BH_REST; i++) {
        int32_t n = beh.note[i];
        uint32_t at = beh.at[i], len = beh.len[i] ? beh.len[i] : 200u;
        if (i == skip)
            continue;
        if (what == BH_ANSWER)
            n = beh_snap(2 * beh.note[0] - n);
        else if (what == BH_BRANCH)
            n = beh_step_up(n, beh.branch);
        else if (what == BH_VARIATE && (beh_rand(i) & 1u) && i + 1u < beh.n) {   /* (this one's and the next's length
                                                                                  * swapped: the rhythm varies) */
            uint32_t nl = beh.len[i + 1u] ? beh.len[i + 1u] : 200u;
            len = nl;
        }
        beh_note((uint32_t)n, vel, at, len);
        beh.trace = (beh.trace ^ (uint32_t)n ^ what << 28) * 16777619u;   /* (the choices, not the ms jitter) */
        if (at + len > end)
            end = at + len;
    }
    beh.acting = (uint8_t)what;
    beh.act_until = now + end + 300u;
    beh.busy_until = now + end;
    beh.next_ms = now + end + (what == BH_REST ? 2u : 1u) * beh_beat_ms();
    beh.step++;
    beh.proposals++;
}

static void beh_reset(void)                      /* a new start: no motif, nothing proposed */
{
    beh.n = 0;
    beh.step = 0;
    beh.branch = 0;
    beh.acting = NBH;
}

/* PREPARED, for the screen (main loop: beh lives here): what the instrument will propose next, and in how many ms,
 * if the player keeps still. 0 when nothing is prepared (not ECOSYSTEM, no motif, three proposals made, the player
 * holding a key, or the guard resting it). Never draw it as sounding: it is a candidate until it plays. */
typedef struct { uint8_t what, step, motif_n, pad; uint32_t in_ms; } beh_prepared_t;   /* what: BH_REPEAT .. BH_REST */
static int beh_prepared(beh_prepared_t *p)
{
    const character_t *c = &CHARACTERS[sys.character % NCHAR];
    uint32_t now = fm1_ms;
    if (sys.mode != MODE_ECO || synth_pressure >= 2u || !beh.n || beh.step >= BH_MAX_PROPOSALS ||
        beh_player_holds() || (beh.n == 1u && beh_mem.n < 2u))
        return 0;
    p->what = BH_PROFILE[c->behave & 3u][beh.step % 3u];
    p->step = beh.step;
    p->motif_n = beh.n;
    p->pad = 0;
    p->in_ms = (int32_t)(beh.next_ms - now) > 0 ? beh.next_ms - now : 0u;
    return 1;
}

/* main loop: listen, and propose when the player pauses */
static void beh_service(void)
{
    uint32_t now = fm1_ms;
    int active = sys.mode == MODE_ECO && synth_pressure < 2u;
    static uint8_t was_active;
    if (active != was_active) {                  /* (into or out of ECOSYSTEM: it starts listening afresh) */
        was_active = (uint8_t)active;
        beh_reset();
    }
    while (bq_r != bq_w) {                       /* the player's notes */
        net_ev_t e = beh_q[bq_r % NETQ];
        uint32_t t = (now >> 16 << 16) | e.delay_ms;
        RING_PUBLISH();
        bq_r++;
        if (t > now)                             /* (the 16-bit time wrapped since) */
            t -= 65536u;
        if (e.type == EV_NOTE_ON) {
            if (beh.step && now < beh.busy_until + beh_beat_ms()) {   /* the player plays over a proposal: it yields */
                beh_cancel_n++;
                beh.cancels++;
            }
            if (!beh.n || beh.step || t - beh.last_ms > 2u * beh_beat_ms() + 500u) {   /* (a new motif) */
                beh.n = 0;
                beh.t0 = t;
                beh.step = 0;
                beh.branch = 0;
            }
            if (beh.n < BH_MOTIF) {
                beh.note[beh.n] = e.note;
                beh.at[beh.n] = (uint16_t)clamp((int32_t)(t - beh.t0), 0, 20000);
                beh.len[beh.n] = 0;
                beh.n++;
            }
        } else if (e.type == EV_NOTE_OFF) {
            uint32_t i;
            for (i = beh.n; i-- > 0u;)           /* (its length: the latest of that note still open) */
                if (beh.note[i] == e.note && !beh.len[i]) {
                    beh.len[i] = (uint16_t)clamp((int32_t)(t - beh.t0 - beh.at[i]), 1, 8000);
                    break;
                }
        }
        beh.last_ms = t;
        beh.next_ms = t + beh_beat_ms();         /* (a proposal waits for a beat of silence) */
    }
    if (beh.acting != NBH && (int32_t)(now - beh.act_until) >= 0)
        beh.acting = NBH;
    if (!active || beh_player_holds() || !beh.n || (int32_t)(now - beh.next_ms) < 0 || beh.step >= BH_MAX_PROPOSALS)
        return;
    if (beh.step == 0u && beh.n == 1u && !beh_recall())
        return;                                  /* (one note and nothing remembered: nothing to work on) */
    if (beh.step == 0u)
        beh_remember();                          /* (a motif of its own: it becomes the memory) */
    beh_propose(now);
}
