/* SPDX-License-Identifier: GPL-3.0-only */
/* Host test of the LIMINAL basis app: the keyboard and MIDI in (keys.c), the event layer (events.c) and the synth
 * (synth.c), the same sources as the firmware. The second core is played by this program: off, run at once, or a
 * real second thread (under ThreadSanitizer: run_tests.sh). Writes build/host/liminal.wav when given a path. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define memset felucca_memset              /* (libc.c's own, beside the host's) */
#define memcpy felucca_memcpy
#define memcmp felucca_memcmp
#include "../firmware/src/libc.c"
#undef memset
#undef memcpy
#undef memcmp
static struct { volatile uint32_t notes, buttons; } fm1_in;

#include "../firmware/src/core.h"

/* the MIDI rings of usb.c */
#define MQ 64u
static uint32_t midi_in_q[MQ];
static uint8_t midi_in_source[MQ];             /* 1 USB, 2 TRS */
static volatile uint32_t mi_w, mi_r;
static volatile uint8_t midi_in_overflow;
static uint32_t out_log[256], out_n;
static void midi_out_event(uint32_t pkt) { if (out_n < 256u) out_log[out_n++] = pkt; }
static void midi_in(uint32_t src, uint32_t st, uint32_t d1, uint32_t d2)
{
    midi_in_q[mi_w % MQ] = (st >> 4) | st << 8 | d1 << 16 | d2 << 24;
    midi_in_source[mi_w % MQ] = (uint8_t)src;
    mi_w++;
}

/* the second core: 0 off, 1 run at once, 2 a real thread, 3 it stops answering (core 0 takes its voices back) */
#include <pthread.h>
static int c1_mode;
static void (*c1_fn)(uint32_t);
static uint32_t c1_arg, c1_jobs;
static pthread_t c1_thread;
static void *c1_thread_main(void *p) { (void)p; c1_fn(c1_arg); return 0; }
static int c1_run(void (*fn)(uint32_t), uint32_t arg)
{
    c1_fn = fn;
    c1_arg = arg;
    c1_jobs++;
    if (c1_mode == 1)
        fn(arg);
    else if (c1_mode == 2)
        pthread_create(&c1_thread, 0, c1_thread_main, 0);
    return 1;
}
static int c1_wait(void)
{
    if (c1_mode == 2)
        pthread_join(c1_thread, 0);
    return c1_mode == 3 ? -1 : 0;
}
#define C1_ON() (c1_mode != 0)
#define C1_RUN(fn, arg) c1_run(fn, arg)
#define C1_WAIT() c1_wait()
#include "../firmware/src/synth.c"
#include "../firmware/src/events.c"
#include "../firmware/src/keys.c"

/* SYNAPTIC against a fake peer: its own router (synaptic.c) on the other end of the BLE link */
static uint8_t ble_ready = 1;
uint8_t ble_app_status(void) { return ble_ready ? BLE_APP_ST_READY : BLE_APP_ST_OFF; }
/* (BLE presence for PLACE: one fake presence, selected or not, its strength, confidence and age) */
static uint8_t fake_pres_n, fake_pres_sel, fake_pres_s = 200, fake_pres_c = 255;
static uint32_t fake_pres_age;
uint8_t ble_app_presence_count(void) { return fake_pres_n; }
int ble_app_presence_device(uint8_t index, char name[24], uint8_t *strength, uint8_t *confidence, uint32_t *age_ms,
                            int *selected)
{
    if (index >= fake_pres_n) return -1;
    name[0] = 0; *strength = fake_pres_s; *confidence = fake_pres_c; *age_ms = fake_pres_age; *selected = fake_pres_sel;
    return 0;
}
int ble_app_presence_select(int index) { fake_pres_sel = index == 0; return index; }
#include "../firmware/src/synaptic.c"
static sn_node_t fake;                           /* the peer */
static uint8_t inbox[16][SN_FRAME_MAX];
static uint32_t inbox_n[16], ib_w, ib_r;
static int fake_got[SN_NTYPES], fake_notes[128];
static uint8_t fake_held[16];                    /* (the last HELD it got from this node) */
static int fake_tx(void *ctx, uint32_t link, const uint8_t *b, uint32_t n)
{
    (void)ctx; (void)link;
    if (!ble_ready || ib_w - ib_r >= 16u) return -1;
    memcpy(inbox[ib_w % 16u], b, n);
    inbox_n[ib_w % 16u] = n;
    ib_w++;
    return 0;
}
static void fake_deliver(void *ctx, const sn_frame_t *f, uint32_t peer)
{
    (void)ctx; (void)peer;
    fake_got[f->type]++;
    if (f->type == SN_NOTE_ON) fake_notes[f->p[0]]++;
    if (f->type == SN_HELD) memcpy(fake_held, f->p, 16);
}
int ble_app_sysex_send(const uint8_t *b, uint32_t n) { if (!ble_ready) return -1; sn_rx(&fake, 0, b, n, fm1_ms); return 0; }
int ble_app_sysex_take(uint8_t *b, uint32_t max)
{
    uint32_t n;
    if (ib_r == ib_w) return 0;
    n = inbox_n[ib_r % 16u];
    memcpy(b, inbox[ib_r % 16u], n < max ? n : max);
    ib_r++;
    return (int)n;
}
#include "../firmware/src/synnet.c"
#include "../firmware/src/behave.c"

static int bad;
static void check(const char *what, int ok)
{
    printf("%-66s %s\n", what, ok ? "ok" : "FAIL");
    bad += !ok;
}

static int32_t buf[2 * CTL];
static int32_t peak;
static FILE *wav;
static void block(void)                      /* audio.c's audio_block, minus the USB tap */
{
    uint32_t i;
    keys_block();
    synth_render(buf, CTL);
    for (i = 0; i < 2u * CTL; i++) {
        int32_t a = buf[i] < 0 ? -buf[i] : buf[i];
        if (a > peak)
            peak = a;
    }
    if (wav)
        for (i = 0; i < CTL; i++) {
            int16_t s[2] = {(int16_t)buf[2 * i], (int16_t)buf[2 * i + 1]};
            fwrite(s, 2, 2, wav);
        }
}
static uint32_t ms_frac;
static void run_ms(uint32_t ms)
{
    uint32_t n = ms * FS / 1000u / CTL + 1u;
    while (n--) {
        block();
        ms_frac += CTL;                          /* (the clock with the audio; the network side every ms) */
        while (ms_frac >= FS / 1000u) {
            ms_frac -= FS / 1000u;
            fm1_ms++;
            if (syn.send)
                syn_service();
            if (fake.send)
                sn_tick(&fake, fm1_ms);
            beh_service();
        }
    }
}
static uint32_t sounding(void) { uint32_t i, n = 0; for (i = 0; i < NVOICE; i++) n += voice[i].stage != ST_OFF; return n; }
static uint32_t held(void) { uint32_t i, n = 0; for (i = 0; i < NVOICE; i++) n += voice[i].stage == ST_ATK || voice[i].stage == ST_SUS; return n; }
static uint32_t key_of_c4(void) { return 60u - KEY_BASE_NOTE; }
static void reset(void)
{
    synth_kill();
    keys_init();
    fm1_in.notes = 0;
    mi_r = mi_w = 0;
    out_n = 0;
    sys.octave = 0;
    run_ms(5);
}

/* one second of a held note: upward zero crossings */
static uint32_t measure_hz(uint32_t note)
{
    uint32_t frames = 0, cross = 0, i;
    int32_t prev = 0;
    reset();
    synth_note_on(note, 127, ZONE_ALL);
    while (frames < (uint32_t)FS) {
        synth_render(buf, CTL);
        for (i = 0; i < CTL; i++, frames++) {
            if (prev < 0 && buf[2 * i] >= 0)
                cross++;
            prev = buf[2 * i];
        }
    }
    synth_kill();
    return cross;
}

/* a fixed passage, its output hashed: the same on one core, two, a thread, and a core that stops */
static uint64_t passage(int mode, uint32_t ch, uint32_t md)
{
    uint64_t h = 1469598103934665603ull;
    uint32_t b, i;
    c1_mode = mode;
    reset();
    sys.character = (uint8_t)ch;
    sys.mode = (uint8_t)md;
    for (b = 0; b < 4u; b++)
        sys.lvl[b] = CHARACTERS[ch].lvl[b];
    memset(eco_drift, 0, sizeof eco_drift);
    eco_rnd = 0x1234567u;
    eco_t = 0;
    synth_beat = 0;
    beat_nudge = 0;
    beat_req_seen = beat_req_n;
    for (b = 0; b < 3000u; b++) {
        if (b == 1200u)
            sys.lvl[0] = 110;                    /* (a knob turned while notes sound) */
        if (b % 40u == 0u)
            fm1_in.notes ^= 1u << ((b / 40u * 7u) % NKEYS);
        if (b == 900u)
            midi_in(1, 0x90, 60, 90);
        if (b == 1500u)
            midi_in(2, 0x80, 60, 0);
        keys_block();
        synth_render(buf, CTL);
        for (i = 0; i < 2u * CTL; i++)
            h = (h ^ (uint32_t)buf[i]) * 1099511628211ull;
    }
    fm1_in.notes = 0;
    c1_mode = 0;
    sys.character = 0;
    sys.mode = 0;
    sys.lvl[0] = sys.lvl[1] = sys.lvl[2] = 0;
    sys.lvl[3] = 64;
    return h;
}

/* RHYTHM: pulses a second (rising edges of the level over a window) */
static uint32_t pulses_per_s(void)
{
    uint32_t b, i, edges = 0, on = 0;
    for (b = 0; b < (uint32_t)FS / CTL; b++) {
        int32_t pk = 0;
        synth_render(buf, CTL);
        for (i = 0; i < 2u * CTL; i++)
            pk = buf[i] > pk ? buf[i] : -buf[i] > pk ? -buf[i] : pk;
        if (!on && pk > 2000) { on = 1; edges++; }
        else if (on && pk < 300) on = 0;
    }
    return edges;
}

