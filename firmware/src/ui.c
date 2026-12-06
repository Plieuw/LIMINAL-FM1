/* SPDX-License-Identifier: GPL-3.0-only */
#include "fx.h"
#include "cosmo.h"
#include "glyph.h"
/* LIMINAL basis: the screen, the LEDs, the buttons and the saved settings. Main loop only.
 *
 * The screen is one canvas (the design documents: no virtual buttons or menus), in two parts:
 *   top     the character, the mode, the five zones with their levels and the couplings between them (arcs)
 *   bottom  the constellation: every sounding voice where it is (across: SPACE, up: PITCH, size: its level, a ring:
 *           TIMBRE); then the note, octave, voices, tempo, the second core, the audio load, a status line
 * Controls:
 *   PRESETS   the character (Basis, Matrix, Organism, Pulse, Dream, Chaos, Resonance): levels, couplings, mode
 *   SELECT    the mode: MATRIX, MORPH, ECOSYSTEM
 *   KNOB 1..4 the levels of TIMBRE, MOTION, RHYTHM, SPACE
 *   ALGORITHM the tempo (RHYTHM); with HOME held: how strongly the couplings act
 *   HOME held + PRESETS  the play model (KEYS, ORBIT, MYCELIUM, FLUX, TOTEM: models.c)
 *   HOME held + SELECT   the visual world (CONSTELLATION, ORGANISM, TERRAIN, MANUSCRIPT)
 *   OCT- / OCT+ the octave (both held 5 s: update mode, main.c); SAVE keeps all of it
 *   GLO       the NETWORK view (BLE MIDI, the start of SYNAPTIC), connected as on HAWK CHUA's BLE MIDI page:
 *             KNOB 1 BLE MODE (OFF, DEVICE, HOST: turning it starts the radio), KNOB 2 SCAN, KNOB 3 the DEVICE,
 *             KNOB 4 LINK (connect / disconnect). GLO again: back. The radio is off at every power-on (builds without
 *             BLE say so)
 *   GLO 2x    the SYNAPTIC view: the other nodes and how they are reached (a line: direct; dotted: through others),
 *             PRESETS the peer, KNOB 1 MODE (PLAY, ECHO, CALL, MUTATION, GRAFT), KNOB 2 SEND, KNOB 3 RECEIVE (NONE,
 *             NOTES, LEVELS, ALL), KNOB 4 INFLUENCE (synnet.c)
 *   GLO 3x    the DIAG view: the hardware audit's numbers (KNOB 1 clears the peaks). GLO 4x: back */
#define UI_VERSION FELUCCA_VERSION
#define UI_PALETTE 4u                    /* VIOLET (build/gen/ui_palettes.h) */
#define SET_MAGIC 0x4C494D32u            /* "LIM2": v0.1 .. v0.2 (read, moved over) */

static uint8_t fm1_emu;                  /* an emulated FM-1 (a browser's): the main loop paces slower */
static uint8_t ui_force = 1;             /* redraw everything (after the splash, the update screen) */
static char ui_event[24];
static uint32_t ui_event_ms;
static uint8_t ui_focus_knob = 0xFFu;       /* last physical K1..K4 used in the Morphic page */
static uint32_t ui_focus_ms;
static fx_snapshot_t ui_fx_cache;
static uint8_t ui_fx_cache_valid;

static void ui_fx_refresh(void)
{
    fx_snapshot_t next;
    if (fx_layer && fx_snapshot(&next) == 0) {
        ui_fx_cache = next;
        ui_fx_cache_valid = 1u;
    }
}

static int32_t ui_fx_value(uint32_t k)
{
    if (!ui_fx_cache_valid)
        return fx_lvl[k];
    switch (k) {
    case 0: return ui_fx_cache.matter;
    case 1: return ui_fx_cache.motion;
    case 2: return ui_fx_cache.time;
    default: return ui_fx_cache.space;
    }
}

static int ui_focus_active(void)
{
    return ui_focus_knob < 4u && ui_focus_ms && fm1_ms - ui_focus_ms < 1800u;
}

static void ui_focus_set(uint32_t knob)
{
    if (knob < 4u) {
        ui_focus_knob = (uint8_t)knob;
        ui_focus_ms = fm1_ms;
    }
}

static void ui_say(const char *s)        /* the status line, for 2 s */
{
    str_cpy(ui_event, s, sizeof ui_event);
    ui_event_ms = fm1_ms | 1u;
}

static void ui_cat(char *d, uint32_t n, const char *s)
{
    uint32_t i = 0;
    while (i + 1u < n && d[i])
        i++;
    while (i + 1u < n && *s)
        d[i++] = *s++;
    d[i] = 0;
}

static void style_apply(void)
{
    palette_set(UI_PALETTE);
    ui_force = 1;
}

/* ---------------------------------------------------------- settings --- */
/* The saved state (Musical Memory MVP, blueprint §6): one versioned record, checked by a CRC, written only by SAVE
 * (main loop, never the audio side). Older records are read and moved over; a damaged one is ignored (the defaults
 * play). tests/ui_shot.c: round trip, a damaged CRC, an older version, a cut-off record, LIM2. */
#define SET_MAGIC3 0x4C494D33u           /* "LIM3" */
#define SET_VERSION 3u
typedef struct {
    uint32_t magic;
    uint16_t version, size;              /* SET_VERSION, sizeof: a later firmware reads what it knows */
    int8_t octave;
    uint8_t character, species_version, mode;
    uint8_t lvl[4];
    uint8_t bpm, coupling, model, world;
    uint16_t node_id, pad;
    uint32_t seed;
    uint8_t motif_n, motif_note[8];      /* (v0.5: the Behaviour Engine's memory; older records end before it) */
    uint8_t pad2[3];
    uint16_t motif_at[8], motif_len[8];
    uint8_t hyb[2], pad3[2];             /* (v0.7: HYBRID's parents) */
    uint32_t crc;                        /* CRC-32 of everything before it */
} settings_t;
#define SET3_MIN 32u                     /* the first LIM3 records (v0.3, v0.4): up to the seed and the CRC */
typedef struct {                         /* LIM2 (v0.1 .. v0.2): read, never written */
    uint32_t magic;
    int8_t octave;
    uint8_t character, mode, bpm;
    uint8_t lvl[4];
    uint8_t coupling, pad[3];
    uint16_t node_id;                    /* (v0.2 only) */
    uint8_t model, world;                /* (v0.2 only) */
} settings2_t;
static uint32_t settings_from;           /* the record found at power-on: 0 none, 2 LIM2, 3 LIM3, 0xBAD damaged */
static uint32_t fl_jedec_id;             /* the flash chip's JEDEC ID (the DIAG view) */

static uint32_t crc32(const void *p, uint32_t n)
{
    const uint8_t *b = (const uint8_t *)p;
    uint32_t c = 0xFFFFFFFFu, k;
    while (n--) {
        c ^= *b++;
        for (k = 0; k < 8u; k++)
            c = c >> 1 ^ (0xEDB88320u & (0u - (c & 1u)));
    }
    return ~c;
}

static void character_load(uint32_t ch)          /* its levels and mode (the knobs then change them) */
{
    uint32_t j;
    ch %= NCHAR;
    if (ch == CH_HYBRID)
        hyb_ready();
    sys.character = (uint8_t)ch;
    sys.mode = CHARACTERS[ch].mode;
    for (j = 0; j < 4u; j++)
        sys.lvl[j] = CHARACTERS[ch].lvl[j];
    if (CHARACTERS[ch].model_p1)                 /* (a species: its play model, its world, its seed) */
        sys.model = (uint8_t)(CHARACTERS[ch].model_p1 - 1u);
    if (CHARACTERS[ch].world_p1)
        sys.world = (uint8_t)(CHARACTERS[ch].world_p1 - 1u);
    sys.seed = CHARACTERS[ch].seed ? CHARACTERS[ch].seed : 0x9E3779B9u * (ch + 1u);
}

static void settings_boot(void)          /* power-on, before the audio */
{
    uint32_t f = irq_save();
    fl_jedec_id = FL_FAR(fl_jedec_ram)();
    flash_ok = fl_id_ok(fl_jedec_id);    /* (either flash chip the FM-1 ships with: fm1_flash.h) */
    if (fl_emulated())
        fm1_emu = 1;
    irq_restore(f);
    sys.octave = 0;                      /* the defaults (what plays when nothing good is saved) */
    sys.bpm = 120;
    sys.coupling = 100;
    sys.model = 0;
    sys.world = 0;
    character_load(0);
    settings_from = 0;
    syn_id = 0;
    if (flash_ok) {
        union { settings_t v3; settings2_t v2; uint8_t raw[128]; } r;
        int n;
        memset(&r, 0, sizeof r);
        n = st_load(OBJ_SETTINGS, &r, sizeof r);
        uint32_t want = 0;
        if (n >= (int)SET3_MIN && r.v3.size >= SET3_MIN && r.v3.size <= (uint32_t)n)
            memcpy(&want, r.raw + r.v3.size - 4u, 4);    /* (the CRC sits last; memcpy: any alignment) */
        if (n >= (int)SET3_MIN && r.v3.magic == SET_MAGIC3 && r.v3.size >= SET3_MIN &&
            r.v3.size <= (uint32_t)n && crc32(&r.v3, r.v3.size - 4u) == want) {
            /* (a later, longer record: its first fields are these) */
            uint32_t j;
            settings_from = 3;
            if (r.v3.size >= __builtin_offsetof(settings_t, pad3) + 4u && r.v3.hyb[0] < CH_HYBRID &&
                r.v3.hyb[1] < CH_HYBRID && r.v3.hyb[0] != r.v3.hyb[1]) {   /* (v0.7 on: before the character) */
                hyb_pair[0] = r.v3.hyb[0];
                hyb_pair[1] = r.v3.hyb[1];
            }
            sys.octave = (int8_t)clamp(r.v3.octave, OCT_MIN, OCT_MAX);
            character_load(r.v3.character % NCHAR);
            sys.mode = (uint8_t)(r.v3.mode % NMODES);
            for (j = 0; j < 4u; j++)
                sys.lvl[j] = r.v3.lvl[j] & 127u;
            sys.bpm = (uint8_t)clamp(r.v3.bpm, 40, 240);
            sys.coupling = r.v3.coupling & 127u;
            sys.model = (uint8_t)(r.v3.model % NPM);
            sys.world = (uint8_t)(r.v3.world % 4u);
            syn_id = r.v3.node_id & 0x3FFFu;
            if (r.v3.seed)
                sys.seed = r.v3.seed;
            beh_mem.n = 0;
            if (r.v3.size >= __builtin_offsetof(settings_t, hyb) + 4u && r.v3.motif_n >= 2u && r.v3.motif_n <= 8u) {   /* (v0.5 on) */
                beh_mem.n = r.v3.motif_n;
                for (j = 0; j < beh_mem.n; j++) {
                    beh_mem.note[j] = r.v3.motif_note[j] & 127u;
                    beh_mem.at[j] = (uint16_t)clamp(r.v3.motif_at[j], 0, 20000);
                    beh_mem.len[j] = (uint16_t)clamp(r.v3.motif_len[j], 1, 8000);
                }
            }
        } else if (n >= 16 && r.v2.magic == SET_MAGIC) {   /* LIM2: moved over (no CRC to check: every field clamped) */
            uint32_t j;
            settings_from = 2;
            sys.octave = (int8_t)clamp(r.v2.octave, OCT_MIN, OCT_MAX);
            character_load(r.v2.character % NCHAR);
            sys.mode = (uint8_t)(r.v2.mode % NMODES);
            sys.bpm = (uint8_t)clamp(r.v2.bpm, 40, 240);
            sys.coupling = r.v2.coupling & 127u;
            for (j = 0; j < 4u; j++)
                sys.lvl[j] = r.v2.lvl[j] & 127u;
            if (n >= (int)sizeof(settings2_t)) {
                syn_id = r.v2.node_id & 0x3FFFu;
                sys.model = (uint8_t)(r.v2.model % NPM);
                sys.world = (uint8_t)(r.v2.world % 4u);
            }
        } else if (n > 0)
            settings_from = 0xBADu;              /* (damaged or unknown: the defaults play, the next SAVE replaces it) */
    }
    if (!syn_id) {                               /* a new node: an identity from the clock (kept by the next SAVE) */
        uint32_t t = fm1_ticks() * 2654435761u ^ fm1_ms * 40503u;
        syn_id = (uint16_t)(1u + (t >> 7) % 0x3FFEu);
    }
}

static int settings_save(void)           /* 0 = saved */
{
    settings_t s;
    uint32_t j;
    if (!flash_ok)
        return 1;
    memset(&s, 0, sizeof s);
    s.magic = SET_MAGIC3;
    s.version = SET_VERSION;
    s.size = sizeof s;
    s.octave = sys.octave;
    s.character = sys.character;
    s.species_version = SPECIES_VERSION;
    s.mode = sys.mode;
    for (j = 0; j < 4u; j++)
        s.lvl[j] = sys.lvl[j];
    s.bpm = sys.bpm;
    s.coupling = sys.coupling;
    s.model = sys.model;
    s.world = sys.world;
    s.node_id = syn_id;
    s.seed = sys.seed;
    if (beh.n >= 2u && beh.step == 0u)           /* (a motif just played and not yet answered: that one) */
        beh_remember();
    s.motif_n = beh_mem.n;
    for (j = 0; j < beh_mem.n && j < 8u; j++) {
        s.motif_note[j] = beh_mem.note[j];
        s.motif_at[j] = beh_mem.at[j];
        s.motif_len[j] = beh_mem.len[j];
    }
    s.hyb[0] = hyb_pair[0];
    s.hyb[1] = hyb_pair[1];
    s.crc = crc32(&s, sizeof s - 4u);
    return st_save(OBJ_SETTINGS, &s, sizeof s);
}

/* ------------------------------------------------------------ screen --- */
static const char *const ZONE_NAME[ND] = {"PITCH", "MATERIE", "LEVEN", "PULSE", "WERELD"};
static const char *const ZONE_CELL[ND] = {"PITCH", "MATERIE", "LEVEN", "PULSE", "WERELD"};
static const char *const MODEL_GRAMMAR[NPM] = {"CHROMATIC", "FIFTHS", "BRANCH", "GLIDE", "OBJECT"};

