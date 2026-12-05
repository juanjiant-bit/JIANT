/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (v1.4a2) ALIEN's songs on the host: renders and the listening proxies (eng_alien.c, alien_comp.c).
 *   cc -std=gnu99 -O2 -w -Ibuild/gen -Ifirmware/src -Itests tests/alien_song.c -lm -o build/alien_song
 *   build/alien_song info D [BIAS WILD WORLD]           the station at dial D (0..255): its song, as text
 *   build/alien_song render D SEC OUT [BIAS WILD WORLD] [SKIP]   SEC seconds of the radio (raw 16-bit stereo 44.1 kHz),
 *                                                       SKIP seconds skipped first
 *   build/alien_song sweep SEC OUT D0 D1                the dial turned from D0 to D1 over SEC seconds
 *   build/alien_song stats                              the proxies over many stations (chord tones, repetition, form) */
#define UI_TEST_NO_MAIN 1
#include <stdio.h>
static FILE *als_tf;
static unsigned long als_blk;                           /* blocks rendered since the render began (the events' time) */                                    /* the events, a line each: step role a b */
static unsigned als_mute;
#define AL_MUTE als_mute
#define AL_TRACE(x, r, a, b) do { if (als_tf) fprintf(als_tf, "%u %u %u %u %u %u %lu %u\n", (x)->steps, (unsigned)(r), (unsigned)(a), (unsigned)(b), (x)->sec, (x)->bar, als_blk, (x)->stp); } while (0)
#include "ui_test.c"
#include <math.h>