static void morphic_tests(void)
{
    uint32_t k, midi_usb_saved = sys.midi_usb;
    int32_t lpk, rpk;
    voice_t *v;
    reset();
    sys.character = 3;                           /* PULSE: RHYTHM 70 -> 1/16 at 120 BPM = 8 a second */
    sys.mode = MODE_MATRIX;
    sys.lvl[0] = 30; sys.lvl[1] = 0; sys.lvl[2] = 70; sys.lvl[3] = 64;
    sys.coupling = 0;
    synth_note_on(60, 100, ZONE_ALL);
    k = pulses_per_s();
    check("RHYTHM 70 at 120 BPM: 8 pulses a second (+-1)", k >= 7u && k <= 9u);
    sys.bpm = 60;
    synth_kill();
    synth_note_on(60, 100, ZONE_ALL);
    k = pulses_per_s();
    check("the same at 60 BPM: 4 a second (+-1)", k >= 3u && k <= 5u);
    sys.bpm = 120;
    synth_kill();

    sys.character = 0;                           /* SPACE: 0 all left, 127 all right */
    for (k = 0; k < 2u; k++) {
        uint32_t b, i;
        sys.lvl[3] = k ? 127 : 0;
        synth_kill();
        synth_note_on(60, 127, ZONE_ALL);
        lpk = rpk = 0;
        for (b = 0; b < 200u; b++) {
            synth_render(buf, CTL);
            for (i = 0; i < CTL; i++) {
                if (abs(buf[2 * i]) > lpk) lpk = abs(buf[2 * i]);
                if (abs(buf[2 * i + 1]) > rpk) rpk = abs(buf[2 * i + 1]);
            }
        }
        check(k ? "SPACE 127: on the right only" : "SPACE 0: on the left only",
              k ? rpk > 1000 && lpk < 200 : lpk > 1000 && rpk < 200);
    }
    sys.lvl[3] = 64;
    synth_kill();

    sys.mode = MODE_MATRIX;                      /* MATRIX keeps a note's values; MORPH follows the knob */
    sys.lvl[0] = 20;
    synth_note_on(60, 100, ZONE_ALL);
    sys.lvl[0] = 100;
    run_ms(100);
    v = &voice[0];
    check("MATRIX: a sounding note keeps its TIMBRE when the knob turns", v->dim[D_TIMBRE] == 20);
    sys.mode = MODE_MORPH;
    run_ms(100);
    check("MORPH: it glides to the knob's TIMBRE", v->dim[D_TIMBRE] == 100);
    sys.mode = MODE_MATRIX;
    sys.lvl[0] = 0;
    synth_kill();

    sys.character = 2;                           /* ORGANISM: PITCH -> TIMBRE: a higher note brighter */
    sys.coupling = 127;
    sys.lvl[0] = 50;
    synth_note_on(40, 100, ZONE_ALL);
    synth_note_on(84, 100, ZONE_ALL);
    check("coupling PITCH -> TIMBRE: C6 brighter than E2", voice[1].dim[D_TIMBRE] > voice[0].dim[D_TIMBRE] + 20);
    sys.coupling = 0;
    synth_kill();
    synth_note_on(40, 100, ZONE_ALL);
    synth_note_on(84, 100, ZONE_ALL);
    check("coupling 0: the same TIMBRE for both", voice[1].dim[D_TIMBRE] == voice[0].dim[D_TIMBRE]);
    synth_kill();
    sys.coupling = 100;

    sys.character = 1;                           /* physical note keys are now one full-zone octave */
    keys_init();
    check("Morphic pitch keys: the twelve note positions drive the full instrument",
          key_dna[0] == ZONE_ALL && key_dna[11] == ZONE_ALL);
    check("Morphic control positions never enter the note DNA",
          morphic_depth[4] == 0u && morphic_held == 0u);
    sys.character = 0;
    sys.model = PM_KEYS;
    fm1_in.notes = 1u << 0;
    run_ms(5);
    check("local pitch surface: key 0 starts the octave's base note",
          sounding() > 0u && voice[0].note == (uint8_t)(KEY_BASE_NOTE + 12 * sys.octave));
    fm1_in.notes = 0;
    run_ms(5);
    synth_kill();

    /* Momentary control gestures: per-triad priority and Yamaha-inspired assignable CC values. */
    reset();
    sys.midi_usb = (midi_usb_saved & 1u) | 2u; /* enable TX without disabling the existing USB-MIDI RX test route */
    sys.midi_tx = 0u;
    fm1_in.notes = 1u << 12;                       /* MATERIE ROOT */
    run_ms(5);
    check("Morphic ROOT sends CC16 value 32", out_n == 1u && (out_log[0] & 255u) == 0x0Bu &&
          ((out_log[0] >> 8) & 255u) == 0xB0u && ((out_log[0] >> 16) & 127u) == 16u &&
          ((out_log[0] >> 24) & 127u) == 32u);
    fm1_in.notes |= 1u << 14;                      /* BLOOM supersedes ROOT */
    run_ms(5);
    check("BLOOM wins while ROOT remains held; CC16 becomes 127",
          morphic_depth[0] == 3u && ((out_log[1] >> 24) & 127u) == 127u);
    fm1_in.notes &= ~(1u << 14);                   /* reveal ROOT again */
    run_ms(5);
    check("releasing BLOOM restores held ROOT; CC16 returns to 32",
          morphic_depth[0] == 1u && ((out_log[2] >> 24) & 127u) == 32u);
    fm1_in.notes &= ~(1u << 12);
    run_ms(5);
    check("releasing the final depth sends CC16 value 0",
          morphic_depth[0] == 0u && ((out_log[3] >> 24) & 127u) == 0u && out_n == 4u);
    sys.midi_usb = midi_usb_saved;

    /* A physical gesture guides a bounded, eased growth curve rather than jumping to its full depth. */
    reset();
    sys.mode = MODE_MATRIX;
    sys.lvl[0] = 24u;
    synth_morphic_set(0u, 3u);
    synth_render(buf, CTL);
    check("Morphic BLOOM begins as a gradual growth, not a parameter jump",
          blk.lvl[D_TIMBRE] > 24 && blk.lvl[D_TIMBRE] < 60);
    run_ms(500);
    check("held BLOOM unfolds toward its full bounded influence", blk.lvl[D_TIMBRE] >= 58);
    synth_morphic_set(0u, 0u);
    synth_render(buf, CTL);
    check("released BLOOM begins its organic return", blk.lvl[D_TIMBRE] > 24);
    run_ms(500);
    check("released growth returns to the unchanged base", blk.lvl[D_TIMBRE] == 24);
    synth_kill();

    /* The gesture offsets sounding MATRIX voices without changing their saved base level. */
    reset();
    sys.character = 0;
    sys.mode = MODE_MATRIX;
    sys.coupling = 0;
    sys.lvl[0] = 24;
    fm1_in.notes = 1u << 0;
    run_ms(5);
    v = &voice[0];
    fm1_in.notes |= 1u << 14;                      /* MATERIE BLOOM */
    run_ms(120);
    check("Morphic BLOOM changes a sounding MATRIX voice's TIMBRE", v->dim[D_TIMBRE] > 50);
    fm1_in.notes &= ~(1u << 14);
    run_ms(350);
    check("releasing BLOOM glides the voice back to its knob base", v->dim[D_TIMBRE] == 24 &&
          sys.lvl[0] == 24u);
    fm1_in.notes = 0;
    run_ms(5);
    synth_kill();

    sys.character = 6;                           /* RESONANCE, ECOSYSTEM: a new note pulls the others' timbre */
    sys.mode = MODE_ECO;
    for (k = 0; k < 4u; k++)
        sys.lvl[k] = CHARACTERS[6].lvl[k];
    synth_note_on(48, 100, ZONE_ALL);
    run_ms(20);
    sys.lvl[0] = 120;
    synth_note_on(72, 100, ZONE_ALL);
    check("ECOSYSTEM: the new note pulls the sounding one's TIMBRE", voice[0].nudge[D_TIMBRE] > 0);
    {
        int32_t lo = 0, hi = 0;
        for (k = 0; k < 2000u; k++) {
            synth_render(buf, CTL);
            for (uint32_t j = 1; j < ND; j++) {
                if (eco_drift[j] < lo) lo = eco_drift[j];
                if (eco_drift[j] > hi) hi = eco_drift[j];
            }
        }
        check("ECOSYSTEM: the levels drift, within +-24", (lo < 0 || hi > 0) && lo >= -24 && hi <= 24);
    }
    synth_kill();
    sys.character = 0;
    sys.mode = MODE_MATRIX;
    sys.lvl[0] = sys.lvl[1] = sys.lvl[2] = 0;
    sys.lvl[3] = 64;
    keys_init();
}

static uint32_t k_i;
static void character_load_test(uint32_t ch)    /* (ui.c character_load, not in this test) */
{
    uint32_t j;
    sys.character = (uint8_t)ch;
    sys.mode = CHARACTERS[ch].mode;
    for (j = 0; j < 4u; j++)
        sys.lvl[j] = CHARACTERS[ch].lvl[j];
    if (CHARACTERS[ch].model_p1)
        sys.model = (uint8_t)(CHARACTERS[ch].model_p1 - 1u);
    sys.seed = CHARACTERS[ch].seed ? CHARACTERS[ch].seed : 0x9E3779B9u * (ch + 1u);
}
static void press(uint32_t k) { fm1_in.notes |= 1u << k; run_ms(5); }
static void lift(uint32_t k) { fm1_in.notes &= ~(1u << k); run_ms(5); }
/* the note lifecycle under everything at once (blueprint §15.2): keys in every play model, USB / TRS / BLE MIDI
 * (repeated ons, stray offs), a peer's notes, ALL OFF, panic, character, mode, model and CPU-guard changes, at random
 * (seeded). Then every source lets go: nothing may sound on, nothing may stay held anywhere */
