/* SPDX-License-Identifier: GPL-3.0-only */
/* The screen without the hardware: firmware/src/ui.c and gfx.c (the real drawing code) into a 240 x 240 framebuffer,
 * with the synth sounding. Writes one PPM per view into the folder given (tests/run_tests.sh makes PNGs of them) and
 * checks that nothing is drawn off the screen and that the settings survive a save and a load.
 * (The LCD, input and flash shims after HAWK CHUA's tests/ui_shot.c.) */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define memset felucca_memset
#define memcpy felucca_memcpy
#define memcmp felucca_memcmp
#include "../firmware/src/libc.c"
#undef memset
#undef memcpy
#undef memcmp

static uint16_t fb[240 * 240];
static int off_screen;
static void lcd_sync(void) {}
static void lcd_wake_now(void) {}
static uint8_t lcd_fresh = 1;
static void lcd_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{
    uint32_t i, j;
    lcd_fresh = 1;
    for (j = y; j < y + h && j < 240u; j++)
        for (i = x; i < x + w && i < 240u; i++)
            fb[j * 240u + i] = c;
}
static uint32_t rows_sent;
static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *px)
{
    uint32_t i, j;
    rows_sent += h;
    if (x + w > 240u || y + h > 240u)
        off_screen++;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++)
            if (x + i < 240u && y + j < 240u)
                fb[(y + j) * 240u + x + i] = (uint16_t)(px[j * w + i] >> 8 | px[j * w + i] << 8);
}
#include "../firmware/src/gfx.c"

