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
#include <time.h>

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
static void part(int32_t dial, int32_t clim, int32_t wild, int32_t world)
{
    uint32_t k;
    ui_power_on(); song.sel = 0; select_engine(ENGI_ALIEN); frame();
    for (k = 1; k < NTRK; k++) trk[k].p[P_MUTE] = 1;
    song.master_q12 = 4096;
    TSEL->p[P_E0] = (int16_t)(dial - 128); TSEL->p[P_E1] = (int16_t)clim; TSEL->p[P_E2] = (int16_t)wild;
    TSEL->p[P_E4] = (int16_t)world;
    if (getenv("ALS_V")) TSEL->p[P_E3] = (int16_t)atoi(getenv("ALS_V"));
    if (getenv("ALS_DRIFT")) TSEL->p[P_E5] = (int16_t)atoi(getenv("ALS_DRIFT"));
    if (getenv("ALS_DENS")) TSEL->p[P_E6] = (int16_t)atoi(getenv("ALS_DENS"));
    math_poll();
}
static void info(const al_gen_t *g)
{
    uint32_t k, j;
    printf("dial %u kind %s style %s bpm %u swing %u key %s %s songn %u energy %u fl %02x meter %u fl2 %02x mom %x\n", g->dial, AL_KIND_N[g->kind],
           al_sty_name(g->sty), g->bpm, g->swing, NN12[g->root], AL_MD_N[g->mode % 9u], g->songn, g->energy, g->fl,
           g->meter ? g->meter : 16u, g->fl2, g->energy >> 3 & 15u);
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
            uint32_t c = argc > 3 ? (uint32_t)atoi(argv[3]) : 64u, w = argc > 4 ? (uint32_t)atoi(argv[4]) : 32u, wo = argc > 5 ? (uint32_t)atoi(argv[5]) : 40u, v = argc > 6 ? (uint32_t)atoi(argv[6]) : 64u;
            al_gen(&g, (uint32_t)atoi(argv[2]) | (c >> 1) << 8 | (w >> 1) << 14 | (v >> 1) << 20 | (wo >> 1) << 26, s);
            info(&g);
        }
        return 0;
    }
    if (argc > 4 && !strcmp(argv[1], "render")) {
        int32_t pk = 0;
        double sec = atof(argv[3]), skip = argc > 8 ? atof(argv[8]) : 0;
        part(atoi(argv[2]), argc > 5 ? atoi(argv[5]) : 64, argc > 6 ? atoi(argv[6]) : 32, argc > 7 ? atoi(argv[7]) : 40);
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
        part(d0, 64, 32, 40);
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
        part(D[0], 64, 32, 40);
        TSEL->p[P_REV] = 35; TSEL->p[P_DLY] = 25;
        als_wf = fopen(argv[2], "wb");
        for (k = 0; k < 3u; k++) {                      /* tune, listen, capture (an empty white tapped) */
            TSEL->p[P_E0] = (int16_t)(D[k] - 128);
            blocks((uint32_t)(FS * 3u / CTL), 0);
            key_down(white(k)); blocks(4, 0); key_up(white(k)); blocks(4, 0);
            printf("captured W%u: %s (section %u bar %u)\n", k + 1u, al_sty_name(al_cap(0, k)->sty), al_cap(0, k)->pos >> 4, al_cap(0, k)->pos & 15u);
        }
        
        blocks((uint32_t)(FS / 2u / CTL), 0);
        for (i = 0; i < sizeof P / sizeof P[0]; i++) {
            key_down(white(P[i].k)); blocks((uint32_t)(P[i].on * (FS / 1000u) / CTL), 0);
            key_up(white(P[i].k)); blocks((uint32_t)(P[i].off * (FS / 1000u) / CTL), 0);
        }
        fclose(als_wf);
        return 0;
    }
    if (argc > 2 && !strcmp(argv[1], "snare")) {        /* ALIEN's snare alone: the old one, then with its body and wires,
                                                         * kits 2 (fat, low) 5 (tight, high) 6 (ringing) 9 (breakcore) */
        static const uint8_t KITS[4] = {2, 5, 6, 9}, PAT[16] = {0, 0, 0, 0, 120, 0, 0, 30, 0, 40, 0, 0, 120, 0, 35, 0};
        static al_rx_t x;
        al_gen_t g;
        int32_t o[CTL];
        uint32_t k, old, st, i, sp = FS * 60u / 100u / 4u;
        als_wf = fopen(argv[2], "wb");
        for (k = 0; k < 4u; k++)
            for (old = 0; old < 2u; old++) {
                memset(&x, 0, sizeof x); memset(&g, 0, sizeof g); g.kit = KITS[k]; x.nz = 1234567u;
                als_mute = old ? 0u : 64u;
                for (st = 0; st < 32u; st++) {
                    uint32_t n = sp, v = PAT[st & 15u];
                    if (v) al_drum_hit(&x, 1, v, &g);
                    if (!(st & 7u) && st) al_drum_hit(&x, 0, 110, &g);   /* (a kick now and then: the wires' rattle) */
                    while (n) {
                        uint32_t m = n > CTL ? CTL : n;
                        memset(o, 0, sizeof o);
                        al_sn_run(&x, AL_KIT[KITS[k]], KITS[k], o, m);
                        al_dr_run(&x.dv[ADV_KICK], ADV_KICK, &x.nz, AL_KIT[KITS[k]], o, m, 0);
                        for (i = 0; i < m; i++) { int16_t a = (int16_t)clamp(o[i] / 2, -32768, 32767); fwrite(&a, 2, 1, als_wf); fwrite(&a, 2, 1, als_wf); }
                        n -= m;
                    }
                }
            }
        fclose(als_wf);
        return 0;
    }
    if (argc > 3 && !strcmp(argv[1], "worst")) {         /* host ns a block over SEC s: the mean, the worst (a station) */
        double mx = 0, sum = 0;
        uint32_t k, n;
        int32_t o[CTL * 2];
        part(atoi(argv[2]), argc > 4 ? atoi(argv[4]) : 64, argc > 5 ? atoi(argv[5]) : 32, argc > 6 ? atoi(argv[6]) : 40);
        n = (uint32_t)(atof(argv[3]) * FS / CTL);
        for (k = 0; k < n; k++) {
            struct timespec t0, t1;
            double d;
            host_ticks += CTL * 24000000u / FS;
            if (!(k & 3u)) math_poll();
            clock_gettime(CLOCK_MONOTONIC, &t0); mix_block(o, CTL); clock_gettime(CLOCK_MONOTONIC, &t1);
            d = (t1.tv_sec - t0.tv_sec) * 1e9 + (t1.tv_nsec - t0.tv_nsec);
            sum += d; if (k > 100u && d > mx) mx = d;
        }
        printf("worst: mean %.0f ns, max %.0f ns a block (%u blocks)\n", sum / n, mx, n);
        return 0;
    }
    if (argc > 3 && !strcmp(argv[1], "cost")) {          /* (callgrind: N blocks of the station after 20 s) */
        part(atoi(argv[2]), getenv("ALS_C") ? atoi(getenv("ALS_C")) : 64, getenv("ALS_W") ? atoi(getenv("ALS_W")) : 32, 40);
        blocks(13780u, 0);
        blocks((uint32_t)atoi(argv[3]), 0);
        return 0;
    }
    return 1;
}
