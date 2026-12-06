/* SPDX-License-Identifier: GPL-3.0-only */
/* LIMINAL: SYNAPTIC on the FM-1 (main loop): the router (synaptic.c) on the transport (link 0: BLE MIDI, frames as
 * SysEx through ble_app.c), and the musical interaction (work document §3.2, §3.3, §7).
 *
 * Per peer (the SYNAPTIC view: PRESETS picks the peer):
 *   SEND       what it gets from here: NOTES, LEVELS (the character and the zone levels), both, or nothing
 *   RECEIVE    what is taken from it
 *   INFLUENCE  how strongly it acts on this instrument, 0..127
 *   MODE       PLAY (its notes sound here as they are), ECHO (they sound, and come back a beat later, a fifth up,
 *              softer: a harmonised echo), CALL (CALL & RESPONSE: its phrase, after a pause, is answered here, mirrored round its
 *              first note, and the answer goes back to it), MUTATION (its levels pull ours, by INFLUENCE), GRAFT (this
 *              instrument takes its character and levels while GRAFT is on; ours come back after), FUSION (its notes
 *              join the harmony held here: each moves to the nearest pitch class of the notes sounding here),
 *              COLLECTIVE (one beat for the group: tempo and RHYTHM's grid follow the node with the lowest ID, a
 *              technical coordinator with no say over the music, §4.1.5), CASCADE (its notes sound here and go on to
 *              the other peers a fourth higher: a chain of transformations)
 * Local autonomy (§7): nothing here ever blocks the keys; the network side only adds. A peer that goes away (no HELLO
 * for 3.5 s) has its notes released and its settings forgotten. */

enum { SEND_NONE, SEND_NOTES, SEND_LEVELS, SEND_ALL, NSEND };
enum { IM_PLAY, IM_ECHO, IM_CALL, IM_MUTATION, IM_GRAFT, IM_FUSION, IM_COLLECTIVE, IM_CASCADE, NIM };
static const char *const SEND_NAME[NSEND] = {"NONE", "NOTES", "LEVELS", "ALL"};
static const char *const IM_NAME[NIM] = {"PLAY", "ECHO", "CALL", "MUTATION", "GRAFT", "FUSION", "COLLECTIVE",
                                         "CASCADE"};

typedef struct {
    uint16_t id;                                 /* whose settings these are (0: none yet) */
    uint8_t send, recv, influence, mode;
} peer_cfg_t;

static sn_node_t syn;
static peer_cfg_t pcfg[SN_PEERS];
static uint8_t fusion_map[SN_PEERS][128];        /* FUSION: where each of a peer's notes was moved */
static uint16_t syn_id;                          /* this node (ui.c settings: kept in flash) */
static uint32_t syn_levels_ms, syn_flash_ms, syn_beat_ms;

/* HELD (blueprint phase 6, a reliable note lifecycle): a note off can be lost (a full send ring, a dropped frame,
 * a relay that went away). Twice a second each node tells its peers which of its notes it still holds, F2..G9
 * (16 .. 127: 112 bits, 7 to a byte). A note heard on but missing from two HELDs in a row (a second: an on still on
 * its way is not cut) ends here as if its note off had come. Notes below E1 are left to ALL OFF and peer expiry */
#define HELD_LO 16u
static uint8_t tx_on[128];                       /* this node's notes sent on, minus those sent off */
static uint8_t rx_on[SN_PEERS][16], rx_miss[SN_PEERS][16];   /* a peer's notes heard on; missing from its last HELD */
static uint32_t syn_held_ms, syn_held_ends;      /* (notes HELD ended: the DIAG / tests) */

static void tx_note(uint32_t type, uint32_t note) /* (once a note, however many peers it goes to) */
{
    note &= 127u;
    if (type == SN_NOTE_ON) {
        if (tx_on[note] < 255u)
            tx_on[note]++;
    } else if (tx_on[note]) {
        tx_on[note]--;
    }
}
static uint8_t syn_led;                          /* COLLECTIVE: 1 while following a coordinator (the screen) */
static uint32_t syn_events;                      /* events delivered here (the screen) */
static struct {                                  /* GRAFT: ours while we wear the peer's */
    uint8_t on, peer, character, mode, lvl[4];
} graft;
static struct {                                  /* CALL & RESPONSE: the phrase being heard, per peer */
    uint8_t n, note[16], peer;
    uint16_t at[16];
    uint32_t t0, last;
} call;

