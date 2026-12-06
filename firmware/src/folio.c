/* SPDX-License-Identifier: GPL-3.0-only */
/* folio.c: the play-model folios (docs/architecture/LIMINAL_PLAY_MODEL_FOLIO_UI.md): in the MANUSCRIPT lens the
 * whole 240 x 240 screen is one composition owned by the play model, drawn only from real state:
 *
 *   KEYS      f113r GLYPH      finished notes (glyph_read) written as marks, a line a phrase; held notes inked bright
 *   ORBIT     f71r ASTROLABE   the twelve keys on their circle of fifths (key_note); held and sounding positions lit,
 *                              the intervals between sounding notes as chords of the circle
 *   MYCELIUM  f3r HERBARIUM    the root (the key played) and its branches: solid while sounding, dotted while only
 *                              scheduled (PREPARED), their length the time still to go (model_snapshot)
 *   FLUX      f79r BALNEA      one channel across the register: the sounding note a pool, where it came from, the
 *                              glide between the two only while the synth really glides; the held keys as basins
 *   TOTEM     f93r APOTHECA    twelve vessels: drones, rhythm cells, chords; filled while their object is on
 *
 * No panels, no knobs, no permanent labels: the physical controls stay the controls. The one text is the status line's
 * transient message (a knob's value, a mode), at the foot, while it lasts. K1..K4 shape the ink (MATERIE the hatching,
 * LEVEN the sway, PULSE the recurrence marks, WERELD the spread), from their real values. Main loop only, bounded.
 * Included by ui.c (it uses ui.c's palette, focus and note helpers). */
static model_view_t fv;                          /* (the last coherent model snapshot) */

static int32_t fol_x_of_note(uint32_t n)         /* the register across the page (two octaves round the keys) */
{
    int32_t lo = KEY_BASE_NOTE + 12 * sys.octave - 6;
    return clamp(16 + ((int32_t)n - lo) * 208 / 24, 8, 232);
}

static uint32_t fol_env_of(uint32_t note)        /* a sounding note's envelope, 0..255 (0: not sounding) */
{
    uint32_t k, e = 0;
    for (k = 0; k < NVOICE; k++)
        if (voice[k].stage != ST_OFF && voice[k].note == note) {
            uint32_t v = (uint32_t)(voice[k].env >> 16);
            e = v > e ? v : e;
        }
    return e > 255u ? 255u : e;
}

static void fol_dotted(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c)   /* PREPARED: every 3rd pixel */
{
    int32_t i, n = (x1 > x0 ? x1 - x0 : x0 - x1) + (y1 > y0 ? y1 - y0 : y0 - y1);
    n = n < 1 ? 1 : n > 400 ? 400 : n;
    for (i = 0; i <= n; i += 3)
        cv_pset(x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n, c);
}

static void fol_margin(void)                     /* the folio's edge: ruled lines, hatching density = MATERIE */
{
    int32_t i, step = 18 - (int32_t)(sys.lvl[0] & 127u) / 10;   /* (MATERIE: denser ink) */
    cv_line(8, 6, 8, 233, T_DIM);
    cv_line(232, 6, 232, 233, T_DIM);
    for (i = 10; i < 232; i += step)
        cv_pset(4, i, T_DIM), cv_pset(236, i + step / 2, T_DIM);
    {                                            /* the acoustic grammar's seal: a tint, top left, never the layout */
        uint32_t ac = CHARACTERS[sys.character % NCHAR].acoustic;
        int32_t x = 22, y = 20;
        switch (ac) {
        case AC_HERBARIUM:                       /* a leaf */
            cv_line(x - 6, y + 6, x + 6, y - 6, T_MID);
            cv_line(x - 6, y + 6, x - 4, y - 4, T_MID);
            cv_line(x - 4, y - 4, x + 6, y - 6, T_MID);
            break;
        case AC_ASTROLABE:                       /* rays */
            for (i = 0; i < 8; i++)
                cv_line(x, y, x + (int32_t)(sine_at((uint32_t)i * 0x20000000u + 0x40000000u) * 7 >> 15),
                        y + (int32_t)(sine_at((uint32_t)i * 0x20000000u) * 7 >> 15), T_MID);
            break;
        case AC_BALNEA:                          /* water */
            for (i = 0; i < 3; i++)
                cv_line(x - 7, y - 4 + i * 4, x, y - 2 + i * 4, T_MID), cv_line(x, y - 2 + i * 4, x + 7, y - 4 + i * 4, T_MID);
            break;
        case AC_COSMOGRAPH:                      /* a rosette */
            cv_frame(x - 7, y - 7, 15, 15, T_MID);
            cv_line(x - 7, y - 7, x + 7, y + 7, T_MID);
            cv_line(x - 7, y + 7, x + 7, y - 7, T_MID);
            break;
        case AC_APOTHECA:                        /* a jar */
            cv_frame(x - 5, y - 2, 11, 9, T_MID);
            cv_line(x - 2, y - 6, x + 2, y - 6, T_MID);
            cv_line(x - 2, y - 6, x - 2, y - 2, T_MID);
            cv_line(x + 2, y - 6, x + 2, y - 2, T_MID);
            break;
        case AC_GLYPH:                           /* a looped stroke */
            cv_frame(x - 3, y - 7, 6, 6, T_MID);
            cv_line(x, y - 1, x - 3, y + 7, T_MID);
            break;
        default:                                 /* (the basic folio: a ring) */
            cv_frame(x - 4, y - 4, 9, 9, T_MID);
            break;
        }
    }
}