static void note_name(char *b, uint32_t n)
{
    static const char *const NN[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    char v[8];
    str_cpy(b, NN[n % 12u], 8);
    fmt_int(v, (int32_t)(n / 12u) - 1);
    ui_cat(b, 8, v);
}

/* -------------------------------------------------------------- diag --- */
/* The DIAG view (GLO 3x): the hardware audit's numbers (docs/engineering/FM1_HARDWARE_PROFILE.md), read on the device.
 * Peaks since power-on; KNOB 1 clears them. Reading only: nothing here changes how anything runs. */
static void hex4(char *b, uint32_t v);
extern uint32_t _data_start[], _bss_end[], _pool_start[], _pool_end[];   /* (app.ld) */
#define _ustack_top _guard1                      /* (app.ld: the main stack ends where guard band 1 starts) */
#define STACK_MARK 0x5AA5C33Cu
static struct { uint32_t ui_us, ui_us_max, stack_painted; } diag;

static void diag_stack_paint(void)               /* main.c, first thing: the free part of the main stack marked */
{
    volatile uint32_t here = 0;
    uint32_t *p = (uint32_t *)((uintptr_t)_ustack_lo + 256u), *e = (uint32_t *)((uintptr_t)&here - 1024u);
    if ((uintptr_t)&here <= (uintptr_t)_ustack_lo || (uintptr_t)&here > (uintptr_t)_ustack_top)
        return;                                  /* (not on the main stack: nothing marked, the view says so) */
    while (p < e)
        *p++ = STACK_MARK;
    diag.stack_painted = 1;
}

static uint32_t diag_stack_used(void)            /* bytes of the main stack ever used (marks overwritten) */
{
    const uint32_t *p = (const uint32_t *)((uintptr_t)_ustack_lo + 256u);
    if (!diag.stack_painted)
        return 0;
    while ((uintptr_t)p < (uintptr_t)_ustack_top && *p == STACK_MARK)
        p++;
    return (uint32_t)((uintptr_t)_ustack_top - (uintptr_t)p);
}

static void diag_line(int32_t y, const char *a, int32_t v1, const char *b, int32_t v2, const char *c)
{
    char t[48], n[12];
    str_cpy(t, a, sizeof t);
    if (v1 >= 0) { fmt_int(n, v1); ui_cat(t, sizeof t, n); }
    ui_cat(t, sizeof t, b);
    if (v2 >= 0) { fmt_int(n, v2); ui_cat(t, sizeof t, n); }
    ui_cat(t, sizeof t, c);
    cv_text(6, y, &AF_S, t, T_TEXT);
}

static void draw_diag(void)                      /* the top, in the DIAG view: rows 0 .. 115 */
{
    char t[40], h[8];
    uint32_t half_us = HALF_FRAMES * 1000000u / 44118u;   /* (2,901 us: the time one half may take) */
    cv_begin(240, 116, T_BG);
    str_cpy(t, "DIAG  ", sizeof t);
    ui_cat(t, sizeof t, UI_VERSION);
    ui_cat(t, sizeof t, "  NODE ");
    hex4(h, syn_id);
    ui_cat(t, sizeof t, h);
    cv_text(6, 2, &AF_S, t, T_THEME);
    str_cpy(t, "FLASH ", sizeof t);
    hex4(h, fl_jedec_id >> 8);
    ui_cat(t, sizeof t, h);
    hex4(h, fl_jedec_id & 0xFFu);
    ui_cat(t, sizeof t, h + 2);
    ui_cat(t, sizeof t, flash_ok ? " OK  SAVED " : " ??  SAVED ");
    ui_cat(t, sizeof t, settings_from == 3u ? "LIM3" : settings_from == 2u ? "LIM2" : settings_from ? "BAD" : "NONE");
    cv_text(6, 16, &AF_S, t, T_TEXT);
    diag_line(30, "HALF ", (int32_t)felucca_dbg.last_us, " MAX ", (int32_t)felucca_dbg.max_us, "");
    {
        char u[12];
        str_cpy(t, " / ", sizeof t);
        fmt_int(u, (int32_t)half_us); ui_cat(t, sizeof t, u);
        ui_cat(t, sizeof t, " US  LATE ");
        fmt_int(u, (int32_t)felucca_dbg.late); ui_cat(t, sizeof t, u);
        cv_text(130, 30, &AF_S, t, T_MID);
    }
    diag_line(44, "CPU ", (int32_t)(sys.cpu_q8 * 100u / 256u), "%  PEAK ",
              (int32_t)(felucca_dbg.max_us * 100u / half_us), "%");
    diag_line(58, "VOICES ", sys.voices, " ALLOWED ", synth_max, "");
    {
        char u[12];
        str_cpy(t, "MIN ", sizeof t);
        fmt_int(u, synth_max_min); ui_cat(t, sizeof t, u);
        cv_text(170, 58, &AF_S, t, T_MID);
    }
#if FELUCCA_CPU2
    diag_line(72, fm1_c1_on ? "CORE 2 ON  WAIT " : fm1_c1_gave_up ? "CORE 2 GAVE UP  WAIT " : "CORE 2 OFF  WAIT ",
              (int32_t)(fm1_c1_wait_max / FM1_TICKS_PER_US), " US  STACK ", (int32_t)fm1_cpu1_stack_used(), "");
#else
    diag_line(72, "ONE CORE (BUILT WITHOUT CORE 2)", -1, "", -1, "");
#endif
    diag_line(86, "RAM ", (int32_t)((uintptr_t)_bss_end - (uintptr_t)_data_start) / 1024, "K+",
              (int32_t)((uintptr_t)_pool_end - (uintptr_t)_pool_start) / 1024, "K");
    {
        char u[12];
        str_cpy(t, "STACK ", sizeof t);
        if (diag.stack_painted) {
            fmt_int(u, (int32_t)diag_stack_used()); ui_cat(t, sizeof t, u);
            ui_cat(t, sizeof t, " B");
        } else
            ui_cat(t, sizeof t, "?");
        cv_text(120, 86, &AF_S, t, T_TEXT);
    }
    diag_line(100, "UI ", (int32_t)(diag.ui_us / 1000u), " MS  MAX ", (int32_t)(diag.ui_us_max / 1000u), " MS");
    {
        char u[12];
        str_cpy(t, "NET DROP ", sizeof t);
        fmt_int(u, (int32_t)(net_in_drop + net_out_drop + syn.drop)); ui_cat(t, sizeof t, u);
        cv_text(150, 100, &AF_S, t, T_MID);
    }
    cv_blit(0, 0);
}

static void diag_clear(void)                     /* KNOB 1 in the DIAG view: the peaks start again */
{
    felucca_dbg.max_us = 0;
    felucca_dbg.late = 0;
    diag.ui_us_max = 0;
    synth_max_min = synth_max;
#if FELUCCA_CPU2
    fm1_c1_wait_max = 0;
#endif
}

/* ----------------------------------------------------------- network --- */
enum { PAGE_MORPHIC, PAGE_NETWORK, PAGE_SYNAPTIC, PAGE_DIAG };
static uint8_t syn_sel;                          /* the peer the SYNAPTIC view points at (router slot) */
static uint8_t net_cursor, net_place_cursor;      /* K3 selects MIDI peer; PRESETS selects a PLACE orbit */
static const char *const ROLE_NAME[3] = {"OFF", "DEVICE", "HOST"};
static const char *const BLE_ST_NAME[7] = {"OFF", "ADVERTISING", "SCANNING", "CONNECTING", "CONNECTED", "MIDI READY",
                                           "ERROR"};

static void draw_network(void)                   /* shared live folio: MIDI link plus selected PLACE presences */
{
    uint32_t st = ble_app_status(), n = ble_app_scan_count();
    uint32_t pn = ble_app_presence_count(), i;
    char b[40], name[24], val[4][24];
    uint8_t strength = 0, confidence = 0;
    uint32_t age = 0;
    int selected = 0;
    cv_begin(240, 116, T_BG);
    cv_text(8, 4, &AF_S, "LIMINAL  /  NETWORK", T_THEME);
    cv_text_r(232, 4, &AF_S, INF_NAME[inf_sel % 5u], inf_enable ? T_ACCENT : T_DIM, T_BG);   /* (SELECT: the influence) */
#if !FELUCCA_BLE_RUNTIME
    cv_text(ink_in(&AF_M, "NO BLE IN THIS BUILD", 240), 40, &AF_M, "NO BLE IN THIS BUILD", T_TEXT);
    cv_text(ink_in(&AF_S, "INSTALL LIMINAL-BLE.FWSC", 240), 64, &AF_S, "INSTALL LIMINAL-BLE.FWSC", T_MID);
    (void)st; (void)n; (void)pn; (void)i; (void)b; (void)name; (void)val;
    (void)strength; (void)confidence; (void)age; (void)selected;
#else
    /* Six small orbit positions share the manuscript's central folio. Their radius is relative signal only,
       never a claim about physical direction or metres. */
    {
        const int32_t cx = 120, cy = 40, radius = 27;
        cv_frame(cx - 5, cy - 5, 11, 11, T_THEME);
        cv_rect(cx - 1, cy - 1, 3, 3, T_ACCENT);
        for (i = 0; i < 6u; i++) {
            uint32_t th = i * 0x2AAAAAAAu;
            int present = ble_app_presence_device((uint8_t)i, name, &strength, &confidence, &age, &selected) == 0;
            int32_t orbit_r = present ? 18 + (int32_t)(255u - strength) * 12 / 255 : radius;
            int32_t x = cx + (int32_t)((int64_t)sine_at(th + 0x40000000u) * orbit_r >> 23);
            int32_t y = cy + (int32_t)((int64_t)sine_at(th) * orbit_r >> 23);
            int32_t dx = x - cx, dy = y - cy;
            if (present) {
                if (selected)
                    net_place_cursor = (uint8_t)i;  /* keep the highlighted name aligned after expiry/reordering */
                uint16_t ink = selected ? T_ACCENT : confidence > 96u ? T_THEME : T_MID;
                cv_line(cx + dx / 3, cy + dy / 3, x, y, selected ? T_THEME : T_DIM);
                if (selected) cv_frame(x - 5, y - 5, 11, 11, T_SEL);
                cv_rect(x - 2, y - 2, 5, 5, ink);
                if (confidence < 64u)
                    cv_pset(x + 4, y - 4, T_DIM);
            } else {
                cv_pset(x, y, T_LINE);
            }
        }
        if (pn && net_place_cursor >= pn)
            net_place_cursor = 0;
        if (pn) {
            (void)ble_app_presence_device(net_place_cursor, name, &strength, &confidence, &age, &selected);
            str_cpy(b, selected ? "ORBIT  " : "UNCLAIMED  ", sizeof b);
            ui_cat(b, sizeof b, name[0] ? name : "ANONYMOUS");
            cv_text(ink_in(&AF_S, b, 240), 67, &AF_S, b, selected ? T_ACCENT : T_TEXT);
            str_cpy(b, "SIGNAL ", sizeof b);
            fmt_int(val[0], (int32_t)(strength * 100u / 255u)); ui_cat(b, sizeof b, val[0]);
            ui_cat(b, sizeof b, "%  CONF ");
            fmt_int(val[0], confidence * 100 / 255); ui_cat(b, sizeof b, val[0]);
            ui_cat(b, sizeof b, "%  AGE ");
            fmt_int(val[0], (int32_t)(age / 100u) / 10); ui_cat(b, sizeof b, val[0]);
            ui_cat(b, sizeof b, "s");
            cv_text(ink_in(&AF_S, b, 240), 79, &AF_S, b, T_MID);
        } else {
            cv_text(ink_in(&AF_S, "NO PRESENCE YET  /  TURN K2 TO SCAN", 240), 72, &AF_S,
                    "NO PRESENCE YET  /  TURN K2 TO SCAN", T_MID);
        }
    }
    {
        uint32_t k;
        static const char *const LBL[4] = {"K1 MODE", "K2 SCAN", "K3 PEER", "K4 LINK"};
        str_cpy(val[0], ROLE_NAME[ble_app_mode() % 3u], sizeof val[0]);
        str_cpy(val[1], st == BLE_APP_ST_SCANNING ? "SCANNING" : "START", sizeof val[1]);
        if (n) {
            if (net_cursor >= n) net_cursor = 0;
            if (ble_app_scan_device(net_cursor, val[2], 0) != 0 || !val[2][0])
                str_cpy(val[2], "UNKNOWN", sizeof val[2]);
        } else str_cpy(val[2], "NONE", sizeof val[2]);
        str_cpy(val[3], BLE_ST_NAME[st < 7u ? st : 6u], sizeof val[3]);
        for (k = 0; k < 4u; k++) {
            int32_t x = (int32_t)(k & 1u) * 120, y = 91 + (int32_t)(k >> 1) * 12;   /* (AF_S: 12 px a row; 116 tall) */
            cv_text(x + 4, y, &AF_S, LBL[k], T_MID);
            {   /* (a long name is cut to the room left of it, with a dot) */
                int32_t room = 112 - 6 - text_w(&AF_S, LBL[k]);
                uint32_t len = 0;
                while (val[k][len]) len++;
                while (len > 1u && text_w(&AF_S, val[k]) > room) {
                    val[k][--len] = 0;
                    val[k][len - 1u] = '.';
                }
            }
            cv_text_r(x + 116, y, &AF_S, val[k], k == 3u && st == BLE_APP_ST_READY ? T_THEME : T_TEXT, T_BG);
        }
    }
#endif
    cv_blit(0, 0);
}

static void hex4(char *b, uint32_t v)
{
    uint32_t i;
    for (i = 0; i < 4u; i++)
        b[i] = "0123456789ABCDEF"[(v >> (12u - 4u * i)) & 15u];
    b[4] = 0;
}

static int syn_sel_valid(void)                   /* the pointed-at peer is live; else the first that is */
{
    uint32_t k;
    if (syn_sel < SN_PEERS && syn.peer[syn_sel].live)
        return 1;
    for (k = 0; k < SN_PEERS; k++)
        if (syn.peer[k].live) {
            syn_sel = (uint8_t)k;
            return 1;
        }
    return 0;
}

static void draw_synaptic(void)                  /* the top, in the SYNAPTIC view: rows 0 .. 115 */
{
    char b[24];
    uint32_t k, n = 0, live[SN_PEERS], i;
    int flash = fm1_ms - syn_flash_ms < 150u;
    cv_begin(240, 116, T_BG);
    cv_text(8, 4, &AF_S, "SYNAPTIC", T_MID);
    str_cpy(b, "NODE ", sizeof b);
    hex4(b + 5, syn_id);
    cv_text_r(232, 4, &AF_S, b, T_THEME, T_BG);
    for (k = 0; k < SN_PEERS; k++)
        if (syn.peer[k].live)
            live[n++] = k;
    cv_rect(16, 34, 10, 10, flash ? T_TEXT : T_ACCENT);   /* this node */
    for (i = 0; i < n; i++) {                    /* the peers, and how each is reached */
        const sn_peer_t *p = &syn.peer[live[i]];
        int32_t x = n == 1u ? 200 : 70 + (int32_t)(i * 150u / (n - 1u)), y = i & 1u ? 50 : 24, t, len;
        uint16_t c = live[i] == syn_sel ? T_THEME : T_MID;
        len = x - 26;
        for (t = 0; t < len; t++)                /* (direct: solid; through other nodes: dotted) */
            if (p->hops <= 1u || (t / 3) % 2 == 0)
                cv_pset(26 + t, 39 + (y + 5 - 39) * t / len, c);
        if (live[i] == syn_sel)
            cv_rect(x - 1, y - 1, 12, 12, T_SEL);
        cv_rect(x, y, 10, 10, c);
    }
    if (!n) {
        cv_text(ink_in(&AF_S, "NO PEERS: CONNECT BLE (GLO)", 240), 64, &AF_S, "NO PEERS: CONNECT BLE (GLO)", T_MID);
        cv_blit(0, 0);
        return;
    }
    (void)syn_sel_valid();
    {
        const sn_peer_t *p = &syn.peer[syn_sel];
        peer_cfg_t *c = syn_cfg(syn_sel);
        static const char *const LBL[4] = {"1 MODE", "2 SEND", "3 RECEIVE", "4 INFL."};
        char val[4][16];
        str_cpy(b, "PEER ", sizeof b);
        hex4(b + 5, p->id);
        ui_cat(b, sizeof b, "  ");
        ui_cat(b, sizeof b, p->ncaps ? CHARACTERS[p->caps[0] % NCHAR].name : "?");
        ui_cat(b, sizeof b, p->hops > 1u ? "  (RELAYED)" : "");
        cv_text(8, 62, &AF_S, b, T_TEXT);
        str_cpy(val[0], IM_NAME[c->mode % NIM], 16);
        str_cpy(val[1], SEND_NAME[c->send % NSEND], 16);
        str_cpy(val[2], SEND_NAME[c->recv % NSEND], 16);
        fmt_int(val[3], c->influence);
        for (i = 0; i < 4u; i++) {
            int32_t x = (int32_t)(i * 60u);
            cv_text(x + 4, 80, &AF_S, LBL[i] + 2, T_MID);
            cv_text(x + 4, 94, &AF_S, val[i], T_TEXT);
        }
    }
    cv_blit(0, 0);
}

static uint32_t top_key(void)                    /* what the top shows: redrawn when it changes */
{
    uint32_t h = 2166136261u, v[19] = {sys.character, sys.model, sys.mode, sys.lvl[0], sys.lvl[1], sys.lvl[2],
                                       sys.lvl[3], sys.coupling, sys.world, fx_layer, 0, 0, 0,
                                       ui_focus_active() ? (uint32_t)ui_focus_knob + 1u : 0u,
                                       (uint32_t)ui_focus_active(), 0, 0, 0, 0}, i;
    if (fx_layer) {
        ui_fx_refresh();
        if (ui_fx_cache_valid) {
            v[10] = ui_fx_cache.lfo_phase >> 8; /* phase changes drive the moving marks */
            v[11] = ui_fx_cache.wet_peak >> 7;  /* measured signal decay changes the ink */
            v[12] = ((uint32_t)ui_fx_cache.time << 8) | ui_fx_cache.space;
            v[15] = ui_fx_cache.matter;
            v[16] = ui_fx_cache.motion;
            v[17] = ui_fx_cache.time;
            v[18] = ui_fx_cache.space;
        }
    }
    for (i = 0; i < 19u; i++)
        h = (h ^ v[i]) * 16777619u;
    return h;
}

/* the five cells of the top: PITCH narrow (it is the key itself), then K1 .. K4 wide enough for their names
 * (MATERIE, the widest, is 47 px in AF_S) */
static int32_t cell_x(uint32_t z) { return z ? 24 + ((int32_t)z - 1) * 54 : 0; }
static int32_t cell_w(uint32_t z) { return z ? 54 : 24; }
static int32_t cell_cx(uint32_t z) { return cell_x(z) + cell_w(z) / 2; }

static void draw_top(void)                       /* rows 0 .. 115 */
{
    const character_t *c = &CHARACTERS[sys.character % NCHAR];
    uint32_t z, i;
    char b[24], v[8];
    static const char *const KNOBCELL[4] = {"K1", "K2", "K3", "K4"};
    cv_begin(240, 116, T_BG);
    if (sys.world == 3u) {                       /* MANUSCRIPT: controls become an illuminated folio index */
        static const char *const FOLIO_ZONE[6] = {"KEY", "MAT", "LEV", "PUL", "WER", "LINK"};
        int32_t j;
        cv_line(7, 15, 233, 15, T_DIM);
        cv_text(8, 2, &AF_S, "LIMINAL  /  CODEX", T_THEME);
        cv_text_r(232, 2, &AF_S, "FOLIO 01", T_MID, T_BG);
        cv_text(8, 14, &AF_L, c->name, T_TEXT);   /* (AF_L ink to ~y 48) */
        cv_text(8, 51, &AF_S, PM_NAME[sys.model % NPM], T_THEME);
        cv_text(14 + text_w(&AF_S, PM_NAME[sys.model % NPM]), 51, &AF_S, MODE_NAME[sys.mode % NMODES], T_MID);
        cv_text_r(178, 51, &AF_S, MODEL_GRAMMAR[sys.model % NPM], T_MID, T_BG);

        /* One of five model grammars: an emblem for the way physical keys relate.
         * These are symbolic signatures, not extra controls or claims about hidden key sensors. */
        if (sys.model == 0u) {                    /* KEYS: a measured chromatic ladder */
            cv_line(188, 27, 220, 27, T_DIM);
            cv_line(188, 43, 220, 43, T_DIM);
            cv_line(188, 59, 220, 59, T_DIM);
            for (j = 0; j < 9u; j++) {
                int32_t x = 190 + (int32_t)j * 4;
                cv_line(x, 27, x, 34 + (int32_t)(j & 1u) * 3, j % 3u ? T_MID : T_THEME);
                cv_line(x, 52 - (int32_t)(j & 1u) * 3, x, 59, T_DIM);
            }
        } else if (sys.model == 1u) {             /* ORBIT: the fifth-cycle, 7 steps around 12 */
            for (j = 0; j < 12u; j++) {
                uint32_t t0 = j * 0x15555555u;
                uint32_t t1 = ((j + 7u) % 12u) * 0x15555555u;
                int32_t x0 = 204 + (int32_t)((int64_t)sine_at(t0 + 0x40000000u) * 18 >> 23);
                int32_t y0 = 43 + (int32_t)((int64_t)sine_at(t0) * 18 >> 23);
                int32_t x1 = 204 + (int32_t)((int64_t)sine_at(t1 + 0x40000000u) * 18 >> 23);
                int32_t y1 = 43 + (int32_t)((int64_t)sine_at(t1) * 18 >> 23);
                cv_line(x0, y0, x1, y1, j & 1u ? T_DIM : T_THEME);
            }
            cv_frame(201, 40, 7, 7, T_ACCENT);
        } else if (sys.model == 2u) {             /* MYCELIUM: one root, three branching generations */
            cv_line(204, 59, 204, 43, T_THEME);
            cv_line(204, 43, 194, 33, T_MID);
            cv_line(204, 43, 214, 33, T_MID);
            cv_line(194, 33, 190, 25, T_DIM);
            cv_line(194, 33, 198, 24, T_DIM);
            cv_line(214, 33, 210, 24, T_DIM);
            cv_line(214, 33, 220, 26, T_DIM);
            cv_rect(201, 56, 7, 7, T_ACCENT);
            cv_rect(187, 22, 6, 6, T_THEME);
            cv_rect(217, 23, 6, 6, T_THEME);
        } else if (sys.model == 3u) {             /* FLUX: a continuous path with a return */
            int32_t px = 186, py = 43;
            for (j = 1; j <= 12u; j++) {
                int32_t x = 186 + (int32_t)j * 3;
                int32_t y = 43 + (int32_t)(sine_at(j * 0x15555555u) * 17 >> 23);
                cv_line(px, py, x, y, j & 1u ? T_THEME : T_MID);
                px = x; py = y;
            }
            cv_line(218, 37, 224, 43, T_ACCENT);
            cv_line(224, 43, 218, 49, T_ACCENT);
        } else {                                  /* TOTEM: three persistent object seals */
            for (j = 0; j < 3u; j++) {
                int32_t y = 27 + (int32_t)j * 16;
                cv_line(204, y - 6, 212, y, T_MID);
                cv_line(212, y, 204, y + 6, T_THEME);
                cv_line(204, y + 6, 196, y, T_MID);
                cv_line(196, y, 204, y - 6, T_DIM);
                cv_pset(204, y, T_ACCENT);
            }
        }

        /* The existing coupling matrix is rendered as fine marginal connections. */
        for (i = 0; i < ND; i++)
            for (z = 0; z < ND; z++) {
                int32_t w = c->cpl[i][z] * sys.coupling / 127;
                if (i != z && w) {
                    int32_t x0 = (int32_t)i * 48 + 23, x1 = (int32_t)z * 48 + 23;
                    int32_t xm = (x0 + x1) / 2;
                    int32_t lift = 2 + (w < 0 ? -w : w) / 14;
                    cv_line(x0, 76, xm, 76 - lift, w > 0 ? T_THEME : T_ACCENT);
                    cv_line(xm, 76 - lift, x1, 76, w > 0 ? T_THEME : T_ACCENT);
                }
            }
        cv_line(7, 78, 233, 78, T_DIM);
        for (j = 0; j < 6; j++) {
            static const char *const KNOB_ID[6] = {"KEY", "K1", "K2", "K3", "K4", "ALGO"};
            int32_t x = 7 + j * 38, cx = x + 31;   /* (the bar right, the words left) */
            int32_t lv = j == 0 ? 127 : j == 5 ? sys.coupling :
                         fx_layer ? ui_fx_value((uint32_t)j - 1u) : sys.lvl[j - 1];
            int32_t h = 4 + lv * 14 / 127;
            if (ui_focus_active() && j == (int32_t)ui_focus_knob + 1)
                cv_frame(x, 80, 36, 34, T_ACCENT);
            cv_line(cx, 82, cx, 98, T_LINE);
            cv_rect(cx - 1, 98 - h, 3, h, lv ?
                    (ui_focus_active() && j == (int32_t)ui_focus_knob + 1 ? T_ACCENT : T_SEL) : T_DIM);
            cv_line(cx - 5, 98 - h, cx, 94 - h, T_THEME);
            cv_line(cx, 94 - h, cx + 5, 98 - h, T_THEME);
            static const char *const FX_SHORT[4] = {"MAT", "MOT", "TIM", "SPA"};
            /* (a 36-px column: its name above, its control and value under; measured with AF_S's widths) */
            cv_text(x, 80, &AF_S, fx_layer && j > 0 && j < 5 ? FX_SHORT[j - 1] : FOLIO_ZONE[j], lv ? T_TEXT : T_DIM);
            if (j > 0 && j < 5)
                cv_text(x, 101, &AF_S, KNOB_ID[j], T_DIM);
            if (j > 0) {
                fmt_int(v, lv);
                cv_text_r(x + 33, 101, &AF_S, v, T_TEXT, T_BG);
            }
        }
        cv_blit(0, 0);
        return;
    }
    {
        char hd[24] = "LIMINAL  ";
        ui_cat(hd, sizeof hd, PM_NAME[sys.model % NPM]);
        cv_text(8, 4, &AF_S, hd, T_MID);
    }
    cv_text_r(232, 4, &AF_S, MODE_NAME[sys.mode % NMODES], T_THEME, T_BG);
    cv_text(ink_in(&AF_L, c->name, 240), 20, &AF_L, c->name, T_TEXT);
    for (i = 0; i < ND; i++)                     /* the couplings: an arc from cell i to cell j, its height the strength */
        for (z = 0; z < ND; z++) {
            int32_t w = c->cpl[i][z] * sys.coupling / 127, x0, x1, xm, h;
            if (i == z || !w)
                continue;
            x0 = cell_cx(i);
            x1 = cell_cx(z);
            xm = (x0 + x1) / 2;
            h = 6 + (w < 0 ? -w : w) / 4;
            cv_line(x0, 72, xm, 72 - h, w > 0 ? T_THEME : T_ACCENT);
            cv_line(xm, 72 - h, x1, 72, w > 0 ? T_THEME : T_ACCENT);
        }
    for (z = 0; z < ND; z++) {                   /* the five zones: a cell each, its level as a fill */
        int32_t x = cell_x(z), cw = cell_w(z);
        int32_t lv = z == D_PITCH ? 127 :
                     fx_layer ? ui_fx_value((uint32_t)z - 1u) : sys.lvl[z - 1];
        int focused = ui_focus_active() && z == (uint32_t)ui_focus_knob + 1u;
        cv_frame(x, 74, cw - 1, 38, focused ? T_ACCENT : T_LINE);
        if (lv)
            cv_rect(x + 1, 74 + 37 - lv * 36 / 127, cw - 3, lv * 36 / 127, focused ? T_ACCENT : T_SEL);
        if (z == D_PITCH) {
            cv_text(x + ink_in(&AF_S, "P", cw - 1), 88, &AF_S, "P", T_TEXT);   /* (PITCH: the key itself) */
        } else {
            cv_text(x + 3, 77, &AF_S, KNOBCELL[z - 1u], T_THEME);
            fmt_int(v, lv);
            cv_text_r(x + cw - 4, 77, &AF_S, v, T_TEXT, T_BG);
            cv_text(x + 3, 92, &AF_S, fx_layer ? FX_KNOB[z - 1u] : ZONE_CELL[z], lv ? T_TEXT : T_DIM);
        }
    }
    (void)b;
    cv_blit(0, 0);
}

/* the visual worlds (the first design document): the sounding voices, drawn three ways, in the 240 x 78 above the
 * text. A snapshot of the audio side's voices: it moves on, the picture follows a frame later */
static const char *const WORLD_NAME[4] = {"CONSTELLATION", "ORGANISM", "TERRAIN", "MANUSCRIPT"};

/* the Playable Canvas (phase 4): every note that starts leaves a mark that fades in ~0.6 s, drawn in the world's own
 * grammar (a ripple, a bud, a pulse) and coloured by who started it: the player, a peer, or the instrument itself
 * (echoes, branches, the Behaviour Engine's proposals). At most CANVAS_MARKS; the first thing dropped under CPU
 * pressure (blueprint §9). Fixed state, no allocation, a bounded redraw */
#define CANVAS_MARKS 12u
#define MARK_MS 600u
static struct { uint8_t note, kind, used; uint32_t born; } mark[CANVAS_MARKS];
static uint32_t vis_r, mark_w;

static void canvas_take(void)                    /* the notes started since the last frame */
{
    uint32_t w = vis_w;
    if (w - vis_r > VISQ)
        vis_r = w - VISQ;                        /* (the screen fell behind: the latest only) */
    while (vis_r != w) {
        uint16_t v = vis_q[vis_r % VISQ];
        vis_r++;
        mark[mark_w % CANVAS_MARKS].note = (uint8_t)(v & 127u);
        mark[mark_w % CANVAS_MARKS].kind = (uint8_t)(v >> 8);
        mark[mark_w % CANVAS_MARKS].born = fm1_ms;
        mark[mark_w % CANVAS_MARKS].used = 1;
        mark_w++;
    }
}

static uint16_t mark_ink(uint32_t k, uint32_t age)
{
    if (age > MARK_MS * 2u / 3u)
        return T_DIM;
    return k == VIS_PEER ? T_TEXT : k == VIS_LATER ? T_THEME : T_ACCENT;
}

static int32_t note_x(uint32_t note)            /* a note's place across the screen (the keyboard's range) */
{
    int32_t lo = KEY_BASE_NOTE + 12 * sys.octave;
    int32_t width = fx_layer ? 160 : 239;
    return clamp(((int32_t)note - lo) * width / 11, 0, width);
}

static void canvas_marks(void)                   /* (after the world: on top of it) */
{
    uint32_t k;
    if (synth_pressure)
        return;
    for (k = 0; k < CANVAS_MARKS; k++) {
        uint32_t age = fm1_ms - mark[k].born;
        int32_t x, y, r, i;
        uint16_t c;
        if (!mark[k].used)
            continue;
        if (age > MARK_MS) {
            mark[k].used = 0;
            continue;
        }
        c = mark_ink(mark[k].kind, age);
        x = note_x(mark[k].note);
        if (sys.world == 1u) {                   /* ORGANISM: a bud on the membrane, growing out and falling back */
            uint32_t th = (uint32_t)mark[k].note * 0x0D000000u;
            int32_t len = (int32_t)(age < MARK_MS / 2u ? age : MARK_MS - age) / 12;
            int32_t r0 = 18 * 256, r1 = (18 + len) * 256;
            int32_t x0 = 120 + (int32_t)((int64_t)sine_at(th + 0x40000000u) * r0 >> 23);
            int32_t y0 = 40 + (int32_t)((int64_t)sine_at(th) * r0 >> 23);
            int32_t x1 = 120 + (int32_t)((int64_t)sine_at(th + 0x40000000u) * r1 >> 23);
            int32_t y1 = 40 + (int32_t)((int64_t)sine_at(th) * r1 >> 23);
            cv_line(x0, y0, x1, y1, c);
            cv_rect(x1 - 1, y1 - 1, 3, 3, c);
        } else if (sys.world == 2u) {            /* TERRAIN: a pulse rising from the ground at its place */
            int32_t h = 70 - (int32_t)age * 70 / (int32_t)MARK_MS;
            for (i = 0; i < h; i += 3)
                cv_rect(x - 1, 76 - i, 3, 1, c);
            cv_rect(x - 2, 74 - h, 5, 3, c);     /* (its head) */
        } else if (sys.world == 3u) {           /* MANUSCRIPT: a living marginal glyph, inked by this note */
            y = clamp(68 - ((int32_t)mark[k].note - 24) * 54 / 84, 8, 68);
            r = 2 + (int32_t)(age < MARK_MS / 2u ? age : MARK_MS - age) / 90;
            cv_line(x, y + 5, x, y - 5, c);
            cv_line(x, y, x + r + 2, y - 3, c);
            cv_line(x, y + 2, x - r, y + 5, c);
            cv_frame(x - 1, y - 1, 3, 3, c);
            cv_pset(x + r + 2, y - 3, c);
        } else {                                 /* CONSTELLATION: a ripple spreading from its place */
            y = clamp(74 - ((int32_t)mark[k].note - 24) * 68 / 84, 4, 76);
            r = 2 + (int32_t)age / 25;
            cv_frame(x - r, y - r, 2 * r + 1, 2 * r + 1, c);
        }
    }
}

/* The Musical Memory Garden: a saved motif remains as a quiet trace beneath the live performance.
 * It is drawn from the actual remembered notes and onset offsets, not from invented animation. Fixed at eight
 * points, deterministic, and deliberately faint: the player can recognise a musical history without losing
 * the present phrase. The three worlds interpret the same motif in their own visual grammar. */
static void canvas_memory(void)
{
    uint32_t i, span = 1u;
    int32_t px = 0, py = 0;
    if (beh_mem.n < 2u || synth_pressure)
        return;
    for (i = 0; i < beh_mem.n && i < 8u; i++)
        if (beh_mem.at[i] > span)
            span = beh_mem.at[i];
    for (i = 0; i < beh_mem.n && i < 8u; i++) {
        int32_t x = 10 + (int32_t)((uint32_t)beh_mem.at[i] * (fx_layer ? 150u : 220u) / span);
        int32_t y = clamp(72 - ((int32_t)beh_mem.note[i] - 24) * 64 / 84, 5, 72);
        int32_t dur = clamp(((int32_t)beh_mem.len[i] + 199) / 200, 1, 10);
        if (sys.world == 1u) {                 /* ORGANISM: durations become bud size; phrase order becomes a branch */
            uint32_t th = (uint32_t)beh_mem.note[i] * 0x0D000000u + i * 0x18000000u;
            int32_t radius = 13 + dur + (int32_t)i;
            int32_t bx = 120 + (int32_t)((int64_t)sine_at(th + 0x40000000u) * radius * 256 >> 23);
            int32_t by = 40 + (int32_t)((int64_t)sine_at(th) * radius * 230 >> 23);
            if (i)
                cv_line(px, py, bx, by, T_DIM);
            cv_line(120, 40, bx, by, T_DIM);
            cv_rect(bx - 1 - dur / 5, by - 1 - dur / 5, 3 + dur / 2, 3 + dur / 2, T_MID);
            px = bx;
            py = by;
        } else if (sys.world == 2u) {          /* TERRAIN: note length is a little ridge rising from its place */
            if (i)
                cv_line(px, py, x, y, T_DIM);
            cv_line(x, y, x, y - dur * 2, T_MID);
            cv_line(x - 2, y - dur * 2, x + 2, y - dur * 2, T_MID);
            px = x;
            py = y;
        } else if (sys.world == 3u) {          /* MANUSCRIPT: each remembered note becomes a glyph in phrase-script */
            int32_t gy = clamp(y, 15, 66);
            int32_t width = 2 + dur / 3;
            if (i)
                cv_line(px, py, x, gy, T_DIM);
            cv_line(x, gy + 5, x, gy - 5, T_MID);
            cv_line(x, gy, x + width, gy - 3, T_MID);
            cv_line(x, gy + 2, x - width, gy + 4, T_MID);
            if (beh_mem.note[i] & 1u)
                cv_line(x + 1, gy - 4, x + width + 2, gy - 1, T_DIM);
            cv_frame(x - 1, gy - 1, 3 + dur / 4, 3 + dur / 4, T_MID);
            px = x;
            py = gy;
        } else {                               /* CONSTELLATION: interval direction and size bend the phrase bridge */
            if (i) {
                int32_t interval = (int32_t)beh_mem.note[i] - (int32_t)beh_mem.note[i - 1u];
                int32_t lift = 2 + clamp(interval < 0 ? -interval : interval, 0, 24) / 4;
                int32_t mx = (px + x) / 2;
                int32_t my = (py + y) / 2 + (interval > 0 ? -lift : interval < 0 ? lift : 0);
                cv_line(px, py, mx, my, T_DIM);
                cv_line(mx, my, x, y, T_DIM);
                cv_pset(mx, my, T_MID);            /* a quiet interval marker: flat for a repeated pitch */
            }
            cv_frame(x - 1 - dur / 4, y - 1 - dur / 4, 3 + dur / 2, 3 + dur / 2, T_MID);
            px = x;
            py = y;
        }
    }
}

static void world_constellation(void)            /* every voice where it is: across SPACE, up PITCH, a ring TIMBRE */
{
    uint32_t k;
    for (k = 0; k < NVOICE; k++) {
        const voice_t *vo = &voice[k];
        int32_t x, y, r, e;
        if (vo->stage == ST_OFF)
            continue;
        e = vo->env >> 16;                       /* 0..256 */
        x = 6 + vo->dim[D_SPACE] * (fx_layer ? 150 : 228) / 127;
        y = 74 - ((int32_t)vo->note - 24) * 68 / 84;
        y = clamp(y, 4, 76);
        r = 1 + e * 5 / 256;
        cv_rect(x - r, y - r, 2 * r + 1, 2 * r + 1, vo->stage == ST_REL ? T_MID : T_ACCENT);
        if (vo->dim[D_TIMBRE] > 8 && !synth_pressure) {   /* (under CPU pressure: the detail goes first) */
            int32_t q = r + 2 + vo->dim[D_TIMBRE] / 32;
            cv_frame(x - q, y - q, 2 * q + 1, 2 * q + 1, T_THEME);
        }
    }
}

static void world_organism(void)                 /* one living body: each voice a lobe (its note the count, TIMBRE the
                                                  * depth), breathing with MOTION, leaning with SPACE */
{
    int32_t px = 0, py = 0, x0 = 0, y0 = 0, a, cx = 120, lean = 0, n = 0;
    uint32_t k, t = fm1_ms;
    for (k = 0; k < NVOICE; k++)
        if (voice[k].stage != ST_OFF) {
            lean += voice[k].dim[D_SPACE] - 64;
            n++;
        }
    if (n)
        cx += lean / n / 2;
    for (a = 0; a <= 64; a++) {
        uint32_t th = (uint32_t)a << 26;         /* (a 64th of the round) */
        int32_t r = 14 * 256 + (int32_t)(sine_at(th * 3u + t * 150000u) >> 8) * 5;   /* (it breathes by itself) */
        int32_t x, y;
        for (k = 0; k < NVOICE; k++) {
            const voice_t *vo = &voice[k];
            if (vo->stage == ST_OFF)
                continue;
            r += (int32_t)((int64_t)sine_at(th * (2u + vo->note % 5u) + t * (40000u + vo->dim[D_MOTION] * 4000u)) *
                           (vo->env >> 16) * (8 + vo->dim[D_TIMBRE] / 8) >> 15) / 2;
            r += (int32_t)(vo->env >> 19);       /* (each voice makes it bigger too) */
        }
        r = clamp(r, 4 * 256, 36 * 256);
        x = cx + (int32_t)((int64_t)sine_at(th + 0x40000000u) * r >> 23);
        y = 40 + (int32_t)((int64_t)sine_at(th) * r >> 23) * 9 / 10;
        if (a) {
            cv_line(px, py, x, y, n ? T_THEME : T_MID);
            if (n && (a & 3) == 0 && !synth_pressure)
                cv_line(cx, 40, x, y, T_TINT);   /* (its inside: faint spokes) */
        } else {
            x0 = x;
            y0 = y;
        }
        px = x;
        py = y;
    }
    cv_line(px, py, x0, y0, n ? T_THEME : T_MID);
    cv_rect(cx - 2, 38, 5, 5, n ? T_ACCENT : T_DIM);
}

static void world_terrain(void)                  /* the notes as places: the keyboard's range across, each voice a hill
                                                  * (its height the level, its width TIMBRE); the keys held marked */
{
    int32_t x, lo = KEY_BASE_NOTE + 12 * sys.octave, hi = lo + (int32_t)NKEYS - 1;
    uint32_t k;
    int32_t st = synth_pressure ? 4 : 2;         /* (under CPU pressure: coarser) */
    {
        int32_t width = fx_layer ? 178 : 240;
        for (x = 0; x < width; x += st) {
        int32_t h = 0, nx = lo * 16 + x * (hi - lo) * 16 / (width - 1);   /* (the note at x, x 16) */
        for (k = 0; k < NVOICE; k++) {
            const voice_t *vo = &voice[k];
            int32_t d, w;
            if (vo->stage == ST_OFF)
                continue;
            d = nx - vo->note * 16;
            d = d < 0 ? -d : d;
            w = 24 + vo->dim[D_TIMBRE];          /* (a brighter note a wider hill) */
            if (d < w)
                h += (int32_t)(vo->env >> 18) * (w - d) / w;   /* (env 0..64) */
        }
        h = clamp(h, 0, 70);
        if (h)
            cv_rect(x, 76 - h, st, h, T_SEL);
        cv_pset(x, 76 - h, T_THEME);
        cv_pset(x + 1, 76 - h, T_THEME);
        }
    }
    /* Held-key state is rendered once by draw_key_register() across every visual lens. */
}


/* MANUSCRIPT — an original living codex page. GLYPH inhabits the margin,
 * HERBARIUM the living specimens, ASTROLABE/COSMOGRAPH the seal, BALNEA the root-channel,
 * and APOTHECA the vessel. Changing marks derive only from live musical state. */
/* ----------------------------------------------------- living folios --- */
/* The renderers below are read-only: every mark comes from a real world, voice or completed event. */
/* a folio's caption on the world's last line (y 68): left out where it would run under the FX margin (x >= 179) */
static void ui_caption(int32_t x, const char *t, uint16_t ink)
{
    if (fx_layer && x + text_w(&AF_S, t) > 178)
        return;
    cv_text(x, 68, &AF_S, t, ink);
}

static void draw_cosmograph(void)
{
    cosmo_node_t nodes[NCHAR];
    uint8_t chosen[9], used[NCHAR];
    int32_t x[9], y[9];
    static const int8_t ox[8] = {0, 1, 1, 1, 0, -1, -1, -1};
    static const int8_t oy[8] = {-1, -1, 0, 1, 1, 1, 0, -1};
    uint32_t n, count, i, j, center = 0xFFFFFFFFu, slot = 1u;
    int32_t cx = fx_layer ? 91 : 119, rx = fx_layer ? 49 : 70, ry = 23;
    memset(used, 0, sizeof used);
    count = cosmo_nodes(nodes, NCHAR);
    for (i = 0; i < count; i++)
        if (nodes[i].flags & COSMO_CURRENT) { center = i; break; }
    if (center == 0xFFFFFFFFu || !count) return;
    chosen[0] = (uint8_t)center;
    used[center] = 1u;
    /* The eight surrounding roundels favour real doors: next, previous, hybrid and its parents. */
    for (i = 0; i < count && slot < 9u; i++)
        if (!used[i] && (nodes[i].flags & (COSMO_NEXT | COSMO_PREV | COSMO_HYBRID | COSMO_PARENT))) {
            chosen[slot++] = (uint8_t)i; used[i] = 1u;
        }
    for (i = 0; i < count && slot < 9u; i++)
        if (!used[i]) { chosen[slot++] = (uint8_t)i; used[i] = 1u; }
    n = slot;
    x[0] = cx; y[0] = 43;
    for (i = 1; i < n; i++) {
        uint32_t p = i - 1u;
        x[i] = cx + ox[p] * rx;
        y[i] = 43 + oy[p] * ry;
    }
    /* A line is drawn only when the engine confirms a real passage. */
    for (i = 0; i < n; i++)
        for (j = i + 1u; j < n; j++) {
            uint32_t route = cosmo_passage(nodes[chosen[i]].id, nodes[chosen[j]].id);
            if (route & COSMO_BY_PRESETS)
                cv_line(x[i], y[i], x[j], y[j], T_MID);
            else if (route & COSMO_BY_BREEDING) {
                int32_t t;
                for (t = 1; t < 6; t += 2)
                    cv_pset(x[i] + (x[j] - x[i]) * t / 6, y[i] + (y[j] - y[i]) * t / 6, T_THEME);
            }
        }
    for (i = 0; i < n; i++) {
        const cosmo_node_t *node = &nodes[chosen[i]];
        uint16_t ink = (node->flags & COSMO_CURRENT) ? T_ACCENT :
                       (node->flags & (COSMO_NEXT | COSMO_PREV | COSMO_HYBRID | COSMO_PARENT)) ? T_THEME : T_DIM;
        char tag[4] = {0, 0, 0, 0};
        uint32_t k;
        for (k = 0; k < 3u && node->name[k]; k++)
            tag[k] = node->name[k];
        if (i == 0u) cv_frame(x[i] - 5, y[i] - 5, 11, 11, ink);
        else cv_frame(x[i] - 3, y[i] - 3, 7, 7, ink);
        cv_pset(x[i], y[i], ink);
        if (i) cv_text(x[i] - 6, y[i] + 5, &AF_S, tag, ink);
        else cv_text(x[i] - 9, y[i] + 7, &AF_S, tag, ink);
    }
    ui_caption(28, "PRESETS / OPEN A PASSAGE", T_THEME);
}

static void draw_glyph_folio(void)
{
    glyph_ev_t ev[8];
    int n = glyph_read(ev, 8u), i;
    int32_t last_x = 0, last_y = 0;
    uint8_t last_phrase = 0xFFu;
    cv_text(30, 13, &AF_S, "RECENT / REMEMBERED", T_MID);
    if (n <= 0) {
        cv_text(42, 42, &AF_S, "PLAY A PHRASE", T_DIM);
        cv_text(42, 53, &AF_S, "TO WRITE THE FOLIO", T_DIM);
        return;
    }
    /* glyph_read is newest-first; write oldest-to-newest across the page. */
    for (i = n - 1; i >= 0; i--) {
        int32_t px = 34 + (n - 1 - i) * 18;
        int32_t py, h;
        uint16_t ink = ev[i].kind == GLYPH_GESTURE ? T_THEME : T_ACCENT;
        if (ev[i].kind == GLYPH_NOTE) {
            py = clamp(54 - ((int32_t)ev[i].a - 60) / 2, 20, 64);
            h = clamp((int32_t)ev[i].dur_ms / 90, 2, 12);
            if (last_phrase == ev[i].phrase)
                cv_line(last_x, last_y, px, py, T_MID);
            cv_line(px, py, px, py - h, ink);
            cv_line(px - 2, py - h, px + 2, py - h, ink);
            if (ev[i].interval)
                cv_line(px, py - h - 2, px + (ev[i].interval > 0 ? 3 : -3), py - h - 5, T_THEME);
            cv_pset(px, py, ink);
        } else {
            py = 61 - (int32_t)ev[i].b * 4;
            cv_line(px, py + 4, px, py - 4, ink);
            cv_line(px - 4, py, px + 4, py, ink);
            cv_line(px - 3, py - 3, px + 3, py + 3, T_MID);
            cv_line(px - 3, py + 3, px + 3, py - 3, T_MID);
        }
        last_x = px; last_y = py; last_phrase = ev[i].phrase;
    }
    ui_caption(32, "PHRASE / TRACE", T_DIM);
}

static void draw_astrolabe(void)
{
    uint32_t k, j;
    int32_t cx = fx_layer ? 149 : 207, cy = 42, radius = fx_layer ? 18 : 19;
    for (j = 0; j < 16u; j++) {
        uint32_t a = j * 0x10000000u, b = (j + 1u) * 0x10000000u;
        int32_t x0 = cx + (int32_t)((int64_t)sine_at(a + 0x40000000u) * radius >> 23);
        int32_t y0 = cy + (int32_t)((int64_t)sine_at(a) * radius >> 23);
        int32_t x1 = cx + (int32_t)((int64_t)sine_at(b + 0x40000000u) * radius >> 23);
        int32_t y1 = cy + (int32_t)((int64_t)sine_at(b) * radius >> 23);
        cv_line(x0, y0, x1, y1, T_DIM);
    }
    cv_frame(cx - 2, cy - 2, 5, 5, T_THEME);
    for (k = 0; k < NVOICE; k++) {
        const voice_t *v = &voice[k];
        if (v->stage != ST_OFF) {
            int32_t r = 5 + (int32_t)(v->env >> 16) * (radius - 6) / 256;
            int32_t px = cx + (int32_t)((int64_t)sine_at(v->lfo_ph + 0x40000000u) * r >> 23);
            int32_t py = cy + (int32_t)((int64_t)sine_at(v->lfo_ph) * r >> 23);
            cv_line(cx, cy, px, py, T_MID);
            cv_pset(px, py, T_ACCENT);
        }
    }
    ui_caption(cx - 19, "PHASE / CYCLE", T_THEME);
}

static void draw_balnea(void)
{
    uint32_t k;
    cv_line(30, 27, 30, 63, T_MID);
    cv_line(30, 63, 171, 63, T_MID);
    cv_line(171, 63, 171, 27, T_MID);
    cv_line(35, 31, 166, 31, T_DIM);
    for (k = 0; k < NVOICE; k++) {
        const voice_t *v = &voice[k];
        if (v->stage != ST_OFF) {
            int32_t x = clamp(38 + note_x(v->note) * 126 / 239, 38, 164);
            int32_t level = clamp((int32_t)(v->env >> 16) * 26 / 256, 1, 26);
            int32_t y = 62 - level;
            cv_line(x, 31, x, y, T_MID);
            cv_line(x - 3, y, x + 3, y, T_THEME);
            cv_pset(x, y - 2, T_ACCENT);
        }
    }
    ui_caption(42, "BASIN / RESONANCE FLOW", T_THEME);
}

static void draw_apotheca(void)
{
    uint32_t k, active = 0, sum = 0, transient = 0;
    int32_t cx = fx_layer ? 149 : 207, top = 27, bottom = 65;
    for (k = 0; k < NVOICE; k++)
        if (voice[k].stage != ST_OFF) {
            int32_t tr = voice[k].transient;
            active++;
            sum += (uint32_t)(voice[k].env >> 16);
            transient += (uint32_t)(tr < 0 ? -tr : tr) >> 8;
        }
    cv_line(cx - 10, top, cx + 10, top, T_MID);
    cv_line(cx - 7, top, cx - 7, top + 5, T_MID);
    cv_line(cx + 7, top, cx + 7, top + 5, T_MID);
    cv_line(cx - 7, top + 5, cx - 12, top + 10, T_MID);
    cv_line(cx - 12, top + 10, cx - 12, bottom, T_MID);
    cv_line(cx + 7, top + 5, cx + 12, top + 10, T_MID);
    cv_line(cx + 12, top + 10, cx + 12, bottom, T_MID);
    cv_line(cx - 12, bottom, cx + 12, bottom, T_MID);
    if (active) {
        int32_t fill = clamp((int32_t)(sum / active) * 20 / 256 + (int32_t)(transient / active) / 64, 1, 25);
        int32_t water = bottom - fill;
        cv_line(cx - 11, water, cx + 11, water, T_THEME);
        cv_pset(cx, water - 2, T_ACCENT);
    }
    ui_caption(cx - 20, "INGREDIENTS", T_THEME);
}

static void world_manuscript(void)
{
    static const char *const folio_name[N_ACOUSTIC] = {
        "BASIS / FOLIO", "HERBARIUM / f3r", "ASTROLABE / f71r",
        "BALNEA / f79r", "COSMOGRAPH / ROS", "APOTHECA / f93r", "GLYPH / f113r"
    };
    uint32_t k, acoustic = CHARACTERS[sys.character % NCHAR].acoustic;
    if (acoustic >= N_ACOUSTIC) acoustic = AC_LEGACY;
    cv_line(5, 5, 5, 76, T_DIM);
    cv_line(18, 8, 232, 8, T_DIM);
    cv_line(18, 75, 232, 75, T_DIM);
    cv_line(181, 10, 181, 73, T_DIM);
    cv_text(22, 1, &AF_S, folio_name[acoustic], T_THEME);
    cv_text_r(230, 1, &AF_S, "01", T_MID, T_BG);

    switch (acoustic) {
    case AC_COSMOGRAPH:
        /* f85v–86r: a continuous map. Every path is verified by cosmo_passage(). */
        draw_cosmograph();
        break;
    case AC_GLYPH:
        /* f113r: only completed musical events are inscribed; silence is an empty page. */
        draw_glyph_folio();
        break;
    case AC_ASTROLABE:
        /* f71r: actual per-voice LFO phase, never a decorative clock. */
        draw_astrolabe();
        break;
    case AC_BALNEA:
        /* f79r: active envelopes flow through a bounded basin. */
        draw_balnea();
        break;
    case AC_APOTHECA:
        /* f93r: live envelope and transient energy are the ingredients. */
        draw_apotheca();
        break;
    case AC_HERBARIUM:
    case AC_LEGACY:
    default:
        /* f3r: each sounding voice grows as a specimen from its actual note and envelope. */
        for (k = 0; k < NVOICE; k++) {
            const voice_t *vo = &voice[k];
            int32_t x, h, top, mid, spread, side, bud;
            uint16_t stem, leaf;
            if (vo->stage == ST_OFF) continue;
            x = clamp(34 + note_x(vo->note) * 130 / 239, 34, 164);
            h = 9 + (int32_t)(vo->env >> 16) * 35 / 256;
            top = 69 - h;
            mid = top + h / 2;
            spread = 3 + vo->dim[D_TIMBRE] / 11;
            side = (vo->note & 1u) ? 1 : -1;
            bud = 2 + (int32_t)(vo->env >> 17) / 32;
            stem = vo->stage == ST_REL ? T_MID : T_THEME;
            leaf = vo->stage == ST_REL ? T_DIM : T_MID;
            cv_line(x, 69, x, top, stem);
            cv_line(x, 69, x + (int32_t)(vo->dim[D_SPACE] / 32) - 2, 73, T_DIM);
            cv_line(x, mid, x + side * spread, mid - 5, leaf);
            cv_line(x + side * spread, mid - 5, x + side * spread / 2, mid - 1, leaf);
            cv_line(x, mid, x - side * spread, mid + 3, leaf);
            cv_line(x - side * spread, mid + 3, x - side * spread / 2, mid + 1, leaf);
            cv_line(x - 2, top + 5, x, top, T_THEME);
            cv_line(x, top, x + 2, top + 5, T_THEME);
            cv_line(x + 2, top + 5, x - 2, top + 5, T_THEME);
            cv_frame(x - bud, top - bud - 1, 2 * bud + 1, 2 * bud + 1,
                     vo->stage == ST_REL ? T_MID : T_ACCENT);
            cv_pset(x, 69, T_DIM);
        }
        ui_caption(38, "ROOT / STEM / LEAF", T_THEME);
        break;
    }
}

static void draw_fx_overlay(void)
{
    /* Living Effects: the margin becomes an instrument diagram while FX is open.
     * Moving/bright state comes from the coherent audio snapshot; signal ink never invents energy. */
    if (fx_layer) {
        fx_snapshot_t fx;
        static fx_snapshot_t last_fx;
        static uint8_t have_fx;
        uint32_t i;
        if (fx_snapshot(&fx) == 0) {
            last_fx = fx;
            have_fx = 1;
        } else if (have_fx) {
            fx = last_fx;
        } else {
            memset(&fx, 0, sizeof fx);
        }
        cv_line(181, 10, 181, 74, T_THEME);
        cv_text(185, 10, &AF_S, fx.org == FX_ECHO ? "ECHO" : fx.org == FX_ORBIT ? "ORBIT" : "FX", T_THEME);
        if (sys.world == 0u) {                 /* CONSTELLATION: effect as relationships */
            int32_t cx = 208, cy = 42, radius = 8 + fx.space * 10 / 127;
            int32_t prevx = 0, prevy = 0;
            uint16_t ink = fx.wet_peak > 48u ? T_THEME : T_DIM;
            for (i = 0; i < 6u; i++) {
                uint32_t th = (uint32_t)i * 0x2AAAAAAAu + ((uint32_t)fx.lfo_phase << 16);
                int32_t x = cx + (int32_t)((int64_t)sine_at(th + 0x40000000u) * radius >> 23);
                int32_t y = cy + (int32_t)((int64_t)sine_at(th) * radius >> 23);
                if (i) cv_line(prevx, prevy, x, y, fx.org == 1u ? ink : T_DIM);
                cv_rect(x - 1, y - 1, 3, 3, ink);
                if (fx.org == 2u && i) {
                    int32_t echo_x = x + (int32_t)(fx.delay_ms10 / 12u);
                    if (echo_x < 238) cv_pset(echo_x, y, fx.wet_peak ? T_ACCENT : T_DIM);
                }
                prevx = x; prevy = y;
            }
            cv_text_r(238, 67, &AF_S, "LINKS", T_MID, T_BG);
        } else if (sys.world == 1u) {          /* ORGANISM: circulation / remembered folds */
            int32_t cx = 208, cy = 41;
            int32_t rx = 6 + fx.space * 10 / 127, ry = 5 + fx.motion * 8 / 127;
            uint16_t ink = fx.wet_peak > 48u ? T_THEME : T_DIM;
            for (i = 0; i < 3u; i++) {
                uint32_t a = (uint32_t)i * 0x55555555u + ((uint32_t)fx.lfo_phase << 16);
                uint32_t b = (uint32_t)(i + 1u) * 0x55555555u + ((uint32_t)fx.lfo_phase << 16);
                int32_t x0 = cx + (int32_t)((int64_t)sine_at(a + 0x40000000u) * rx >> 23);
                int32_t y0 = cy + (int32_t)((int64_t)sine_at(a) * ry >> 23);
                int32_t x1 = cx + (int32_t)((int64_t)sine_at(b + 0x40000000u) * rx >> 23);
                int32_t y1 = cy + (int32_t)((int64_t)sine_at(b) * ry >> 23);
                cv_line(x0, y0, x1, y1, ink);
            }
            cv_frame(cx - rx / 2, cy - ry / 2, rx, ry, fx.wet_peak ? T_ACCENT : T_DIM);
            cv_text_r(238, 67, &AF_S, fx.org == 2u ? "FOLDS" : "CIRCLE", T_MID, T_BG);
        } else if (sys.world == 2u) {          /* TERRAIN: temporal strata / moving currents */
            int32_t prevy = 43;
            uint16_t ink = fx.wet_peak > 48u ? T_THEME : T_DIM;
            for (i = 0; i < 5u; i++) {
                int32_t x = 184 + (int32_t)i * 11;
                if (fx.org == 2u) {
                    int32_t yy = 43 - (int32_t)i * (2 + fx.fb_q7 / 32);
                    cv_line(x, yy - 3, x, yy + 3, ink);
                    cv_line(x - 2, yy, x + 2, yy, fx.wet_peak ? T_ACCENT : T_DIM);
                } else {
                    uint32_t phase = ((uint32_t)fx.lfo_phase << 16) + i * 0x18000000u;
                    int32_t yy = 43 + (int32_t)((int64_t)sine_at(phase) * (3 + fx.motion * 5 / 127) >> 23);
                    if (i) cv_line(x - 11, prevy, x, yy, ink);
                    prevy = yy;
                }
            }
            cv_text_r(238, 67, &AF_S, fx.org == 2u ? "STRATA" : "FLOW", T_MID, T_BG);
        } else {                               /* MANUSCRIPT: phase / temporal notation */
            if (fx.org == 1u) {
                int32_t cx = 207, cy = 43;
                int32_t r0 = 8 + fx.space * 9 / 127, r1 = r0 + 2 + fx.motion * 5 / 127;
                int32_t px = 0, py = 0;
                uint16_t ink = fx.wet_peak > 48u ? T_THEME : T_DIM;
                for (i = 0; i <= 24u; i++) {
                    uint32_t th = ((uint32_t)fx.lfo_phase << 16) + i * 0x0AAAAAAAu;
                    int32_t x = cx + (int32_t)((int64_t)sine_at(th + 0x40000000u) * r0 >> 23);
                    int32_t y = cy + (int32_t)((int64_t)sine_at(th) * r0 >> 23);
                    int32_t x2 = cx + (int32_t)((int64_t)sine_at(th + 0x40000000u) * r1 >> 23);
                    int32_t y2 = cy + (int32_t)((int64_t)sine_at(th) * r1 >> 23);
                    if (i) {
                        cv_line(px, py, x, y, ink);
                        if ((i & 3u) == 0u) cv_line(x, y, x2, y2, fx.wet_peak ? T_MID : T_DIM);
                    }
                    px = x; py = y;
                }
                cv_text_r(238, 67, &AF_S, "CIRCLE", T_MID, T_BG);
            } else if (fx.org == 2u) {
                uint32_t w = fx_env_w;             /* one measured peak every ~11.6 ms; 128 entries ~= 1.49 s */
                for (i = 0; i < 32u; i++) {        /* four entries per mark, oldest left, newest right */
                    uint32_t k, peak = 0;
                    int32_t x = 232 - (int32_t)(i * 44u / 31u);
                    for (k = 0; k < 4u; k++) {
                        uint32_t age = i * 4u + k;
                        uint32_t p = age < w ? fx_env[(w - 1u - age) & 127u] : 0u;
                        if (p > peak) peak = p;
                    }
                    if (peak) {
                        int32_t h = 2 + (int32_t)(peak * 10u / 32767u);
                        uint16_t ink = peak > 256u ? T_THEME : T_DIM;
                        cv_line(x, 43 - h, x, 43 + h, ink);
                        cv_pset(x, 43, T_ACCENT);
                    }
                }
                cv_text_r(238, 67, &AF_S, "MEMORY", T_MID, T_BG);
            } else {
                cv_text(185, 34, &AF_S, "SELECT", T_DIM);
            }
        }
        {
            char v[8];
            fmt_int(v, fx.time);
            cv_text(184, 53, &AF_S, "T", T_MID);
            cv_text(192, 53, &AF_S, v, T_TEXT);
            fmt_int(v, fx.space);
            cv_text(214, 53, &AF_S, "S", T_MID);
            cv_text_r(238, 53, &AF_S, v, T_TEXT, T_BG);
        }
    }
}

/* The physical Morphic Keyboard is the instrument's primary surface: twelve pitch keys and fifteen parameter keys.
 * This is a control folio, not a virtual/touch keyboard. Only real key-down, gesture and TOTEM states light it. */
/* The Morphic Keyboard's register: one row (y 79 .. 96 of the bottom canvas), under the world (0 .. 78) and above
 * the two status lines (97, 109). Left: the twelve pitch keys with the octave's range; right: the five triads, an
 * initial each (M L P W V) over their three depth marks (ROOT GROW BLOOM, left to right). Laid out with the font's
 * real widths (AF_S: a 15-pixel line, ink rows 3 .. 11): nothing overlaps at 240 x 240. Which depth is held is told
 * in words on the status line when it changes (ui_input), not by a legend. */
static void draw_key_register(void)
{
    static const char *const ROOT[5] = {"M", "L", "P", "W", "V"};
    uint32_t k, g;
    char lo_name[8], hi_name[8], range[20];
    int32_t lo = KEY_BASE_NOTE + 12 * sys.octave;
    const volatile uint8_t *depth = fx_layer ? fx_gesture : morphic_depth;
    note_name(lo_name, (uint32_t)lo);
    note_name(hi_name, (uint32_t)(lo + 11));
    str_cpy(range, lo_name, sizeof range);
    ui_cat(range, sizeof range, "-");
    ui_cat(range, sizeof range, hi_name);
    cv_text(2, 80, &AF_S, range, T_MID);
    cv_line(50, 94, 138, 94, T_DIM);
    for (k = 0; k < 12u; k++) {                  /* x 52 .. 136: a tick each, the held ones lit */
        int32_t x = 52 + (int32_t)(k * 84u) / 11u;
        int held = (int)((fm1_in.notes >> k) & 1u);
        uint16_t ink = held ? T_ACCENT : totem_on[k] ? T_THEME : T_DIM;
        int32_t h = (k == 0u || k == 6u) ? 7 : 4;
        cv_line(x, 94 - h, x, 94, ink);
        if (held)
            cv_rect(x - 1, 82, 3, 3, T_ACCENT);
        else if (totem_on[k])
            cv_rect(x - 1, 83, 3, 2, T_THEME);
    }
    for (g = 0; g < 5u; g++) {                   /* x 146 .. 238: a triad each, 19 px apart */
        int32_t x0 = 146 + (int32_t)g * 19;
        cv_text(x0 + 6 - text_w(&AF_S, ROOT[g]) / 2, 77, &AF_S, ROOT[g], depth[g] ? T_THEME : T_MID);
        for (k = 0; k < 3u; k++) {
            uint32_t bit = g * 3u + k;
            int on = depth[g] == k + 1u;
            uint16_t ink = (morphic_held & (1u << bit)) ? (on ? T_ACCENT : T_MID) : T_DIM;
            cv_line(x0 + (int32_t)k * 5, 95, x0 + (int32_t)k * 5, 91 - (int32_t)k, ink);
            if (on)
                cv_rect(x0 + (int32_t)k * 5 - 1, 88 - (int32_t)k, 3, 3, T_ACCENT);
        }
    }
}

static const char *const ACOUSTIC_NAME[N_ACOUSTIC] = {
    "BASE", "HERBARIUM", "ASTROLABE", "BALNEA", "COSMOGRAPH", "APOTHECA", "GLYPH"
};

/* A small live signature in every lens: the active species' acoustic DNA, not a virtual control. */
static void draw_acoustic_signature(void)
{
    uint32_t ac = sys.character < NCHAR ? CHARACTERS[sys.character].acoustic : AC_LEGACY;
    int32_t x = 225;
    if (ac >= N_ACOUSTIC) ac = AC_LEGACY;
    cv_text_r(214, 4, &AF_S, ACOUSTIC_NAME[ac], T_ACCENT, T_BG);   /* (ends before the glyph at 218..232) */
    if (ac == AC_HERBARIUM) {
        cv_line(x, 5, x, 19, T_ACCENT);
        cv_line(x, 9, x - 5, 6, T_MID); cv_line(x, 9, x + 5, 6, T_MID);
        cv_line(x, 14, x - 5, 11, T_MID); cv_line(x, 14, x + 5, 11, T_MID);
    } else if (ac == AC_ASTROLABE) {
        cv_frame(x - 7, 4, 15, 15, T_ACCENT);
        cv_line(x - 6, 16, x + 6, 6, T_MID);
        cv_rect(x - 1, 9, 3, 3, T_ACCENT);
    } else if (ac == AC_BALNEA) {
        cv_line(x - 7, 7, x + 7, 7, T_MID);
        cv_line(x - 5, 11, x + 5, 11, T_ACCENT);
        cv_line(x - 3, 15, x + 3, 15, T_MID);
    } else if (ac == AC_COSMOGRAPH) {
        cv_frame(x - 7, 4, 15, 15, T_DIM);
        cv_frame(x - 4, 7, 9, 9, T_MID);
        cv_rect(x - 1, 10, 3, 3, T_ACCENT);
    } else if (ac == AC_APOTHECA) {
        cv_line(x - 3, 4, x + 3, 4, T_ACCENT);
        cv_line(x - 2, 4, x - 2, 8, T_MID); cv_line(x + 2, 4, x + 2, 8, T_MID);
        cv_line(x - 2, 8, x - 6, 17, T_ACCENT); cv_line(x + 2, 8, x + 6, 17, T_ACCENT);
        cv_line(x - 6, 17, x + 6, 17, T_ACCENT);
        cv_line(x - 4, 13, x + 4, 13, T_MID);
    } else if (ac == AC_GLYPH) {
        cv_line(x, 4, x, 19, T_ACCENT);
        cv_line(x, 8, x - 6, 5, T_MID); cv_line(x, 12, x + 6, 9, T_MID);
        cv_line(x, 16, x - 5, 19, T_MID);
    } else {
        cv_line(x - 6, 12, x + 6, 12, T_ACCENT);
        cv_rect(x - 1, 10, 3, 3, T_MID);
    }
}

/* Full-screen play-model folio: no virtual controls, labels or dashboard.
 * The five keyboard models are the primary visual grammar. All marks derive from
 * actual held voices, completed GLYPH events or persistent TOTEM objects. */
static model_view_t fv;                          /* the play models' last coherent snapshot (models.c model_snapshot) */

static void play_model_part(void)        /* drawn twice: the top and the bottom canvas (cv_oy) */
{
    uint32_t i, active = 0;
    int32_t cx = 120, cy = 119;
    uint16_t ink = T_THEME;
    /* A faint manuscript boundary and central binding; the composition reaches every edge. */
    cv_line(7, 7, 232, 7, T_DIM);
    cv_line(7, 232, 232, 232, T_DIM);
    cv_line(7, 7, 7, 232, T_DIM);
    cv_line(232, 7, 232, 232, T_DIM);
    for (i = 0; i < NVOICE; i++)
        if (voice[i].stage != ST_OFF) active++;

    if (sys.model == PM_KEYS) {                 /* f113r: phrase glyphs, remembered and sounding kept distinct */
        glyph_ev_t ev[12];
        int n = glyph_read(ev, 12u), x0 = 18, lastx = -1, lasty = -1;
        cv_frame(91, 91, 58, 58, active ? T_THEME : T_DIM);
        cv_rect(117, 117, 6, 6, active ? T_ACCENT : T_DIM);
        for (i = 0; i < (uint32_t)(n > 0 ? n : 0); i++) {
            uint32_t q = (uint32_t)(n - 1) - i;
            int32_t x = x0 + (int32_t)i * 17;
            int32_t y = 42 + (int32_t)(ev[q].a % 48u) * 3;
            int32_t h = clamp((int32_t)ev[q].dur_ms / 35, 3, 26);
            if (ev[q].kind == GLYPH_NOTE) {
                if (lastx >= 0 && ev[q].phrase == ev[q + 1u].phrase)
                    cv_line(lastx, lasty, x, y, T_MID);
                cv_line(x, y, x, y - h, T_ACCENT);
                cv_line(x - 4, y - h, x + 4, y - h, T_THEME);
                cv_pset(x, y, T_TEXT);
            } else {
                cv_line(x, y - 6, x, y + 6, T_THEME);
                cv_line(x - 5, y, x + 5, y, T_ACCENT);
            }
            lastx = x; lasty = y;
        }
        for (i = 0; i < NVOICE; i++) if (voice[i].stage != ST_OFF) {
            int32_t x = 20 + (int32_t)voice[i].note * 200 / 127;
            int32_t y = 198 - (int32_t)(voice[i].env >> 16) * 38 / 256;
            cv_line(x, 207, x, y, voice[i].stage == ST_REL ? T_MID : T_ACCENT);
            cv_rect(x - 2, y - 2, 5, 5, T_THEME);
        }
    } else if (sys.model == PM_ORBIT) {         /* f71r: actual pitch classes on the circle of fifths */
        int32_t px[12], py[12];
        for (i = 0; i < 12u; i++) {
            uint32_t p = ((i * 7u) % 12u);
            uint32_t th = p * 0x15555555u;
            px[i] = cx + (int32_t)((int64_t)sine_at(th + 0x40000000u) * 88 >> 15);
            py[i] = cy + (int32_t)((int64_t)sine_at(th) * 88 >> 15);
        }
        for (i = 0; i < 12u; i++) {
            uint32_t j = (i + 1u) % 12u;
            cv_line(px[i], py[i], px[j], py[j], T_DIM);
            cv_frame(px[i] - 3, py[i] - 3, 7, 7, T_MID);
        }
        for (i = 0; i < NVOICE; i++) if (voice[i].stage != ST_OFF) {
            uint32_t pc = voice[i].note % 12u, pos = (pc * 7u) % 12u;
            int32_t r = 5 + (int32_t)(voice[i].env >> 16) * 8 / 256;
            cv_line(cx, cy, px[pos], py[pos], T_THEME);
            cv_frame(px[pos] - r, py[pos] - r, 2 * r + 1, 2 * r + 1, T_ACCENT);
        }
        cv_frame(cx - 5, cy - 5, 11, 11, active ? T_ACCENT : T_MID);
    } else if (sys.model == PM_MYCELIUM) {      /* f3r: each actual sounding note is a root and specimen */
        for (i = 0; i < NVOICE; i++) if (voice[i].stage != ST_OFF) {
            int32_t x = 28 + (int32_t)voice[i].note * 184 / 127;
            int32_t h = 22 + (int32_t)(voice[i].env >> 16) * 78 / 256;
            int32_t spread = 8 + voice[i].dim[D_TIMBRE] / 5;
            int32_t top = 207 - h;
            uint16_t stem = voice[i].stage == ST_REL ? T_MID : T_THEME;
            cv_line(x, 210, x, top, stem);
            cv_line(x, top + h / 3, x - spread, top + h / 3 - 17, T_MID);
            cv_line(x - spread, top + h / 3 - 17, x - spread / 2, top + h / 3 - 9, T_DIM);
            cv_line(x, top + h / 2, x + spread, top + h / 2 - 20, T_THEME);
            cv_line(x + spread, top + h / 2 - 20, x + spread / 2, top + h / 2 - 11, T_DIM);
            cv_frame(x - 3, top - 4, 7, 7, T_ACCENT);
            cv_line(x - 5, 211, x + 5, 211, T_DIM);
        }
        if (fv.myc_root != 0xFFu)                /* PREPARED: branches the model has scheduled, dotted until they sound */
            for (i = 0; i < fv.nb_wait && i < 8u; i++) {
                int32_t x0 = 28 + (int32_t)fv.myc_root * 184 / 127, x1 = 28 + (int32_t)fv.b_wait[i] * 184 / 127;
                int32_t y1 = 150 - (int32_t)(fv.b_wait_ms[i] > 600u ? 600u : fv.b_wait_ms[i]) / 10, d;
                for (d = 0; d <= 32; d += 3)
                    cv_pset(x0 + (x1 - x0) * d / 32, 210 + (y1 - 210) * d / 32, T_MID);
            }
        if (!active) {
            cv_line(cx, 210, cx, 145, T_DIM);
            cv_frame(cx - 4, 139, 9, 9, T_DIM);
        }
    } else if (sys.model == PM_FLUX) {          /* f79r: one continuous channel; only real voice positions */
        int32_t lastx = -1, lasty = -1;
        cv_line(18, 194, 222, 194, T_DIM);
        cv_line(18, 44, 18, 194, T_DIM);
        cv_line(222, 44, 222, 194, T_DIM);
        for (i = 0; i < NVOICE; i++) if (voice[i].stage != ST_OFF) {
            int32_t x = 24 + (int32_t)voice[i].note * 192 / 127;
            int32_t y = 180 - (int32_t)(voice[i].env >> 16) * 118 / 256;
            if (lastx >= 0) cv_line(lastx, lasty, x, y, T_THEME);
            cv_line(x, 194, x, y, T_MID);
            cv_frame(x - 4, y - 4, 9, 9, voice[i].stage == ST_REL ? T_MID : T_ACCENT);
            lastx = x; lasty = y;
        }
        if (!active) cv_line(24, 119, 216, 119, T_DIM);
    } else {                                    /* f93r: TOTEM's persistent drone, rhythm and chord vessels */
        for (i = 0; i < 12u; i++) {
            int32_t x = 22 + (int32_t)i * 17;
            int32_t top = i < 4u ? 76 : i < 8u ? 112 : 148;
            int32_t bottom = top + 44;
            uint16_t c = (fv.totem_on >> i & 1u) ? T_ACCENT : T_DIM;
            cv_line(x - 5, top, x + 5, top, T_MID);
            cv_line(x - 5, top, x - 8, top + 9, c);
            cv_line(x + 5, top, x + 8, top + 9, c);
            cv_line(x - 8, top + 9, x - 8, bottom - 4, c);
            cv_line(x + 8, top + 9, x + 8, bottom - 4, c);
            cv_line(x - 8, bottom - 4, x + 8, bottom - 4, c);
            if ((fv.totem_on >> i & 1u)) {
                uint32_t j;
                for (j = 0; j < fv.totem_n[i] && j < 3u; j++) {
                    int32_t yy = bottom - 10 - (int32_t)j * 8;
                    cv_line(x - 6, yy, x + 6, yy, T_THEME);
                }
                cv_rect(x - 2, top + 3, 5, 5, T_ACCENT);
            }
        }
        cv_line(12, 65, 228, 65, T_DIM);
        cv_line(12, 105, 228, 105, T_DIM);
        cv_line(12, 145, 228, 145, T_DIM);
    }
    /* Four stable encoder dimensions are written into the folio, not shown as controls. */
    {
        uint32_t marks = 1u + sys.lvl[0] / 22u;       /* K1 MATERIE: more spectral ink, never fake activity */
        uint32_t m;
        for (m = 0; m < marks && m < 6u; m++) {
            int32_t x = 14 + (int32_t)m * 7;
            cv_line(x, 17, x + 3, 21, sys.lvl[0] > 80u ? T_THEME : T_DIM);
            cv_line(226 - x + 14, 17, 229 - x + 14, 21, sys.lvl[0] > 80u ? T_THEME : T_DIM);
        }
    }
    {
        uint32_t phase = 0u;
        int have_phase = 0;
        for (i = 0; i < NVOICE; i++) if (voice[i].stage != ST_OFF) {
            phase = voice[i].lfo_ph;              /* K2 LEVEN: only a real running modulation phase */
            have_phase = 1;
            break;
        }
        if (have_phase && sys.lvl[1]) {
            int32_t r = 43 + (int32_t)sys.lvl[1] * 24 / 127;
            int32_t x = cx + (int32_t)((int64_t)sine_at(phase + 0x40000000u) * r >> 15);
            int32_t y = cy + (int32_t)((int64_t)sine_at(phase) * r >> 15);
            cv_line(cx, cy, x, y, T_MID);
            cv_frame(x - 3, y - 3, 7, 7, T_ACCENT);
        }
    }
    {
        uint32_t divisions = 2u + (uint32_t)sys.lvl[2] * 10u / 127u; /* K3 PULSE: subdivision; BPM drives its actual rate */
        uint32_t phase = synth_beat % divisions;
        uint32_t m;
        for (m = 0; m < divisions; m++) {
            int32_t x = 24 + (int32_t)m * 192 / (int32_t)divisions;
            int32_t h = (m == phase) ? 10 : 4;
            cv_line(x, 218 - h, x, 218, m == phase ? T_ACCENT : T_DIM);
        }
    }
    {
        int32_t radius = 34 + (int32_t)sys.lvl[3] * 42 / 127; /* K4 WERELD: spatial extent */
        cv_frame(cx - radius, cy - radius, radius * 2 + 1, radius * 2 + 1,
                 ui_focus_active() && ui_focus_knob == 3u ? T_ACCENT : T_DIM);
        cv_line(cx - radius, cy, cx - radius + 5, cy, T_MID);
        cv_line(cx + radius - 5, cy, cx + radius, cy, T_MID);
    }
    /* A short-lived focus trace identifies which physical dimension was just touched. */
    if (ui_focus_active()) {
        uint16_t focus_ink = T_ACCENT;
        if (ui_focus_knob == 0u) cv_line(14, 26, 44, 26, focus_ink);
        else if (ui_focus_knob == 1u) cv_line(14, 31, 44, 31, focus_ink);
        else if (ui_focus_knob == 2u) cv_line(14, 36, 44, 36, focus_ink);
        else cv_line(14, 41, 44, 41, focus_ink);
    }
    (void)ink;
    if (fx_layer)
        draw_fx_overlay();                         /* live FX folio occupies the reserved upper-right margin */
}

static void draw_play_model(void)                /* the 240 x 240 folio: two canvases (gfx.c holds 240 x 124) */
{
    model_view_t v;
    const char *msg = 0;
    if (model_snapshot(&v) == 0)
        fv = v;
    cv_begin(240, 116, T_BG);
    cv_oy = 0;
    play_model_part();
    cv_blit(0, 0);
    cv_begin(240, 124, T_BG);
    cv_oy = -116;
    play_model_part();
    cv_oy = 0;
    if (fm1_in.buttons & btn_bit(B_HOME))        /* the one text: transient, at the foot */
        msg = "PRESETS MODEL  SELECT LENS  ALGO LINK";
    else if (ui_event_ms && fm1_ms - ui_event_ms < 2000u)
        msg = ui_event;
    if (msg)
        cv_text(ink_in(&AF_S, msg, 240), 108, &AF_S, msg, T_THEME);
    cv_blit(0, 116);
}

static void draw_bottom(void)                    /* rows 116 .. 239 */
{
    char b[56], v[12];
    int home = (fm1_in.buttons & btn_bit(B_HOME)) != 0u;
    cv_begin(240, 124, T_BG);
    cv_rect(0, 0, 240, 1, T_LINE);
    if (sys.world == 1u)
        world_organism();
    else if (sys.world == 2u)
        world_terrain();
    else if (sys.world == 3u)
        world_manuscript();
    else
        world_constellation();
    if (!fx_layer)
        draw_acoustic_signature();              /* FX owns the narrow right margin while its diagram is open */
    canvas_memory();                           /* the remembered phrase: a quiet trace in the current world */
    canvas_take();
    canvas_marks();
    draw_fx_overlay();                         /* after the world and history: the same FX truth in every lens */
    draw_key_register();                        /* persistent reference to the real Morphic Keyboard */
    if (sys.last_note < 128u)
        note_name(b, sys.last_note);
    else
        str_cpy(b, "-", sizeof b);
    ui_cat(b, sizeof b, "   OCT ");
    if (sys.octave > 0)
        ui_cat(b, sizeof b, "+");
    fmt_int(v, sys.octave); ui_cat(b, sizeof b, v);
    ui_cat(b, sizeof b, "   ");
    fmt_int(v, sys.voices); ui_cat(b, sizeof b, v);
    ui_cat(b, sizeof b, "/");
    fmt_int(v, NVOICE); ui_cat(b, sizeof b, v);
    ui_cat(b, sizeof b, "   ");
    fmt_int(v, sys.bpm); ui_cat(b, sizeof b, v);
    ui_cat(b, sizeof b, " BPM");
    cv_text(ink_in(&AF_S, b, 240), 97, &AF_S, b, T_TEXT);
    if (home && sys.page == PAGE_MORPHIC)
        str_cpy(b, "PRESETS MODEL  SELECT LENS  ALGO LINK", sizeof b);   /* (HOME held: 233 px) */
    else if (ui_event_ms && fm1_ms - ui_event_ms < 2000u)
        str_cpy(b, ui_event, sizeof b);
    else if (beh.acting != NBH) {                /* the Behaviour Engine proposes */
        str_cpy(b, "LIMINAL: ", sizeof b);
        ui_cat(b, sizeof b, BH_NAME[beh.acting]);
    } else {
        ui_event_ms = 0;
#if FELUCCA_CPU2
        str_cpy(b, fm1_c1_on ? "CORE 2 ON" : sys.cpu2 ? "CORE 2 WAIT" : "CORE 2 OFF", sizeof b);
#else
        str_cpy(b, "ONE CORE", sizeof b);
#endif
        ui_cat(b, sizeof b, "   CPU ");
        fmt_int(v, (int32_t)(sys.cpu_q8 * 100u / 256u)); ui_cat(b, sizeof b, v);
        ui_cat(b, sizeof b, "%   ");
        ui_cat(b, sizeof b, UI_VERSION);
    }
    cv_text(ink_in(&AF_S, b, 240), 109, &AF_S, b, home || ui_event_ms || beh.acting != NBH ? T_THEME : T_DIM);
    cv_blit(0, 116);
}

static void ui_draw(void)
{
    static uint32_t last, shown_top = 0xFFFFFFFFu;
    if (ui_force) {
        ui_force = 0;
        lcd_fill(0, 0, 240, 240, T_BG);
        shown_top = ~top_key();
        last = fm1_ms - 1000u;
    }
    if (fm1_ms - last < 33u)                     /* (~30 frames/s) */
        return;
    last = fm1_ms;
    if (sys.page == PAGE_NETWORK || sys.page == PAGE_SYNAPTIC || sys.page == PAGE_DIAG) {
        static uint32_t net_ms;
        if (shown_top != 0xFFFFFFFEu - sys.page || fm1_ms - net_ms > 100u) {   /* (it changes by itself) */
            net_ms = fm1_ms;
            shown_top = 0xFFFFFFFEu - sys.page;
            if (sys.page == PAGE_NETWORK)
                draw_network();
            else if (sys.page == PAGE_SYNAPTIC)
                draw_synaptic();
            else
                draw_diag();
        }
    } else {
        /* The normal instrument is one full-screen folio, not stacked control panels. */
        static uint32_t fol_ms;
        if (fm1_ms - fol_ms < 66u && shown_top == 0xFFFFFF00u)   /* (~15 frames/s: both canvases each time) */
            return;
        fol_ms = fm1_ms;
        shown_top = 0xFFFFFF00u;
        draw_play_model();
    }
}

static void draw_splash(void)
{
    lcd_fill(0, 0, 240, 240, T_BG);
    draw_text_box(0, 84, 240, &AF_L, "LIMINAL", T_THEME, 1);
    draw_text_box(0, 128, 240, &AF_S, "MORPHIC KEYBOARD", T_MID, 1);
    draw_text_box(0, 216, 240, &AF_S, UI_VERSION, T_DIM, 1);
}

/* -------------------------------------------------------------- LEDs --- */
/* The picture is built off-line and written one byte per column (clearing and relighting would let the 10 kHz scan
 * catch the dark gap and flicker). Every LED glows dim (fm1_led_dim), lit while pressed. */
static void led_on(uint8_t *nl, uint32_t id)            /* matrix id: button 0..13, note key 14..40 */
{
    uint32_t p, r;
    for (p = 0; p < FM1_NCOL; p++)
        for (r = 1; r < 5u; r++)
            if (FM1_KEYMAP[r][p] == (int8_t)id)
                nl[p] |= (uint8_t)(1u << r);
}

static void ui_leds(void)
{
    uint8_t nl[FM1_NCOL];
    uint32_t i, notes = fm1_in.notes, btns = fm1_in.buttons;
    if (fm1_led_anim_on())                               /* the power-on sweep still runs (hal/fm1_led_anim.h) */
        return;
    memset(nl, 0, sizeof nl);
    memset(fm1_led_mid, 0, sizeof fm1_led_mid);
    for (i = 0; i < 12u; i++)
        if ((notes >> i) & 1u || totem_on[i])
            led_on(nl, 14u + i);
    /* Five triads: winning depth full, superseded held depths mid, root landmarks mid. */
    for (i = 0; i < 5u; i++) {
        uint32_t d, root = 12u + i * 3u;
        if (!morphic_depth[i])
            led_on(fm1_led_mid, 14u + root);
        for (d = 1u; d <= 3u; d++) {
            uint32_t bit = i * 3u + d - 1u, key = root + d - 1u;
            if (morphic_held & (1u << bit)) {
                if (morphic_depth[i] == d)
                    led_on(nl, 14u + key);
                else
                    led_on(fm1_led_mid, 14u + key);
            }
        }
    }
    for (i = 0; i < 14u; i++)
        if ((btns >> i) & 1u)
            led_on(nl, i);
    if (sys.octave > -3)
        led_on(fm1_led_mid, panel.btn[B_OCTDN]); /* an available direction: steady mid-level */
    if (sys.octave < 3)
        led_on(fm1_led_mid, panel.btn[B_OCTUP]);
    led_on(nl, panel.btn[sys.page != PAGE_MORPHIC ? B_GLO : B_HOME]);
    if (ble_app_status() == BLE_APP_ST_READY)            /* PLAY (red): a BLE MIDI peer is connected */
        led_on(nl, panel.btn[B_PLAY]);
    if (fx_layer)                                        /* FX: the effects layer is open */
        led_on(nl, panel.btn[B_FX]);
    if (kiem_state == KIEM_PLAY || (kiem_state != KIEM_EMPTY && (fm1_ms >> 7 & 1u)))
        led_on(nl, panel.btn[B_REC]);                    /* REC: the seed plays (lit), is being taken (blinking) */
    if (synth_beat < 0x40000000u)                        /* ARP: the beat (RHYTHM's grid); SEQ with it: COLLECTIVE */
        led_on(nl, panel.btn[syn_led ? B_SEQ : B_ARP]);
#if FELUCCA_CPU2
    if (fm1_c1_on)                                       /* PLAY's green: the second core is working */
        nl[LED_PLAY_GREEN_COL] |= (uint8_t)(1u << LED_PLAY_GREEN_ROW);
#endif
    for (i = 0; i < FM1_NCOL; i++) {
        fm1_led[i] = nl[i];
        /* mid-level landmarks were assembled from the Morphic Keyboard state above. */
    }
}

static void ui_leds_init(void)                           /* the idle glow under every LED */
{
    uint8_t nl[FM1_NCOL];
    uint32_t i;
    memset(nl, 0, sizeof nl);
    for (i = 0; i < 14u + NKEYS; i++)
        led_on(nl, i);
    for (i = 0; i < FM1_NCOL; i++)
        fm1_led_dim[i] = nl[i];
}

/* ------------------------------------------------------------- input --- */
static void ui_value(const char *name, int32_t v)
{
    char b[24], n[12];
    str_cpy(b, name, sizeof b);
    ui_cat(b, sizeof b, " ");
    fmt_int(n, v);
    ui_cat(b, sizeof b, n);
    ui_say(b);
}

static void ui_input(void)
{
    uint32_t pressed = fm1_input_edges(0) | rm_btn, j;
    int32_t d;
    int home = (fm1_in.buttons & btn_bit(B_HOME)) != 0u;
    rm_btn = 0;
    hyb_listen();
    {   /* a triad's depth changed: say it in words (the register shows only marks) */
        static const char *const G_NAME[5] = {"MATERIE", "LEVEN", "PULSE", "WERELD", "VERBINDING"};
        static const char *const G_FX[5] = {"DRIVE", "MODULATION", "TIME", "SPACE", "FEEDBACK"};
        static const char *const D_NAME[4] = {"", " ROOT", " GROW", " BLOOM"};
        static uint8_t shown[5];
        const volatile uint8_t *dp = fx_layer ? fx_gesture : morphic_depth;
        uint32_t g;
        for (g = 0; g < 5u; g++) {
            uint8_t d = dp[g] > 3u ? 3u : dp[g];
            if (d != shown[g]) {
                shown[g] = d;
                if (d && sys.page == PAGE_MORPHIC) {
                    char t[24];
                    str_cpy(t, fx_layer ? G_FX[g] : G_NAME[g], sizeof t);
                    ui_cat(t, sizeof t, D_NAME[d]);
                    ui_say(t);
                }
            }
        }
    }
    if (pressed & btn_bit(B_GLO)) {
        sys.page = sys.page == PAGE_MORPHIC ? PAGE_NETWORK : sys.page == PAGE_NETWORK ? PAGE_SYNAPTIC :
                   sys.page == PAGE_SYNAPTIC ? PAGE_DIAG : PAGE_MORPHIC;
        ui_force = 1;
    }
    if (sys.page == PAGE_NETWORK && (d = panel_enc(EN_SELECT)) != 0) {   /* SELECT: what Bluetooth may influence */
        char t[24];
        inf_sel = (uint8_t)((inf_sel + 5 * 8 + d) % 5);
        inf_enable = INF_CYCLE[inf_sel];
        str_cpy(t, "INFLUENCE ", sizeof t);
        ui_cat(t, sizeof t, INF_NAME[inf_sel]);
        ui_say(t);
    }
    if (inf_clk.event) {                         /* (the BLE clock locked or lost: said once) */
        ui_say(inf_clk.event == 1u ? (inf_enable & INF_TIME ? "BLE CLOCK: FOLLOWING" : "BLE CLOCK: SELECT TIME")
                                   : "BLE CLOCK LOST: OWN TEMPO");
        inf_clk.event = 0;
    }
    if (sys.page == PAGE_NETWORK) {              /* K1..K4 retain BLE roles; PRESETS chooses the PLACE orbit */
        if ((d = panel_enc(EN_PRESET)) != 0) {
            uint8_t count = ble_app_presence_count();
            if (home) {
                (void)ble_app_presence_select(-1);
                ui_say("PLACE ORBIT RELEASED");
            } else if (count) {
                net_place_cursor = (uint8_t)(((int32_t)net_place_cursor + d + count) % count);
                (void)ble_app_presence_select(net_place_cursor);
                ui_say("PLACE ORBIT SELECTED");
            } else
                ui_say("PLACE: SCAN FIRST");
        }
        if ((d = panel_enc(EN_K1)) != 0) {
            int32_t mode = clamp((int32_t)ble_app_mode() + d, BLE_APP_OFF, BLE_APP_HOST);
            int r = ble_app_set_mode((uint8_t)mode);
            ui_say(r ? "BLE MODE UNAVAILABLE" : mode == BLE_APP_OFF ? "BLE OFF" :
                   mode == BLE_APP_DEVICE ? "BLE DEVICE" : "BLE HOST");
        }
        if ((d = panel_enc(EN_K2)) != 0) {
            int r = ble_app_scan_start();
            ui_say(r == 0 ? "BLE SCANNING" : r == -2 ? "BLE: WAIT" :
                   r == -3 ? "BLE: DISCONNECT FIRST" : "BLE: SELECT HOST");
        }
        if ((d = panel_enc(EN_K3)) != 0) {
            uint8_t count = ble_app_scan_count();
            if (count) {
                net_cursor = (uint8_t)(((int32_t)net_cursor + d + 6 * count) % count);
                ui_say("BLE DEVICE SELECTED");
            } else
                ui_say("BLE: SCAN FIRST");
        }
        if ((d = panel_enc(EN_K4)) != 0) {
            uint8_t st = ble_app_status();
            if (st == BLE_APP_ST_CONNECTED || st == BLE_APP_ST_READY || st == BLE_APP_ST_CONNECTING) {
                ble_app_disconnect();
                ui_say("BLE DISCONNECT");
            } else {
                int r = ble_app_connect(net_cursor);
                ui_say(r == 0 ? "BLE CONNECTING" : r == -2 ? "BLE: WAIT" :
                       r == -3 ? "BLE: ALREADY CONNECTED" : "BLE: NO DEVICE");
            }
        }
    }
    if (sys.page == PAGE_DIAG && panel_enc(EN_K1) != 0) {
        diag_clear();
        ui_say("PEAKS CLEARED");
    }
    if (sys.page == PAGE_SYNAPTIC) {             /* the SYNAPTIC view: the peer and its settings */
        if ((d = panel_enc(EN_PRESET)) != 0 && syn_sel_valid()) {
            uint32_t k = syn_sel, t;
            for (t = 0; t < SN_PEERS; t++) {     /* (the next live one, that way round) */
                k = (k + (d > 0 ? 1u : SN_PEERS - 1u)) % SN_PEERS;
                if (syn.peer[k].live)
                    break;
            }
            syn_sel = (uint8_t)k;
        }
        if (syn_sel_valid()) {
            peer_cfg_t *c = syn_cfg(syn_sel);
            if ((d = panel_enc(EN_K1)) != 0) {
                c->mode = (uint8_t)clamp(c->mode + d, 0, NIM - 1);
                ui_say(IM_NAME[c->mode]);
            }
            if ((d = panel_enc(EN_K2)) != 0)
                c->send = (uint8_t)clamp(c->send + d, 0, NSEND - 1);
            if ((d = panel_enc(EN_K3)) != 0)
                c->recv = (uint8_t)clamp(c->recv + d, 0, NSEND - 1);
            if ((d = panel_enc(EN_K4)) != 0)
                c->influence = (uint8_t)clamp(c->influence + d * 2, 0, 127);
        }
    }
    if (sys.page == PAGE_MORPHIC && home && (d = panel_enc(EN_PRESET)) != 0) {   /* HOME + PRESETS: the play model */
        sys.model = (uint8_t)((sys.model + NPM * 8 + d) % NPM);
        ui_say(PM_NAME[sys.model]);
    }
    if (sys.page == PAGE_MORPHIC && !fx_layer && home && (d = panel_enc(EN_SELECT)) != 0) {   /* HOME + SELECT: the visual world */
        sys.world = (uint8_t)((sys.world + 4 * 8 + d) % 4);
        ui_say(WORLD_NAME[sys.world]);
    }
    if (sys.page == PAGE_MORPHIC && (pressed & btn_bit(B_FX))) {   /* FX: the Living Effects layer (fx.c) */
        fx_layer = !fx_layer;
        ui_say(fx_layer ? (fx_org ? FX_NAME[fx_org] : "FX: SELECT") : "FX CLOSED");
    }
    if (sys.page == PAGE_MORPHIC && fx_layer && !home) {   /* in it: SELECT the organism, KNOB 1..4 its four values */
        if ((d = panel_enc(EN_SELECT)) != 0) {
            fx_org = (uint8_t)((fx_org + FX_SELECTABLE * 8 + d) % FX_SELECTABLE);
            ui_say(FX_NAME[fx_org]);
        }
        for (j = 0; j < 4u; j++)
            if ((d = panel_enc(EN_K1 + j)) != 0) {
                ui_focus_set(j);
                fx_lvl[j] = (uint8_t)clamp(fx_lvl[j] + d * 2, 0, 127);
                ui_value(FX_KNOB[j], fx_lvl[j]);
            }
    }
    if (sys.page != PAGE_MORPHIC && fx_layer)
        fx_layer = 0;                            /* (another view: the layer closes) */
    if (sys.page == PAGE_MORPHIC && (d = panel_enc(EN_PRESET)) != 0) {
        character_load((uint32_t)((int32_t)sys.character + NCHAR * 8 + d) % NCHAR);
        if (sys.character == CH_HYBRID) {
            char b[24];
            hyb_name(b, sizeof b);
            ui_say(b);
        } else {
            ui_say(CHARACTERS[sys.character].name);
        }
    }
    if (sys.page != PAGE_NETWORK && !(sys.page == PAGE_MORPHIC && fx_layer) && (d = panel_enc(EN_SELECT)) != 0) {   /* (the mode: also from SYNAPTIC) */
        sys.mode = (uint8_t)((sys.mode + NMODES * 8 + d) % NMODES);
        ui_say(MODE_NAME[sys.mode]);
    }
    for (j = 0; j < 4u && sys.page == PAGE_MORPHIC && !fx_layer; j++)
        if ((d = panel_enc(EN_K1 + j)) != 0) {
            ui_focus_set(j);
            sys.lvl[j] = (uint8_t)clamp(sys.lvl[j] + d * 2, 0, 127);
            ui_value(ZONE_NAME[j + 1u], sys.lvl[j]);
        }
    if ((d = panel_enc(EN_ALGO)) != 0) {
        if (home) {
            sys.coupling = (uint8_t)clamp(sys.coupling + d * 2, 0, 127);
            ui_value("COUPLING", sys.coupling);
        } else {
            sys.bpm = (uint8_t)clamp(sys.bpm + d, 40, 240);
            ui_value("TEMPO", sys.bpm);
        }
    }
    if (pressed & btn_bit(B_OCTDN) && sys.octave > OCT_MIN)
        sys.octave--;
    if (pressed & btn_bit(B_OCTUP) && sys.octave < OCT_MAX)
        sys.octave++;
    if (pressed & btn_bit(B_SAVE))
        ui_say(!settings_save() ? "SAVED" : flash_ok ? "SAVE FAILED" : "NO FLASH");
    if (sys.page == PAGE_MORPHIC && (pressed & btn_bit(B_REC))) {   /* KIEM (kiem.c): a bar of the field, or let go */
        ui_say(kiem_state == KIEM_EMPTY ? "KIEM: NEXT BAR" : "KIEM CLEARED");
        kiem_req_n++;
    }
}