#define FELUCCA_VERSION "v0.2"
#include "../firmware/src/core.h"
static uint32_t fm1_ms_frac;
#define FM1_NCOL 11u
static const int8_t FM1_KEYMAP[6][FM1_NCOL] = {      /* as hal/fm1_input.h */
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    { 5, 11,  4, 10,  3,  9,  2,  8, -1, -1, -1},
    {34, 35, 36, 37, 38, 40, 39, 13,  7,  6, 12},
    {23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33},
    { 0,  1, 15, 14, 17, 16, 19, 18, 20, 21, 22},
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
};
static struct { volatile uint32_t notes, buttons; } fm1_in;
static uint8_t fm1_led[FM1_NCOL], fm1_led_dim[FM1_NCOL], fm1_led_mid[FM1_NCOL];
static int fm1_led_anim_on(void) { return 0; }
static int32_t enc_steps[7];
static int32_t fm1_enc_take(uint32_t e) { int32_t s = enc_steps[e]; enc_steps[e] = 0; return s; }
static uint32_t edges;
static uint32_t fm1_input_edges(uint32_t *released) { uint32_t p = edges; (void)released; edges = 0; return p; }
static uint8_t flash_ok = 1;
enum { OBJ_SETTINGS, OBJ_USER0, OBJ_COUNT = OBJ_USER0 + 8 };
static uint8_t flash_store[OBJ_COUNT][3840];
static int saved[OBJ_COUNT];
static uint32_t saved_len[OBJ_COUNT];
static int st_load(uint32_t obj, void *dst, uint32_t max) { if (obj >= OBJ_COUNT || !saved[obj] || saved_len[obj] > max) return -1; memcpy(dst, flash_store[obj], saved_len[obj]); return (int)saved_len[obj]; }
static int st_save(uint32_t obj, const void *src, uint32_t len) { if (obj >= OBJ_COUNT || len > 3840u) return -1; memcpy(flash_store[obj], src, len); saved[obj] = 1; saved_len[obj] = len; return 0; }
static uint32_t irq_save(void) { return 0; }
static void irq_restore(uint32_t f) { (void)f; }
static uint32_t fl_jedec(void) { return 0xB36014u; }
static int fl_id_ok(uint32_t id) { return id == 0x856014u || id == 0xB36014u; }
static int fl_emulated(void) { return 0; }
#define FL_FAR(f) fl_jedec
#ifdef SHOT_BLE
#define SHOT_PRESENCE 2u
#else
#define SHOT_PRESENCE 0u
#endif
#ifdef SHOT_BLE                                  /* (the BLE build's NETWORK view: a fake HOST with two devices) */
#define FELUCCA_BLE_RUNTIME 1
static uint8_t fake_mode = BLE_APP_HOST, fake_st = BLE_APP_ST_READY;
void ble_app_init(void) {}
int ble_app_set_mode(uint8_t mode) { fake_mode = mode; return 0; }
uint8_t ble_app_mode(void) { return fake_mode; }
uint8_t ble_app_status(void) { return fake_st; }
int ble_app_scan_start(void) { return 0; }
uint8_t ble_app_scan_count(void) { return 2u; }
int ble_app_scan_device(uint8_t index, char name[24], int *rssi)
{ if (name) str_cpy(name, index ? "WIDI MASTER" : "LIMINAL FM-1", 24); if (rssi) *rssi = -60; return 0; }   /* (NULL allowed, as ble_app.c) */
int ble_app_connect(uint8_t index) { (void)index; return 0; }
void ble_app_disconnect(void) {}
void ble_app_task(void) {}
#else
void ble_app_init(void) {}                       /* (main.c's stubs: a build without BLE) */
int ble_app_set_mode(uint8_t mode) { (void)mode; return -1; }
uint8_t ble_app_mode(void) { return BLE_APP_OFF; }
uint8_t ble_app_status(void) { return BLE_APP_ST_OFF; }
int ble_app_scan_start(void) { return -1; }
uint8_t ble_app_scan_count(void) { return 0u; }
int ble_app_scan_device(uint8_t index, char name[24], int *rssi) { (void)index; name[0] = 0; *rssi = 0; return -1; }
int ble_app_connect(uint8_t index) { (void)index; return -1; }
void ble_app_disconnect(void) {}
void ble_app_task(void) {}
#endif
/* (BLE presence, from the bluetooth-folio branch: two presences in the BLE shot, none otherwise) */
uint8_t ble_app_presence_count(void) { return SHOT_PRESENCE; }
int ble_app_presence_device(uint8_t index, char name[24], uint8_t *strength, uint8_t *confidence, uint32_t *age_ms,
                            int *selected)
{
    if (index >= SHOT_PRESENCE) { name[0] = 0; return -1; }
    str_cpy(name, index ? "WIDI MASTER" : "LIMINAL FM-1", 24);
    *strength = index ? 90u : 180u; *confidence = 200u; *age_ms = 500u; *selected = index == 0u;
    return 0;
}
int ble_app_presence_select(int index) { return index < (int)SHOT_PRESENCE ? index : -1; }
int ble_app_sysex_send(const uint8_t *b, uint32_t n) { (void)b; (void)n; return -1; }
int ble_app_sysex_take(uint8_t *b, uint32_t max) { (void)b; (void)max; return 0; }
static uint32_t fm1_ticks(void) { return 12345u; }
uint32_t _data_start[1], _bss_end[1], _pool_start[1], _pool_end[1];   /* (app.ld's symbols: the DIAG view) */
char _ustack_lo[2048], _guard1[1];
static struct { uint32_t late, max_us, last_us; } felucca_dbg = {0, 1240, 830};
#include "../firmware/src/panel.c"
#include "../firmware/src/synth.c"
#include "../firmware/src/events.c"
static void midi_out_event(uint32_t pkt) { (void)pkt; }
#define KB_SILENT 0xFFu
#define KEY_VEL 100u
#include "../firmware/src/models.c"
#include "../firmware/src/synaptic.c"
#include "../firmware/src/synnet.c"
#include "../firmware/src/behave.c"
#include "../firmware/src/breed.c"
#include "../firmware/src/cosmo.c"
#include "../firmware/src/ui.c"

static void k_check(const char *w, int ok, int *bad) { printf("%-70s %s\n", w, ok ? "ok" : "FAIL"); *bad += !ok; }
static int32_t abuf_[2 * CTL];
static void run_ms(uint32_t ms)
{
    uint32_t n = ms * FS / 1000u / CTL + 1u;
    while (n--) {
        model_publish();                         /* (as keys_block does each block: the screen's model snapshot) */
        synth_render(abuf_, CTL);
        fm1_ms_frac += CTL;
        while (fm1_ms_frac >= FS / 1000u) {
            fm1_ms_frac -= FS / 1000u;
            fm1_ms++;
        }
    }
}
static uint32_t region_hash(uint32_t x, uint32_t y, uint32_t w, uint32_t h)
{
    uint32_t i, j, hash = 2166136261u;
    for (j = y; j < y + h; j++)
        for (i = x; i < x + w; i++)
            hash = (hash ^ fb[j * 240u + i]) * 16777619u;
    return hash;
}