static void fol_keys(void)                       /* f113r GLYPH */
{
    glyph_ev_t g[GLYPH_N];
    int n = glyph_read(g, GLYPH_N), i;
    int32_t x = 222, y = 200, sway = (int32_t)(sys.lvl[1] & 127u) / 32;   /* (LEVEN: the hand's sway) */
    uint32_t k, line = 0, ph = n > 0 ? g[0].phrase : 0;
    for (i = 0; i < n && line < 7u; i++) {       /* newest first: right to left, a line up per older phrase */
        int32_t h = 4 + (int32_t)(g[i].dur_ms > 800u ? 800u : g[i].dur_ms) / 60, slant = g[i].interval / 2;
        if (g[i].kind != GLYPH_NOTE)
            continue;
        if (g[i].phrase != ph) {
            ph = g[i].phrase;
            line++;
            x = 222;
            y = 200 - (int32_t)line * 27;
        }
        cv_line(x, y, x + slant, y - h, T_MID);  /* a stroke: its height the length, its slant the interval */
        if (g[i].a % 12u == 0u || g[i].a % 12u == 7u)
            cv_frame(x - 2, y - h - 4, 4, 4, T_MID);   /* (C and G: a loop on the stroke) */
        if (g[i].a % 2u)
            cv_line(x, y - h / 2, x - 3, y - h / 2 + 2 + sway, T_DIM);
        x -= 9 + (g[i].dur_ms > 400u ? 3 : 0);
        if (x < 20)
            break;
    }
    for (k = 0; k < 12u; k++)                    /* ACTUAL: the held keys write now, bright, on the newest line */
        if (fv.held >> k & 1u) {
            int32_t xx = 222 - (int32_t)k * 3, hh = 6 + (int32_t)fol_env_of((uint32_t)key_note(k)) / 16;
            cv_line(xx, 226, xx, 226 - hh, T_ACCENT);
            cv_rect(xx - 1, 226 - hh - 2, 3, 3, T_ACCENT);
        }
    cv_line(16, 228, 224, 228, T_DIM);           /* (the line being written) */
}