static void syn_in(const net_ev_t *e)            /* main -> audio */
{
    if (net_push(net_in_q, &ni_w, &ni_r, e))
        net_in_drop++;
}

static peer_cfg_t *syn_cfg(uint32_t slot)        /* the settings of the peer in router slot k (made on first use) */
{
    peer_cfg_t *c = &pcfg[slot % SN_PEERS];
    if (c->id != syn.peer[slot % SN_PEERS].id) {
        c->id = syn.peer[slot % SN_PEERS].id;
        c->send = SEND_ALL;
        c->recv = SEND_ALL;
        c->influence = 64;
        c->mode = IM_PLAY;
    }
    return c;
}

/* ---- the transport: link 0 is BLE MIDI */
static int syn_link_send(void *ctx, uint32_t link, const uint8_t *b, uint32_t n)
{
    (void)ctx;
    return link == 0u ? ble_app_sysex_send(b, n) : -1;
}

static void graft_end(void)
{
    uint32_t j;
    if (!graft.on)
        return;
    graft.on = 0;
    sys.character = graft.character;
    sys.mode = graft.mode;
    for (j = 0; j < 4u; j++)
        sys.lvl[j] = graft.lvl[j];
}

static void syn_lost(void *ctx, uint16_t id)
{
    uint32_t k;
    (void)ctx;
    for (k = 0; k < SN_PEERS; k++)
        if (pcfg[k].id == id) {
            net_ev_t off = {EV_ALL_OFF, 0, 0, 0, (uint8_t)k, 0, 0};
            syn_in(&off);                        /* (its notes end) */
            if (graft.on && graft.peer == k)
                graft_end();
            if (call.peer == k)
                call.n = 0;
            pcfg[k].id = 0;
            memset(rx_on[k], 0, sizeof rx_on[k]);
            memset(rx_miss[k], 0, sizeof rx_miss[k]);
        }
}

/* CALL & RESPONSE: a phrase is heard; after 700 ms of silence it is answered, mirrored round its first note */
static void call_hear(uint32_t k, uint32_t note, uint32_t now)
{
    if (call.peer != k || !call.n || now - call.last > 700u) {
        call.peer = (uint8_t)k;
        call.n = 0;
        call.t0 = now;
    }
    if (call.n < 16u) {
        call.note[call.n] = (uint8_t)note;
        call.at[call.n] = (uint16_t)clamp((int32_t)(now - call.t0), 0, 8000);
        call.n++;
    }
    call.last = now;
}

static void call_answer(uint32_t now)
{
    uint32_t i;
    if (!call.n || now - call.last < 700u)
        return;
    for (i = 0; i < call.n; i++) {
        int32_t m = 2 * call.note[0] - call.note[i];   /* (the mirror: up becomes down) */
        uint32_t len = i + 1u < call.n ? (uint32_t)(call.at[i + 1u] - call.at[i]) : 300u;
        net_ev_t on = {EV_NOTE_ON, (uint8_t)clamp(m, 24, 108), 96, ZONE_ALL, call.peer, 1, 0};
        net_ev_t off = on;
        on.delay_ms = (uint16_t)(1u + call.at[i]);
        off.type = EV_NOTE_OFF;
        off.vel = 0;
        off.delay_ms = (uint16_t)(1u + call.at[i] + (len > 40u ? len - 20u : len));
        syn_in(&on);
        syn_in(&off);
    }
    call.n = 0;
}