static void shot(const char *dir, const char *name, int draw)
{
    char path[512];
    FILE *f;
    uint32_t i;
    if (draw) {
        ui_draw();
        run_ms(150);                             /* (the network views redraw by themselves, 10 x a second) */
        ui_draw();
    }
    snprintf(path, sizeof path, "%s/%s.ppm", dir, name);
    f = fopen(path, "wb");
    if (!f)
        exit(2);
    fprintf(f, "P6 240 240 255\n");
    for (i = 0; i < 240u * 240u; i++) {
        uint16_t c = fb[i];
        uint8_t p[3] = {(uint8_t)((c >> 11) << 3), (uint8_t)(((c >> 5) & 63u) << 2), (uint8_t)((c & 31u) << 3)};
        fwrite(p, 1, 3, f);
    }
    fclose(f);
}

int main(int argc, char **argv)
{
    const char *dir = argc > 1 ? argv[1] : ".";
    uint32_t ch;
    int bad = 0;
    settings_boot();
    style_apply();
    draw_splash();
    shot(dir, "00_splash", 0);
    ui_force = 1;
    for (ch = 0; ch < NCHAR; ch++) {
        char name[32];
        character_load(ch);
        synth_kill();
        synth_note_on(48, 100, ZONE_ALL);
        synth_note_on(60, 100, ZONE_ALL);
        synth_note_on(67, 100, ZONE_ALL);
        synth_note_on(76, 100, ZONE_ALL);
        run_ms(300);
        snprintf(name, sizeof name, "%02u_%s", ch + 1u, CHARACTERS[ch].name);
        shot(dir, name, 1);
    }
    for (ch = 0; ch < 4u; ch++) {                /* the visual worlds, including the Voynich folio */
        char name[32];
        character_load(2);
        sys.world = (uint8_t)ch;
        synth_kill();
        synth_note_on(48, 100, ZONE_ALL);
        synth_note_on(64, 100, ZONE_ALL);
        synth_note_on(71, 100, ZONE_ALL);
        run_ms(300);
        snprintf(name, sizeof name, "1%u_world_%s", ch, WORLD_NAME[ch]);
        shot(dir, name, 1);
    }
    for (ch = 0; ch < 4u; ch++) {                /* the Playable Canvas: marks of a player's, a peer's, a later note */
        char name[32];
        lm_ev_t e = {EV_NOTE_ON, SRC_KEY, 60, 100, 7, ZONE_ALL};
        sys.world = (uint8_t)ch;
        synth_kill();
        memset(ev_held, 0, sizeof ev_held);
        ev_dispatch(&e);
        e.src = SRC_NET; e.note = 67; ev_dispatch(&e);
        e.src = SRC_ECHO; e.note = 72; ev_dispatch(&e);
        run_ms(120);
        snprintf(name, sizeof name, "1%u_canvas_%s", 3u + ch, WORLD_NAME[ch]);
        shot(dir, name, 1);
    }
    run_ms(800);
    {   /* The Musical Memory Garden: the same saved phrase in each world grammar. */
        static const uint8_t mn[6] = {48, 60, 55, 55, 67, 50}; /* up, down, repeat, leap, down */
        static const uint16_t ml[6] = {120, 260, 480, 900, 360, 700};
        uint32_t i;
        char name[40];
        memset(&beh_mem, 0, sizeof beh_mem);
        beh_mem.n = 6;
        for (i = 0; i < 6u; i++) {
            beh_mem.note[i] = mn[i];
            beh_mem.at[i] = (uint16_t)(i * 260u);
            beh_mem.len[i] = ml[i];
        }
        synth_kill();
        for (ch = 0; ch < 4u; ch++) {
            sys.world = (uint8_t)ch;
            snprintf(name, sizeof name, "15_memory_%s", WORLD_NAME[ch]);
            shot(dir, name, 1);
        }
        memset(&beh_mem, 0, sizeof beh_mem);     /* later tests start with no remembered motif */
    }
    {   /* the FX layer owns SELECT and KNOB 1..4 while open; closed, they are the synth's again (encoder isolation) */
        uint8_t m0 = sys.mode, l0 = sys.lvl[0], f0 = fx_lvl[0], o0 = fx_org, w0 = sys.world;
        edges = btn_bit(B_FX);
        ui_input();
        enc_steps[panel.enc[EN_K1]] = 5;
        enc_steps[panel.enc[EN_SELECT]] = 1;
        ui_input();
        shot(dir, "19_fx_layer", 1);
        k_check("FX layer: SELECT and KNOB 1 change the FX only (organism, MATTER), not the mode or TIMBRE",
                fx_layer && fx_org != o0 && fx_lvl[0] == (uint8_t)(f0 + 10u) && sys.mode == m0 && sys.lvl[0] == l0 &&
                sys.world == w0, &bad);
        edges = btn_bit(B_FX);
        ui_input();
        enc_steps[panel.enc[EN_K1]] = 5;
        enc_steps[panel.enc[EN_SELECT]] = 1;
        ui_input();
        k_check("... closed: they are the synth's again (the FX values stay)",
                !fx_layer && fx_lvl[0] == (uint8_t)(f0 + 10u) && sys.lvl[0] != l0 && sys.mode != m0, &bad);
        sys.mode = m0; sys.lvl[0] = l0; fx_lvl[0] = f0; fx_org = o0;
        {
            static const char *const lens[4] = {"constellation", "organism", "terrain", "manuscript"};
            uint32_t world, org;
            uint32_t all_lenses = 1u;
            for (world = 0; world < 4u; world++) {
                sys.world = (uint8_t)world;
                for (org = FX_ORBIT; org <= FX_ECHO; org++) {
                    uint32_t hidden, visible;
                    char name[48];
                    fx_layer = 0;                 /* the effect remains audible, but its instrument diagram is hidden */
                    fx_org = (uint8_t)org;
                    synth_kill();
                    synth_note_on(60, 100, ZONE_ALL);
                    run_ms(300);
                    ui_force = 1; fm1_ms += 40u; ui_draw();
                    hidden = region_hash(181u, 10u, 59u, 64u);
                    fx_layer = 1;
                    ui_force = 1; fm1_ms += 40u; ui_draw();
                    visible = region_hash(181u, 10u, 59u, 64u);
                    all_lenses &= hidden != visible;
                    snprintf(name, sizeof name, "19_fx_%s_%s", FX_NAME[org], lens[world]);
                    shot(dir, name, 1);
                }
            }
            k_check("FX overlay: each of the four lenses renders the live effect state", all_lenses, &bad);
        }
        synth_kill();
        fx_layer = 0;
        fx_org = o0;
        sys.world = w0;
        run_ms(100);
    }
    sys.world = 0;
    enc_steps[panel.enc[EN_K1]] = 5;                        /* a knob turned: its status line */
    ui_input();
    shot(dir, "20_knob", 1);
    edges = btn_bit(B_GLO);                      /* the NETWORK view */
    ui_input();
    shot(dir, "21_network", 1);
    edges = btn_bit(B_GLO);                      /* the SYNAPTIC view: no peers, then three (one relayed) */
    ui_input();
    syn_init(0x1A2B);
    shot(dir, "22_synaptic_alone", 1);
    {
        static const uint16_t ids[3] = {0x0456, 0x2F00, 0x3310};
        static const uint8_t hops[3] = {1, 1, 2}, chars[3] = {4, 5, 2};
        uint32_t k;
        for (k = 0; k < 3u; k++) {
            syn.peer[k].live = 1; syn.peer[k].id = ids[k]; syn.peer[k].hops = hops[k];
            syn.peer[k].seen_ms = fm1_ms; syn.peer[k].caps[0] = chars[k]; syn.peer[k].ncaps = 1;
        }
        syn_cfg(0)->mode = IM_ECHO;
        enc_steps[panel.enc[EN_K4]] = 10;
        ui_input();
    }
    shot(dir, "23_synaptic_peers", 1);
    edges = btn_bit(B_GLO);                      /* the DIAG view */
    ui_input();
    shot(dir, "24_diag", 1);
    edges = btn_bit(B_GLO);
    ui_input();
    sys.octave = 2; sys.bpm = 97; sys.coupling = 33; sys.mode = MODE_MORPH;
    edges = btn_bit(B_SAVE);
    ui_input();
    {
        int8_t o = sys.octave;
        uint8_t c = sys.character, l0 = sys.lvl[0], b = sys.bpm, cp = sys.coupling, m = sys.mode;
        uint32_t sd;
        settings_t *r = (settings_t *)(void *)flash_store[OBJ_SETTINGS];
        character_load(8);                       /* (TESLA: a species, with its seed) */
        sys.octave = o; sys.lvl[0] = l0; sys.bpm = b; sys.coupling = cp; sys.mode = m;
        c = sys.character;
        sd = sys.seed;
        edges = btn_bit(B_SAVE);
        ui_input();
        sys.octave = 0; sys.bpm = 120; sys.coupling = 0; sys.mode = 0; sys.seed = 0; character_load(0);
        settings_boot();
        k_check("settings: SAVE and power-on give back everything (LIM3, CRC)", settings_from == 3u &&
                sys.octave == o && sys.character == c && sys.lvl[0] == l0 && sys.bpm == b && sys.coupling == cp &&
                sys.mode == m && sys.seed == sd && sys.model == 0u && sys.world == 0u, &bad);
        r->bpm ^= 1;                             /* a damaged record: ignored, the defaults play */
        settings_boot();
        k_check("settings: a damaged record (CRC) is ignored, the defaults play", settings_from == 0xBADu &&
                sys.character == 0u && sys.bpm == 120u, &bad);
        r->bpm ^= 1;
        saved_len[OBJ_SETTINGS] = 20;            /* cut off */
        settings_boot();
        k_check("settings: a cut-off record is ignored", settings_from == 0xBADu && sys.character == 0u, &bad);
        {   /* LIM2 (v0.2) moved over */
            settings2_t v2;
            memset(&v2, 0, sizeof v2);
            v2.magic = SET_MAGIC; v2.octave = -2; v2.character = 4; v2.mode = 2; v2.bpm = 90;
            v2.lvl[0] = 33; v2.coupling = 50; v2.node_id = 0x1357; v2.model = 3; v2.world = 2;
            memcpy(flash_store[OBJ_SETTINGS], &v2, sizeof v2);
            saved_len[OBJ_SETTINGS] = sizeof v2;
            settings_boot();
            k_check("settings: a LIM2 record (v0.2) is moved over", settings_from == 2u && sys.octave == -2 &&
                    sys.character == 4u && sys.mode == 2u && sys.bpm == 90u && sys.lvl[0] == 33u &&
                    syn_id == 0x1357u && sys.model == 3u && sys.world == 2u, &bad);
            saved_len[OBJ_SETTINGS] = 16;        /* (v0.1: no node ID, model, world) */
            settings_boot();
            k_check("settings: a LIM2 record of v0.1 (16 bytes) too", settings_from == 2u && sys.character == 4u, &bad);
        }
        {   /* a later, longer LIM3: what this firmware knows is read */
            uint8_t big[sizeof(settings_t) + 12];
            settings_t v;
            const uint32_t L = sizeof(settings_t) + 8u;
            character_load(5);
            settings_save();
            memcpy(&v, flash_store[OBJ_SETTINGS], sizeof v);
            memset(big, 0x5A, sizeof big);
            v.size = (uint16_t)L; v.version = 4;
            memcpy(big, &v, sizeof v - 4u);
            {
                uint32_t crc = crc32(big, L - 4u);
                memcpy(big + L - 4u, &crc, 4);
            }
            memcpy(flash_store[OBJ_SETTINGS], big, L);
            saved_len[OBJ_SETTINGS] = L;
            character_load(0);
            settings_boot();
            k_check("settings: a later, longer record: its known fields read", settings_from == 3u && sys.character == 5u, &bad);
        }
        {   /* the Behaviour Engine's memory: SAVE keeps the motif; a v0.4 record (32 bytes, none) still reads */
            static const uint8_t mn[3] = {60, 64, 67};
            uint32_t i;
            settings_t v;
            uint8_t old[32];
            beh_mem.n = 3;
            for (i = 0; i < 3u; i++) {
                beh_mem.note[i] = mn[i]; beh_mem.at[i] = (uint16_t)(i * 240u); beh_mem.len[i] = 180;
            }
            character_load(6);
            settings_save();
            memset(&beh_mem, 0, sizeof beh_mem);
            settings_boot();
            k_check("settings: SAVE keeps the remembered motif", settings_from == 3u && beh_mem.n == 3u &&
                    beh_mem.note[2] == 67u && beh_mem.at[1] == 240u && beh_mem.len[0] == 180u, &bad);
            memcpy(&v, flash_store[OBJ_SETTINGS], sizeof v);
            memcpy(old, &v, 28);                 /* (v0.4's LIM3: up to the seed, then its CRC) */
            ((settings_t *)(void *)old)->size = 32;
            {
                uint32_t crc = crc32(old, 28);
                memcpy(old + 28, &crc, 4);
            }
            memcpy(flash_store[OBJ_SETTINGS], old, 32);
            saved_len[OBJ_SETTINGS] = 32;
            character_load(0);
            settings_boot();
            k_check("settings: a v0.4 record (no memory) reads, nothing remembered", settings_from == 3u &&
                    sys.character == 6u && beh_mem.n == 0u, &bad);
            memset(&beh_mem, 0, sizeof beh_mem);
        }
    }
    {   /* crossbreeding: the last two species played are HYBRID's parents; passing one by is not playing it */
        static const uint8_t played[2] = {2, 4};             /* ORGANISM, DREAM */
        character_t want;
        uint32_t i;
        lm_ev_t e = {EV_NOTE_ON, SRC_KEY, 60, 100, 7, ZONE_ALL};
        for (i = 0; i < 2u; i++) {
            character_load(played[i]);
            ui_input();
            ev_dispatch(&e);
            ui_input();
            e.type = EV_NOTE_OFF; ev_dispatch(&e); e.type = EV_NOTE_ON;
        }
        character_load(CH_HYBRID - 1u);                     /* (MYCELIUM: turned past, nothing played) */
        ui_input();
        enc_steps[panel.enc[EN_PRESET]] = 1;
        ui_input();
        want = CHARACTERS[CH_HYBRID];
        species_breed(2, 4);
        k_check("crossbreeding: PRESETS to HYBRID breeds the last two played (ORGANISM x DREAM)",
                sys.character == CH_HYBRID && strcmp(ui_event, "ORGANISM x DREAM") == 0 &&
                memcmp(&want, &CHARACTERS[CH_HYBRID], sizeof want) == 0, &bad);
        shot(dir, "16_hybrid", 1);
        edges = btn_bit(B_SAVE);
        ui_input();
        hyb_pair[0] = 7; hyb_pair[1] = 8; hyb_bred = 0xFFFFu;
        character_load(0);
        settings_boot();
        k_check("crossbreeding: SAVE keeps the parents; power-on breeds them again", settings_from == 3u &&
                sys.character == CH_HYBRID && hyb_pair[0] == 2u && hyb_pair[1] == 4u &&
                memcmp(&want, &CHARACTERS[CH_HYBRID], sizeof want) == 0, &bad);
        character_load(0);
        run_ms(800);                             /* (the canvas marks fade) */
    }
    {   /* COSMOGRAPH (cosmo.c): the worlds, which sounds, and only the real passages */
        cosmo_node_t m[NCHAR];
        uint32_t nn, k, cur = 0, nxt = 0, par = 0;
        character_load(3);
        hyb_pair[0] = 7; hyb_pair[1] = 8;
        nn = cosmo_nodes(m, NCHAR);
        for (k = 0; k < nn; k++) {
            cur += (m[k].flags & COSMO_CURRENT) != 0u;
            nxt += (m[k].flags & (COSMO_NEXT | COSMO_PREV)) != 0u;
            par += (m[k].flags & COSMO_PARENT) != 0u;
        }
        k_check("COSMOGRAPH: every world once, one sounding, its two PRESETS neighbours, HYBRID's two parents",
                nn == NCHAR && cur == 1u && (m[3].flags & COSMO_CURRENT) && (m[4].flags & COSMO_NEXT) &&
                (m[2].flags & COSMO_PREV) && nxt == 2u && par == 2u && (m[CH_HYBRID].flags & COSMO_HYBRID) &&
                (m[7].flags & COSMO_SPECIES) && !(m[0].flags & COSMO_SPECIES), &bad);
        k_check("... passages: a PRESETS step, a parent to HYBRID; none further",
                cosmo_passage(3, 4) == COSMO_BY_PRESETS && cosmo_passage(0, CH_HYBRID) == COSMO_BY_PRESETS &&
                cosmo_passage(7, CH_HYBRID) == COSMO_BY_BREEDING && cosmo_passage(3, 6) == 0u &&
                cosmo_passage(4, 4) == 0u, &bad);
        character_load(0);
    }
    {   /* Five full-screen folios: the active play model owns the whole 240x240 composition. */
        static const char *const names[NPM] = {
            "25_model_keys_glyph", "26_model_orbit_astrolabe", "27_model_mycelium_herbarium",
            "28_model_flux_balnea", "29_model_totem_apotheca"
        };
        uint32_t i, rendered = 0, distinct = 0;
        uint32_t hashes[NPM] = {0};
        glyph_ev_t ge = {GLYPH_NOTE, 64, 96, SRC_KEY, 100, 420, 4, 7, 0};
        glyph_push(&ge);                          /* a completed remembered event, never shown as sounding */
        sys.world = 3; fx_layer = 0; sys.page = PAGE_MORPHIC;
        for (i = 0; i < NPM; i++) {
            character_load(0);
            sys.model = (uint8_t)i;
            synth_kill();
            memset(totem_on, 0, sizeof totem_on);
            memset(totem_n, 0, sizeof totem_n);
            if (i == PM_TOTEM) {                  /* actual persistent objects for the vessel folio */
                totem_on[0] = 1; totem_n[0] = 1; totem_note[0][0] = 48;
                totem_on[8] = 1; totem_n[8] = 3;
                totem_note[8][0] = 60; totem_note[8][1] = 64; totem_note[8][2] = 67;
            } else {
                synth_note_on(48u + i * 7u, 96, ZONE_ALL);
                synth_note_on(60u + i * 5u, 88, ZONE_ALL);
            }
            run_ms(240);
            ui_force = 1; fm1_ms += 40u; ui_draw();
            shot(dir, names[i], 1);
            hashes[i] = region_hash(0u, 0u, 240u, 240u);
            rendered += hashes[i] != 0u;
        }
        for (i = 0; i < NPM; i++) {
            uint32_t j, unique = 1u;
            for (j = 0; j < i; j++)
                unique &= hashes[i] != hashes[j];
            distinct += unique;
        }
        k_check("Voynich UI: all five play models render a full-screen folio", rendered == NPM, &bad);
        k_check("Voynich UI: each play model has its own full-screen composition", distinct == NPM, &bad);
        synth_kill();
        memset(totem_on, 0, sizeof totem_on);
        memset(totem_n, 0, sizeof totem_n);
        character_load(0);
        sys.world = 0;
        run_ms(100);
    }
    {   /* a still screen sends next to nothing (two canvases, both remembered: gfx.c) */
        uint32_t f;
        synth_kill();
        sys.page = 0;
        ui_force = 1;
        ui_draw();
        run_ms(100);
        ui_draw();
        rows_sent = 0;
        for (f = 0; f < 10u; f++) {
            run_ms(40);
            ui_draw();
        }
        k_check("a still screen: 10 frames send almost nothing (two canvases remembered)", rows_sent < 100u, &bad);
        sys.page = PAGE_DIAG;                    /* (the DIAG view redraws its top 10 x a second) */
        ui_force = 1;
        ui_draw();
        run_ms(150);
        ui_draw();
        rows_sent = 0;
        for (f = 0; f < 10u; f++) {
            run_ms(40);
            ui_draw();
        }
        k_check("... the same in the DIAG view (its top redrawn, unchanged)", rows_sent < 100u, &bad);
        sys.page = 0;
    }
    {   /* The play-model folios (LIMINAL_PLAY_MODEL_FOLIO_UI.md): MANUSCRIPT is one full-screen composition a model,
         * drawn from the model snapshot only; a held key changes it, releasing returns it, FX open gives the old view. */
        static const char *const nm[5] = {"31_model_keys", "32_model_orbit", "33_model_mycelium", "34_model_flux",
                                           "35_model_totem"};
        uint32_t m, i, hidle[5], hplay[5], distinct = 0, changed = 0, snap_ok = 1, after = 0;
        model_view_t mv;
        uint32_t prev = 0;
#define FOL_KEYS(mask) do { uint32_t c_ = (mask) ^ prev, k_; for (k_ = 0; k_ < 12u; k_++) if (c_ >> k_ & 1u) { \
            if ((mask) >> k_ & 1u) model_down(k_); else model_up(k_); } prev = (mask); fm1_in.notes = (mask); } while (0)
