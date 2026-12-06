/* SPDX-License-Identifier: GPL-3.0-only */
/* cosmo.h: the COSMOGRAPH map's truth (docs/architecture/LIMINAL_LIVING_MANUSCRIPT_EXPERIENCE.md §10 pass 2): which
 * worlds exist, which one sounds, and which passages between them are real with the controls that exist today.
 * Main loop only (the character is changed there, ui.c). Nothing here selects anything: it only describes.
 *
 *   cosmo_nodes(out, max)   every character / species / HYBRID, in PRESETS order, with flags
 *   cosmo_passage(a, b)     why a -> b is reachable now (COSMO_BY_*), 0 if it is not
 *
 * A passage is real when one turn of PRESETS goes there (the neighbours, wrapping) or, for HYBRID, when a is one of
 * its two parents (it is bred from them). Further worlds are AVAILABLE (more turns of PRESETS) but not one step away:
 * draw them quieter, never as candidates of the present. Nothing is PREPARED or HYPOTHETICAL yet: no engine prepares
 * an alternative, so draw none. */
#ifndef LIMINAL_COSMO_H
#define LIMINAL_COSMO_H
#include <stdint.h>
enum {
    COSMO_CURRENT = 1,                           /* sounding now (ACTUAL) */
    COSMO_NEXT = 2, COSMO_PREV = 4,              /* one turn of PRESETS away */
    COSMO_HYBRID = 8,                            /* the bred species */
    COSMO_PARENT = 16,                           /* one of HYBRID's two parents (the last two species played) */
    COSMO_SPECIES = 32                           /* a world-species (its own play model, lens and seed) */
};
enum { COSMO_BY_PRESETS = 1, COSMO_BY_BREEDING = 2 };
typedef struct {
    const char *name;
    uint8_t id, flags, acoustic, mode;           /* acoustic: AC_* (synth.c); mode: MATRIX / MORPH / ECOSYSTEM */
} cosmo_node_t;
static uint32_t cosmo_nodes(cosmo_node_t *out, uint32_t max);
static uint32_t cosmo_passage(uint32_t a, uint32_t b);
#endif
