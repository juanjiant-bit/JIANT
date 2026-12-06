/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (0.8.5) HOME's lens (ui_lens.c), in the lens's panel (240 x 140 at y 84). Included by ui_graph.c after ui_level.c.
 * (JIANT EAR) the creatures and the visuals gone (ECO's beings, BEING's, VISUAL's figures): the same pages, plain:
 *   TRACKS  the six tracks in a row, each a level ring in its colour with its number and its sound's engine under it,
 *           the selected one larger; muted, asleep: dim. LIFE (V10.7.62): a line from each track to the one it moves;
 *           LIFE / MACROS: the page's name large, its state under it
 *   TRACK   the selected track's ring large in the middle, its four HOME knobs as organs at the corners (a gauge each,
 *           its name), the sound's name under it */
static int eco_off(uint32_t c) { return trk[c].p[P_MUTE] || c >= trk_live; }   /* (muted, or asleep: TRACKS 4) */
static void lz_arc(int32_t cx, int32_t cy, int32_t r, int32_t w, int32_t f, uint16_t tc, uint16_t vc)
{
    int32_t k, i;
    for (k = 0; k < w; k++) {
        int32_t rr = (r - k) * 16, px = 0, py = 0;
        for (i = 0; i <= 18; i++) {                     /* (18 segments over 270 degrees) */
            uint32_t a = 0x6000u + (uint32_t)i * 0xC000u / 18u;   /* (from 135 degrees, y down) */
            int32_t x = cx * 16 + (og_cos(a) * rr >> 15), y = cy * 16 + (og_sin(a) * rr >> 15);
            if (i)
                og_line(px, py, x, y, i * 1000 <= f * 18 ? vc : tc);
            px = x;
            py = y;
        }
    }
}

/* ------------------------------------------------------------------------------------------------ the panels --- */
static void graph_eco(void)
{
    uint32_t c, n = trk_live < NTRK ? trk_live : NTRK;
    int32_t bot = (int32_t)graph_h() - 18, cy = home_set() && bot > 48 ? 40 + (bot - 40) / 2 : bot / 2;
    int32_t bx[NTRK];
    for (c = 0; c < NTRK; c++) bx[c] = 20 + (int32_t)c * 40;
    if (home_set() == 1u && life_on) {                  /* (V10.7.62) LIFE: who moves whom, as bright as the mover sounds */
        uint32_t j;
        for (c = 0; c < n; c++) {
            j = (c + n - 1u) % n;
            if (j != c)
                og_line_a(bx[j] * 16, (cy - 22) * 16, bx[c] * 16, (cy - 22) * 16, T_THEME, clamp(48 + track_env[j] / 96, 48, 256));
        }
    }
    for (c = 0; c < NTRK; c++) {
        int32_t r = c == song.sel ? 17 : 13;
        uint16_t col = eco_off(c) ? T_DIM : trk_col(c);
        char num[2] = {(char)('1' + c), 0};
        lvl_ring(bx[c], cy, r, eco_off(c) ? 0 : lvl_of(c), col);
        cv_text_in(bx[c] - 20, cy + r + 4, 40, &AF_S, num, col, T_SURF);
        cv_text_in(bx[c] - 20, cy + r + 16, 40, &AF_X, trk_engp(&trk[c])->name, T_DIM, T_SURF);
        if (ott_v[c][OT_DEPTH])                         /* (V10.8.71, BYTE's) its OTT on: a tag above it */
            cv_text_in(bx[c] - 20, cy - r - 12, 40, &AF_X, "OTT", eco_off(c) ? T_DIM :
                       ott_col(ott_s[c].g[0], ott_s[c].g[1]), T_SURF);
    }
    if (home_set())                                     /* (V10.8.64) LIFE / MACROS: the page's name large */
        page_big(home_set() == 1u ? "LIFE" : "MACROS", home_set() == 1u ? (life_on ? "ON" : "OFF") : "HOME+SELECT DICE");
}
static const int16_t ORG_X[4] = {30, 210, 30, 210}, ORG_Y[4] = {28, 28, 116, 116};
static void organ(uint32_t k, int32_t cx, int32_t cy)
{
    int16_t *vp;
    const param_desc_t *d = home_param(k, &vp);
    int32_t gx = ORG_X[k], gy = ORG_Y[k], hot = ui.hot_t && ui.hot_col == k;
    uint16_t c = hot ? T_ACCENT : T_THEME;
    og_quad_a(gx * 16, gy * 16, (gx + cx) * 8, gy * 16, (cx + (gx - cx) * 35 / 100) * 16, (cy + (gy - cy) * 35 / 100) * 16,
              ux_mix(T_SURF, c, 45), 12u, 256);
    og_node(gx * 16, gy * 16, 17, T_RAISE);
    lz_arc(gx, gy, 14, 3, clamp(RATIO(d, enum_rank(d, *vp)), 0, 1000), T_LINE, c);
    GFX_HOOK_ALIGN(gx - 30, 0, gx + 30, 0, AL_H, "TRACK organ name centred");
    cv_text_in(gx - 30, gy - 28, 60, &AF_X, d->label, hot ? T_ACCENT : T_MID, T_SURF);
}
static __attribute__((noinline)) void graph_home_being(void)
{
    uint32_t c = song.sel % NTRK, k;
    int32_t cx = 120, cy = 68;
    char b[16];
    for (k = 0; k < 4u; k++)
        organ(k, cx, cy);
    lvl_ring(cx, cy, 34, eco_off(c) ? 0 : lvl_of(c), eco_off(c) ? T_DIM : trk_col(c));
    sound_name(&trk[c], b);
    GFX_HOOK_ALIGN(60, 0, 180, 0, AL_H, "TRACK sound name centred");
    cv_text_in(60, 129, 120, &AF_X, b[0] ? b : trk_engp(&trk[c])->name, T_MID, T_SURF);
}
static void graph_home_lz(void)
{
    if (home_level() == 1u)
        graph_home_being();
    else
        graph_eco();
}