static void lifecycle_fuzz(void)
{
    uint32_t r = 12345u, step, i, bad_hold = 0, peers_on[128] = {0};
    uint8_t mon[4][128];
    memset(mon, 0, sizeof mon);
    reset();
    for (step = 0; step < 6000u; step++) {
        uint32_t a, x;
        r = r * 1664525u + 1013904223u;
        a = r >> 24;
        x = (r >> 8) & 0xFFFFu;
        if (a < 70u)                             /* a key down or up */
            fm1_in.notes ^= 1u << (x % NKEYS);
        else if (a < 140u) {                     /* MIDI from USB, TRS or BLE */
            uint32_t src = 1u + x % 3u, n = 36u + (x >> 4) % 48u;
            if ((x >> 10) & 1u) { midi_in(src, 0x90, n, 1u + (x >> 11) % 126u); mon[src][n] = 1; }
            else { midi_in(src, 0x80, n, 0); mon[src][n] = 0; }
        } else if (a < 180u) {                   /* a peer's note */
            uint32_t n = 40u + (x >> 3) % 40u;
            net_ev_t e = {(x & 1u) ? EV_NOTE_ON : EV_NOTE_OFF, (uint8_t)n, 90, ZONE_ALL, 0, 0, 0};
            if (!net_push(net_in_q, &ni_w, &ni_r, &e))
                peers_on[n] = e.type == EV_NOTE_ON;
        } else if (a < 186u)
            sys.model = (uint8_t)(x % NPM);
        else if (a < 192u) {
            sys.character = (uint8_t)(x % NCHAR);
            sys.mode = (uint8_t)((x >> 4) % NMODES);
        } else if (a < 196u)
            synth_max = (uint8_t)(4u + x % 5u);
        else if (a == 196u)
            keys_panic_req = 1;
        else if (a == 197u)
            midi_in(1u + x % 3u, 0xB0, 123, 0);
        else if (a == 198u) {                    /* the peer goes */
            net_ev_t e = {EV_ALL_OFF, 0, 0, 0, 0, 0, 0};
            (void)net_push(net_in_q, &ni_w, &ni_r, &e);
            memset(peers_on, 0, sizeof peers_on);
        }
        run_ms(1u + (x & 7u));
    }
    fm1_in.notes = 0;                            /* every source lets go */
    run_ms(10);
    for (i = 0; i < 128u; i++) {
        uint32_t s2;
        for (s2 = 1; s2 <= 3u; s2++)
            if (mon[s2][i]) midi_in(s2, 0x80, i, 0);
        if (peers_on[i]) {
            net_ev_t e = {EV_NOTE_OFF, (uint8_t)i, 0, 0, 0, 0, 0};
            while (net_push(net_in_q, &ni_w, &ni_r, &e))
                run_ms(1);
        }
        if ((i & 15u) == 15u)
            run_ms(2);
    }
    sys.model = PM_KEYS;                         /* (TOTEM's objects end with the model) */
    synth_max = NVOICE;
    run_ms(3000);
    for (i = 0; i < 128u; i++)
        bad_hold += ev_held[i] != 0u;
    for (i = 0; i < NET_PEERS * 16u; i++)
        bad_hold += net_held[i / 16u][i % 16u] != 0u;
    for (i = 0; i < LATER_N; i++)
        bad_hold += later[i].used;
    check("lifecycle fuzz (6000 random steps, every source): all let go, nothing held anywhere", bad_hold == 0u);
    check("... and nothing sounds", sounding() == 0u);
    sys.character = 0;
    sys.mode = 0;
    reset();
}

/* the Behaviour Engine: listens, proposes when the player pauses, yields, stays bounded and repeatable */
static uint32_t behaviour_run(uint32_t character, uint32_t *notes_out)
{
    uint32_t ev0, k;
    static const uint32_t keys[4] = {0, 3, 7, 10};   /* four notes inside the local octave */
    reset();
    character_load_test(character);
    sys.mode = MODE_ECO;
    beh_reset();
    run_ms(5);
    for (k = 0; k < 4u; k++) {
        fm1_in.notes |= 1u << keys[k];
        run_ms(180);
        fm1_in.notes &= ~(1u << keys[k]);
        run_ms(60);
    }
    ev0 = sys.ev_count;
    beh.trace = 0;
    memset(notes_out, 0, 128 * sizeof *notes_out);
    for (k = 0; k < 400u; k++) {                 /* 4 s: the proposals */
        uint32_t i;
        run_ms(10);
        for (i = 0; i < NVOICE; i++)
            if (voice[i].stage == ST_ATK)
                notes_out[voice[i].note]++;
    }
    notes_out[0] = beh.trace;
    return sys.ev_count - ev0;
}
static void memory_tests(void)                  /* the motif remembered; one note calls it up, moved to that note */
{
    uint32_t k, n = 0, r0, hit = 0;
    static uint32_t seen[128];
    memset(&beh_mem, 0, sizeof beh_mem);
    behaviour_run(9, seen);
    check("Memory: the player's motif becomes the memory", beh_mem.n == 4u && beh_mem.note[1] > beh_mem.note[0]);
    reset();
    character_load_test(9);
    sys.mode = MODE_ECO;
    beh_reset();
    run_ms(5);
    r0 = beh.recalls;
    fm1_in.notes |= 1u << 9;                     /* (one note, another than the motif began on) */
    run_ms(150);
    fm1_in.notes &= ~(1u << 9);
    memset(seen, 0, sizeof seen);
    for (k = 0; k < 400u; k++) {
        uint32_t i;
        run_ms(10);
        for (i = 0; i < NVOICE; i++)
            if (voice[i].stage == ST_ATK)
                seen[voice[i].note]++;
    }
    for (k = 0; k < 128u; k++)
        n += seen[k] != 0u;
    for (k = 1; k < 4u; k++)                     /* (the memory's later notes, moved to start on the one played) */
        hit += seen[(beh_mem.note[k] + beh.note[0] - beh_mem.note[0]) & 127u] != 0u;
    check("Memory: one note and a beat's silence call the motif up", beh.recalls == r0 + 1u && n > 0u && hit > 0u);
    reset();
    memset(&beh_mem, 0, sizeof beh_mem);
    character_load_test(9);
    sys.mode = MODE_ECO;
    beh_reset();
    fm1_in.notes |= 1u << 9;
    run_ms(150);
    fm1_in.notes &= ~(1u << 9);
    run_ms(20);
    k = beh.proposals;
    r0 = beh.recalls;
    run_ms(3000);
    check("Memory: one note and nothing remembered: silence", beh.proposals == k && beh.recalls == r0 &&
          beh.step == 0u);
    reset();
}
/* the Morphic field's seed (REC: a bar of gestures, played round) and its coupled pairs (kiem.c, synth.c) */
static void kiem_tests(void)
{
    uint32_t k, on = 0, off = 0, bloom = 0;
    reset();
    sys.bpm = 120;                               /* (a sixteenth 125 ms, the bar 2 s) */
    kiem_req_n++;
    run_ms(200);
    check("KIEM: REC arms, then records from the next sixteenth", kiem_state == KIEM_REC);
    fm1_in.notes = 1u << 12;                     /* MATERIE ROOT for about a quarter of the bar */
    run_ms(500);
    fm1_in.notes = 0;
    run_ms(1700);
    check("... after a bar it plays round", kiem_state == KIEM_PLAY && morphic_depth[0] == 0u);
    for (k = 0; k < 200u; k++) {                 /* (2 s: one turn) */
        run_ms(10);
        on += morph_gesture[0] == 1u;
        off += morph_gesture[0] == 0u;
    }
    check("... the recorded gesture comes back, and goes, with no key held", on > 30u && off > 100u && held() == 0u);
    fm1_in.notes = 1u << 14;                     /* a live BLOOM over the seed: the stronger counts */
    for (k = 0; k < 100u; k++) {
        run_ms(10);
        bloom += morph_gesture[0] == 3u;
    }
    fm1_in.notes = 0;
    run_ms(10);
    check("... a live key over it: the stronger counts (BLOOM throughout)", bloom == 100u);
    kiem_req_n++;
    run_ms(300);
    check("... REC again: the seed is gone", kiem_state == KIEM_EMPTY && morph_gesture[0] == 0u);
    kiem_req_n++;
    run_ms(200);
    keys_panic_req = 1;
    run_ms(10);
    check("... a panic clears a seed being taken", kiem_state == KIEM_EMPTY);

    reset();
    fm1_in.notes = 1u << 13 | 1u << 15;          /* MATERIE GROW + LEVEN ROOT */
    run_ms(10);
    check("PAIRS: two groups held couple their dimensions, by the smaller depth",
          blk.linked && blk.link[D_TIMBRE][D_MOTION] == 16 && blk.link[D_MOTION][D_TIMBRE] == 16 &&
          blk.link[D_TIMBRE][D_SPACE] == 0);
    fm1_in.notes = 1u << 13;
    run_ms(10);
    check("... one group alone: no pair", !blk.linked);
    {   /* the pair moves a sounding note's dimensions, even with COUPLING at 0 */
        int16_t t_one, t_pair;
        sys.coupling = 0;
        sys.lvl[0] = 90; sys.lvl[1] = 90;
        fm1_in.notes = 1u << 13 | 1u << 0;
        run_ms(30);
        t_one = voice[0].tgt[D_TIMBRE];
        fm1_in.notes = 1u << 13 | 1u << 15 | 1u << 0;
        run_ms(30);
        t_pair = voice[0].tgt[D_TIMBRE];
        check("... it pulls a sounding note's TIMBRE along, COUPLING at 0", t_pair > t_one);
    }
    fm1_in.notes = 0;
    run_ms(10);
    reset();
}

