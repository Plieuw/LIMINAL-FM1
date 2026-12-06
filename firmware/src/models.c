/* SPDX-License-Identifier: GPL-3.0-only */
/* LIMINAL: the play models (the first design document: "Speelmodellen"; HOME + PRESETS). What a key press means
 * before it becomes events (events.c). MIDI notes in are not touched by them: they play as they come.
 *
 *   KEYS      a piano keyboard: the key is the note
 *   ORBIT     the circle of fifths: neighbouring keys are a fifth apart (folded into each octave), so every pair of
 *             adjacent keys is consonant; the keyboard walks harmonic space instead of the chromatic line
 *   MYCELIUM  a note grows: each press sends out branches (a third, then a fifth over it, ...) that sound a step of the
 *             beat later, softer and shorter, up to three deep: a network of events from one touch
 *   FLUX      one continuous voice: a new key glides the sounding note there (no new attack); letting go glides back
 *             to the key still held, the last one ends it
 *   TOTEM     keys are objects that stay: keys 0..3 are drones, 4..7 are rhythm cells, and 8..11 are chords
 *
 * Audio ISR only (keyboard_block). Every note started here is ended here: model_reset ends them all. */
enum { PM_KEYS, PM_ORBIT, PM_MYCELIUM, PM_FLUX, PM_TOTEM, NPM };
extern void synth_morphic_set(uint8_t group, uint8_t depth);
static const char *const PM_NAME[NPM] = {"KEYS", "ORBIT", "MYCELIUM", "FLUX", "TOTEM"};
#define ZONE_PULSE 0x80u                         /* (zones flag: the note pulses even with RHYTHM at 0: synth.c) */

static uint8_t kb_note[NKEYS];                   /* the note key k started (KB_SILENT: none) */
static uint8_t kb_ch[NKEYS];                     /* the MIDI channel its note on went out on (its off: the same) */
static uint8_t totem_on[NKEYS], totem_n[NKEYS], totem_note[NKEYS][3];
static uint8_t flux_stack[8], flux_n, flux_sounding = KB_SILENT;
static uint8_t pm_was = PM_KEYS;

/* Physical Morphic Keyboard state: keys 12..26 are controls, never pitched notes. */
volatile uint32_t morphic_held;
volatile uint8_t morphic_depth[5];
static void model_control_cc(uint32_t group, uint32_t depth)
{
    static const uint8_t cc[5] = {16u, 17u, 18u, 19u, 20u};
    static const uint8_t value[4] = {0u, 32u, 80u, 127u};
    if (group < 5u && (sys.midi_usb & 2u))
        midi_out_event(0x0Bu | (0xB0u | (sys.midi_tx & 15u)) << 8 |
                       (uint32_t)cc[group] << 16 | (uint32_t)value[depth > 3u ? 3u : depth] << 24);
}
#include "kiem.c"                                /* (the Morphic field's seed and coupled pairs) */
static void model_control_update(uint32_t key, uint32_t down)
{
    uint32_t rel = key - 12u, group = rel / 3u;
    if (group >= 5u) return;
    if (down) morphic_held |= 1u << rel;
    else morphic_held &= ~(1u << rel);
    {
        uint32_t d, win = 0;
        for (d = 3u; d > 0u; d--)
            if (morphic_held & (1u << (group * 3u + d - 1u))) { win = d; break; }
        if (fx_layer) {                          /* (the FX layer open: the field is FX's gestures, fx.c) */
            fx_gesture[group] = (uint8_t)win;
            return;
        }
        if (morphic_depth[group] != win) {
            morphic_depth[group] = (uint8_t)win;
            glyph_gesture(group, win);           /* (GLYPH memory: a held triad, written when let go) */
            gest_apply(group);
        }
    }
}
static void model_controls_init(void)
{
    uint32_t g;
    morphic_held = 0;
    for (g = 0; g < 5u; g++) { morphic_depth[g] = 0; synth_morphic_set((uint8_t)g, 0); }
    kiem_clear();
}
static void model_controls_reset(void)
{
    uint32_t g;
    morphic_held = 0;
    for (g = 0; g < 5u; g++) {
        if (morphic_depth[g] || gest_applied[g]) model_control_cc(g, 0u);
        morphic_depth[g] = 0;
        synth_morphic_set((uint8_t)g, 0);
    }
    kiem_clear();                                /* (a panic: the seed goes too) */
    fx_controls_reset();
}
static uint32_t myc_rnd = 0x2468ACEu;
static uint8_t flux_from = KB_SILENT, myc_root = KB_SILENT;   /* (for the model snapshot) */