static void syn_deliver(void *ctx, const sn_frame_t *f, uint32_t k)
{
    peer_cfg_t *c = syn_cfg(k);
    uint32_t now = fm1_ms;
    (void)ctx;
    syn_events++;
    syn_flash_ms = now;
    /* Bluetooth peers may contribute control/tone/clock information, never notes or gates.
       SYNAPTIC note frames are therefore observed for routing/diagnostics but not delivered
       into the local audio event queue. HELD and ALL_OFF are note-lifecycle messages too. */
    if (f->type == SN_NOTE_ON || f->type == SN_NOTE_OFF ||
        f->type == SN_ALL_OFF || f->type == SN_HELD)
        return;
    switch (f->type) {
    case SN_NOTE_ON:
    case SN_NOTE_OFF: {
        net_ev_t e;
        if (!(c->recv & SEND_NOTES) || f->len < 3u)
            return;
        e.type = f->type == SN_NOTE_ON ? EV_NOTE_ON : EV_NOTE_OFF;
        e.note = f->p[0];
        if (k < SN_PEERS) {                      /* (as heard: what its HELD is checked against) */
            uint32_t n = f->p[0] & 127u;
            if (f->type == SN_NOTE_ON)
                rx_on[k][n >> 3] |= (uint8_t)(1u << (n & 7u));
            else
                rx_on[k][n >> 3] &= (uint8_t)~(1u << (n & 7u));
        }
        e.vel = f->p[1];
        e.zones = f->p[2];
        e.peer = (uint8_t)k;
        e.answer = 0;
        e.delay_ms = 0;
        if (c->mode == IM_CALL) {                /* (heard, then answered: not played as it comes) */
            if (e.type == EV_NOTE_ON)
                call_hear(k, e.note, now);
            return;
        }
        if (c->mode == IM_FUSION && e.type == EV_NOTE_ON) {   /* to the nearest pitch class sounding here */
            uint32_t pcs = 0, j;
            for (j = 0; j < 128u; j++)
                if (ev_held[j])
                    pcs |= 1u << (j % 12u);
            if (pcs) {
                int32_t best = e.note, d;
                for (d = 0; d <= 6; d++) {
                    if (e.note + d <= 127 && (pcs >> ((e.note + d) % 12) & 1u)) { best = e.note + d; break; }
                    if (e.note - d >= 0 && (pcs >> ((e.note - d) % 12) & 1u)) { best = e.note - d; break; }
                }
                fusion_map[k][e.note] = (uint8_t)best;
                e.note = (uint8_t)best;
            } else
                fusion_map[k][e.note] = e.note;
        } else if (c->mode == IM_FUSION && e.type == EV_NOTE_OFF)
            e.note = fusion_map[k][e.note & 127u];   /* (the note it was moved to ends) */
        if (c->mode == IM_CASCADE) {             /* on to the other peers, a fourth higher, as this node's */
            uint8_t p[3] = {(uint8_t)clamp(e.note + 5, 0, 127), e.vel, e.zones};
            uint32_t j;
            tx_note(f->type, p[0]);
            for (j = 0; j < SN_PEERS; j++)
                if (j != k && syn.peer[j].live && (syn_cfg(j)->send & SEND_NOTES))
                    (void)sn_send(&syn, f->type, syn.peer[j].id, p, 3, now);
        }
        if (c->mode == IM_ECHO) {                /* as it is now, and again a beat later, a fifth up, softer by INFLUENCE */
            syn_in(&e);
            e.delay_ms = (uint16_t)(60000u / (sys.bpm ? sys.bpm : 120u));
            e.note = (uint8_t)clamp(e.note + 7, 0, 127);
            if (e.type == EV_NOTE_ON)
                e.vel = (uint8_t)clamp(e.vel * (32 + c->influence) / 160, 1, 127);
        }
        syn_in(&e);
        break;
    }
    case SN_ALL_OFF: {
        net_ev_t e = {EV_ALL_OFF, 0, 0, 0, (uint8_t)k, 0, 0};
        if (k < SN_PEERS) {
            memset(rx_on[k], 0, sizeof rx_on[k]);
            memset(rx_miss[k], 0, sizeof rx_miss[k]);
        }
        if (c->recv & SEND_NOTES)
            syn_in(&e);
        break;
    }
    case SN_LEVELS:                              /* character, mode, TIMBRE MOTION RHYTHM SPACE */
        if (!(c->recv & SEND_LEVELS) || f->len < 6u)
            return;
        if (c->mode == IM_MUTATION) {            /* ours pulled towards its, an eighth of the way x INFLUENCE */
            uint32_t j;
            for (j = 0; j < 4u; j++) {
                int32_t d = (int32_t)f->p[2u + j] - sys.lvl[j];
                sys.lvl[j] = (uint8_t)clamp(sys.lvl[j] + d * c->influence / (127 * 8) + (d > 0) - (d < 0), 0, 127);
            }
        } else if (c->mode == IM_GRAFT) {        /* its character and levels worn here */
            uint32_t j;
            if (!graft.on) {
                graft.on = 1;
                graft.peer = (uint8_t)k;
                graft.character = sys.character;
                graft.mode = sys.mode;
                for (j = 0; j < 4u; j++)
                    graft.lvl[j] = sys.lvl[j];
            }
            sys.character = (uint8_t)(f->p[0] % NCHAR);
            sys.mode = (uint8_t)(f->p[1] % NMODES);
            for (j = 0; j < 4u; j++)
                sys.lvl[j] = f->p[2u + j] & 127u;
        }
        break;
    case SN_BEAT: {                              /* COLLECTIVE: the coordinator's tempo and beat */
        uint32_t j, lowest = 1;
        if (c->mode != IM_COLLECTIVE || f->len < 3u)
            return;
        for (j = 0; j < SN_PEERS; j++)           /* (the coordinator: the lowest ID among us all in COLLECTIVE) */
            if (syn.peer[j].live && pcfg[j].id == syn.peer[j].id && pcfg[j].mode == IM_COLLECTIVE &&
                syn.peer[j].id < f->src)
                lowest = 0;
        if (!lowest || f->src > syn.id)
            return;
        sys.bpm = (uint8_t)clamp(f->p[0] * 2, 40, 240);
        {   /* its beat phase (14 bits) at sending; ours now: the difference, taken in slowly by the synth */
            uint32_t theirs = (uint32_t)(f->p[1] << 7 | f->p[2]) << 18;
            beat_req = (int32_t)(theirs - synth_beat);
            RING_PUBLISH();
            beat_req_n++;
        }
        syn_led = 1;
        syn_beat_ms = now;
        break;
    }
    case SN_HELD: {                              /* the peer's notes still held: the rest of what we heard ends */
        uint8_t held[16] = {0};
        uint32_t i, n;
        if (k >= SN_PEERS)
            return;
        for (i = 0; i < f->len && i < 16u; i++)
            for (n = 0; n < 7u; n++)
                if (f->p[i] >> n & 1u) {
                    uint32_t note = HELD_LO + 7u * i + n;
                    if (note < 128u)
                        held[note >> 3] |= (uint8_t)(1u << (note & 7u));
                }
        for (i = HELD_LO / 8u; i < 16u; i++) {
            uint8_t missing = (uint8_t)(rx_on[k][i] & ~held[i]), gone = (uint8_t)(missing & rx_miss[k][i]);
            rx_miss[k][i] = (uint8_t)(missing & ~gone);
            for (n = 0; n < 8u; n++)
                if (gone >> n & 1u) {            /* (as its note off: FUSION's moved note, ECHO's copy end too) */
                    sn_frame_t off;
                    memset(&off, 0, sizeof off);
                    off.type = SN_NOTE_OFF;
                    off.src = f->src;
                    off.len = 3;
                    off.p[0] = (uint8_t)(i * 8u + n);
                    off.p[2] = ZONE_ALL;
                    syn_deliver(ctx, &off, k);
                    syn_held_ends++;
                }
        }
        break;
    }
    default:                                     /* (HELLO: the router keeps its payload; GRAFT: not used yet) */
        break;
    }
}