#define FOL_STEP(ms) do { model_follow(); model_publish(); run_ms(ms); } while (0)
        character_load(0);
        synth_kill();
        sys.page = PAGE_MORPHIC; sys.world = 3; fx_layer = 0;
        for (m = 0; m < 5u; m++) {
            sys.model = (uint8_t)m;
            FOL_KEYS(0u); model_reset();
            for (i = 0; i < 4u; i++) FOL_STEP(3);
            ui_force = 1; fm1_ms += 100u; ui_draw();
            hidle[m] = region_hash(0u, 0u, 240u, 240u);
            FOL_KEYS((1u << 0) | (1u << 4) | (1u << 9));   /* (a chord: C, E, A in KEYS) */
            for (i = 0; i < 60u; i++) FOL_STEP(3);
            if (m == PM_MYCELIUM) {              /* a branch pending right now: PREPARED shows */
                FOL_KEYS(0u); FOL_STEP(3); FOL_KEYS(1u << 2); FOL_STEP(3);
            }
            fm1_ms += 100u; ui_draw();
            shot(dir, nm[m], 0);
            hplay[m] = region_hash(0u, 0u, 240u, 240u);
            changed += hplay[m] != hidle[m];
            snap_ok &= model_snapshot(&mv) == 0 && mv.model == m;
            if (m == PM_MYCELIUM)
                snap_ok &= mv.myc_root != KB_SILENT && mv.nb_wait + mv.nb_sound > 0u;
            if (m == PM_FLUX)
                snap_ok &= mv.flux_sounding != KB_SILENT && mv.flux_n == 3u;
            if (m == PM_TOTEM)
                snap_ok &= mv.totem_on == ((1u << 0) | (1u << 4) | (1u << 9)) && mv.totem_n[9] == 3u;
            FOL_KEYS(0u);
            for (i = 0; i < 4u; i++) FOL_STEP(3);
            model_reset();
            for (i = 0; i < 400u; i++) FOL_STEP(5);   /* (the release ends) */
        }
        for (m = 0; m < 5u; m++) {
            uint32_t j, unique = 1u;
            for (j = 0; j < m; j++)
                unique &= hplay[m] != hplay[j];
            distinct += unique;
        }
        k_check("play-model folios: playing changes each model's page", changed == 5u, &bad);
        k_check("play-model folios: the five models draw five distinct compositions", distinct == 5u, &bad);
        k_check("play-model folios: the snapshot carries the model's real state", snap_ok, &bad);
        sys.model = PM_KEYS;
        FOL_STEP(3);
        fm1_ms += 100u; ui_draw();
        k_check("play-model folios: silent again, no sounding marks (model snapshot reset)",
                model_snapshot(&mv) == 0 && mv.held == 0u && mv.nb_wait == 0u && mv.totem_on == 0u, &bad);
        fx_layer = 1; ui_force = 1; fm1_ms += 100u; ui_draw();
        after = region_hash(0u, 0u, 240u, 240u);
        fx_layer = 0; ui_force = 1; fm1_ms += 100u; ui_draw();
        k_check("play-model folios: FX open shows the FX view, closing returns the folio",
                after != region_hash(0u, 0u, 240u, 240u), &bad);
        shot(dir, "36_model_after_fx", 0);
        sys.world = 0; sys.model = PM_KEYS;
        synth_kill();
#undef FOL_KEYS
#undef FOL_STEP
    }
    printf("nothing off the screen %s\n", off_screen ? "FAIL" : "ok");
    bad += off_screen != 0;
    printf(bad ? "%d FAILED\n" : "all ok\n", bad);
    return bad != 0;
}
