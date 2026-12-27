/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Portions Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
#define FELUCCA_FAVORITES 1
/* Stable engine/preset references; fixed capacity independent of optional engines. */
typedef struct {
    uint8_t factory[16][32]; /* engine 0..15, preset 0..255 */
    uint32_t user, filter;
} favorites_t;
static favorites_t favorites;
/* (0.9.9-snd5) the stars of GRAIN's and SLICE's numbers (retired) cleared once: they are STRING's and ADD's now (ui.c
 * prefs_update: the settings' revision 3) */
static void settings_save(void);
static __attribute__((noinline)) void fav_rows_new(void)
{
    memset(favorites.factory[8], 0, sizeof favorites.factory[8]);           /* (core.h ENGI_STRING) */
    memset(favorites.factory[13], 0, sizeof favorites.factory[13]);         /* (core.h ENGI_ADD) */
    favorites.factory[15][25] = 3u;                    /* (prefs_rev) */
    settings_save();
}
/* (WAVE) engine e's stars: its own row, WAVE's (9: PHYS's row holds the crash log, cpu_safe.c CRASH_LOG) the first four
 * bytes of TRIO's retired one (bt.c uses its bytes 19 ..; cleared once: ui.c prefs_update, revision 7) */
/* (V10.9.73) SAMPLER's (4: its row the velocity's, vel.c VC_ROW) TRIO's byte 4 (its eight presets) */
static uint8_t *fav_row(uint32_t engine)
{
    return engine == ENGI_WAVE ? favorites.factory[ENGI_TRIO] : FELUCCA_SAMPLER && engine == ENGI_SAMPLE ? &favorites.factory[ENGI_TRIO][4] :
           favorites.factory[engine];
}
#define FAV_MAX(e) ((e) == ENGI_WAVE ? 32u : FELUCCA_SAMPLER && (e) == ENGI_SAMPLE ? 8u : 256u)
static int favorite_has(uint32_t engine, uint32_t preset)
{
    if (engine == NENGINES)
        return preset < UP_SLOTS && ((favorites.user >> preset) & 1u);
    return engine < NENGINES && engine < 16u && preset < FAV_MAX(engine) &&
        ((fav_row(engine)[preset / 8u] >> (preset % 8u)) & 1u);
}
static int favorite_set(uint32_t engine, uint32_t preset, int on)
{
    if (engine > NENGINES || (engine == NENGINES ? preset >= UP_SLOTS : engine >= 16u || preset >= FAV_MAX(engine)))
        return 0;
    if (favorite_has(engine, preset) == !!on) return 0;
    if (engine == NENGINES) {
        if (on) favorites.user |= 1u << preset;
        else favorites.user &= ~(1u << preset);
    } else {
        uint8_t *b = &fav_row(engine)[preset / 8u];
        if (on) *b |= (uint8_t)(1u << (preset % 8u));
        else *b &= (uint8_t)~(1u << (preset % 8u));
    }
    return 1;
}
