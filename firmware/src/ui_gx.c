/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (V10.8.53, the owner: "todos los gráficos del sistema vengan del mismo motor así se achica el espacio que ocupan")
 * the pictures' shared engine: a few primitives every lens and page picture draws with (included by ui_graph.c)
 *   gx_col    a tube from yb up (gx_tube; v 0..1000 of h filled, c 0: the heat ramp by its height)
 *   gx_pill   a 6 px pill track filled from the left, a ball at the value
 *   gx_sine   a sine's line (k cycles over w, phase ph, amplitude a, clamped to lo .. hi)
 *   gx_chip   a box with its word centred (X), the pictures' chips and tags
 *   gx_keys   oct octaves of keys from x (white keys sp apart, wh tall; the black ones 2/3 of them), col[r] the colour
 *             of semitone r (0: the key's own), lab[r] its word on it (0: none) */
static uint16_t heat_col(int32_t v);
static int32_t bg_sin(uint32_t a);
/* (V10.8.94, JIANT BIO: the faders and bars) the shared tube and pill. A tube: a pill w wide and h tall standing on yb,
 * dim (LINE), filled from the bottom v (0..1000) in c (0: the heat ramp by height, the fill's top as hot as the value),
 * round at both ends of the fill (no cells, no frame) */
static __attribute__((noinline)) void gx_tube(int32_t x, int32_t yb, int32_t w, int32_t h, int32_t v, uint16_t c)
{
    int32_t r = w > 16 ? 8 : w / 2, f = clamp(v, 0, 1000) * h / 1000, i, n;
    GFX_HOOK_DECOR(1);
    cv_rrect(x, yb - h, w, h, r, T_LINE, cv_bg);
    if (f <= 0) {
        GFX_HOOK_DECOR(0);
        return;
    }
    if (f < 2 * r)
        f = 2 * r;
    cv_rrect(x, yb - 2 * r, w, 2 * r, r, c ? c : heat_col(24), cv_bg);
    cv_rrect(x, yb - f, w, 2 * r, r, c ? c : heat_col(24 + (f - r) * 232 / h), T_LINE);
    for (i = r; i < f - r; i += 3) {                    /* (3 px bands, over the caps' inner corners) */
        n = f - r - i < 3 ? f - r - i : 3;
        cv_rect(x, yb - i - n, w, n, c ? c : heat_col(24 + i * 232 / h));
    }
    GFX_HOOK_DECOR(0);
}
/* a pill: a 6 px track w long (dim), filled from the left v (0..1000) in c (0: the heat ramp along it), a 10 px ball at the
 * value (v < 0: the track alone) */
static __attribute__((noinline)) void gx_pill(int32_t x, int32_t y, int32_t w, int32_t v, uint16_t c)
{
    int32_t f = clamp(v, 0, 1000) * (w - 10) / 1000, i;
    uint8_t hl = cv_halo;
    GFX_HOOK_DECOR(1);
    cv_rrect(x, y, w, 6, 3, T_LINE, cv_bg);
    if (v < 0) {
        GFX_HOOK_DECOR(0);
        return;
    }
    for (i = 0; i < f; i += 3)
        cv_rect(x + 3 + i, y, f - i < 3 ? f - i : 3, 6, c ? c : heat_col(24 + i * 232 / w));
    cv_halo = 1;
    cv_rrect(x, y, 6, 6, 3, c ? c : heat_col(24), cv_bg);
    cv_rrect(x + f, y - 2, 10, 10, 5, c ? c : heat_col(24 + f * 232 / w), cv_bg);
    cv_halo = hl;
    GFX_HOOK_DECOR(0);
}
static void gx_col(int32_t x, int32_t yb, int32_t cw, int32_t h, int32_t v, uint16_t c)
{
    int32_t r, nr = h / 6, on = clamp(v, 0, 1000) * nr / 1000;
    if (!cv_vm) {                                       /* (V10.8.94) a tube */
        gx_tube(x, yb, cw, h, v, c);
        return;
    }
    for (r = 0; r < nr; r++)                            /* (V10.8.67) HOME > VISUAL: the cell a line, through its map */
        cv_line(x, yb - (r + 1) * 6 + 2, x + cw - 1, yb - (r + 1) * 6 + 2, r < on ? (c ? c : heat_col(60 + r * 190 / (nr ? nr : 1))) : T_SURF);
}
static void gx_sine(int32_t x, int32_t mid, int32_t w, int32_t a, uint32_t k, uint32_t ph, uint16_t c, int32_t lo, int32_t hi)
{
    int32_t i, py = 0;
    for (i = 0; i <= w; i++) {
        int32_t yy = clamp(mid + (bg_sin((uint32_t)(i * 65536 / (w ? w : 1)) * k + ph) * a >> 15), lo, hi);
        if (i) cv_line_t(x + i - 1, py, x + i, yy, c, 2);
        py = yy;
    }
}
static void gx_chip(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t bg, const char *s, uint16_t ink)
{
    cv_rrect(x, y, w, h, h / 2, bg, cv_bg);             /* (V10.8.94, JIANT BIO: a pill) */
    if (s && s[0])
        cv_text_in(x, y + CAP_IN(X, h), w, &AF_X, s, ink, bg);
}
static void gx_keys(int32_t x, int32_t y, uint32_t oct, int32_t sp, int32_t wh, const uint16_t *col, const char *const *lab)
{
    static const uint8_t WK[7] = {0, 2, 4, 5, 7, 9, 11}, BK[5] = {1, 3, 6, 8, 10}, BX[5] = {1, 2, 4, 5, 6};
    uint32_t o, k;
    int32_t bw = sp * 2 / 3, bh = wh * 6 / 10;
    for (o = 0; o < oct; o++)
        for (k = 0; k < 12u; k++) {
            int blk = k >= 7u;
            uint32_t r = o * 12u + (blk ? BK[k - 7u] : WK[k]);
            int32_t kx = x + (int32_t)(o * 7u) * sp + (blk ? (int32_t)BX[k - 7u] * sp - bw / 2 : (int32_t)k * sp);
            int32_t kw = blk ? bw : sp - 1, kh = blk ? bh : wh;
            uint16_t c = col[r] ? col[r] : blk ? 0x10A2u : T_RAISE;
            gx_chip(kx, y + kh - 14, kw, 14, c, lab[r], T_INK);
            cv_rect(kx, y, kw, kh - 14, c);
        }
}

/* (V10.8.64, the owner: "LIFE en grande ... cuánto se puede agrandar el nombre de lo que hace la página") a page's name
 * at the panel's top left, its state or hint small under it: one call a page, the same place on each. (V10.8.94, JIANT BIO:
 * in M, the heaviest face, as the rest of the pages; Michroma's thin wide capitals clashed) */
static __attribute__((noinline)) void page_big(const char *a, const char *b)
{
    cv_text(6, 4 - AF_M_CAP_Y, &AF_M, a, T_TEXT);
    if (b)
        cv_text(6, 22, &AF_X, b, T_DIM);
}