static FILE *als_wf;
static void blocks(uint32_t n, int32_t *pk)
{
    int32_t o[CTL * 2];
    uint32_t i, k;
    for (k = 0; k < n; k++) {
        host_ticks += CTL * 24000000u / FS;
        if (!(k & 3u)) math_poll();                     /* (the main loop's: the station, its formula) */
        mix_block(o, CTL);
        if (als_wf) als_blk++;
        for (i = 0; i < 2u * CTL; i++) {
            int16_t s = (int16_t)clamp(o[i], -32768, 32767);
            if (pk) *pk = o[i] > *pk ? o[i] : -o[i] > *pk ? -o[i] : *pk;
            if (als_wf) fwrite(&s, 2, 1, als_wf);
        }
    }
}
static void part(int32_t dial, int32_t bias, int32_t wild, int32_t world)
{
    uint32_t k;
    ui_power_on(); song.sel = 0; select_engine(ENGI_ALIEN); frame();
    for (k = 1; k < NTRK; k++) trk[k].p[P_MUTE] = 1;
    song.master_q12 = 4096;
    TSEL->p[P_E0] = (int16_t)(dial - 128); TSEL->p[P_E1] = (int16_t)bias; TSEL->p[P_E2] = (int16_t)wild;
    TSEL->p[P_E3] = 0; TSEL->p[P_E4] = (int16_t)world; TSEL->p[P_E7] = 1;
    math_poll();
}
static void info(const al_gen_t *g)
{
    uint32_t k, j;
    printf("dial %u kind %s style %s bpm %u swing %u key %s %s songn %u energy %u fl %02x\n", g->dial, AL_KIND_N[g->kind],
           al_sty_name(g->sty), g->bpm, g->swing, NN12[g->root], AL_MD_N[g->mode % 9u], g->songn, g->energy, g->fl);
    printf("  form:");
    for (k = 0; k < g->nsec; k++) printf(" %s%u", AL_SEC_N[SE_T(g->form[k])], SE_BARS(g->form[k]));
    printf("\n  progs:");
    for (k = 0; k < 3u; k++) { printf(" ["); for (j = 0; j < g->prn[k]; j++) printf("%u%s ", (g->prog[k][j] & 7u) + 1u, g->prog[k][j] >> 6 ? "*" : ""); printf("]"); }
    printf(" cbars %u\n  drum %u/%u kit %u dens %u fill %u bass %u/%u comp %u arp %u mel %u vox %02x lang %s world %u tim %u %u %u %u\n",
           g->cbars, g->drum[0], g->drum[1], g->kit, g->dens, g->fill, g->bass[0], g->bass[1], g->comp, g->arp, g->mel, g->vox,
           AL_LANG[g->lang[0] & 7u].nm, g->lang[1], g->tim[0], g->tim[1], g->tim[2], g->tim[3]);
}
int main(int argc, char **argv)
{
    if (getenv("ALS_MUTE")) als_mute = (unsigned)atoi(getenv("ALS_MUTE"));
    if (argc > 2 && !strcmp(argv[1], "info")) {
        al_gen_t g;
        uint32_t s;
        for (s = 0; s < 3u; s++) {
            al_gen(&g, (uint32_t)atoi(argv[2]), argc > 3 ? (uint32_t)atoi(argv[3]) : 0u, argc > 4 ? (uint32_t)atoi(argv[4]) : 40u,
                   argc > 5 ? (uint32_t)atoi(argv[5]) : 40u, s);
            info(&g);
        }
        return 0;
    }
    if (argc > 4 && !strcmp(argv[1], "render")) {
        int32_t pk = 0;
        double sec = atof(argv[3]), skip = argc > 8 ? atof(argv[8]) : 0;
        part(atoi(argv[2]), argc > 5 ? atoi(argv[5]) : 0, argc > 6 ? atoi(argv[6]) : 40, argc > 7 ? atoi(argv[7]) : 40);
        info(&al_rt[0].g);
        blocks((uint32_t)(skip * FS / CTL), 0);
        als_wf = fopen(argv[4], "wb");
        { char tn[256]; snprintf(tn, sizeof tn, "%s.ev", argv[4]); als_tf = fopen(tn, "w"); }
        blocks((uint32_t)(sec * FS / CTL), &pk);
        fclose(als_wf); fclose(als_tf); als_tf = 0;
        printf("peak %d\n", pk);
        return 0;
    }
    if (argc > 5 && !strcmp(argv[1], "sweep")) {        /* the dial turned a notch every SEC / stations */
        double sec = atof(argv[2]);
        int32_t d0 = atoi(argv[4]), d1 = atoi(argv[5]), st = argc > 6 ? atoi(argv[6]) : 8, pk = 0, d;
        uint32_t ns = (uint32_t)((d1 - d0) / st) + 1u, per = (uint32_t)(sec * FS / CTL) / ns, k;
        part(d0, 0, 40, 40);
        blocks(200, 0);
        als_wf = fopen(argv[3], "wb");
        for (k = 0, d = d0; k < ns; k++, d += st) {
            TSEL->p[P_E0] = (int16_t)(d - 128);
            blocks(per, &pk);
            printf("%u %s %s\n", (unsigned)d, al_sty_name(al_rt[0].g.sty), AL_KIND_N[al_rt[0].g.kind]);
        }
        fclose(als_wf);
        return 0;
    }
    if (argc > 2 && !strcmp(argv[1], "caps")) {         /* three stations captured off the radio, then played as samples */
        static const struct { uint8_t k; uint16_t on, off; } P[] = {
            {0, 2000, 500}, {0, 1000, 400}, {1, 1500, 400}, {2, 250, 120}, {2, 250, 120}, {2, 250, 120}, {2, 250, 380},
            {0, 600, 150}, {1, 600, 150}, {0, 600, 150}, {1, 600, 600}, {2, 3000, 800}, {0, 400, 100}, {0, 400, 100}, {0, 1200, 900}};
        static const int32_t D[3] = {32, 216, 100};
        uint32_t k, i;
        part(D[0], 0, 40, 40);
        TSEL->p[P_REV] = 35; TSEL->p[P_DLY] = 25;
        als_wf = fopen(argv[2], "wb");
        for (k = 0; k < 3u; k++) {                      /* tune, listen, capture (an empty white tapped) */
            TSEL->p[P_E0] = (int16_t)(D[k] - 128);
            blocks((uint32_t)(FS * 3u / CTL), 0);
            key_down(white(k)); blocks(4, 0); key_up(white(k)); blocks(4, 0);
            printf("captured W%u: %s (section %u bar %u)\n", k + 1u, al_sty_name(al_cap(0, k)->sty), al_cap(0, k)->pos >> 4, al_cap(0, k)->pos & 15u);
        }
        TSEL->p[P_E7] = 0;                              /* (KEYS: only the samples sound) */
        blocks((uint32_t)(FS / 2u / CTL), 0);
        for (i = 0; i < sizeof P / sizeof P[0]; i++) {
            key_down(white(P[i].k)); blocks((uint32_t)(P[i].on * (FS / 1000u) / CTL), 0);
            key_up(white(P[i].k)); blocks((uint32_t)(P[i].off * (FS / 1000u) / CTL), 0);
        }
        fclose(als_wf);
        return 0;
    }
    if (argc > 3 && !strcmp(argv[1], "cost")) {          /* (callgrind: N blocks of the station after 20 s) */
        part(atoi(argv[2]), 0, 40, 40);
        blocks(13780u, 0);
        blocks((uint32_t)atoi(argv[3]), 0);
        return 0;
    }
    return 1;
}