static void fol_orbit(void)                      /* f71r ASTROLABE */
{
    int32_t cx = 120, cy = 116, r = 82 + (int32_t)(sys.lvl[3] & 127u) / 16;   /* (WERELD: the orbit's reach) */
    int32_t px[12], py[12];
    uint32_t k, j, lit[12] = {0};
    for (k = 0; k < 12u; k++) {                  /* a position a key, in fifths (key_note for ORBIT) */
        uint32_t pc = (uint32_t)(key_note(k) % 12 + 12) % 12u, idx = pc * 7u % 12u;
        uint32_t th = idx * 0x15555555u - 0x40000000u;
        px[k] = cx + (int32_t)((int64_t)sine_at(th + 0x40000000u) * r >> 15);
        py[k] = cy + (int32_t)((int64_t)sine_at(th) * r >> 15);
        lit[k] = (fv.held >> k & 1u) ? 2u : fol_env_of((uint32_t)key_note(k)) ? 1u : 0u;
    }
    for (k = 0; k < 24u; k++) {                  /* the ring, as ruled arcs */
        uint32_t a = k * 0x0AAAAAAAu, b = a + 0x0AAAAAAAu;
        cv_line(cx + (int32_t)((int64_t)sine_at(a + 0x40000000u) * r >> 15), cy + (int32_t)((int64_t)sine_at(a) * r >> 15),
                cx + (int32_t)((int64_t)sine_at(b + 0x40000000u) * r >> 15), cy + (int32_t)((int64_t)sine_at(b) * r >> 15),
                T_DIM);
    }
    cv_frame(cx - r / 3, cy - r / 3, 2 * (r / 3) + 1, 2 * (r / 3) + 1, T_DIM);
    for (k = 0; k < 12u; k++)                    /* intervals between sounding positions: chords of the circle */
        for (j = k + 1u; j < 12u; j++)
            if (lit[k] && lit[j])
                cv_line(px[k], py[k], px[j], py[j], lit[k] == 2u && lit[j] == 2u ? T_ACCENT : T_THEME);
    for (k = 0; k < 12u; k++) {
        cv_line(px[k], py[k], cx + (px[k] - cx) * 9 / 10, cy + (py[k] - cy) * 9 / 10, T_MID);
        if (lit[k])
            cv_rect(px[k] - 3, py[k] - 3, 7, 7, lit[k] == 2u ? T_ACCENT : T_THEME);
        else
            cv_frame(px[k] - 2, py[k] - 2, 5, 5, T_DIM);
    }
}

static void fol_mycelium(void)                   /* f3r HERBARIUM */
{
    int32_t rx = 120, ry = 214, k;
    uint32_t root_on = fv.myc_root != KB_SILENT && fol_env_of(fv.myc_root);
    cv_line(rx - 40, 222, rx + 40, 222, T_DIM);  /* (the ground) */
    for (k = -3; k <= 3; k++)
        cv_line(rx, ry, rx + k * 9, ry + 10, T_DIM);   /* (roots) */
    if (fv.myc_root == KB_SILENT)
        return;
    cv_rect(rx - 3, ry - 3, 7, 7, root_on ? T_ACCENT : T_MID);
    for (k = 0; k < (int32_t)fv.nb_sound; k++) { /* ACTUAL branches: solid, their leaf the envelope */
        int32_t bx = fol_x_of_note(fv.b_sound[k]), by = 186 - (int32_t)(fv.b_sound[k] - fv.myc_root) * 5;
        int32_t leaf = 2 + (int32_t)fol_env_of(fv.b_sound[k]) / 40;
        by = clamp(by, 24, 200);
        cv_line(rx, ry, (rx + bx) / 2, (ry + by) / 2 + 8, T_THEME);
        cv_line((rx + bx) / 2, (ry + by) / 2 + 8, bx, by, T_THEME);
        cv_frame(bx - leaf, by - leaf, 2 * leaf + 1, 2 * leaf + 1, T_ACCENT);
    }
    for (k = 0; k < (int32_t)fv.nb_wait; k++) {  /* PREPARED branches: dotted, shorter the longer they wait */
        int32_t bx = fol_x_of_note(fv.b_wait[k]), by = 186 - (int32_t)(fv.b_wait[k] - fv.myc_root) * 5;
        int32_t w = fv.b_wait_ms[k] > 1000u ? 1000 : (int32_t)fv.b_wait_ms[k];
        by = clamp(by, 24, 200);
        fol_dotted(rx, ry, rx + (bx - rx) * (1000 - w) / 1000, ry + (by - ry) * (1000 - w) / 1000, T_MID);
    }
}

