/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (JIANT EAR) what the creatures were (ui_being.c, ui_engvis.c, gone with the engines and the visuals): a track's level,
 * drawn plain. Included by ui_graph.c before the lenses that use it (SAVE, HOME, EDIT). Nothing in the audio path: the
 * parts' peaks and the scope the UI already reads */
static struct {
    int32_t en[NTRK];                                   /* each track's level (0..256), slewed: a step each two ticks */
    uint32_t fr;
} lvl = {{0}, 0xFFFFFFFFu};
static void lvl_step(void)
{
    uint32_t c, k, n;
    if (lvl.fr == anim_fr) return;                     /* (once a tick: a redraw in the same tick draws the same) */
    n = ((anim_fr >> 1) - (lvl.fr >> 1)) & 0x7FFFu;
    lvl.fr = anim_fr;
    for (c = 0; c < NTRK; c++) {
        track_t *t = &trk[c];
        int32_t v = t->peak * 256 / 7000;
        if (v > 256) v = 256;
        t->peak = 0;
        for (k = 0; k < n && k < 8u; k++)
            lvl.en[c] = v > lvl.en[c] ? v : lvl.en[c] + (v - lvl.en[c]) / 4;
    }
}
static int32_t lvl_of(uint32_t c) { lvl_step(); return lvl.en[c % NTRK]; }
/* a level ring (Q0 centre, radius r): the track's colour, its level the arc, the rest a line; muted dim */
static void lvl_ring(int32_t cx, int32_t cy, int32_t r, int32_t en, uint16_t c)
{
    int32_t i, px = 0, py = 0, f = en * 18 / 256;
    for (i = 0; i <= 18; i++) {                         /* (270 degrees from 135, y down) */
        uint32_t a = 0x6000u + (uint32_t)i * 0xC000u / 18u;
        int32_t x = cx * 16 + (og_cos(a) * r * 16 >> 15), y = cy * 16 + (og_sin(a) * r * 16 >> 15);
        if (i)
            og_line(px, py, x, y, i <= f ? c : T_LINE);
        px = x;
        py = y;
    }
    og_node(cx * 16, cy * 16, r / 4 + en * r / 1024, c);
}
/* the output's level now, 0..256, slewed (fast up, slow down): ui_being.c's, kept for the pages' signatures (MASTER's
 * bar, FX live) */
static int32_t bg_energy(void)
{
    static int32_t e;
    static uint32_t fr = 0xFFFFFFFFu;
    uint32_t w = scope_w, i, n = (anim_fr >> 1) - (fr >> 1);
    int32_t pk = 0, v;
    if (fr == anim_fr)                                  /* (once a tick: the same time draws the same) */
        return e;
    fr = anim_fr;
    for (i = 1; i <= 256u; i += 2u) {
        v = scope_buf[(w - i) & (SCOPE_N - 1u)];
        if (v < 0) v = -v;
        if (v > pk) pk = v;
    }
    v = pk * 256 / 12000;
    if (v > 256) v = 256;
    for (i = 0; i < n && i < 8u; i++)
        e += v > e ? (v - e) * 3 / 4 : (v - e) / 6;
    return e;
}