static void syn_init(uint16_t id)
{
    sn_init(&syn, id, 1u);
    syn.send = syn_link_send;
    syn.deliver = syn_deliver;
    syn.lost = syn_lost;
    syn_id = syn.id;
}

/* main loop, every pass (and in its waits): frames in, the local notes out, HELLO, LEVELS, answers, GRAFT's end */
static void syn_service(void)
{
    uint8_t b[SN_FRAME_MAX + 8u];
    int n, budget = 8;
    uint32_t now = fm1_ms, k;
    syn.link_up[0] = ble_app_status() == BLE_APP_ST_READY;
    while (budget-- && (n = ble_app_sysex_take(b, sizeof b)) > 0)
        sn_rx(&syn, 0, b, (uint32_t)n, now);
    while (no_r != no_w) {                       /* the local notes: to each peer that gets them */
        net_ev_t e = net_out_q[no_r % NETQ];
        uint8_t p[3] = {e.note, e.vel, e.zones};
        RING_PUBLISH();
        no_r++;
        if (e.type == EV_ALL_OFF) {              /* (all of ours ended: so at the peers) */
            memset(tx_on, 0, sizeof tx_on);
            for (k = 0; k < SN_PEERS; k++)
                if (syn.peer[k].live && (syn_cfg(k)->send & SEND_NOTES))
                    (void)sn_send(&syn, SN_ALL_OFF, syn.peer[k].id, p, 0, now);
            continue;
        }
        tx_note(e.type == EV_NOTE_ON ? SN_NOTE_ON : SN_NOTE_OFF, e.note);
        for (k = 0; k < SN_PEERS; k++) {
            if (!syn.peer[k].live || (e.peer != 0xFFu && e.peer != k))
                continue;
            if (e.peer == 0xFFu && !(syn_cfg(k)->send & SEND_NOTES))
                continue;
            (void)sn_send(&syn, e.type == EV_NOTE_ON ? SN_NOTE_ON : SN_NOTE_OFF, syn.peer[k].id, p, 3, now);
        }
    }
    syn.hello[0] = sys.character;                /* HELLO: what this node is playing (the peers' map) */
    syn.hello[1] = sys.mode;
    syn.nhello = 2;
    sn_tick(&syn, now);
    if (now - syn_levels_ms >= 250u) {           /* LEVELS, 4 x a second, to the peers that get them */
        uint8_t p[6] = {graft.on ? graft.character : sys.character, graft.on ? graft.mode : sys.mode,
                        graft.on ? graft.lvl[0] : sys.lvl[0], graft.on ? graft.lvl[1] : sys.lvl[1],
                        graft.on ? graft.lvl[2] : sys.lvl[2], graft.on ? graft.lvl[3] : sys.lvl[3]};
        syn_levels_ms = now;
        for (k = 0; k < SN_PEERS; k++)
            if (syn.peer[k].live && (syn_cfg(k)->send & SEND_LEVELS))
                (void)sn_send(&syn, SN_LEVELS, syn.peer[k].id, p, 6, now);
    }
    if (now - syn_held_ms >= 500u) {             /* HELD, twice a second, to the peers that get notes */
        uint8_t p[16] = {0};
        uint32_t n;
        syn_held_ms = now;
        for (n = HELD_LO; n < 128u; n++)
            if (tx_on[n])
                p[(n - HELD_LO) / 7u] |= (uint8_t)(1u << ((n - HELD_LO) % 7u));
        for (k = 0; k < SN_PEERS; k++)
            if (syn.peer[k].live && (syn_cfg(k)->send & SEND_NOTES))
                (void)sn_send(&syn, SN_HELD, syn.peer[k].id, p, 16, now);
    }
    call_answer(now);
    {   /* BEAT: tempo and phase, twice a second, to the peers in COLLECTIVE (everyone sends; the lowest ID leads) */
        static uint32_t last;
        if (now - last >= 500u) {
            uint32_t ph = synth_beat >> 18;      /* (14 bits of the beat) */
            uint8_t p[3] = {(uint8_t)(sys.bpm / 2u), (uint8_t)(ph >> 7 & 127u), (uint8_t)(ph & 127u)};
            last = now;
            for (k = 0; k < SN_PEERS; k++)
                if (syn.peer[k].live && syn_cfg(k)->mode == IM_COLLECTIVE)
                    (void)sn_send(&syn, SN_BEAT, syn.peer[k].id, p, 3, now);
        }
        if (now - syn_beat_ms > 2000u)
            syn_led = 0;
    }
    if (graft.on && (graft.peer >= SN_PEERS || pcfg[graft.peer].mode != IM_GRAFT))
        graft_end();                             /* (GRAFT turned off: ours back) */
}