/* the Living Effects (fx.c): each organism sounds, stays in range, dies away, is the same on two cores; the layer */
static uint32_t fx_level(uint32_t ms)            /* the mean |out| over ms */
{
    uint64_t sum = 0, cnt = 0;
    uint32_t nb = ms * FS / 1000u / CTL + 1u, i;
    while (nb--) {
        block();
        ms_frac += CTL;
        while (ms_frac >= FS / 1000u) { ms_frac -= FS / 1000u; fm1_ms++; }
        for (i = 0; i < 2u * CTL; i++) { sum += (uint64_t)(buf[i] < 0 ? -buf[i] : buf[i]); cnt++; }
    }
    return (uint32_t)(sum / cnt);
}
static int fx_snapshot_ok_delay(uint32_t lo, uint32_t hi)   /* the snapshot's delay (ms x 10) within lo..hi */
{
    fx_tel_t t;
    return !fx_snapshot(&t) && t.delay_ms10 >= lo && t.delay_ms10 <= hi;
}
static void fx_tests(void)
{
    uint32_t org, all_range = 1, all_die = 1, echo_tail = 0, all_wet = 1;
    for (org = FX_ORBIT; org < NFX; org++) {
        uint32_t dry, fxd, late, i;
        reset();
        sys.character = 0; sys.mode = MODE_MATRIX; sys.bpm = 120; sys.lvl[0] = 60;
        fx_org = FX_OFF;
        midi_in(1, 0x90, 60, 110); run_ms(5);
        dry = fx_level(150);
        midi_in(1, 0x80, 60, 0); run_ms(800);
        reset();
        fx_org = (uint8_t)org;
        for (i = 0; i < 4u; i++) fx_lvl[i] = 100;
        peak = 0;
        midi_in(1, 0x90, 60, 110); run_ms(5);
        fxd = fx_level(150);
        midi_in(1, 0x80, 60, 0);
        if (org == FX_ECHO) {
            run_ms(200);                         /* (the voice's release over; the repeats go on) */
            echo_tail = fx_level(800);
        }
        run_ms(6000);
        late = fx_level(300);
        all_range &= peak <= 32767;
        all_die &= late < 20u;
        all_wet &= fxd != dry;
        if (late >= 20u || fxd == dry)
            printf("  (%s: dry %u fx %u late %u)\n", FX_NAME[org], dry, fxd, late);
    }
    check("FX: every organism changes the sound (ORBIT ECHO GLASS ASH)", all_wet);
    check("... stays in range at full settings", all_range);
    check("... and dies away after the notes (bounded feedback)", all_die);
    check("... ECHO: repeats sound after the note has ended", echo_tail > 20u);
    {   /* two cores: the FX run after both cores' voices, so the same */
        uint64_t one, two;
        fx_org = FX_ECHO;
        one = passage(0, 2, MODE_MORPH);
        fx_org = FX_ECHO;
        two = passage(1, 2, MODE_MORPH);
        check("... the same on two cores as on one (ECHO)", one == two);
    }
    {   /* a switch of organism: the wet fades out and in, no jump; then: the DC, the mono sum, the screen's snapshot */
        uint32_t nb, i, steady = 0, sw = 0;
        int32_t prev = 0;
        int64_t dc = 0, mono = 0;
        fx_tel_t t;
        reset();
        sys.character = 0; sys.mode = MODE_MATRIX;   /* (BASIS, TIMBRE 0: a plain sine, A2: small steps) */
        sys.lvl[0] = 0; sys.lvl[1] = 0; sys.lvl[2] = 0;
        fx_lvl[0] = 48; fx_lvl[1] = 48; fx_lvl[2] = 64; fx_lvl[3] = 100;
        fx_org = FX_ORBIT;
        midi_in(1, 0x90, 45, 100);
        run_ms(400);
        prev = buf[2u * (CTL - 1u)];             /* (the last sample so far: steps from there) */
        for (nb = 0; nb < 1378u; nb++) {         /* the largest step between samples, steady (1 s, every block) */
            block();
            for (i = 0; i < CTL; i++) {
                int32_t d = buf[2 * i] - prev;
                prev = buf[2 * i];
                d = d < 0 ? -d : d;
                if (d > (int32_t)steady) steady = (uint32_t)d;
                dc += buf[2 * i] + buf[2 * i + 1];
                mono = (buf[2 * i] + buf[2 * i + 1]) / 2 > mono ? (buf[2 * i] + buf[2 * i + 1]) / 2 : mono;
            }
        }
        check("FX snapshot: the screen reads what the DSP uses (ORBIT, its values, a wet level)",
              !fx_snapshot(&t) && t.org == FX_ORBIT && t.space == fx_lvl[3] && t.wet_q7 > 0u && t.wet_peak > 0u &&
              t.delay_ms10 > 60u);
        fx_org = FX_OFF;
        for (nb = 0; nb < 64u; nb++) {           /* across the switch */
            block();
            for (i = 0; i < CTL; i++) {
                int32_t d = buf[2 * i] - prev;
                prev = buf[2 * i];
                d = d < 0 ? -d : d;
                if (d > (int32_t)sw) sw = (uint32_t)d;
            }
        }
        check("... ORBIT to OFF: the wet fades out, no step larger than in steady play",
              sw <= steady + steady / 2u && fx_was == FX_OFF);
        check("... no DC from the effect (mean within 1 % of full scale), the mono sum in range",
              llabs(dc / (1378 * CTL * 2)) < 328 && mono <= 32767);
        midi_in(1, 0x80, 45, 0);
        run_ms(10);
    }
    {   /* ECHO at a quarter rate: a 1/4 note at 60 BPM (1 s) fits; the repeat comes a second later; the trail ring */
        uint32_t lv[14], k, w0;
        reset();
        sys.character = 0; sys.mode = MODE_MATRIX; sys.bpm = 60;
        fx_lvl[0] = 64; fx_lvl[1] = 0; fx_lvl[2] = 127; fx_lvl[3] = 100;
        fx_org = FX_ECHO;
        run_ms(50);
        w0 = fx_env_w;
        midi_in(1, 0x90, 64, 110); run_ms(100); midi_in(1, 0x80, 64, 0);
        for (k = 0; k < 14u; k++)
            lv[k] = fx_level(100);
        check("ECHO (quarter rate): a 1/4 note at 60 BPM, the repeat a second after the note",
              lv[3] < lv[9] / 4u + 2u && lv[9] > 40u && fx_snapshot_ok_delay(9000u, 11000u));
        check("... the wet's trail ring is written every 16 blocks, and holds the repeat", fx_env_w - w0 > 100u && fx_env_w - w0 < 160u);
        sys.bpm = 120;
    }
    reset();
    fx_org = FX_ORBIT;
    fx_layer = 1;
    run_ms(5);
    fm1_in.notes = 1u << 18 | 1u << 20;          /* PULSE ROOT and BLOOM in the FX layer: BLOOM wins */
    run_ms(10);
    {
        uint32_t b1 = fx_gesture[2];
        fm1_in.notes = 1u << 18;                 /* BLOOM let go: ROOT, still held, shows again */
        run_ms(10);
        check("FX gestures: BLOOM over ROOT; letting go of BLOOM reveals ROOT", b1 == 3u && fx_gesture[2] == 1u);
    }
    fm1_in.notes = 0;
    run_ms(200);
    check("... let go: the eased growth returns to the knob's value", fx_gesture[2] == 0u && fx_growth[2] == 0u);
    fx_layer = 0;
    run_ms(5);
    reset();
    fx_org = FX_GLASS;
    synth_pressure = 3;
    midi_in(1, 0x90, 60, 110); run_ms(5);
    {
        uint32_t lvl = fx_level(100);
        synth_pressure = 0;
        check("... off under CPU pressure 3 (the organism starts afresh after)", fx_was == FX_OFF && lvl > 0u);
    }
    reset();
    fx_org = FX_OFF;
    fx_layer = 1;
    run_ms(5);
    fm1_in.notes = 1u << 14;                     /* MATERIE BLOOM in the FX layer: FX's DRIVE, not the synth's */
    run_ms(10);
    check("FX layer: the Morphic keys are FX gestures (the synth's stay at rest)",
          fx_gesture[0] == 3u && morphic_depth[0] == 0u && morph_gesture[0] == 0u);
    fx_layer = 0;
    run_ms(10);
    check("... closing the layer ends them; the key now shapes the synth again",
          fx_gesture[0] == 0u && morphic_depth[0] == 3u);
    fm1_in.notes = 0;
    run_ms(10);
    keys_panic_req = 1;
    run_ms(5);
    for (org = 0; org < 4u; org++) fx_lvl[org] = 48 + (org >= 2u ? 16u : 0u);
    reset();
}

/* PHASE ARCHAEOLOGY (synth.c): a note inherits a fading trace of its predecessor, in the HERBARIUM grammar only */
static void arch_tests(void)
{
    uint32_t k, b = NVOICE, peak0;
    int32_t a0;
    reset();
    character_load_test(2);                      /* (ORGANISM: HERBARIUM's grammar) */
    midi_in(1, 0x90, 60, 100); run_ms(100);
    midi_in(1, 0x90, 64, 100); run_ms(2);
    for (k = 0; k < NVOICE; k++)
        if (voice[k].stage != ST_OFF && voice[k].note == 64u)
            b = k;
    a0 = b < NVOICE ? voice[b].arch_amt : 0;
    check("PHASE ARCHAEOLOGY: the second note carries a trace of the first (HERBARIUM grammar)",
          b < NVOICE && voice[b].arch_from == 60u && a0 > 3000 && voice[b].arch_inc == NOTE_INC[60]);
    peak = 0;
    run_ms(1500);
    peak0 = (uint32_t)peak;
    check("... it fades away (~0.2 s to a third), in range", b < NVOICE && voice[b].arch_amt == 0 && peak0 <= 32767u);
    midi_in(1, 0xB0, 123, 0); run_ms(300);
    reset();
    character_load_test(2);
    fm1_in.notes = 1u << 14;                     /* MATERIE BLOOM held: the trace transformed, a fifth up */
    run_ms(5);
    midi_in(1, 0x90, 60, 100); run_ms(50);
    midi_in(1, 0x90, 67, 100); run_ms(2);
    b = NVOICE;
    for (k = 0; k < NVOICE; k++)
        if (voice[k].stage != ST_OFF && voice[k].note == 67u)
            b = k;
    check("... MATERIE BLOOM: stronger, and transformed (the predecessor a fifth up)",
          b < NVOICE && voice[b].arch_amt > a0 && voice[b].arch_inc == NOTE_INC[60] + (NOTE_INC[60] >> 1));
    fm1_in.notes = 0;
    midi_in(1, 0xB0, 123, 0); run_ms(300);
    reset();
    character_load_test(0);                      /* (BASIS: the existing engine, no trace) */
    midi_in(1, 0x90, 60, 100); run_ms(50);
    midi_in(1, 0x90, 64, 100); run_ms(2);
    a0 = 0;
    for (k = 0; k < NVOICE; k++)
        a0 |= voice[k].arch_amt;
    check("... not in the other grammars (BASIS sounds as before)", a0 == 0);
    midi_in(1, 0xB0, 123, 0); run_ms(300);
    reset();
}

