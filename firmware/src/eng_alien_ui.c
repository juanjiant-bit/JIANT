/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (v1.4a1; v1.6.0 the radio B) ALIEN's panel (eng_alien.c), with the UI's drawing (ui_engvis.c includes it before
 * vx_draw), the minimal look: the header (RADIO and the dial's frequency, or RADIO OFF), the station (its style and number)
 * and where its song is (the section, the key, the tempo); the dial, a ring of the eight styles' sigils (the tuned one
 * lit under the needle, torn by the static while a station is on its way); the 16 captures (the one playing lit, each
 * its style's sigil). No RAM: all from the radio's state and the transport */
#define AL_ACID 0xAFE7u                                 /* (170, 255, 60) */
#define AL_VIO 0x929Fu                                  /* (150, 80, 255) */
static const char *const AL_SEC_N[4] = {"INTRO", "GROOVE", "BREAK", "DROP"};
static uint32_t al_h(uint32_t x) { x ^= x >> 16; x *= 0x7FEB352Du; x ^= x >> 15; x *= 0x846CA68Bu; return x ^ (x >> 16); }
/* a sigil: three or four lines over a hexagon's points and its centre, r px */
static void al_sig(int32_t cx, int32_t cy, int32_t r, uint32_t k, uint16_t c, int32_t a)
{
    uint32_t h = al_h(k * 40503u + 11u), p = h % 7u, q, j;
    for (j = 0; j < 3u + (h >> 9 & 1u); j++, p = q) {
        q = (p + 1u + al_h(h + j) % 5u) % 7u;
        og_line_a(p < 6u ? cx + (og_cos(p * 10923u) * r >> 11) : cx, p < 6u ? cy + (og_sin(p * 10923u) * r >> 11) : cy,
                  q < 6u ? cx + (og_cos(q * 10923u) * r >> 11) : cx, q < 6u ? cy + (og_sin(q * 10923u) * r >> 11) : cy, c, a);
    }
}
/* the ring's radius at angle a (Q4): r px, warped wp / 256 by two waves that turn with the clock */
static int32_t al_rr(uint32_t a, int32_t r, int32_t wp)
{
    return r * 16 + ((r * 16 * wp >> 8) * (og_sin(a * 3u + anim_fr * 200u) >> 8) * (og_sin(a * 5u - anim_fr * 110u) >> 8) >> 14);
}
static void al_dial(uint32_t d, uint32_t sta, const int32_t *A, uint16_t nc)
{
    uint32_t k, ang, sty = d / AL_NST;
    int32_t cx = (A[0] + A[2] / 2) << 4, cy = (A[1] + (A[3] - 14) / 2 + 9) << 4, R = 36, wp = 12 + (int32_t)sta, px = 0, py = 0;
    for (k = 0; k <= 48u; k++) {
        int32_t rr = al_rr(ang = (k % 48u) * 1365u, R + 4, wp), qx = cx + (og_cos(ang) * rr >> 15), qy = cy + (og_sin(ang) * rr >> 15);
        if (k) og_line_a(px, py, qx, qy, ux_mix(T_BG, AL_VIO, 55), 256);
        px = qx; py = qy;
    }
    for (k = 0; k < AL_NSTY; k++) {                     /* the eight styles, the dial's between them */
        int32_t rr, on = k == sty;
        ang = (uint32_t)(((int32_t)k * (int32_t)AL_NST - (int32_t)d) * 256) - 0x4000u;
        rr = al_rr(ang, R - 6, wp);
        al_sig(cx + (og_cos(ang) * rr >> 15) + (sta ? (og_sin(anim_fr * 7000u + k * 9000u) * (int32_t)sta >> 13) : 0), cy + (og_sin(ang) * rr >> 15),
               on ? 6 : 4, k, on ? AL_ACID : ux_mix(T_BG, AL_VIO, 80), on ? 256 : 220);
    }
    og_line_a(cx, cy - (R + 10) * 16, cx, cy - (R - 2) * 16, nc, 256);   /* the needle (grey: the radio OFF) */
    og_line_a(cx - 64, cy - (R + 10) * 16, cx + 64, cy - (R + 10) * 16, nc, 256);
    og_node(cx, cy, 10 + (int32_t)(d % AL_NST) / 4, ux_mix(T_BG, AL_VIO, 25));
}
C2_FN static void al_draw(const track_t *t, const int32_t *A)
{
    uint32_t tr = (uint32_t)(t - trk) % NTRK, k, d = (uint32_t)(t->p[P_E0] + 128) & 255u, on = al.on && al.tr == tr;
    int32_t xx = A[0], y = A[1], w = A[2], h = A[3];
    char s[48];
    if (w < 120 || h < 90) return;
    str_cpy(s, on ? "RADIO " : "RADIO OFF ", sizeof s);
    fmt_fix(s + str_len(s), 875 + (int32_t)d, 1);
    cv_text(xx + 2, y + 2 - AF_X_CAP_Y, &AF_X, s, T_THEME);
    str_cpy(s, al_sty_name(on ? al.sty : d / AL_NST), sizeof s);   /* the station: its style, its number */
    str_cat(s, " ", sizeof s - str_len(s)); fmt_cat(s, (int32_t)(on ? al.seed : d % AL_NST) + 1);
    cv_text(xx + 2, y + 16 - AF_X_CAP_Y, &AF_X, s, on ? AL_ACID : T_MID);
    if (on) {                                           /* its song: the section, the key, the tempo */
        uint32_t row = chain.running ? chain.row : al.row;
        str_cpy(s, al.pend ? "TUNING" : AL_SEC_N[chain.config.row[row % CHAIN_ROWS].slot & 3u], sizeof s);
        if (!al.pend) { str_cat(s, " ", sizeof s - str_len(s)); fmt_cat(s, (int32_t)row + 1); }
        cv_text_r(xx + w - 2, y + 2 - AF_X_CAP_Y, &AF_X, s, T_TEXT, T_BG);
        if (al.pend != 1u && al.bpm) {             /* (the key and the tempo once a station is written) */
            str_cpy(s, N_NOTE[al.root % 12u], sizeof s);
            str_cat(s, " \xB7 ", sizeof s - str_len(s)); fmt_cat(s, (int32_t)al.bpm);
            cv_text_r(xx + w - 2, y + 16 - AF_X_CAP_Y, &AF_X, s, T_MID, T_BG);
        }
    }
    for (k = 0; k < AL_NCAP; k++) {                     /* the captures: each its style's sigil */
        int32_t bx = xx + 2 + (int32_t)k * ((w - 4) / 16), bw = (w - 4) / 16 - 2, by = y + h - 14;
        const al_cap_t *c = (const al_cap_t *)(const void *)al_cap_get(tr, k);
        uint32_t lit = c && on && c->sty == al.sty && c->seed == al.seed;
        if (lit) cv_rect(bx, by, bw, 12, AL_ACID);
        else if (c) cv_frame(bx, by, bw, 12, ux_mix(T_BG, AL_VIO, 80));
        else cv_rect(bx, by + 10, bw, 1, T_LINE);
        if (c) al_sig((bx << 4) + bw * 8, (by << 4) + 96, 4, c->sty, lit ? 0u : AL_VIO, 256);
    }
    al_dial(d, (uint32_t)(al_au.lvl >> 9), A, on ? 0xF9E7u : T_LINE);
}