/* The play models' state for the screen (docs/architecture/LIMINAL_PLAY_MODEL_FOLIO_UI.md §4, §7.1): written by the
 * audio side once a block (model_publish, keys_block), read by the main loop only through model_snapshot()
 * (a sequence count: a whole block's copy or nothing). Branches are MYCELIUM's real delayed events (later[] with
 * peer 0xFF): `wait` the scheduled ones (PREPARED: not sounding yet) with ms to go, `sound` those whose note on has
 * played and whose note off is still pending (ACTUAL). */
typedef struct {
    uint8_t model, held_n;
    uint8_t flux_sounding, flux_from, flux_n, flux_gliding;   /* KB_SILENT (0xFF): none */
    uint8_t flux_stack[8];
    uint8_t myc_root, nb_wait, nb_sound, pad;
    uint8_t b_wait[8], b_sound[8];
    uint16_t b_wait_ms[8];
    uint16_t totem_on;                                       /* a bit a key (0..11) */
    uint8_t totem_n[12], totem_note[12][3];
    uint32_t held;                                           /* the lower keys held (bits 0..11) */
} model_view_t;
static model_view_t model_view_buf;
static volatile uint32_t model_view_seq;

static void model_publish(void)                  /* audio, once a block: the snapshot */
{
    model_view_t *v = &model_view_buf;
    uint32_t k, j;
    model_view_seq++;
    RING_PUBLISH();
    v->model = sys.model;
    v->held = fm1_in.notes & 0xFFFu;
    v->held_n = 0;
    for (k = 0; k < 12u; k++)
        v->held_n += (uint8_t)(v->held >> k & 1u);
    v->flux_sounding = flux_sounding;
    v->flux_from = flux_from;
    v->flux_n = flux_n;
    for (k = 0; k < 8u; k++)
        v->flux_stack[k] = k < flux_n ? flux_stack[k] : KB_SILENT;
    v->flux_gliding = 0;
    for (k = 0; k < NVOICE; k++)
        if (voice[k].stage != ST_OFF && voice[k].note == flux_sounding && voice[k].glide != voice[k].inc)
            v->flux_gliding = 1;
    v->myc_root = myc_root;
    v->nb_wait = v->nb_sound = 0;
    for (k = 0; k < LATER_N; k++) {
        const net_ev_t *e = &later[k].e;
        if (!later[k].used || e->peer != 0xFFu)
            continue;
        if (e->type == EV_NOTE_ON && v->nb_wait < 8u) {
            uint32_t left = later[k].due - net_clock;
            v->b_wait_ms[v->nb_wait] = (uint16_t)(left / (FS / 1000u) > 65535u ? 65535u : left / (FS / 1000u));
            v->b_wait[v->nb_wait++] = e->note;
        } else if (e->type == EV_NOTE_OFF && v->nb_sound < 8u) {
            int pending_on = 0;                  /* (its on still waiting: it is not sounding yet) */
            for (j = 0; j < LATER_N; j++)
                pending_on |= later[j].used && later[j].e.peer == 0xFFu && later[j].e.type == EV_NOTE_ON &&
                              later[j].e.note == e->note;
            if (!pending_on)
                v->b_sound[v->nb_sound++] = e->note;
        }
    }
    v->totem_on = 0;
    for (k = 0; k < 12u; k++) {
        v->totem_on |= (uint16_t)((totem_on[k] ? 1u : 0u) << k);
        v->totem_n[k] = totem_n[k];
        for (j = 0; j < 3u; j++)
            v->totem_note[k][j] = totem_note[k][j];
    }
    RING_PUBLISH();
    model_view_seq++;
}

static int model_snapshot(model_view_t *out)     /* main loop: 0 a coherent copy, 1 none this time (keep the last) */
{
    uint32_t t, s;
    for (t = 0; t < 4u; t++) {
        s = model_view_seq;
        RING_PUBLISH();
        *out = model_view_buf;
        RING_PUBLISH();
        if (!(s & 1u) && s == model_view_seq)
            return 0;
    }
    return 1;
}

static void key_out(uint32_t on, uint32_t note, uint32_t ch)   /* the keys' notes to USB (and BLE) MIDI */
{
    if (on) {
        if (sys.midi_usb & 2u)
            midi_out_event(0x09u | (0x90u | ch) << 8 | (note & 127u) << 16 | KEY_VEL << 24);
    } else
        midi_out_event(0x08u | (0x80u | ch) << 8 | (note & 127u) << 16);
}