/* GLYPH memory (glyph.c): finished notes and gestures as descriptors for the screen */
static void glyph_tests(void)
{
    glyph_ev_t g[GLYPH_N];
    int n;
    uint32_t ph;
    reset();
    sys.bpm = 120;
    midi_in(1, 0xB0, 123, 0); run_ms(700);       /* (a beat of silence: the next note starts a phrase) */
    midi_in(1, 0x90, 60, 100); run_ms(200); midi_in(1, 0x80, 60, 0); run_ms(50);
    midi_in(1, 0x90, 64, 90); run_ms(100); midi_in(1, 0x80, 64, 0); run_ms(50);
    midi_in(1, 0x90, 67, 80); run_ms(300); midi_in(1, 0x80, 67, 0); run_ms(5);
    n = glyph_read(g, GLYPH_N);
    ph = n >= 3 ? g[2].phrase : 0;
    check("GLYPH: three notes, newest first, with their intervals (0, +4, +3) and lengths",
          n >= 3 && g[0].kind == GLYPH_NOTE && g[0].a == 67u && g[1].a == 64u && g[2].a == 60u &&
          g[2].interval == 0 && g[1].interval == 4 && g[0].interval == 3 &&
          g[2].dur_ms >= 195u && g[2].dur_ms <= 215u && g[0].dur_ms >= 295u && g[0].b == 80u &&
          g[0].phrase == ph && g[1].phrase == ph);
    run_ms(800);                                 /* (more than a beat of silence) */
    midi_in(1, 0x90, 72, 100); run_ms(100); midi_in(1, 0x80, 72, 0); run_ms(5);
    n = glyph_read(g, 4);
    check("... after a beat of silence: a new phrase, its first interval 0",
          n == 4 && g[0].a == 72u && g[0].phrase == (uint8_t)(ph + 1u) && g[0].interval == 0);
    fm1_in.notes = 1u << 13;                     /* MATERIE GROW held 200 ms, then BLOOM a moment */
    run_ms(200);
    fm1_in.notes = 1u << 13 | 1u << 14;
    run_ms(50);
    fm1_in.notes = 0;
    run_ms(10);
    n = glyph_read(g, 1);
    check("... a held triad: one GESTURE when let go, its deepest depth (BLOOM) and length",
          n == 1 && g[0].kind == GLYPH_GESTURE && g[0].a == 0u && g[0].b == 3u && g[0].dur_ms >= 240u);
    midi_in(1, 0x90, 50, 100); run_ms(20);
    keys_panic_req = 1; run_ms(10);
    n = glyph_read(g, 1);
    check("... a panic ends notes without a descriptor (they did not end by themselves)",
          n == 1 && g[0].kind == GLYPH_GESTURE);
    reset();
}

/* PREPARED (behave.c beh_prepared): what the instrument will propose next, only while it really would */
static void prepared_tests(void)
{
    beh_prepared_t p;
    uint32_t k;
    static const uint32_t keys[3] = {7, 11, 2};
    reset();
    character_load_test(9);                      /* (MYCELIUM: ANSWER first) */
    sys.mode = MODE_ECO;
    beh_reset();
    run_ms(5);
    check("PREPARED: nothing before a motif", !beh_prepared(&p));
    for (k = 0; k < 3u; k++) {
        fm1_in.notes = 1u << keys[k];
        run_ms(150);
        check(k ? "... nothing while a key is held" : "... nothing while a key is held (first note)", !beh_prepared(&p));
        fm1_in.notes = 0;
        run_ms(60);
    }
    check("... after the motif: ANSWER prepared, within a beat", beh_prepared(&p) && p.what == BH_ANSWER &&
          p.step == 0u && p.motif_n == 3u && p.in_ms <= 500u);
    sys.mode = MODE_MATRIX;
    check("... not in MATRIX (the instrument proposes nothing there)", !beh_prepared(&p));
    sys.mode = MODE_ECO;
    beh_reset();
    reset();
}

/* Bluetooth as influence (influence.c): TONE, TIME, PLACE, opt-in; never a note */
static void inf_run(uint32_t ms)                 /* (the main loop's inf_service with the audio) */
{
    uint32_t k;
    for (k = 0; k < ms; k++) {
        run_ms(1);
        inf_service();
    }
}
static void influence_tests(void)
{
    uint32_t ev0, k, t;
    int16_t base;
    reset();
    sys.character = 0; sys.mode = MODE_MATRIX; sys.lvl[0] = 64; sys.bpm = 120;
    inf_enable = 0;
    inf_reset();
    inf_rx(0x0Bu | 0xB0u << 8 | 74u << 16 | 127u << 24);   /* CC 74 = 127 */
    inf_run(300);
    base = blk.lvl[D_TIMBRE];
    check("INFLUENCE off: a BLE peer's CC changes nothing", base == 64);
    inf_enable = INF_TONE;
    inf_run(300);
    check("TONE: CC 74 opens TIMBRE (+31, glided)", blk.lvl[D_TIMBRE] >= 93 && blk.lvl[D_TIMBRE] <= 96);
    inf_rx(0x0Bu | 0xB0u << 8 | 16u << 16 | 127u << 24);   /* another LIMINAL's MATERIE BLOOM (CC 16 = 127) */
    inf_rx(0x0Bu | 0xB0u << 8 | 7u << 16 | 0u << 24);      /* CC 7 (volume): not on the list */
    inf_run(300);
    check("... CC 16 (a LIMINAL's Morphic triad) adds its depth, bounded (+40 in all); CC 7 is ignored",
          blk.lvl[D_TIMBRE] >= 102 && blk.lvl[D_TIMBRE] <= 104 && sys.master_q12 == 4096);   /* (64 + the bound, 40) */
    inf_reset();                                 /* (the link goes) */
    inf_run(400);
    check("... the link goes: back to the knob's value", blk.lvl[D_TIMBRE] == 64);
    ev0 = sys.ev_count;
    inf_rx(0x9u | 0x90u << 8 | 60u << 16 | 100u << 24);    /* (a note on handed to the influence path anyway) */
    run_ms(20);
    check("... a note is never an influence: nothing sounds", sys.ev_count == ev0 && held() == 0u);

    inf_enable = INF_TIME;                       /* TIME: a 100 BPM clock with +-1 ms jitter, one pulse missing */
    inf_reset();
    t = fm1_ms;
    for (k = 0; k < 24u * 6u; k++) {
        uint32_t due = t + 1u + k * 600u / 24u + (k * 7u % 3u) - 1u;   /* (25 ms a pulse at 100 BPM, +-1 ms) */
        while ((int32_t)(fm1_ms - due) < 0) { block(); ms_frac += CTL; while (ms_frac >= FS / 1000u) { ms_frac -= FS / 1000u; fm1_ms++; inf_service(); } }
        if (k != 50u)
            inf_rx(0xFu | 0xF8u << 8);
    }
    inf_run(5);
    check("TIME: the BLE clock locks and the tempo follows (100 BPM), jitter and a lost pulse ridden over",
          inf_clk.locked && sys.bpm >= 99u && sys.bpm <= 101u && sys.ev_count == ev0);
    inf_run(2500);
    check("... no clock for 2 s: unlocked, the tempo holds (holdover), the time goes on",
          !inf_clk.locked && sys.bpm >= 99u && sys.bpm <= 101u);
    sys.bpm = 120;
    inf_enable = INF_TONE;                       /* (TIME off: a clock leaves the tempo alone) */
    for (k = 0; k < 24u * 4u; k++) {
        inf_run(25);
        inf_rx(0xFu | 0xF8u << 8);
    }
    check("... TIME not chosen: the clock is seen, the tempo stays", sys.bpm == 120u);

    inf_enable = INF_PLACE;                      /* PLACE: the selected presence widens the field */
    fake_pres_n = 1; fake_pres_sel = 1; fake_pres_s = 255; fake_pres_c = 255; fake_pres_age = 100;
    inf_run(300);
    check("PLACE: a near, certain presence widens the stereo field", blk.place >= 120);
    fake_pres_age = 5000;
    inf_run(300);
    check("... stale: back to neutral", blk.place == 0);
    fake_pres_n = 0;
    inf_enable = 0;
    inf_reset();
    sys.bpm = 120;
    reset();
}