static void fol_flux(void)                       /* f79r BALNEA */
{
    uint32_t k;
    int32_t y = 120, sway = (int32_t)(sys.lvl[1] & 127u) / 16;
    for (k = 0; k < 20u; k++) {                  /* the channel across the register */
        int32_t x0 = 12 + (int32_t)k * 11, x1 = x0 + 11;
        cv_line(x0, y - 10 + (int32_t)((k & 1u) ? sway : 0), x1, y - 10 + (int32_t)((k & 1u) ? 0 : sway), T_DIM);
        cv_line(x0, y + 10, x1, y + 10, T_DIM);
    }
    for (k = 0; k < fv.flux_n && k < 8u; k++) {  /* the held keys: basins below the channel */
        int32_t bx = fol_x_of_note((uint32_t)key_note(fv.flux_stack[k] % 12u));
        cv_frame(bx - 6, y + 30, 13, 9, T_MID);
        cv_line(bx, y + 11, bx, y + 30, T_DIM);
    }
    if (fv.flux_sounding == KB_SILENT || !fol_env_of(fv.flux_sounding))
        return;                                  /* (released: an empty channel) */
    {
        int32_t sx = fol_x_of_note(fv.flux_sounding), lvl = 4 + (int32_t)fol_env_of(fv.flux_sounding) / 32;
        if (fv.flux_from != KB_SILENT && fv.flux_from != fv.flux_sounding) {
            int32_t fx = fol_x_of_note(fv.flux_from);
            if (fv.flux_gliding)                 /* the glide, only while the synth really glides */
                cv_line(fx, y, sx, y, T_THEME);
            cv_frame(fx - 3, y - 3, 7, 7, T_MID);   /* (where it came from) */
        }
        cv_rect(sx - lvl, y - lvl / 2, 2 * lvl + 1, lvl + 1, T_ACCENT);   /* the pool: the sounding note */
    }
}

static void fol_totem(void)                      /* f93r APOTHECA */
{
    uint32_t k, j;
    for (k = 0; k < 12u; k++) {
        int32_t row = (int32_t)(k / 4u), col = (int32_t)(k % 4u);
        int32_t x = 30 + col * 50, y = 34 + row * 66, w = 30, h = 46;
        int on = (fv.totem_on >> k & 1u) != 0u;
        cv_line(x + 10, y, x + 20, y, T_MID);    /* the vessel: a neck and a body */
        cv_line(x + 10, y, x + 10, y + 8, T_MID);
        cv_line(x + 20, y, x + 20, y + 8, T_MID);
        cv_line(x + 10, y + 8, x, y + 18, T_MID);
        cv_line(x + 20, y + 8, x + w, y + 18, T_MID);
        cv_frame(x, y + 18, w + 1, h - 18, on ? T_THEME : T_DIM);
        if (!on)
            continue;
        for (j = 0; j < fv.totem_n[k] && j < 3u; j++) {   /* its notes: a layer each, filled by their envelopes */
            int32_t f = (int32_t)fol_env_of(fv.totem_note[k][j]) * (h - 20) / 255 / (int32_t)fv.totem_n[k];
            int32_t y0 = y + h - 1 - (int32_t)j * (h - 20) / (int32_t)fv.totem_n[k];
            cv_rect(x + 2, y0 - f, w - 3, f, j ? T_THEME : T_ACCENT);
        }
        if (row == 1)                            /* rhythm cells: PULSE's marks beside it */
            for (j = 0; j < 4u; j++)
                cv_pset(x + w + 4, y + 22 + (int32_t)j * 6, (sys.lvl[2] & 127u) > j * 32u ? T_ACCENT : T_DIM);
    }
}

static void fol_part(void)                       /* the whole composition (the canvas's cv_oy picks the rows) */
{
    fol_margin();
    switch (fv.model) {
    case PM_ORBIT: fol_orbit(); break;
    case PM_MYCELIUM: fol_mycelium(); break;
    case PM_FLUX: fol_flux(); break;
    case PM_TOTEM: fol_totem(); break;
    default: fol_keys(); break;
    }
}

static void folio_draw(void)                     /* MANUSCRIPT: the full screen, top then bottom canvas */
{
    model_view_t v;
    int home = (fm1_in.buttons & btn_bit(B_HOME)) != 0u;
    const char *msg = 0;
    if (model_snapshot(&v) == 0)
        fv = v;
    cv_begin(240, 116, T_BG);
    cv_oy = 0;
    fol_part();
    cv_blit(0, 0);
    cv_begin(240, 124, T_BG);
    cv_oy = -116;
    fol_part();
    if (home)                                    /* the one text: transient, at the foot */
        msg = "PRESETS MODEL  SELECT LENS  ALGO LINK";
    else if (ui_event_ms && fm1_ms - ui_event_ms < 2000u)
        msg = ui_event;
    cv_oy = 0;
    if (msg)
        cv_text(ink_in(&AF_S, msg, 240), 108, &AF_S, msg, T_THEME);
    cv_blit(0, 116);
}
