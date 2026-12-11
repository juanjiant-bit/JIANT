/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
 * SCL > PROG's picture (HARMONY), included by ui_graph.c (V10.8.99: what was left of ui_scene.c, SCENE gone) */
static uint8_t sc_trk = 5;                              /* (SCENE's RAM, unused: seq.c SCENE_KEEP) */
static int16_t sc_v[4];
static param_desc_t sc_d;
/* (V10.8.99) SCENE gone: what its code left in the sound's build, kept so that the sound compiles and sits as it did
 * (its RAM's merged places, its constants' pool, scn_notes's peek); never called (params.c: no page has its ids) */
static __attribute__((noinline)) const param_desc_t *sc_gone(int16_t **valp)
{
    static const uint16_t KICK[4] = {0x1111, 0x0481, 0x0801, 0x0101}, SNR[4] = {0x1010, 0x1010, 0x0100, 0x1000},
                          HAT[4] = {0x4444, 0x5555, 0x5555, 0x4040};   /* (SCENE's DRUM beats: the sound's merged
                                                         * constants after them where they were) */
    uint8_t o[KB_CH + 1];
    uint32_t r[4] = {1, 2, 3, 4};                       /* (its dice's roles: the merged constants as they were) */
    SCENE_KEEP(r);
    SCENE_KEEP(sc_trk); SCENE_KEEP(sc_d); SCENE_KEEP(sc_v);
    SCENE_KEEP(o[scn_notes(trk, sc_trk, 60, o, 1)]);   /* (its peek, as the SCENE graph's: seq.c's code as it was) */
    sc_v[0] = (int16_t)(KICK[sc_trk & 3u] ^ SNR[sc_trk & 3u] ^ HAT[sc_trk & 3u]);
    *valp = sc_v;
    return &sc_d;
}
/* (V10.8.14, the owner's "teclado y grados") SCL's pictures share a key's names, a chord's name and an octave of keys */
/* (V10.8.71, flash: params.c NOTE_NM, one list of the notes' names) */
static const char RN7[7][4] = {"I", "II", "III", "IV", "V", "VI", "VII"};
/* the triad on degree d of the seven notes pc (semitones from ROOT rt) as b (4): its root's name, "-" minor, the degree
 * sign diminished, "+" augmented (the faces have no lowercase) */
static void chord_nm(char *b, const uint8_t *pc, uint32_t d, uint32_t rt)
{
    uint32_t r = pc[d % 7u], th = (pc[(d + 2u) % 7u] + 12u - r) % 12u, fi = (pc[(d + 4u) % 7u] + 12u - r) % 12u;
    str_cpy(b, NOTE_NM((r + rt) % 12u), 4);
    str_cat(b, fi == 6u ? "\xB0" : fi == 8u ? "+" : th == 3u ? "-" : "", 2);
}
/* (V10.7.70; V10.8.14) SCL > PROG: a card a chord of the progression, its name, its degree and its bar, the one playing
 * lit, under them where the progression is; OFF: the cards dim and what turns it on */
static __attribute__((noinline)) void graph_harm(void)
{
    const track_t *t = trk;
    uint32_t i, m, np = 0, off = !song.g[G_HPROG] || !hm_n, n = off ? 4u : hm_n, now = song.playing && !off ? hm_now() : 9u;
    int32_t w = 224 / (int32_t)n;
    uint8_t pc[12];
    char b[8];
    while (t < trk + trk_live - 1 && drum_track(t)) t++;
    m = scale_mask(t);
    if (__builtin_popcount(m & 0xFFFu) != 7) m = 0xAB5u;   /* (no mode of seven: major's, as seq.c's chords) */
    for (i = 0; i < 12u; i++) if ((m >> i) & 1u) pc[np++] = (uint8_t)i;
    for (i = 0; i < n; i++) {
        int32_t x = 8 + (int32_t)i * w;
        uint32_t d = off ? i : (uint32_t)hm_dg[i] % 7u;
        uint16_t c = i == now ? T_ACCENT : T_RAISE, ink = i == now ? T_INK : off ? T_DIM : T_TEXT;
        cv_rect(x, 2, w - 6, 72, c);
        if (off) str_cpy(b, "-", 2); else chord_nm(b, pc, d, (uint32_t)t->p[P_ROOT]);
        cv_text_in(x, 12, w - 6, text_w(&AF_L, b) <= w - 8 && large_face_has(b) ? &AF_L : &AF_M, b, ink, c);
        if (!off) cv_text_in(x, 50, w - 6, &AF_X, RN7[d], ink, c);   /* (V10.8.59: "BAR n" gone, the order says it) */
    }
    gx_pill(8, 80, 218, now < n ? (int32_t)(now + 1u) * 1000 / (int32_t)n : -1, 0);   /* (V10.8.94: a pill) */
    if (off) cv_text(8, 94, &AF_X, "PROG OFF", T_DIM);
}