static void behaviour_tests(void)
{
    static uint32_t a[128], b[128];
    uint32_t n1, n2, p0;
    n1 = behaviour_run(9, a);
    p0 = beh.proposals - beh.step;                    /* (MYCELIUM: ANSWER, VARIATE, BRANCH) */
    check("Behaviour (ECOSYSTEM): after the player's motif and a beat's silence, it proposes", n1 > 0u &&
          beh.proposals > p0);
    check("... at most three proposals a motif", beh.proposals - p0 <= 3u && beh.step == 3u);
    run_ms(1500);
    check("... and nothing of it left sounding", held() == 0u);
    n2 = behaviour_run(9, b);
    check("... the same species and motif: the same proposals (seeded)", n1 == n2 && a[0] == b[0] && a[0] != 0u);
    {
        uint32_t c0 = beh.cancels;
        behaviour_run(9, a);                     /* again, and the player plays over the first proposal */
        reset();
        character_load_test(9);
        sys.mode = MODE_ECO;
        fm1_in.notes = 1u << 7; run_ms(150); fm1_in.notes = 0; run_ms(60);
        fm1_in.notes = 1u << 11; run_ms(150); fm1_in.notes = 0;
        run_ms(700);                             /* (a beat at 120 BPM: the proposal starts) */
        fm1_in.notes = 1u << 2;                  /* the player plays */
        run_ms(20);
        check("... the player plays over it: it yields at once", beh.cancels > c0);
        fm1_in.notes = 0;
        run_ms(1000);
        check("... and what it held ends", held() == 0u && !echo_held[60 >> 3]);
    }
    sys.mode = MODE_MATRIX;
    p0 = beh.proposals;
    {
        uint32_t k;
        for (k = 0; k < 3u; k++) { fm1_in.notes = 1u << (7 + k); run_ms(150); fm1_in.notes = 0; run_ms(50); }
        run_ms(2000);
    }
    check("not in MATRIX: the instrument only does what is played", beh.proposals == p0);
    sys.mode = MODE_ECO;
    synth_pressure = 2;                          /* CPU pressure: it rests first */
    p0 = beh.proposals;
    {
        uint32_t k;
        for (k = 0; k < 3u; k++) { fm1_in.notes = 1u << (7 + k); run_ms(150); fm1_in.notes = 0; run_ms(50); }
        run_ms(2000);
    }
    check("under CPU pressure (level 2) it rests", beh.proposals == p0);
    synth_pressure = 0;
    sys.mode = MODE_MATRIX;
    reset();
}

/* MATTER: the wavefolder (blueprint phase 2): in range, off at no cost, off under CPU pressure 3 */
/* crossbreeding: the same parents give the same hybrid; every gene from a parent or between them; every pair plays */
static void breed_tests(void)
{
    character_t h1, h2;
    uint32_t a, b, j, i, genes_ok = 1, differ = 0, inrange = 1;
    species_breed(7, 8);
    h1 = CHARACTERS[CH_HYBRID];
    species_breed(2, 9);
    species_breed(7, 8);
    h2 = CHARACTERS[CH_HYBRID];
    check("Crossbreeding: the same parents, the same hybrid", memcmp(&h1, &h2, sizeof h1) == 0);
    for (a = 0; a < CH_HYBRID; a++)
        for (b = 0; b < CH_HYBRID; b++) {
            const character_t *pa = &CHARACTERS[a], *pb = &CHARACTERS[b], *h = &CHARACTERS[CH_HYBRID];
            if (a == b)
                continue;
            species_breed(a, b);
            genes_ok &= (h->mode == pa->mode || h->mode == pb->mode) &&
                        (h->ratio_q4 == pa->ratio_q4 || h->ratio_q4 == pb->ratio_q4) &&
                        (h->fold == pa->fold || h->fold == pb->fold) && h->behave < 4u &&
                        h->atk >= (pa->atk < pb->atk ? pa->atk : pb->atk) &&
                        h->atk <= (pa->atk > pb->atk ? pa->atk : pb->atk) + 1u;
            for (i = 0; i < ND; i++)
                genes_ok &= memcmp(h->cpl[i], pa->cpl[i], ND) == 0 || memcmp(h->cpl[i], pb->cpl[i], ND) == 0;
            differ += memcmp(h->cpl, pa->cpl, sizeof h->cpl) != 0 && memcmp(h->cpl, pb->cpl, sizeof h->cpl) != 0;
            peak = 0;
            reset();
            character_load_test(CH_HYBRID);
            for (j = 0; j < 4u; j++)
                midi_in(1, 0x90, 48 + 7 * j, 127);
            run_ms(300);
            midi_in(1, 0xB0, 123, 0);
            run_ms(400);
            inrange &= peak <= 32767;
            for (j = 0; j < NVOICE; j++)
                inrange &= voice[j].stage == ST_OFF || voice[j].stage == ST_REL;   /* (released) */
        }
    check("Crossbreeding: every gene from one parent or between them", genes_ok);
    check("... and some hybrids mix both parents' couplings", differ > 0u);
    check("... every pair (90) plays in range and lets go", inrange);
    reset();
}

static void primitive_tests(void)
{
    uint32_t i, b, z0 = 0, z1 = 0;
    int32_t prev;
    reset();
    for (i = 0; i < 2u; i++) {                   /* zero crossings of a held note: folded, many more */
        uint32_t *z = i ? &z1 : &z0;
        character_load_test(i ? 8u : 0u);        /* (BASIS: no fold; TESLA: fold 70) */
        sys.lvl[0] = 0; sys.lvl[1] = 0; sys.coupling = 0;
        synth_kill();
        synth_note_on(48, 127, ZONE_ALL);
        prev = 0;
        peak = 0;
        for (b = 0; b < 400u; b++) {
            synth_render(buf, CTL);
            for (k_i = 0; k_i < CTL; k_i++) {
                if ((prev < 0) != (buf[2 * k_i] < 0)) (*z)++;
                prev = buf[2 * k_i];
                if (abs(buf[2 * k_i]) > peak) peak = abs(buf[2 * k_i]);
            }
        }
    }
    check("MATTER: TESLA's fold adds partials (many more zero crossings than BASIS)", z1 > z0 * 2u && peak <= 32767);
    synth_pressure = 3;
    synth_settle();
    check("... CPU pressure 3: the fold is off", blk.fold == 0);
    synth_pressure = 0;
    synth_kill();
    sys.coupling = 100;
    character_load_test(0);
    reset();
}

static void acoustic_tests(void)
{
    uint64_t hashes[N_ACOUSTIC];
    uint32_t g, h, i, unique = 1u, inrange = 1u;
    int32_t peak;
    reset();
    sys.character = 0u;
    sys.mode = MODE_MATRIX;
    sys.coupling = 0u;
    sys.lvl[0] = 70u; sys.lvl[1] = 20u; sys.lvl[2] = 0u; sys.lvl[3] = 64u;
    for (g = 0; g < N_ACOUSTIC; g++) {
        uint64_t hash = 1469598103934665603ull;
        CHARACTERS[0].acoustic = (uint8_t)g;
        synth_kill();
        synth_note_on(60u, 127u, ZONE_ALL);
        peak = 0;
        for (h = 0; h < 180u; h++) {
            synth_render(buf, CTL);
            for (i = 0; i < 2u * CTL; i++) {
                int32_t sample = buf[i];
                int32_t mag = sample < 0 ? -sample : sample;
                if (mag > peak) peak = mag;
                hash = (hash ^ (uint32_t)sample) * 1099511628211ull;
            }
        }
        hashes[g] = hash;
        inrange &= peak <= 32767;
        if (g == AC_BALNEA)
            check("BALNEA excites its independent resonant body", voice[0].body_re != 0 || voice[0].body_im != 0);
    }
    for (g = 0; g < N_ACOUSTIC; g++)
        for (h = g + 1u; h < N_ACOUSTIC; h++)
            unique &= hashes[g] != hashes[h];
    check("six acoustic grammars produce distinct audio from one common voice", unique);
    check("all acoustic grammars remain inside the Q15 output range", inrange);
    CHARACTERS[0].acoustic = AC_LEGACY;
    synth_kill();
    reset();
}

static void model_tests(void)
{
    uint32_t k;
    reset();
    sys.model = PM_ORBIT;                        /* ORBIT: neighbouring keys a fifth apart */
    run_ms(2);
    press(0); k = sys.last_note; lift(0);
    press(1);
    check("ORBIT: key 0 is F3, key 1 a fifth up (C4)", k == 53u && sys.last_note == 60u);
    lift(1);
    press(2);
    check("... key 2 G3 (folded into the octave)", sys.last_note == 55u);
    lift(2);
    run_ms(500);
    check("... nothing left sounding", held() == 0u);

    sys.model = PM_MYCELIUM;                     /* MYCELIUM: one press, branches later */
    run_ms(2);
    press(7);
    k = sys.ev_count;
    run_ms(1200);
    check("MYCELIUM: one press grows three branches (six more events)", sys.ev_count - k == 6u);
    lift(7);
    run_ms(800);
    check("... and they all end", held() == 0u);

    sys.model = PM_FLUX;                         /* FLUX: one voice, gliding */
    run_ms(2);
    press(7);
    press(11);
    check("FLUX: a second pitch key glides the one voice there (no new note)", held() == 1u && sys.last_note == 64u &&
          voice[0].glide == NOTE_INC[64]);
    run_ms(100);
    check("... the pitch arrives", voice[0].inc == NOTE_INC[64]);
    lift(11);
    check("... letting go glides back to the key still held", held() == 1u && voice[0].note == 60u);
    lift(7);
    check("... the last one ends it", held() == 0u && ev_held[60] == 0u && ev_held[64] == 0u);

    sys.model = PM_TOTEM;                        /* TOTEM: objects that stay */
    run_ms(2);
    press(2); lift(2);
    check("TOTEM: a low key's drone stays after the key is let go", held() == 1u);
    press(4); lift(4);
    {
        uint32_t j, ok = 0;
        for (j = 0; j < NVOICE; j++)
            ok |= voice[j].note == 57u && voice[j].stage != ST_OFF && voice[j].dim[D_RHYTHM] >= 48;
        check("... a middle key's rhythm cell pulses at RHYTHM 0", held() == 2u && ok);
    }
    press(8); lift(8);
    check("... a top key's chord (three notes)", held() == 5u);
    press(2); lift(2);
    check("... pressed again: the drone ends", held() == 4u);
    sys.model = PM_KEYS;
    run_ms(5);
    check("another model: every object ends", held() == 0u);

    sys.character = 3;                           /* the CPU guard: fewer voices allowed, the oldest let go */
    synth_kill();
    for (k = 0; k < 8u; k++)
        midi_in(1, 0x90, 50 + k, 100);
    run_ms(5);
    synth_max = 5;
    run_ms(5);
    check("CPU guard at 5: the three oldest let go", held() == 5u);
    midi_in(1, 0x90, 70, 100);
    run_ms(5);
    check("... a new note takes an old one's voice, still 5", held() == 5u && sys.last_note == 70u);
    synth_max = NVOICE;
    midi_in(1, 0xB0, 123, 0);
    run_ms(1000);
    sys.character = 0;
    reset();
}

