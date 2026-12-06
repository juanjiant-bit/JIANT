/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (JIANT EAR) The playful UI engine (docs/JIANT-EAR.es.md 0.11): every page drawn as the approved mock-up
 * (build/ui_mock2): three bands, each a canvas of its own, drawn again only when what it shows changed.
 *
 *   0..48    the header (the track's dot and number, the room in heavy letters, its sound, the tempo) and the pill tabs
 *   48..176  the room's object: the sample as ovals, the grain as a halftone, the envelope as a hill, the LFO as a pipe
 *            with a ball, the sends as shapes, the steps as dots, the mix as pills with balls, the tracks as balls; a
 *            room without one keeps its page's graph (ui_graph.c draw_graph) in the same place
 *   176..240 the four knobs: balls over the physical knobs, the value inside, a satellite round them, the name under
 *
 * The cards' values come from the pages as ever (draw_columns): draw_column records them here (pl_rec) instead of
 * drawing. Shapes: antialiased discs, rings, ellipses and round pens (Q4: 1/16 px). */

#define PL_TOP_H 48u
#define PL_MID_Y 48u
#define PL_MID_H 128u
#define PL_BOT_Y 176u
#define PL_BOT_H 64u

/* ---------------------------------------------------------------- shapes --- */
static uint32_t pl_isqrt(uint32_t v)
{
    uint32_t r = 0, b = 1u << 30;
    while (b > v) b >>= 2;
    while (b) {
        if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1;
        b >>= 2;
    }
    return r;
}
static uint16_t pl_px(int32_t x, int32_t y)                /* the canvas's pixel (its colour) */
{
    y += cv_oy;
    if ((uint32_t)x >= cv_w || (uint32_t)y >= cv_h) return 0;
    return swap16(cv_px[(uint32_t)y * cv_w + (uint32_t)x]);
}
static uint16_t pl_mul(uint16_t a, uint16_t b)            /* multiply, as the mock-up's overlapping balls */
{
    uint32_t r = ((a >> 11) * (b >> 11)) / 31u, g = (((a >> 5) & 63u) * ((b >> 5) & 63u)) / 63u, l = ((a & 31u) * (b & 31u)) / 31u;
    return (uint16_t)(r << 11 | g << 5 | l);
}
/* a disc (Q4 centre and radius), a = 0..256 its opacity; mul: multiplied with what lies under it */
static __attribute__((noinline)) void pl_disc(int32_t cx, int32_t cy, int32_t r, uint16_t c, int32_t a, int mul)
{
    int32_t x0 = (cx - r) >> 4, x1 = (cx + r) >> 4, y0 = (cy - r) >> 4, y1 = (cy + r) >> 4, x, y;
    if (r <= 0) return;
    if (y0 + cv_oy < 0) y0 = -cv_oy;
    if (y1 + cv_oy >= (int32_t)cv_h) y1 = (int32_t)cv_h - 1 - cv_oy;
    if (x0 < 0) x0 = 0;
    if (x1 >= (int32_t)cv_w) x1 = (int32_t)cv_w - 1;
    for (y = y0; y <= y1; y++)
        for (x = x0; x <= x1; x++) {
            int32_t dx = x * 16 + 8 - cx, dy = y * 16 + 8 - cy, d2 = dx * dx + dy * dy, k;
            if (d2 >= (r + 8) * (r + 8)) continue;
            k = d2 <= (r - 8) * (r - 8) ? 256 : (r + 8 - (int32_t)pl_isqrt((uint32_t)d2)) * 16;
            if (k > 256) k = 256;
            og_plot(x, y, mul ? pl_mul(pl_px(x, y), c) : c, k * a >> 8);
        }
}
/* a ring: radius r, w wide (Q4) */
static __attribute__((noinline)) void pl_ring(int32_t cx, int32_t cy, int32_t r, int32_t w, uint16_t c, int32_t a)
{
    int32_t ro = r + w / 2 + 8, x0 = (cx - ro) >> 4, x1 = (cx + ro) >> 4, y0 = (cy - ro) >> 4, y1 = (cy + ro) >> 4, x, y;
    for (y = y0; y <= y1; y++)
        for (x = x0; x <= x1; x++) {
            int32_t dx = x * 16 + 8 - cx, dy = y * 16 + 8 - cy, d = (int32_t)pl_isqrt((uint32_t)(dx * dx + dy * dy)) - r, k;
            if (d < 0) d = -d;
            k = (w / 2 + 8 - d) * 16;
            if (k <= 0) continue;
            og_plot(x, y, c, (k > 256 ? 256 : k) * a >> 8);
        }
}
/* an ellipse, its half axes rx, ry (Q4) */
static __attribute__((noinline)) void pl_oval(int32_t cx, int32_t cy, int32_t rx, int32_t ry, uint16_t c, int32_t a)
{
    int32_t x0 = (cx - rx) >> 4, x1 = (cx + rx) >> 4, y0 = (cy - ry) >> 4, y1 = (cy + ry) >> 4, x, y, rm = rx < ry ? rx : ry;
    if (rx <= 0 || ry <= 0) return;
    for (y = y0; y <= y1; y++)
        for (x = x0; x <= x1; x++) {
            int32_t dx = x * 16 + 8 - cx, dy = y * 16 + 8 - cy, k;
            int32_t u = dx * 4096 / rx, v = dy * 4096 / ry, q = (u * u >> 12) + (v * v >> 12);   /* (d^2, Q12) */
            /* (1 - d) * the smaller half axis: the edge's distance, near enough at the edge (d^2 ~ 1 - 2 (1 - d)) */
            k = (4096 - q) * rm / 8192 * 16 + 128;
            if (k <= 0) continue;
            og_plot(x, y, c, (k > 256 ? 256 : k) * a >> 8);
        }
}
/* a round pen from (x0, y0) to (x1, y1), r its half width (Q4) */
static void pl_seg(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t r, uint16_t c)
{
    int32_t dx = x1 - x0, dy = y1 - y0, ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy, st = r > 32 ? r / 2 : 16,
            n = (ax > ay ? ax : ay) / st + 1, s;
    for (s = 0; s <= n; s++)
        pl_disc(x0 + dx * s / n, y0 + dy * s / n, r, c, 256, 0);
}
static void pl_pill(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c, uint16_t under)
{
    cv_rrect(x, y, w, h, (w < h ? w : h) / 2, c, under);
}
/* black text on a light colour, cream on a dark one */
static uint16_t pl_ink(uint16_t bg)
{
    uint32_t l = (bg >> 11) * 2u * 77u + ((bg >> 5) & 63u) * 150u + (bg & 31u) * 2u * 29u;   /* (0 .. ~16000) */
    return l > 7600u ? RM_BLACK : RM_CREAM;
}
#define PL_Q(v) ((int32_t)(v) * 16)
#define PL_CAPY(F, cy) ((cy) - AF_##F##_CAP_H / 2 - AF_##F##_CAP_Y)   /* the line top that centres F's capitals on cy */
static void pl_text_c(int32_t cx, int32_t cy, const aafont_t *f, int big, const char *s, uint16_t fg, uint16_t bg)
{
    int32_t y = big ? PL_CAPY(M, cy) : PL_CAPY(S, cy);
    cv_text_on(cx + ink_in(f, s, 0), y, f, s, fg, bg);
}

/* ---------------------------------------------------------------- the cards --- */
static struct { char l[12], v[16]; int16_t r; uint8_t hot; } pl_card[4];
static uint8_t pl_rec;                                  /* draw_column records (the bands draw) */
static void pl_record(uint32_t c, const char *label, const char *val, const char *unit, int32_t ratio, int hot)
{
    char v[24];
    if (c >= 4u) return;
    str_cpy(v, val, sizeof v);
    if (unit[0] && !str_eq(unit, "%") && !str_eq(unit, label) && text_w(&AF_S, v) + text_w(&AF_S, unit) <= 34) {
        str_cat(v, unit, sizeof v - str_len(v));       /* "18MS", "1.2HZ": the unit where the ball has room */
    }
    str_cpy(pl_card[c].l, label, sizeof pl_card[c].l);
    str_cpy(pl_card[c].v, v, sizeof pl_card[c].v);
    pl_card[c].r = (int16_t)ratio;
    pl_card[c].hot = (uint8_t)hot;
}
static uint32_t pl_cards_sig(void)
{
    uint32_t c, h = 0x811C9DC5u + ux.gen * 31u;
    for (c = 0; c < 4u; c++)
        h = str_hash(str_hash(h ^ (uint32_t)(pl_card[c].r + 7) * 2654435761u ^ pl_card[c].hot * 97u, pl_card[c].l), pl_card[c].v);
    return h;
}
/* the four balls: centres 30 + 60 c (the knobs under them), r 20; the satellite 135 .. 405 degrees, 25 out */
static void play_bot(void)
{
    static uint32_t drawn;
    uint32_t c, sig = pl_cards_sig() + room_now * 7919u;
    if (!ui.force && sig == drawn) return;
    drawn = sig;
    cv_begin(240, PL_BOT_H, T_BG);
    for (c = 0; c < 4u; c++) {
        const char *l = pl_card[c].l, *v = pl_card[c].v;
        int32_t cx = 30 + 60 * (int32_t)c, cy = 26, r = pl_card[c].hot ? 21 : 20;
        uint16_t bc = room_k[c], vc;
        const aafont_t *f = &AF_M;
        if (!l[0] && !v[0]) continue;
        if (pl_card[c].hot) bc = bc == RM_BLACK || T_BG == RM_BLACK ? T_ACCENT : RM_BLACK;
        if (bc == T_BG) bc = ux_mix(T_BG, T_TEXT, 20);  /* (a ball the ground's colour: lifted off it) */
        vc = pl_ink(bc);
        if (!v[0]) {                                   /* an action (LOAD, SAVE): a ring, OCT+ does it */
            pl_ring(PL_Q(cx) + 8, PL_Q(cy) + 8, PL_Q(r - 2), PL_Q(4), bc, 256);
            pl_disc(PL_Q(cx) + 8, PL_Q(cy) + 8, PL_Q(5), bc, 256, 0);
        } else
        pl_disc(PL_Q(cx) + 8, PL_Q(cy) + 8, PL_Q(r), bc, 256, 0);
        if (pl_card[c].r >= 0) {                       /* the satellite: where the value stands */
            uint32_t ang = (uint32_t)(0x6000 + (int32_t)pl_card[c].r * 0xC000 / 1000) & 0xFFFFu;   /* 135 + 270 r degrees */
            int32_t sx = PL_Q(cx) + 8 + (og_cos(ang) * 25 * 16 >> 15), sy = PL_Q(cy) + 8 + (og_sin(ang) * 25 * 16 >> 15);
            pl_disc(sx, sy, 72, T_TEXT, 256, 0);
        }
        if (text_w(f, v) > 34) f = &AF_S;
        {
            char b[16];
            text_fit(b, sizeof b, v, f, 38);
            pl_text_c(cx, cy, f, f == &AF_M, b, vc, bc);
        }
        {
            char b[12];
            text_fit(b, sizeof b, l, &AF_S, 58);
            pl_text_c(cx, 57, &AF_S, 0, b, pl_card[c].hot ? T_TEXT : ux_mix(T_BG, T_TEXT, 75), T_BG);
        }
    }
    cv_blit(0, PL_BOT_Y);
}

/* ---------------------------------------------------------------- the header and the tabs --- */
static const char *pl_room_word(void)
{
    static const char W[RM_N][8] = {"TRACKS", "EDIT", "ENV", "LFO", "FX", "SEQ", "SCALE", "ARP", "MIX", "SAVE", "MENU"};
    return W[room_now % RM_N];
}
static int pl_trk_room(void) { return room_now == RM_EDIT || room_now == RM_ENV || room_now == RM_LFO || room_now == RM_SEQ ||
                                      room_now == RM_SCL || room_now == RM_ARP; }
static void play_top(void)
{
    static uint32_t drawn;
    char ttl[24], sub[24], bpm[8];
    const char *nm[8], *tab[8];
    uint8_t cnt[8];
    uint32_t lv = 0, at = 0, n = lz_on() ? tabs_now(nm, tab, cnt, &lv, &at) : 0u, k, sig, first = 0;
    uint16_t tc = trk_col(song.sel), mid = ux_mix(T_BG, T_TEXT, 60), pc = room_now == RM_LFO ? T_THEME : T_TEXT;
    int32_t x;
    sub[0] = 0;
    if (room_now == RM_EDIT) {                          /* EDIT: the sound's name, the engine under it */
        sound_name(TSEL, ttl);
        if (!ttl[0]) str_cpy(ttl, "EDIT", sizeof ttl);
        str_cpy(sub, trk_engp(TSEL)->name, sizeof sub);
    } else {
        str_cpy(ttl, room_now == RM_SEQ && n ? nm[lv] : pl_room_word(), sizeof ttl);   /* (SEQ: STEP, EUCLID ..) */
        if (pl_trk_room()) sound_name(TSEL, sub);
        if (!sub[0] && pl_trk_room()) str_cpy(sub, trk_engp(TSEL)->name, sizeof sub);
    }
    if (ui.msg_t) str_cpy(sub, ui.msg, sizeof sub);    /* a message: where the sound's name was */
    fmt_int(bpm, song.g[G_BPM]);
    sig = str_hash(str_hash(str_hash(song.sel * 131u + room_now * 7u + ux.gen * 977u, ttl), sub), bpm) +
          (uint32_t)song.playing * 3u + (song.rec != 0u) * 5u + (uint32_t)ui.msg_t * 0u + lv * 40503u + n * 7919u;
    for (k = 0; k < n; k++) sig = (sig ^ str_hash(k, nm[k])) * 16777619u;
    if (!ui.force && sig == drawn) return;
    drawn = sig;
    cv_begin(240, PL_TOP_H, T_BG);
    {   /* the track's dot and number */
        char d[2] = {(char)('1' + song.sel % NTRK), 0};
        pl_disc(PL_Q(16) + 8, PL_Q(15) + 8, PL_Q(9) + 8, tc, 256, 0);
        pl_text_c(16, 15, &AF_S, 0, d, pl_ink(tc), tc);
    }
    {   /* the tempo at the right; playing: a triangle before it, REC: a dot */
        int32_t w = text_w(&AF_M, bpm), bx = 232 - w;
        cv_text_on(bx, PL_CAPY(M, 15), &AF_M, bpm, T_TEXT, T_BG);
        x = bx - 6;
        if (song.playing) {
            int32_t r;
            for (r = 0; r < 9; r++) cv_rect(x - 7, 11 + r, 1 + (4 - (r < 4 ? 4 - r : r - 4)) * 6 / 4, 1, T_TEXT);
            x -= 11;
        }
        if (song.rec) {
            pl_disc(PL_Q(x - 4) + 8, PL_Q(15) + 8, PL_Q(4), T_BG == RM_RED ? RM_BLACK : RM_RED, 256, 0);
            x -= 11;
        }
    }
    {   /* the room in heavy letters, its sound lighter after it */
        char b[24];
        int32_t e;
        text_fit(b, sizeof b, ttl, &AF_M, x - 40);
        e = cv_text_on(32, PL_CAPY(M, 15), &AF_M, b, T_TEXT, T_BG);
        if (sub[0] && x - (e + 6) > 20) {
            text_fit(b, sizeof b, sub, &AF_S, x - (e + 6) - 4);
            cv_text_on(e + 6, PL_CAPY(M, 15) + AF_M_CAP_Y + AF_M_CAP_H - AF_S_CAP_H - AF_S_CAP_Y, &AF_S, b,
                       ui.msg_t ? T_TEXT : mid, T_BG);
        }
    }
    if (n) {   /* the tabs: words, the open one in a pill */
        if (n > 5u) { first = lv < 2u ? 0u : lv + 3u > n ? n - 5u : lv - 2u; n = 5u; }
        for (k = 0; k < n; k++) {
            int32_t w = 232 / (int32_t)n, cx = 4 + w * (int32_t)k + w / 2;
            const char *s = nm[first + k];
            char b[16];
            int on = first + k == lv;
            if (tab[first + k] && text_w(&AF_S, s) > w - 10) s = tab[first + k];
            if (on) pl_pill(cx - w / 2 + 3, 30, w - 6, 18, pc, T_BG);
            text_fit(b, sizeof b, s, &AF_S, w - 8);
            pl_text_c(cx, 39, &AF_S, 0, b, on ? T_BG : ux_mix(T_BG, T_TEXT, 55), on ? pc : T_BG);
        }
    }
    cv_blit(0, 0);
}

/* ---------------------------------------------------------------- the rooms' objects --- */
static uint32_t pl_mid_sig;
static uint32_t pl_mid_kind;
enum { PM_NONE, PM_HOME, PM_SAMPLE, PM_GRAIN, PM_ENV, PM_LFO, PM_FX, PM_STEP, PM_MIX };
static uint32_t pl_kind(void)
{
    const page_t *pg = cur_page();
    if (ui.home) return lz_level() == 0u ? PM_HOME : PM_NONE;
    if (pg->fam == FAM_EDIT && str_eq(pg->title, "EDIT 1")) {
        const engine_t *e = trk_engp(TSEL);
        return e == &ENG_SAMPLE ? PM_SAMPLE : e == &ENG_GRAIN ? PM_GRAIN : PM_NONE;
    }
    if (pg->graph == GR_ADSR && pg->fam == FAM_ENV) return PM_ENV;
    if (pg->graph == GR_LFO) return PM_LFO;
    if (pg->graph == GR_FX) return PM_FX;
    if (pg->graph == GR_ROLL && str_eq(pg->title, "STEP")) return PM_STEP;
    if (pg->graph == GR_TRK) return PM_MIX;
    return PM_NONE;
}
static int32_t pl_r(uint32_t c) { return pl_card[c & 3u].r < 0 ? 0 : pl_card[c & 3u].r; }   /* a card's 0..1000 */

static void pm_home(void)
{
    static const uint8_t P[6][2] = {{62, 46}, {128, 30}, {184, 52}, {100, 88}, {160, 94}, {210, 96}};
    uint32_t k, sel = song.sel % NTRK;
    for (k = 0; k < NTRK; k++) {                        /* the six tracks, multiplied where they cross */
        const track_t *t = &trk[k];
        int32_t r = 12 + (int32_t)trk_level(k) * 16 / 127 + (k == sel ? 5 : 0);
        if (song.playing && t->seq_active && t->step[seq_src(t, t->seq_idx) % NSTEP].time == ST_NOTE &&
            (t->step[seq_src(t, t->seq_idx) % NSTEP].n || t->step[seq_src(t, t->seq_idx) % NSTEP].hit))
            r += 3;                                     /* (a beat: it swells) */
        if (t->p[P_MUTE]) r = r * 2 / 3;
        pl_disc(PL_Q(P[k][0]), PL_Q(P[k][1]), PL_Q(r), t->p[P_MUTE] ? ux_mix(T_BG, TRK_COL[k], 35) : TRK_COL[k], 236, 1);
        if (k == sel) {                                 /* the one chosen: a dashed ring round it */
            int32_t a;
            for (a = 0; a < 65536; a += 65536 / 28)
                pl_disc(PL_Q(P[k][0]) + og_cos((uint32_t)a) * (r + 5) * 16 / 32768, PL_Q(P[k][1]) + og_sin((uint32_t)a) * (r + 5) * 16 / 32768,
                        22, T_TEXT, 256, 0);
        }
    }
    for (k = 0; k < NTRK; k++) {
        char d[2] = {(char)('1' + k), 0};
        uint16_t under = pl_px(P[k][0], P[k][1]);
        if (k == sel) {
            char nm[16];
            pl_text_c(P[k][0], P[k][1] - 4, &AF_M, 1, d, RM_BLACK, under);
            sound_name(&trk[k], nm);
            if (!nm[0]) str_cpy(nm, trk_engp(&trk[k])->name, sizeof nm);
            text_fit(nm, sizeof nm, nm, &AF_S, 56);
            pl_text_c(P[k][0], P[k][1] + 12, &AF_S, 0, nm, RM_BLACK, pl_px(P[k][0], P[k][1] + 12));
        } else
            pl_text_c(P[k][0], P[k][1], &AF_S, 0, d, RM_BLACK, under);
    }
}
static void pm_sample(void)
{
    const track_t *t = TSEL;
    const smp_t *s = smp_get((uint32_t)clamp(t->p[P_E0], 0, 15));
    int32_t st = t->p[P_E1], ln = t->p[P_E2], i, b0, b1, cx0 = 16, dx = 152;   /* (x = 16 + 15.2 i) */
    uint32_t nb = s && s->fr ? s->fr / SMP_BLK : 0u;
    int32_t pk[14], mx = 1;
    char b[24];
    for (i = 0; i < 14; i++) {                          /* the loudness of each fourteenth: the blocks' heads */
        uint32_t a = nb * (uint32_t)i / 14u, e = nb * (uint32_t)(i + 1) / 14u, j;
        int32_t m = 0;
        for (j = a; j < e && s; j++) {
            int32_t v = s->fmt == SMP_ULAW ? EAR_ULAW[s->d[j * SMP_BLK]] : (int16_t)(s->d[j * SMP_BB] | s->d[j * SMP_BB + 1u] << 8);
            if (v < 0) v = -v;
            if (v > m) m = v;
        }
        pk[i] = m;
        if (m > mx) mx = m;
    }
    b0 = st * 14 / 128;
    b1 = (st + (127 - st) * ln / 127) * 14 / 128;
    for (i = 0; i < 14; i++) {
        int32_t h = 10 + pk[i] * 80 / mx, in = i >= b0 && i <= b1;
        pl_oval(PL_Q(cx0) + i * dx * 16 / 10, PL_Q(68), PL_Q(7), h * 8, in ? T_THEME : ux_mix(T_BG, T_TEXT, 35), 256);
    }
    {   /* START and LENGTH: a yellow bracket under them; the head a red dot */
        int32_t xa = cx0 + b0 * dx / 10 - 9, xb = cx0 + b1 * dx / 10 + 5;
        pl_pill(xa, 112, 4, 12, T_ACCENT, T_BG);
        pl_pill(xb, 112, 4, 12, T_ACCENT, T_BG);
        pl_pill(xa, 118, xb - xa + 4, 3, T_ACCENT, T_BG);
        pl_disc(PL_Q(cx0 + b0 * dx / 10) + 8, PL_Q(68), PL_Q(6), RM_RED, 256, 0);
    }
    str_cpy(b, "SLOT ", sizeof b);
    fmt_cat(b, t->p[P_E0] + 1);
    if (s && s->fr) {
        str_cat(b, " \xB7 ", sizeof b);
        fmt_cat(b, (int32_t)(44 >> s->sh));
        str_cat(b, "K", sizeof b);
    }
    cv_text_on(16, PL_CAPY(S, 10), &AF_S, b, ux_mix(T_BG, T_TEXT, 60), T_BG);
}
static uint32_t pl_rnd;
static uint32_t pl_rand(void) { pl_rnd = pl_rnd * 1103515245u + 12345u; return pl_rnd >> 16; }
static void pm_grain(void)
{
    const track_t *t = TSEL;
    int32_t x, y, spray = 40 + t->p[P_E3] * 50 / 127, dens = 30 + t->p[P_E2] * 70 / 127, size = 3 + t->p[P_E1] * 3 / 127;
    pl_rnd = 7;
    for (y = 0; y < 10; y++)
        for (x = 0; x < 19; x++) {
            int32_t px = 12 + x * 12 + (y & 1) * 6, py = 14 + y * 11, dx = px - 118, dy = (py - 64) * 14 / 10;
            int32_t d2 = (dx * dx + dy * dy) * 100 / (spray * spray), r = (100 - d2) * size * 16 / 100;   /* (Q4) */
            if ((int32_t)(pl_rand() % 100u) >= dens) r = r / 2;
            if (r > 10) pl_disc(PL_Q(px), PL_Q(py), r, T_TEXT, 256, 0);
        }
    if (song.playing) {                /* the grains sounding: coloured dots in the cloud */
        pl_rnd = ui.frame / 4u + 1u;
        for (x = 0; x < 3; x++)
            pl_disc(PL_Q(118 + (int32_t)(pl_rand() % 120u) - 60), PL_Q(64 + (int32_t)(pl_rand() % 60u) - 30), PL_Q(5 + x * 2),
                    x == 1 ? RM_COBALT : RM_RED, 230, 0);
    } else {
        pl_disc(PL_Q(150), PL_Q(52), PL_Q(10), RM_RED, 230, 0);
        pl_disc(PL_Q(96), PL_Q(78), PL_Q(6), RM_COBALT, 230, 0);
    }
}
/* the hill's height at x: up the attack, down the decay to the sustain, along it, down the release (eased) */
static int32_t pl_ease(int32_t a, int32_t b, int32_t x, int32_t x0, int32_t x1)   /* a .. b over x0 .. x1, smooth */
{
    int32_t u;
    if (x1 <= x0) return b;
    u = (x - x0) * 32768 / (x1 - x0);
    u = (int32_t)(32768 - og_cos((uint32_t)u >> 1)) / 2;   /* (1 - cos(pi u)) / 2 */
    return a + (b - a) * u / 32768;
}
static void pm_env(void)
{
    int32_t base = 122, top = 16, x1 = 14 + 8 + pl_r(0) * 60 / 1000, x2 = x1 + 10 + pl_r(1) * 50 / 1000,
            ys = base - pl_r(2) * (base - top) / 1000, x3 = 228 - (10 + pl_r(3) * 60 / 1000), x;
    if (x3 < x2 + 8) x3 = x2 + 8;
    for (x = 14; x <= 228; x++) {
        int32_t y = x < x1 ? pl_ease(base, top, x, 14, x1) : x < x2 ? pl_ease(top, ys, x, x1, x2) : x < x3 ? ys : pl_ease(ys, base, x, x3, 228);
        cv_rect(x, y, 1, base - y + 1, T_TEXT);
    }
    for (x = 16; x < x1; x += 6) {                      /* the attack's dotted line */
        int32_t y = pl_ease(base, top, x, 14, x1) - 0;
        pl_disc(PL_Q(x), PL_Q(y + 3), 26, RM_BLACK, 256, 0);
    }
    pl_disc(PL_Q(x1), PL_Q(top), PL_Q(8), pl_card[0].hot ? RM_BLACK : room_k[0], 256, 0);
    pl_disc(PL_Q(x2), PL_Q(ys), PL_Q(8), pl_card[1].hot || pl_card[2].hot ? RM_BLACK : room_k[2], 256, 0);
    pl_disc(PL_Q(x3), PL_Q(ys), PL_Q(8), pl_card[3].hot ? RM_BLACK : room_k[3], 256, 0);
}
static void pm_lfo(void)
{
    const track_t *t = TSEL;
    static const char DN[4][7] = {"PITCH", "FILTER", "SHAPE", "AMP"};
    static const uint8_t DP[4] = {P_LD_PIT, P_LD_FLT, P_LD_SHP, P_LD_AMP};
    uint32_t span = 0xFFFFFFFFu / 147u, ph0 = t->lfo_ph - 50u * span, k;   /* (1.5 cycles across) */
    int32_t x, px = 0, py = 0, val;
    for (x = 0; x <= 220; x += 4) {                     /* the pipe */
        int32_t y = 64 - lfo_wave((track_t *)t, ph0 + (uint32_t)x * span) * 38 / 32768;
        if (x) pl_seg(PL_Q(10 + px), PL_Q(py), PL_Q(10 + x), PL_Q(y), PL_Q(5), T_THEME);
        px = x;
        py = y;
    }
    val = mulq15(t->lfo_val, t->lfo_fade);
    for (k = 4; k-- > 0;) {                             /* the ball riding it, its trail */
        int32_t y = 64 - lfo_wave((track_t *)t, t->lfo_ph - k * span * 4u) * 38 / 32768 - 13;
        if (!k) y = 64 - val * 38 / 32768 - 13;
        pl_disc(PL_Q(60 - (int32_t)k * 9), PL_Q(y + (int32_t)k * 2), PL_Q(7) - (int32_t)k * 22, T_ACCENT, 256 - (int32_t)k * 56, 0);
    }
    for (k = 0; k < 4u; k++)                            /* where it goes: the first destination it has */
        if (t->p[DP[k]]) {
            char b[12] = "> ";
            str_cat(b, DN[k], sizeof b);
            pl_pill(150, 10, 76, 18, T_ACCENT, T_BG);
            pl_text_c(188, 19, &AF_S, 0, b, pl_ink(T_ACCENT), T_ACCENT);
            break;
        }
}
static void pm_fx(void)
{
    /* the cards: CHORUS DELAY SPACE DIST (FX's SENDS); each shape grows with its knob */
    int32_t ch = pl_r(0), dl = pl_r(1), sp = pl_r(2), ds = pl_r(3), i, amp = 4 + ds * 14 / 1000;
    uint16_t lc = ux_mix(T_BG, T_TEXT, 80);
    for (i = 0; i < 4; i++)                             /* DIST: a zigzag */
        pl_seg(PL_Q(14 + i * 10), PL_Q(i & 1 ? 38 - amp : 38 + amp), PL_Q(24 + i * 10), PL_Q(i & 1 ? 38 + amp : 38 - amp), 56, RM_RED);
    for (i = 0; i < 5; i++)                             /* DELAY: balls that shrink */
        pl_disc(PL_Q(84 + i * 13), PL_Q(38), PL_Q(13) - i * (40 - dl * 20 / 1000), RM_YEL, 256 - i * (60 - dl * 30 / 1000), 0);
    for (i = 4; i >= 0; i--)                            /* SPACE: rings */
        pl_ring(PL_Q(192), PL_Q(38), PL_Q(4 + i * (3 + sp * 4 / 1000)), PL_Q(4), RM_SKY, 256 - i * 40);
    {   /* CHORUS: two circles crossing, further apart the deeper */
        int32_t d = 6 + ch * 14 / 1000;
        pl_disc(PL_Q(117 - d), PL_Q(92), PL_Q(18), RM_PINK, 240, 0);
        pl_disc(PL_Q(117 + d), PL_Q(92), PL_Q(18), RM_COBALT, 200, 0);
    }
    pl_text_c(34, 72, &AF_S, 0, "DIST", lc, T_BG);
    pl_text_c(106, 66, &AF_S, 0, "DELAY", lc, T_BG);
    pl_text_c(192, 76, &AF_S, 0, "SPACE", lc, T_BG);
    pl_text_c(117, 121, &AF_S, 0, "CHORUS", lc, T_BG);
}
static void pm_step(void)
{
    const track_t *t = TSEL;
    uint32_t i, base = (uint32_t)ui.bank * 16u, len = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP), pl = song.playing ? seq_src(t, t->seq_idx) : 0xFFFFu;
    uint16_t mid = ux_mix(T_BG, T_TEXT, 60);
    for (i = 0; i < 16u; i++) {
        const step_t *s = &t->step[(base + i) % NSTEP];
        int32_t x = 24 + (int32_t)(i & 7u) * 55 / 2, y = 32 + (int32_t)(i >> 3) * 52;
        int has = s->time == ST_NOTE && (s->n || s->hit), cur = base + i == ui.cursor, out = base + i >= len;
        if (has) pl_disc(PL_Q(x), PL_Q(y), PL_Q(12), out ? ux_mix(T_BG, T_TEXT, 30) : T_TEXT, 256, 0);
        else if (s->time == ST_TIE) pl_pill(x - 12, y - 5, 24, 10, ux_mix(T_BG, T_TEXT, 50), T_BG);
        else pl_ring(PL_Q(x), PL_Q(y), PL_Q(10), 40, out ? ux_mix(T_BG, T_TEXT, 30) : T_TEXT, 256);
        if (has && (s->flags & SF_ACCENT || s->acc)) pl_pill(x - 5, y - 4, 10, 8, T_BG, T_TEXT);
        if (s->probability && s->probability < 100u) pl_disc(PL_Q(x + 8), PL_Q(y - 9), PL_Q(5), RM_COBALT, 256, 0);
        if (base + i == pl && !cur) pl_ring(PL_Q(x), PL_Q(y), PL_Q(15), 40, T_ACCENT, 256);
        if (cur) {
            char d[4];
            fmt_int(d, (int32_t)(base + i) + 1);
            pl_disc(PL_Q(x), PL_Q(y), PL_Q(15), T_ACCENT, 240, 0);
            pl_text_c(x, y, &AF_S, 0, d, pl_ink(T_ACCENT), T_ACCENT);
        }
    }
    cv_text_on(24, PL_CAPY(S, 122), &AF_S, "ACCENT", mid, T_BG);
    pl_disc(PL_Q(86), PL_Q(122), PL_Q(4), RM_COBALT, 256, 0);
    cv_text_on(94, PL_CAPY(S, 122), &AF_S, "CHANCE", mid, T_BG);
}
static void pm_mix(void)
{
    uint32_t k, sel = song.sel % NTRK;
    for (k = 0; k < NTRK; k++) {
        int32_t x = 30 + (int32_t)k * 36, l = (int32_t)trk_level(k), y = 112 - l * 96 / 127;
        uint16_t bc = k == sel ? T_TEXT : TRK_COL[k];
        char d[2] = {(char)('1' + k), 0};
        pl_pill(x - 7, 12, 14, 104, ux_mix(T_BG, T_TEXT, 10), T_BG);
        if (!trk[k].p[P_MUTE]) pl_pill(x - 7, y, 14, 116 - y, TRK_COL[k], ux_mix(T_BG, T_TEXT, 10));
        pl_disc(PL_Q(x) + 8, PL_Q(y + 7), PL_Q(13), trk[k].p[P_MUTE] ? ux_mix(T_BG, T_TEXT, 30) : bc, 256, 0);
        pl_text_c(x, y + 7, &AF_S, 0, d, pl_ink(bc), bc);
    }
}
/* the object's signature: what it shows (it is drawn again when that changes) */
static uint32_t pm_sig(uint32_t kind)
{
    const track_t *t = TSEL;
    uint32_t h = kind * 2654435761u + pl_cards_sig() + song.sel * 977u + ux.gen * 31u + (uint32_t)song.playing * 7u, k;
    switch (kind) {
    case PM_HOME:
    case PM_MIX:
        for (k = 0; k < NTRK; k++)
            h = h * 31u + trk_level(k) * 3u + (uint32_t)trk[k].p[P_MUTE] + (song.playing ? seq_src(&trk[k], trk[k].seq_idx) * 101u : 0u);
        break;
    case PM_SAMPLE: h += (uint32_t)t->p[P_E0] * 7u + (uint32_t)t->p[P_E1] * 131u + (uint32_t)t->p[P_E2] * 1031u; break;
    case PM_GRAIN: h += (uint32_t)t->p[P_E1] * 7u + (uint32_t)t->p[P_E2] * 131u + (uint32_t)t->p[P_E3] * 1031u + (song.playing ? ui.frame / 4u : 0u); break;
    case PM_LFO: h += (t->lfo_ph >> 25) + (uint32_t)t->p[P_LD_PIT] + (uint32_t)t->p[P_LD_FLT] * 3u + (uint32_t)t->p[P_LD_SHP] * 5u + (uint32_t)t->p[P_LD_AMP] * 7u; break;
    case PM_STEP:
        h += ui.cursor * 7919u + ui.bank * 31u + (song.playing ? seq_src(t, t->seq_idx) * 13u : 0u) + (uint32_t)t->p[P_SLEN];
        for (k = 0; k < 16u; k++) {
            const step_t *s = &t->step[(ui.bank * 16u + k) % NSTEP];
            h = h * 33u + s->time * 5u + s->n + s->hit * 7u + s->flags + s->acc + s->probability * 3u;
        }
        break;
    default: break;
    }
    return h;
}
/* the panel: the room's object; 0 = none (the page's graph there) */
static int play_mid(void)
{
    uint32_t kind = pl_kind(), sig;
    if (kind == PM_NONE) {
        if (pl_mid_kind != PM_NONE) ui.force = 1;       /* (the graph's own redraw follows) */
        pl_mid_kind = PM_NONE;
        return 0;
    }
    sig = pm_sig(kind);
    if (!ui.force && kind == pl_mid_kind && sig == pl_mid_sig) return 1;
    pl_mid_kind = kind;
    pl_mid_sig = sig;
    cv_begin(240, PL_MID_H, T_BG);
    switch (kind) {
    case PM_HOME: pm_home(); break;
    case PM_SAMPLE: pm_sample(); break;
    case PM_GRAIN: pm_grain(); break;
    case PM_ENV: pm_env(); break;
    case PM_LFO: pm_lfo(); break;
    case PM_FX: pm_fx(); break;
    case PM_STEP: pm_step(); break;
    case PM_MIX: pm_mix(); break;
    default: break;
    }
    cv_blit(0, PL_MID_Y);
    return 1;
}
