/* breed.c: which species are HYBRID's parents (blueprint phase 7, crossbreeding). The genes are crossed in synth.c
 * (species_breed); this file only follows the player: the last two species a note was played on. Main loop only.
 * Kept out of ui.c so the screen can change without touching it; ui.c calls hyb_listen, hyb_ready, hyb_name and
 * saves hyb_pair. */

/* crossbreeding (phase 7): HYBRID, the last entry under PRESETS, is bred from the last two species played (a note
 * played on it, not one passed on the way). Bred again only when that pair changes; never while it sounds */
static uint8_t hyb_pair[2] = {7, 8};             /* (oldest first; at first HERBARIUM x TESLA) */
static uint16_t hyb_bred = 0xFFFFu;
static uint32_t hyb_r;                           /* (its own place in the canvas ring: the player's notes) */

static void hyb_ready(void)
{
    uint16_t pair = (uint16_t)(hyb_pair[0] << 8 | hyb_pair[1]);
    if (pair != hyb_bred && sys.character != CH_HYBRID) {
        species_breed(hyb_pair[0], hyb_pair[1]);
        hyb_bred = pair;
    }
}

static void hyb_listen(void)                     /* a note played here makes this species a parent */
{
    uint32_t w = vis_w, played = 0;
    if (w - hyb_r > VISQ)
        hyb_r = w - VISQ;
    while (hyb_r != w)
        played |= (vis_q[hyb_r++ % VISQ] >> 8) == VIS_PLAYER;
    if (played && sys.character < CH_HYBRID && sys.character != hyb_pair[1]) {
        hyb_pair[0] = hyb_pair[1];
        hyb_pair[1] = sys.character;
    }
}

static void hyb_add(char *b, uint32_t n, const char *s)
{
    uint32_t i = 0;
    while (i + 1u < n && b[i])
        i++;
    while (i + 1u < n && *s)
        b[i++] = *s++;
    b[i] = 0;
}

static void hyb_name(char *b, uint32_t n)        /* its lineage: "HERBARIUM x TESLA" (for the screen) */
{
    b[0] = 0;
    hyb_add(b, n, CHARACTERS[hyb_pair[0] % CH_HYBRID].name);
    hyb_add(b, n, " x ");
    hyb_add(b, n, CHARACTERS[hyb_pair[1] % CH_HYBRID].name);
}