static void fake_play(uint32_t type, uint32_t note, uint32_t vel)
{
    uint8_t p[3] = {(uint8_t)note, (uint8_t)vel, ZONE_ALL};
    sn_send(&fake, type, syn.id, p, 3, fm1_ms);
}
static void fake_held_send(const uint8_t *on)   /* the peer's HELD: the notes it says it holds */
{
    uint8_t p[16] = {0};
    uint32_t n;
    for (n = HELD_LO; n < 128u; n++)
        if (on[n])
            p[(n - HELD_LO) / 7u] |= (uint8_t)(1u << ((n - HELD_LO) % 7u));
    sn_send(&fake, SN_HELD, syn.id, p, 16, fm1_ms);
}
static int fake_says_held(uint32_t n) { return n >= HELD_LO && (fake_held[(n - HELD_LO) / 7u] >> ((n - HELD_LO) % 7u) & 1u); }

static void held_tests(void)                     /* remote note lifecycle is deliberately not a local gate source */
{
    static uint8_t on[128];
    uint32_t i, e0, rnd = 12345u, wrong = 0;
    memset(on, 0, sizeof on);
    synth_kill();
    memset(ev_held, 0, sizeof ev_held);
    e0 = syn_held_ends;
    fake_play(SN_NOTE_ON, 70, 100);              /* a peer's note must not open a local gate */
    run_ms(20);
    fake_held_send(on);                          /* nor can a remote HELD create/release one */
    run_ms(20);
    fake_held_send(on);
    run_ms(20);
    check("BLE note and HELD ingress never creates a local voice", held() == 0u &&
          syn_held_ends == e0 && !ev_held[70]);
    on[72] = 1;
    fake_play(SN_NOTE_ON, 72, 100);
    for (i = 0; i < 4u; i++) {
        fake_held_send(on);
        run_ms(20);
    }
    check("a remote HELD snapshot cannot hold or retrigger a local note", held() == 0u && !ev_held[72]);
    fake_play(SN_NOTE_OFF, 72, 0);
    on[72] = 0;
    run_ms(20);
    memset(fake_held, 0, sizeof fake_held);
    fm1_in.notes = 1u << key_of_c4();
    run_ms(600);
    check("local keyboard HELD still reports its held key (C4)", fake_says_held(60));
    fm1_in.notes = 0;
    run_ms(600);
    check("local keyboard HELD clears when the key is released", !fake_says_held(60));
    for (i = 0; i < 400u; i++) {                 /* lossy remote note/HELD traffic remains inert */
        uint32_t n = 40u + (rnd >> 8) % 40u;
        rnd = rnd * 1103515245u + 12345u;
        if (!on[n]) {
            on[n] = 1;
            fake_play(SN_NOTE_ON, n, 90);
        } else {
            on[n] = 0;
            if ((rnd >> 12) % 5u)
                fake_play(SN_NOTE_OFF, n, 0);
        }
        run_ms(7);
        if (i % 64u == 63u)
            fake_held_send(on);
    }
    for (i = 0; i < 128u; i++)
        if (on[i]) {
            on[i] = 0;
            rnd = rnd * 1103515245u + 12345u;
            if ((rnd >> 12) % 5u)
                fake_play(SN_NOTE_OFF, i, 0);
        }
    for (i = 0; i < 3u; i++) {
        fake_held_send(on);
        run_ms(500);
    }
    for (i = 0; i < 128u; i++)
        wrong += ev_held[i] != 0u;
    check("lossy remote note lifecycle traffic never leaves a hanging local voice",
          held() == 0u && wrong == 0u && syn_held_ends == e0);
    memset(fake_got, 0, sizeof fake_got);
    fm1_in.notes = 1u << key_of_c4();
    run_ms(20);
    keys_panic_req = 1;
    run_ms(20);
    fm1_in.notes = 0;
    run_ms(20);
    check("local ALL OFF is still sent to the peer", fake_got[SN_ALL_OFF] == 1);
    synth_kill();
    memset(ev_held, 0, sizeof ev_held);
}

static void synaptic_tests(void)
{
    peer_cfg_t *c;
    int k;
    reset();
    syn_init(0x0123);
    sn_init(&fake, 0x0456, 1);
    fake.send = fake_tx;
    fake.deliver = fake_deliver;
    fake.link_up[0] = 1;
    fake.hello[0] = 4; fake.nhello = 1;          /* (it plays DREAM) */
    run_ms(1500);
    k = sn_peer_find(&syn, fake.id);
    check("DUET: the two nodes find each other over the BLE link", k >= 0 && sn_peer_find(&fake, syn.id) >= 0);
    check("... and this one knows what the peer plays (HELLO: DREAM)", k >= 0 && syn.peer[k].caps[0] == 4);
    c = syn_cfg((uint32_t)k);

    memset(fake_got, 0, sizeof fake_got);
    fm1_in.notes = 1u << key_of_c4();
    run_ms(10);
    fm1_in.notes = 0;
    run_ms(10);
    check("a key here: the peer gets its note on and its note off", fake_got[SN_NOTE_ON] == 1 && fake_got[SN_NOTE_OFF] == 1);

    fake_play(SN_NOTE_ON, 72, 100);
    run_ms(10);
    check("BLE peer NOTE_ON is observed but never opens a local gate", held() == 0u && sys.last_note != 72u);
    memset(fake_got, 0, sizeof fake_got);
    run_ms(10);
    check("blocked peer note is never echoed back", fake_got[SN_NOTE_ON] == 0);
    fake_play(SN_NOTE_OFF, 72, 0);
    run_ms(10);
    check("BLE peer NOTE_OFF cannot alter local note state", held() == 0u);

    fake_play(SN_NOTE_ON, 74, 100);
    fake.send = 0;                               /* the peer goes silent (no HELLO, nothing) */
    run_ms(4000);
    check("peer expiry cleans network state without releasing local notes", sn_peers(&syn) == 0u && held() == 0u);
    fake.send = fake_tx;
    fake.send = fake_tx;
    run_ms(1500);
    k = sn_peer_find(&syn, fake.id);
    c = syn_cfg((uint32_t)k);
    check("it comes back: found again", k >= 0);

    c->mode = IM_ECHO;
    synth_kill();
    fake_play(SN_NOTE_ON, 60, 100);
    run_ms(20);
    check("ECHO cannot turn a peer note into a local voice", held() == 0u);
    run_ms(600);
    check("ECHO timing may run, but its delayed fifth never becomes a gate", held() == 0u);

    c->mode = IM_CALL;
    synth_kill();
    memset(fake_got, 0, sizeof fake_got);
    memset(fake_notes, 0, sizeof fake_notes);
    fake_play(SN_NOTE_ON, 60, 100); run_ms(150); fake_play(SN_NOTE_OFF, 60, 0); run_ms(50);
    fake_play(SN_NOTE_ON, 64, 100); run_ms(150); fake_play(SN_NOTE_OFF, 64, 0); run_ms(50);
    fake_play(SN_NOTE_ON, 67, 100); run_ms(150); fake_play(SN_NOTE_OFF, 67, 0);
    run_ms(300);
    check("CALL observes no usable remote phrase and opens no gate", held() == 0u && !fake_got[SN_NOTE_ON]);
    run_ms(1200);
    check("CALL cannot synthesize a reply from blocked remote notes",
          fake_notes[60] == 0 && fake_notes[56] == 0 && fake_notes[53] == 0);
    run_ms(500);
    check("no delayed CALL note remains sounding", held() == 0u);

    c->mode = IM_MUTATION;
    c->influence = 127;
    sys.lvl[0] = 10;
    {
        uint8_t p[6] = {2, 1, 110, 0, 0, 64};
        sn_send(&fake, SN_LEVELS, syn.id, p, 6, fm1_ms);
        run_ms(5);
        check("MUTATION: the peer's TIMBRE pulls ours towards it", sys.lvl[0] > 10u && sys.lvl[0] < 110u);
        c->mode = IM_GRAFT;
        sys.character = 0;
        sn_send(&fake, SN_LEVELS, syn.id, p, 6, fm1_ms);
        run_ms(5);
        check("GRAFT: its character worn here (ORGANISM)", sys.character == 2u && sys.lvl[0] == 110u);
        c->mode = IM_PLAY;
        run_ms(5);
        check("... and ours back when GRAFT is off", sys.character == 0u && sys.lvl[0] != 110u);
    }

    c->mode = IM_FUSION;                         /* remote note frames are inert, local harmony is unchanged */
    synth_kill();
    midi_in(1, 0x90, 60, 100);
    midi_in(1, 0x90, 67, 100);
    run_ms(5);
    fake_play(SN_NOTE_ON, 63, 100);
    run_ms(10);
    check("FUSION cannot insert a peer note into the locally held C-G harmony", held() == 2u);
    fake_play(SN_NOTE_OFF, 63, 0);
    run_ms(10);
    midi_in(1, 0xB0, 123, 0);
    run_ms(10);
    check("local ALL NOTES OFF still ends the local harmony", held() == 0u);

    c->mode = IM_COLLECTIVE;                     /* COLLECTIVE: this node has the higher ID? the lower leads */
    {
        uint8_t p[3] = {50, 0, 0};               /* (100 BPM, at the beat) */
        sys.bpm = 120;
        sn_send(&fake, SN_BEAT, syn.id, p, 3, fm1_ms);
        run_ms(5);
        check("COLLECTIVE: a peer with a higher ID does not lead this one", sys.bpm == 120u);
        fake.id = 0x0050;                        /* (now the peer's ID is the lowest) */
        run_ms(1500);
        k = sn_peer_find(&syn, fake.id);
        c = syn_cfg((uint32_t)k);
        c->mode = IM_COLLECTIVE;
        {
            uint32_t ph = (synth_beat + 0x40000000u) >> 18;   /* (a quarter beat ahead of ours) */
            uint8_t q[3] = {50, (uint8_t)(ph >> 7), (uint8_t)(ph & 127u)};
            uint32_t before = synth_beat;
            sn_send(&fake, SN_BEAT, syn.id, q, 3, fm1_ms);
            run_ms(5);
            (void)before;
            check("... the lowest ID leads: its tempo taken (100 BPM)", sys.bpm == 100u && syn_led == 1u);
            run_ms(2500);                        /* (an eighth faster than the beat: a quarter beat in ~2 beats) */
            check("... and its beat: the phase correction taken in", beat_nudge == 0 && beat_req_seen == beat_req_n);
        }
        sys.bpm = 120;
        c->mode = IM_PLAY;
    }

    c->recv = SEND_NONE;
    synth_kill();
    fake_play(SN_NOTE_ON, 80, 100);
    run_ms(10);
    check("RECEIVE NONE: the peer's notes are not taken", held() == 0u);
    c->recv = SEND_ALL;
    c->send = SEND_NONE;
    memset(fake_got, 0, sizeof fake_got);
    fm1_in.notes = 1u;
    run_ms(10);
    fm1_in.notes = 0;
    run_ms(10);
    check("SEND NONE: this node's notes stay here", !fake_got[SN_NOTE_ON]);
    c->send = SEND_ALL;
    c->mode = IM_PLAY;
    held_tests();

    {   /* a full ring: note ons dropped, note offs still go in */
        net_ev_t on = {EV_NOTE_ON, 50, 100, ZONE_ALL, 0, 0, 0}, off = on;
        uint32_t i, w0;
        off.type = EV_NOTE_OFF;
        for (i = 0; i < NETQ; i++)
            (void)net_push(net_in_q, &ni_w, &ni_r, &on);
        w0 = ni_w;
        check("a full ring: no more note ons, but a note off still goes in",
              net_push(net_in_q, &ni_w, &ni_r, &on) != 0 && net_push(net_in_q, &ni_w, &ni_r, &off) == 0 && ni_w == w0 + 1u);
        run_ms(50);
    }
    keys_panic_req = 1;
    run_ms(5);
    fake.send = 0;
    syn.send = 0;
    synth_kill();
}

