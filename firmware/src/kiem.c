/* SPDX-License-Identifier: GPL-3.0-only */
/* kiem.c: two ways of playing the Morphic field (the upper 15 keys), included at the end of models.c.
 *
 *   KIEM (a seed: REC on the MORPHIC page). REC, then the next bar of Morphic gestures is recorded, one depth per group
 *        every sixteenth on the shared beat (16 steps); after it the bar plays round, under the live keys (the
 *        stronger of the two counts). REC again: the seed is gone. A panic (ALL OFF) clears it too.
 *   PAIRS (synth.c, blk.link): two of the four dimension groups held at once couple those two for as long as they are
 *        held: each pulls the other along, by the smaller of the two depths. From a seed too.
 *
 * Audio ISR only (keys_block), except kiem_req_n (main -> audio). Fixed state, no allocation, bounded work. */
#define KIEM_STEPS 16u
enum { KIEM_EMPTY, KIEM_ARMED, KIEM_REC, KIEM_PLAY };
static uint16_t kiem[KIEM_STEPS];                /* a step: 5 groups x 2 bits (their depth 0..3) */
static uint8_t kiem_state, kiem_step, kiem_left, kiem_q;
static uint8_t kiem_acc[5];                      /* (the deepest each group went in the step being recorded) */
static uint8_t gest_applied[5];                  /* what the synth has now (live or seed) */
static volatile uint8_t kiem_req_n;              /* main loop: REC pressed (counted) */
static uint8_t kiem_req_seen;

static uint32_t kiem_depth(uint32_t g)           /* the seed's depth for group g now */
{
    return kiem_state == KIEM_PLAY ? (kiem[kiem_step % KIEM_STEPS] >> (2u * g)) & 3u : 0u;
}

static void gest_apply(uint32_t g)               /* the live key or the seed, the stronger, to the synth and CC */
{
    uint32_t live = morphic_depth[g], seed = kiem_depth(g), eff = live > seed ? live : seed;
    if (kiem_state == KIEM_REC && live > kiem_acc[g])
        kiem_acc[g] = (uint8_t)live;
    if (gest_applied[g] != eff) {
        gest_applied[g] = (uint8_t)eff;
        synth_morphic_set((uint8_t)g, (uint8_t)eff);
        model_control_cc(g, eff);
    }
}

static void kiem_clear(void)
{
    uint32_t g;
    kiem_state = KIEM_EMPTY;
    for (g = 0; g < 5u; g++)
        gest_applied[g] = morphic_depth[g];      /* (the caller has set the synth to the live depths) */
}

static void kiem_block(void)                     /* once an audio block, after the keys */
{
    uint32_t q = synth_beat >> 30, g;            /* (the sixteenth within the beat) */
    if (kiem_req_n != kiem_req_seen) {           /* REC: arm a new seed, or let the one there go */
        kiem_req_seen = kiem_req_n;
        kiem_state = kiem_state == KIEM_EMPTY ? KIEM_ARMED : KIEM_EMPTY;
    }
    if (q != kiem_q) {                           /* a sixteenth went by */
        kiem_q = (uint8_t)q;
        if (kiem_state == KIEM_REC) {
            uint16_t s = 0;
            for (g = 0; g < 5u; g++)
                s |= (uint16_t)((kiem_acc[g] & 3u) << (2u * g));
            kiem[kiem_step % KIEM_STEPS] = s;
            if (--kiem_left == 0u)
                kiem_state = KIEM_PLAY;
        }
        kiem_step = (uint8_t)((kiem_step + 1u) % KIEM_STEPS);
        if (kiem_state == KIEM_ARMED) {          /* (it starts on this sixteenth) */
            kiem_state = KIEM_REC;
            kiem_step = 0;
            kiem_left = KIEM_STEPS;
        }
        for (g = 0; g < 5u; g++)
            kiem_acc[g] = morphic_depth[g];
    }
    for (g = 0; g < 5u; g++)
        gest_apply(g);
}