static int32_t key_note(uint32_t k)              /* the note a key plays in the model (KEYS, ORBIT) */
{
    int32_t base = KEY_BASE_NOTE + 12 * sys.octave;
    if (sys.model == PM_ORBIT)                   /* F, C, G, D, A, E, B, F#, ... folded into the key's octave */
        return base + 12 * (int32_t)(k / 12u) + (int32_t)((k % 12u) * 7u % 12u);
    return base + (int32_t)k;
}

static void note_on_key(uint32_t note, uint32_t vel, uint32_t k, uint32_t zones_extra)
{
    lm_ev_t e;
    if (key_dna_char != sys.character && sys.character < NCHAR)
        key_dna_load(sys.character);
    e.type = EV_NOTE_ON;
    e.src = SRC_KEY;
    e.note = (uint8_t)(note & 127u);
    e.vel = (uint8_t)vel;
    e.key = (uint8_t)k;
    e.zones = (uint8_t)((k < NKEYS ? key_dna[k] : ZONE_ALL) | zones_extra);
    ev_dispatch(&e);
}

static void later_note(uint32_t note, uint32_t vel, uint32_t on_ms, uint32_t len_ms)
{
    net_ev_t on = {EV_NOTE_ON, (uint8_t)note, (uint8_t)vel, ZONE_ALL, 0xFFu, 0, 0}, off = on;
    uint32_t k, put = 0;
    off.type = EV_NOTE_OFF;
    off.vel = 0;
    for (k = 0; k < LATER_N && put < 2u; k++)    /* (two free slots, or nothing: never an on without its off) */
        put += !later[k].used;
    if (put < 2u)
        return;
    for (k = 0, put = 0; k < LATER_N && put < 2u; k++)
        if (!later[k].used) {
            later[k].used = 1;
            later[k].e = put ? off : on;
            later[k].due = net_clock + (put ? on_ms + len_ms : on_ms) * (FS / 1000u);
            put++;
        }
}

static void model_reset(void)                    /* everything the models hold ends */
{
    uint32_t k, j;
    for (k = 0; k < NKEYS; k++) {
        if (kb_note[k] != KB_SILENT) {
            ev_note(EV_NOTE_OFF, SRC_KEY, kb_note[k], 0, k);
            key_out(0, kb_note[k], kb_ch[k]);
            kb_note[k] = KB_SILENT;
        }
        if (totem_on[k]) {
            for (j = 0; j < totem_n[k]; j++) {
                ev_note(EV_NOTE_OFF, SRC_KEY, totem_note[k][j], 0, k);
                key_out(0, totem_note[k][j], sys.midi_tx & 15u);
            }
            totem_on[k] = 0;
        }
    }
    for (k = 0; k < LATER_N; k++)                /* (MYCELIUM's branches not yet grown: an on dropped, an off whose
                                                  * on already sounded played now, never left out) */
        if (later[k].used && later[k].e.peer >= 0xFEu) {   /* (and the Behaviour Engine's) */
            later[k].used = 0;
            if (later[k].e.type == EV_NOTE_OFF)
                net_play(&later[k].e);
        }
    if (flux_sounding != KB_SILENT) {
        ev_note(EV_NOTE_OFF, SRC_KEY, flux_sounding, 0, 0xFFu);
        key_out(0, flux_sounding, sys.midi_tx & 15u);
    }
    flux_n = 0;
    flux_sounding = flux_from = myc_root = KB_SILENT;
}