int main(int argc, char **argv)
{
    uint32_t k, hz;
    if (argc > 1)
        wav = fopen(argv[1], "wb");
    if (wav) {                                   /* (a WAV header for 2 x 16 bit; sizes left open) */
        static const uint8_t H[44] = {'R','I','F','F',0xFF,0xFF,0xFF,0x7F,'W','A','V','E','f','m','t',' ',16,0,0,0,1,0,2,0,
                                      0x5C,0xAC,0,0,0x70,0xB1,2,0,4,0,16,0,'d','a','t','a',0xFF,0xFF,0xFF,0x7F};
        fwrite(H, 1, 44, wav);
    }
    sys.master_q12 = 4096;
    c1_mode = 1;

    reset();
    fm1_in.notes = 1u << key_of_c4();
    run_ms(10);
    check("a key plays a voice", held() == 1u && sys.last_note == 60u);
    check("its note on goes out on USB MIDI (ch 1, vel 100)", out_n == 1u && out_log[0] == (0x09u | 0x90u << 8 | 60u << 16 | 100u << 24));
    fm1_in.notes = 0;
    run_ms(10);
    check("letting go releases it, its note off goes out", held() == 0u && out_n == 2u && ((out_log[1] >> 8) & 0xF0u) == 0x80u);
    run_ms(1000);
    check("the release ends", sounding() == 0u);

    reset();
    sys.octave = 2;
    fm1_in.notes = 1u << key_of_c4();
    run_ms(5);
    sys.octave = -1;                             /* (changed while held) */
    fm1_in.notes = 0;
    run_ms(5);
    check("OCT +2: C6; the octave changed under the key leaves nothing hanging", sys.last_note == 84u && held() == 0u);

    reset();
    midi_in(1, 0x90, 64, 80);
    run_ms(2);
    check("USB MIDI note on plays", held() == 1u && sys.last_note == 64u && sys.last_vel == 80u);
    midi_in(2, 0x90, 64, 0);
    run_ms(2);
    check("another source's note off (TRS) does not end USB's note", held() == 1u);
    midi_in(1, 0x90, 64, 0);
    run_ms(2);
    check("note on with velocity 0 is a note off", held() == 0u);
    midi_in(1, 0x90, 62, 100);
    midi_in(1, 0x90, 62, 100);                   /* (a repeated note on from one source) */
    run_ms(2);
    midi_in(1, 0x80, 62, 0);
    run_ms(2);
    check("a repeated note on, then one note off: nothing left hanging", held() == 0u && ev_held[62] == 0u);
    midi_in(3, 0x90, 67, 90);
    run_ms(2);
    check("BLE MIDI (source 3) note on plays", held() == 1u && sys.last_note == 67u);
    midi_in(3, 0x80, 67, 0);
    run_ms(2);
    check("its note off ends it", held() == 0u);

    reset();
    fm1_in.notes = 1u << key_of_c4();            /* the key and MIDI on the same note: one voice, held till the last */
    midi_in(1, 0x90, 60, 100);
    run_ms(3);
    check("a key and MIDI on one note: one voice", held() == 1u);
    fm1_in.notes = 0;
    run_ms(3);
    check("the key let go, MIDI still holds it", held() == 1u);
    midi_in(1, 0x80, 60, 0);
    run_ms(3);
    check("MIDI's off ends it", held() == 0u);
    midi_in(1, 0x80, 60, 0);
    run_ms(3);
    check("a stray note off does nothing", held() == 0u && ev_held[60] == 0u);

    reset();
    for (k = 0; k < 12u; k++)
        midi_in(1, 0x90, 48 + k, 100);
    run_ms(3);
    check("12 notes on 8 voices: 8 sound, the newest", held() == NVOICE && sys.last_note == 59u);
    midi_in(1, 0xB0, 123, 0);
    run_ms(3);
    check("CC 123 releases everything", held() == 0u);

    reset();
    for (k = 0; k < 12u; k++)
        midi_in(1, 0x90, 48 + k, 127);
    run_ms(2);
    keys_panic_req = 1;
    run_ms(3);
    check("keys_panic_req releases everything", held() == 0u);

    reset();
    sys.midi_rx = 3;
    midi_in(1, 0x90, 60, 100);
    midi_in(1, 0x92, 62, 100);
    run_ms(3);
    check("RX channel 3: channel 1 ignored, channel 3 plays", held() == 1u && sys.last_note == 62u);
    sys.midi_rx = 0;

    reset();
    kb_boot_hold = 1;
    fm1_in.notes = 1u;
    run_ms(3);
    check("keys silent under the splash", held() == 0u && out_n == 0u);
    kb_boot_hold = 0;
    fm1_in.notes = 0;

    for (k = 0; k < 2u; k++) {
        hz = measure_hz(k ? 81u : 69u);
        check(k ? "A5 sounds at 880 Hz (+-1)" : "A4 sounds at 440 Hz (+-1)", abs((int)hz - (k ? 880 : 440)) <= 1);
    }

    reset();
    peak = 0;
    for (k = 0; k < NVOICE; k++)
        midi_in(1, 0x90, 40 + 5 * k, 127);
    run_ms(500);
    check("8 voices at full level stay in range", peak <= 32767);
    midi_in(1, 0xB0, 123, 0);
    run_ms(1000);

    species_breed(5, 8);                         /* (HYBRID as CHAOS x TESLA: the loudest, most restless genes) */
    {
        uint32_t ch, md, same = 1, same_thr = 1, same_gone = 1, inrange = 1;
        for (ch = 0; ch < NCHAR; ch++)
            for (md = 0; md < NMODES; md++) {
                uint64_t one, two, thr, gone;
                peak = 0;
                one = passage(0, ch, md);
                inrange &= peak <= 32767;
                two = passage(1, ch, md);
                thr = passage(2, ch, md);
                gone = passage(3, ch, md);
                if (one != two || one != thr || one != gone)
                    printf("  (%s %s differs)\n", CHARACTERS[ch].name, MODE_NAME[md]);
                same &= one == two;
                same_thr &= one == thr;
                same_gone &= one == gone;
            }
        check("every character x mode: two cores bit for bit one core's", same);
        check("every character x mode: core 1 as a real thread, the same", same_thr);
        check("every character x mode: core 1 stops answering, the same", same_gone);
        check("every character x mode: in range", inrange);
    }
    morphic_tests();
    acoustic_tests();
    model_tests();
    lifecycle_fuzz();
    behaviour_tests();
    kiem_tests();
    fx_tests();
    arch_tests();
    glyph_tests();
    prepared_tests();
    influence_tests();
    memory_tests();
    breed_tests();
    primitive_tests();
    synaptic_tests();
    c1_jobs = 0;
    c1_mode = 1;
    reset();
    midi_in(1, 0x90, 60, 100);
    midi_in(1, 0x90, 64, 100);
    run_ms(10);
    check("two voices sounding: core 1 gets a job each block", c1_jobs > 0u && c1_blocks > 0u);
    synth_kill();

    if (wav)
        fclose(wav);
    printf(bad ? "%d FAILED\n" : "all ok\n", bad);
    return bad != 0;
}
