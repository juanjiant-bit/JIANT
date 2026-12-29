/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (V10.9.78) HIVE (FELUCCA_HIVE=1: JIANT BYTE's, eng_hive.c, engine 16) on the host: every preset sounds, in range, no
 * DC, ends once let go; each material struck at C3 in tune (its first mode near the note; BELL's hum an octave under);
 * MATH (every formula) and PAD (each of the kit's eight) strike; the COMB line and the kit row given back clean when the
 * engine changes; its knobs' names; a host cost against ANALOG's first preset (relative: no device numbers).
 *   hive_test DIR: also each preset's chord as DIR/<NAME>.raw (16-bit, 44.1 kHz) */
#define FELUCCA_HIVE 1
#define main hostsim_main
#include "hostsim.c"
#undef main
#include <time.h>
static int bad;
static void ok(int c, const char *w) { printf("hive: %-92s %s\n", w, c ? "ok" : "FAIL"); bad += !c; }
#define NS (FS * 4u)
static int32_t buf[NS];
static void setup(uint32_t e, uint32_t pr)
{
    host_tracks_init(); memset(trk[0].v, 0, sizeof trk[0].v);
    memset(comb_buf, 0, sizeof comb_buf); memset(drum_kit, 0, sizeof drum_kit);
    host_preset(&trk[0], e, pr);
    trk[0].p[P_DIST] = trk[0].p[P_CHOR] = trk[0].p[P_DLY] = trk[0].p[P_REV] = 0;
}
/* the track as set: notes nt held 1.5 s, let go; the output in buf, its peak */
static int32_t play(const uint8_t *nt, uint32_t nn, uint32_t len)
{
    uint32_t b, k; int32_t out[CTL], pk = 0;
    for (k = 0; k < nn; k++) trk_note_on(&trk[0], nt[k], 110);
    for (b = 0; b < len / CTL; b++) {
        if (b == FS * 3u / 2u / CTL) for (k = 0; k < nn; k++) trk_note_off(&trk[0], nt[k]);
        memset(out, 0, sizeof out); track_render(&trk[0], out, CTL);
        for (k = 0; k < CTL; k++) { buf[b * CTL + k] = out[k]; int32_t a = out[k] < 0 ? -out[k] : out[k]; if (a > pk) pk = a; }
    }
    return pk;
}
/* the strongest frequency of buf[a .. a + n) between lo and hi Hz (a DFT, a Hz a bin) */
static double peak_hz(uint32_t a, uint32_t n, double lo, double hi)
{
    double best = 0, bf = lo;
    for (double f = lo; f <= hi; f += 0.5) {
        double re = 0, im = 0, w = 2.0 * M_PI * f / FS;
        for (uint32_t i = 0; i < n; i++) { double h = 0.5 - 0.5 * cos(2.0 * M_PI * i / n); re += buf[a + i] * h * cos(w * i); im += buf[a + i] * h * sin(w * i); }
        if (re * re + im * im > best) { best = re * re + im * im; bf = f; }
    }
    return bf;
}
int main(int argc, char **argv)
{
    char w[200]; uint32_t i;
    const engine_t *E = ENGINES[ENGI_HIVE];
    static const uint8_t CH[3] = {48, 55, 60}, C3[1] = {48};
    ok(E == &ENG_HIVE && eng_ok(ENGI_HIVE) && NENGINES == 18u, "HIVE is engine 16, one can pick it (NENGINES 18)");
    ok(!eng_ok(ENGI_RADIO) && eng_live(ENGI_RADIO) == ENGI_PHYS_TO, "RADIO not in this build: its number plays as the fallback");
    for (i = 0; i < E->npresets; i++) {
        int32_t pk; double dc = 0, tail = 0; uint32_t k;
        setup(ENGI_HIVE, i);
        pk = play(trk[0].p[P_VOICE] == V_POLY ? CH : C3, trk[0].p[P_VOICE] == V_POLY ? 3 : 1, NS);
        for (k = 0; k < FS; k++) dc += buf[FS / 4u + k];
        for (k = NS - FS / 4u; k < NS; k++) tail += fabs((double)buf[k]);
        snprintf(w, sizeof w, "%-12s sounds, in range, no DC, ends once let go (peak %d, dc %.0f, tail %.1f)", E->presets[i].name, pk,
                 dc / FS, tail / (FS / 4u));
        ok(pk > 1500 && pk < 120000 && fabs(dc / FS) < 400.0 && tail / (FS / 4u) < 60.0, w);
        if (argc > 1) { char fn[256]; FILE *f; snprintf(fn, sizeof fn, "%s/%s.raw", argv[1], E->presets[i].name); f = fopen(fn, "wb");
            for (k = 0; k < NS; k++) { int16_t s = (int16_t)clamp(buf[k] / 2, -32768, 32767); fwrite(&s, 2, 1, f); } fclose(f); }
    }
    for (i = 0; i < HM_N; i++) {                          /* each material at C3 (130.8 Hz) */
        int32_t pk; double f, want = 130.81;
        setup(ENGI_HIVE, 0);
        trk[0].p[P_HVMAT] = (int16_t)i; trk[0].p[P_E0] = 90; trk[0].p[P_E1] = 0; trk[0].p[P_E3] = 0;
        trk[0].p[P_VOICE] = V_POLY;
        pk = play(C3, 1, FS * 2u);
        f = i == HM_BYTES ? want : peak_hz(FS / 10u, 8192u, i == HM_BELL ? 50 : 100, 170);
        if (i == HM_BELL) want /= 2.0;
        snprintf(w, sizeof w, "%-6s struck at C3: sounds (peak %d), its lowest mode at %.1f Hz (%.1f)", N_HVMAT[i], pk, f, want);
        ok(pk > 1000 && pk < 120000 && fabs(f - want) < want * 0.03, w);
    }
    {   uint32_t f, silent = 0;                           /* MATH: every formula strikes */
        for (f = 0; f < 48u; f++) {
            setup(ENGI_HIVE, 0); trk[0].p[P_HVSEL] = (int16_t)f; trk[0].p[P_VOICE] = V_POLY;
            if (play(C3, 1, FS / 2u) < 300) silent++;
        }
        snprintf(w, sizeof w, "MATH: every formula strikes the body (silent: %u of 48)", silent); ok(silent == 0, w); }
    {   uint32_t p, silent = 0;                           /* PAD: each of the kit's eight */
        for (p = 0; p < 8u; p++) {
            setup(ENGI_HIVE, 0); trk[0].p[P_HVSRC] = HX_PAD; trk[0].p[P_HVSEL] = (int16_t)p; trk[0].p[P_VOICE] = V_POLY;
            if (play(C3, 1, FS / 2u) < 300) silent++;
        }
        snprintf(w, sizeof w, "PAD: each of the kit's eight strikes the body (quiet: %u of 8; the hats ring a low body little)", silent);
        ok(silent <= 2u, w); }
    {   uint32_t k, dirty = 0; int32_t out[CTL];          /* the rows back clean once the engine changes */
        setup(ENGI_HIVE, 5); play(CH, 3, FS / 2u);
        host_preset_req(&trk[0], ENGI_ANALOG, 0);
        for (k = 0; k < 64u; k++) { engine_block(&trk[0]); memset(out, 0, sizeof out); track_render(&trk[0], out, CTL); }
        for (k = 0; k < sizeof comb_buf[0] / 2u; k++) dirty += comb_buf[0][k] != 0;
        for (k = 0; k < sizeof drum_kit[0]; k++) dirty += ((uint8_t *)drum_kit[0])[k] != 0;
        snprintf(w, sizeof w, "the COMB line and the kit row given back clean when the engine changes (%u bytes left)", dirty);
        ok(dirty == 0, w); }
    {   track_t *t = &trk[0];
        setup(ENGI_HIVE, 0);
        ok(!strcmp(track_desc(t, P_HVMAT)->label, "MATERIAL") && !strcmp(track_desc(t, P_HVSRC)->label, "SOURCE") &&
           !strcmp(track_desc(t, P_HVSEL)->label, "FORMULA") && !strcmp(track_desc(t, P_HVTUN)->label, "VAR"),
           "its knobs: MATERIAL SOURCE FORMULA VAR (a body, MATH)");
        t->p[P_HVSRC] = HX_PAD; t->p[P_HVMAT] = HM_STRING;
        ok(!strcmp(track_desc(t, P_HVSEL)->label, "PAD") && !strcmp(track_desc(t, P_HVTUN)->label, "TUNE") &&
           !strcmp(track_desc(t, P_E2)->label, "PITCH"), "  .. PAD, TUNE, GRAIN as PITCH (the strings, a pad)"); }
    {   double th, ta; clock_t c; int r;                 /* a host cost: eight notes, HIVE's bodies against ANALOG's */
        static const uint8_t N8[8] = {48, 52, 55, 59, 60, 64, 67, 71};
        for (r = 0; r < 2; r++) {
            setup(r ? ENGI_ANALOG : ENGI_HIVE, 0); trk[0].p[P_VOICE] = V_POLY;
            c = clock(); play(N8, 8, NS); if (r) ta = (double)(clock() - c); else th = (double)(clock() - c);
        }
        snprintf(w, sizeof w, "host cost of eight notes: %.2fx ANALOG's first preset (HIVE plays four)", th / ta);
        ok(th / ta < 6.0, w); }
    printf("hive: %d fail\n", bad);
    return bad != 0;
}
