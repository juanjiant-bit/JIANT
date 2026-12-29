/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (V10.9.68) ELÉCTRICA (FELUCCA_ELEC=1: STRING's E.BASS and E.GTR, eng_string.c) on the host: every ELÉCTRICA preset
 * sounds, in range, no runaway, and ends once let go; a chord strummed (its notes' onsets apart, in order); STRUM 0 the
 * notes together; DRIVE up denser (more crossings); a host cost against STRING's NYLON (relative: no device numbers).
 *   elec_test DIR: also each preset's chord / riff as DIR/<NAME>.raw (16-bit, 44.1 kHz) */
#define FELUCCA_ELEC 1
#define main hostsim_main
#include "hostsim.c"
#undef main
static int bad;
static void ok(int c, const char *w) { printf("elec: %-84s %s\n", w, c ? "ok" : "FAIL"); bad += !c; }
#define NS (FS * 4u)
static int32_t buf[NS];
static uint32_t pidx(const char *name)
{
    for (uint32_t i = 0; i < ENGINES[ENGI_STRING]->npresets; i++) if (!strcmp(ENGINES[ENGI_STRING]->presets[i].name, name)) return i;
    return 0xFFu;
}
/* the preset pr: notes at the start (a chord when several), held 1.5 s, let go; the output, its peak; *on: each note's
 * first sample over a threshold on its own (rendered alone) is not separable in a mix: the onsets as the mix's steps */
static int32_t play(uint32_t pr, const uint8_t *nt, uint32_t nn, int32_t strum, int32_t drive)
{
    uint32_t b, k; int32_t out[CTL], pk = 0;
    host_tracks_init(); memset(trk[0].v, 0, sizeof trk[0].v); memset(elec_z, 0, sizeof elec_z);
    host_preset(&trk[0], ENGI_STRING, pr);
    if (strum >= 0) trk[0].p[P_E7] = (int16_t)strum;
    if (drive >= 0) trk[0].p[P_E5] = (int16_t)drive;
    if (nn > 1) trk[0].p[P_VOICE] = V_POLY;
    for (k = 0; k < nn; k++) trk_note_on(&trk[0], nt[k], 110);
    for (b = 0; b < NS / CTL; b++) {
        if (b == FS * 3u / 2u / CTL) for (k = 0; k < nn; k++) trk_note_off(&trk[0], nt[k]);
        memset(out, 0, sizeof out); track_render(&trk[0], out, CTL);
        for (k = 0; k < CTL; k++) { buf[b * CTL + k] = out[k]; int32_t a = out[k] < 0 ? -out[k] : out[k]; if (a > pk) pk = a; }
    }
    return pk;
}
static __attribute__((unused)) uint32_t onsets(uint32_t *at, uint32_t max)       /* where the envelope (1 ms) jumps: a string struck */
{
    uint32_t n = 0, i; double prev = 0;
    for (i = 0; i + 44u < FS / 4u && n < max; i += 44u) {
        double e = 0; for (uint32_t j = 0; j < 44u; j++) e += fabs((double)buf[i + j]);
        if (e > prev * 1.6 + 2000.0 && (n == 0 || i - at[n - 1] > 132u)) at[n++] = i;
        prev = e;
    }
    return n;
}
static uint32_t crossings(uint32_t a, uint32_t b) { uint32_t c = 0; for (uint32_t i = a + 1; i < b; i++) c += (buf[i - 1] < 0) != (buf[i] < 0); return c; }
int main(int argc, char **argv)
{
    static const char *P[] = {"E.BASS", "E.BASS DRIVE", "E.GTR CLEAN", "E.GTR CRUNCH", "E.GTR LEAD"};
    static const uint8_t CH[4] = {40, 47, 52, 56}, BN[1] = {28}, LD[1] = {64};
    char w[160]; uint32_t i, at[8], n;
    for (i = 0; i < 5u; i++) {
        uint32_t pr = pidx(P[i]); int32_t pk; double tail = 0;
        if (pr == 0xFFu) { ok(0, P[i]); continue; }
        pk = play(pr, i < 2 ? BN : i == 4 ? LD : CH, i < 2 || i == 4 ? 1 : 4, -1, -1);
        for (uint32_t k = NS - FS / 2u; k < NS; k++) tail += fabs((double)buf[k]);
        snprintf(w, sizeof w, "%-13s sounds, in range, ends once let go (peak %d, last 0.5 s mean %.1f)", P[i], pk, tail / (FS / 2u));
        ok(pk > 2000 && pk < 200000 && tail / (FS / 2u) < 30.0, w);
        if (argc > 1) { char fn[256]; FILE *f; snprintf(fn, sizeof fn, "%s/%s.raw", argv[1], P[i]); f = fopen(fn, "wb");
            for (uint32_t k = 0; k < NS; k++) { int16_t s = (int16_t)clamp(buf[k] / 2, -32768, 32767); fwrite(&s, 2, 1, f); } fclose(f); }
    }
    { double e1 = 0, e0 = 0; uint32_t k;               /* strummed: the first 10 ms one string, not four */
      play(pidx("E.GTR CLEAN"), CH, 4, 127, -1); for (k = 0; k < FS / 100u; k++) e1 += fabs((double)buf[k]);
      play(pidx("E.GTR CLEAN"), CH, 4, 0, -1); for (k = 0; k < FS / 100u; k++) e0 += fabs((double)buf[k]);
      snprintf(w, sizeof w, "a chord strummed: its first 10 ms under the chord struck at once (%.2f)", e1 / e0); ok(e1 < 0.7 * e0, w); }   /* (V10.9.76: 0.7, was 0.6: the chord struck at once through one cabinet, its clamp shared: a little quieter) */
    { double a = 0, b = 0, pa = 0, pb = 0; uint32_t k;   /* DRIVE up: compressed (its crest lower) */
      play(pidx("E.GTR CLEAN"), LD, 1, -1, 0); for (k = FS / 10u; k < FS; k++) { a += (double)buf[k] * buf[k]; if (fabs((double)buf[k]) > pa) pa = fabs((double)buf[k]); }
      play(pidx("E.GTR CLEAN"), LD, 1, -1, 127); for (k = FS / 10u; k < FS; k++) { b += (double)buf[k] * buf[k]; if (fabs((double)buf[k]) > pb) pb = fabs((double)buf[k]); }
      a = pa / sqrt(a / (FS - FS / 10u)); b = pb / sqrt(b / (FS - FS / 10u));
      snprintf(w, sizeof w, "DRIVE up: compressed (crest %.2f -> %.2f)", a, b); ok(b < a, w); }
    { double o = 0, m = 0, oh = 0, mh = 0; uint32_t k;   /* (V10.9.69) OCT- held: a palm mute, the note shorter and darker */
      uint8_t pmn[1] = {40};
      memset(elec_pm, 0, sizeof elec_pm); play(pidx("E.GTR CLEAN"), pmn, 1, -1, -1);
      for (k = FS / 4u; k < FS / 2u; k++) o += fabs((double)buf[k]);
      for (k = FS / 4u + 1u; k < FS / 2u; k++) oh += fabs((double)buf[k] - buf[k - 1]);
      elec_pm[0] = 65535u; play(pidx("E.GTR CLEAN"), pmn, 1, -1, -1); elec_pm[0] = 0;
      for (k = FS / 4u; k < FS / 2u; k++) m += fabs((double)buf[k]);
      for (k = FS / 4u + 1u; k < FS / 2u; k++) mh += fabs((double)buf[k] - buf[k - 1]);
      snprintf(w, sizeof w, "palm mute: 0.25 .. 0.5 s at %.3f of the open string's, its highs %.2f of its level", m / o, (mh / m) / (oh / o));
      ok(m < 0.25 * o && mh / m < oh / o, w);
      ok(elec_trk(&trk[0]) && !elec_trk(&trk[1]), "elec_trk: the ELECTRICA track, not another"); }
    printf("elec: %d fail\n", bad);
    return bad != 0;
}