static void model_down(uint32_t k)
{
    int32_t n;
    if (k >= 12u) return;
    n = key_note(k);
    uint32_t ch = sys.midi_tx & 15u;
    if (n < 0 || n > 127)
        return;
    switch (sys.model) {
    case PM_FLUX:
        if (flux_n < 8u)
            flux_stack[flux_n++] = (uint8_t)k;
        if (flux_sounding != KB_SILENT && ev_held[flux_sounding] == 1u && !ev_held[n] &&
            synth_glide(flux_sounding, (uint32_t)n)) {
            ev_held[flux_sounding] = 0;          /* (the one voice moves: the bookkeeping with it) */
            ev_held[n] = 1;
            key_out(0, flux_sounding, ch);
        } else {                                 /* (no glide possible: the old note ends, the new one starts) */
            if (flux_sounding != KB_SILENT) {
                ev_note(EV_NOTE_OFF, SRC_KEY, flux_sounding, 0, k);
                key_out(0, flux_sounding, ch);
            }
            note_on_key((uint32_t)n, KEY_VEL, k, 0);
        }
        flux_from = flux_sounding;               /* (the screen: where the stream came from) */
        flux_sounding = (uint8_t)n;
        key_out(1, (uint32_t)n, ch);
        break;
    case PM_TOTEM:
        if (totem_on[k]) {                       /* the object ends */
            uint32_t j;
            for (j = 0; j < totem_n[k]; j++) {
                ev_note(EV_NOTE_OFF, SRC_KEY, totem_note[k][j], 0, k);
                key_out(0, totem_note[k][j], ch);
            }
            totem_on[k] = 0;
            break;
        }
        totem_on[k] = 1;
        totem_n[k] = 1;
        totem_note[k][0] = (uint8_t)n;
        if (k >= 8u) {                           /* the upper four pitch keys: a chord object */
            uint32_t m = (uint32_t)n % 12u, minor = m == 1u || m == 3u || m == 6u || m == 8u || m == 10u;
            totem_note[k][1] = (uint8_t)clamp(n + (minor ? 3 : 4), 0, 127);
            totem_note[k][2] = (uint8_t)clamp(n + 7, 0, 127);
            totem_n[k] = 3;
        }
        {
            uint32_t j;
            for (j = 0; j < totem_n[k]; j++) {
                note_on_key(totem_note[k][j], KEY_VEL, k, k >= 4u && k < 8u ? ZONE_PULSE : 0u);
                key_out(1, totem_note[k][j], ch);
            }
        }
        break;
    default:                                     /* KEYS, ORBIT, MYCELIUM */
        kb_note[k] = (uint8_t)n;
        kb_ch[k] = (uint8_t)ch;
        note_on_key((uint32_t)n, KEY_VEL, k, 0);
        key_out(1, (uint32_t)n, ch);
        if (sys.model == PM_MYCELIUM) {          /* branches: thirds and fifths, a step of the beat apart */
            myc_root = (uint8_t)n;               /* (the screen: the root its branches grow from) */
            uint32_t step = 15000u / (sys.bpm ? sys.bpm : 120u), d, at = 0, v = KEY_VEL;   /* (1/16 of a beat x 4: 1/8) */
            int32_t m = n;
            for (d = 0; d < 3u; d++) {
                uint32_t r = (myc_rnd = myc_rnd * 1664525u + 1013904223u) >> 28;
                m += r < 6u ? 4 : r < 11u ? 3 : 7;      /* (a major third, a minor third, a fifth) */
                if (m > 108)
                    m -= 24;
                at += step * (1u + (r & 1u));
                v = v * 2u / 3u;
                later_note((uint32_t)m, v, at, step);
            }
        }
        break;
    }
}

static void model_up(uint32_t k)
{
    uint32_t ch = sys.midi_tx & 15u;
    if (k >= 12u) return;
    if (sys.model == PM_FLUX) {
        uint32_t i, j;
        for (i = j = 0; i < flux_n; i++)         /* (out of the stack) */
            if (flux_stack[i] != k)
                flux_stack[j++] = flux_stack[i];
        flux_n = (uint8_t)j;
        if (flux_sounding == KB_SILENT)
            return;
        if (flux_n) {                            /* back to the last key still held */
            int32_t n = key_note(flux_stack[flux_n - 1u]);
            if (n >= 0 && n <= 127 && (uint32_t)n != flux_sounding && ev_held[flux_sounding] == 1u && !ev_held[n] &&
                synth_glide(flux_sounding, (uint32_t)n)) {
                key_out(0, flux_sounding, ch);
                ev_held[flux_sounding] = 0;
                ev_held[n] = 1;
                flux_from = flux_sounding;
                flux_sounding = (uint8_t)n;
                key_out(1, (uint32_t)n, ch);
            }
            return;
        }
        ev_note(EV_NOTE_OFF, SRC_KEY, flux_sounding, 0, k);
        key_out(0, flux_sounding, ch);
        flux_sounding = KB_SILENT;
        return;
    }
    if (sys.model == PM_TOTEM)
        return;                                  /* (objects stay until pressed again) */
    if (kb_note[k] != KB_SILENT) {
        ev_note(EV_NOTE_OFF, SRC_KEY, kb_note[k], 0, k);
        key_out(0, kb_note[k], kb_ch[k]);
        kb_note[k] = KB_SILENT;
    }
}

static void model_follow(void)                   /* the model changed: what the old one held ends */
{
    if (sys.model != pm_was) {
        model_reset();
        pm_was = sys.model;
    }
}
