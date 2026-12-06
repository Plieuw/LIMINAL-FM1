/* SPDX-License-Identifier: GPL-3.0-only */
/* cosmo.c: the COSMOGRAPH map's truth (see cosmo.h). Reads CHARACTERS (synth.c), sys.character and HYBRID's
 * parents (breed.c); main loop only; no state of its own. */
#include "cosmo.h"
static uint32_t cosmo_passage(uint32_t a, uint32_t b)
{
    uint32_t by = 0;
    a %= NCHAR;
    b %= NCHAR;
    if (a == b)
        return 0;
    if ((a + 1u) % NCHAR == b || (b + 1u) % NCHAR == a)
        by |= COSMO_BY_PRESETS;
    if (b == CH_HYBRID && (a == hyb_pair[0] || a == hyb_pair[1]))
        by |= COSMO_BY_BREEDING;
    return by;
}

static uint32_t cosmo_nodes(cosmo_node_t *out, uint32_t max)
{
    uint32_t k, cur = sys.character % NCHAR, n = max < NCHAR ? max : NCHAR;
    for (k = 0; k < n; k++) {
        uint8_t f = 0;
        f |= k == cur ? COSMO_CURRENT : 0;
        f |= k == (cur + 1u) % NCHAR ? COSMO_NEXT : 0;
        f |= k == (cur + NCHAR - 1u) % NCHAR ? COSMO_PREV : 0;
        f |= k == CH_HYBRID ? COSMO_HYBRID : 0;
        f |= k != CH_HYBRID && (k == hyb_pair[0] || k == hyb_pair[1]) ? COSMO_PARENT : 0;
        f |= CHARACTERS[k].model_p1 && k != CH_HYBRID ? COSMO_SPECIES : 0;
        out[k].name = CHARACTERS[k].name;
        out[k].id = (uint8_t)k;
        out[k].flags = f;
        out[k].acoustic = CHARACTERS[k].acoustic;
        out[k].mode = CHARACTERS[k].mode;
    }
    return n;
}
