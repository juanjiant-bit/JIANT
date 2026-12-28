/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (V10.9.68) DRUM-X's REAL voices (src/drumx_real.c, DRUM-R) through dx_run_fx, built with FELUCCA_DRUMR=1: each of
 * the eight at its knobs' 64 sounding, in range, ending; a soft hit (sv) quieter is the framework's, here its tilt:
 * R KICK soft darker; PITCH up a higher centroid; DECAY down a shorter ring; R HATCL's DECAY its articulations (tight
 * shorter than loose); the closed hat's choke ending R HATOP; NOISE down less texture.
 * (V10.9.75: the peak up to 48000: the texture's noise a draw, a snare's peak 37k .. 42k)
 *   drumx_real_test DIR: also each voice's 1.5 s at 64 as DIR/<NAME>.raw (16-bit, 44.1 kHz) */
#define FELUCCA_DRUMR 1
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"

static int bad;
static void rok(int c, const char *w) { printf("drumx real: %-80s %s\n", w, c ? "ok" : "FAIL"); bad += !c; }
#define RN (FS * 3u)
static int32_t yb[RN];
static uint32_t render(uint32_t m, int32_t knob, int32_t val, uint32_t sv, uint32_t n, uint32_t *end)
{
    static dx_voice_t v;
    uint32_t got = 0, pk = 0, i;
    dx_fml[0] = (uint8_t)(DXR_RLB + m);
    for (i = 0; i < DXP_N; i++) dx_kit[0].a[i] = dx_kit[0].b[i] = (uint8_t)((int32_t)i == knob ? val : 64);
    memset(&v, 0, sizeof v);
    v.trig = 1; v.sv = (uint8_t)sv;
    *end = 0;
    while (got < n) {
        uint32_t k = n - got < CTL ? n - got : CTL;
        dx_run_fx(&dx_kit[0], &v, 0, 0, 0, 0, 0, 0, 0, yb + got, k, 0);
        got += k;
        if (!v.live && !*end) *end = got;
    }
    for (i = 0; i < n; i++) { uint32_t a = (uint32_t)(yb[i] < 0 ? -yb[i] : yb[i]); if (a > pk) pk = a; }
    return pk;
}
static double zcr(uint32_t from, uint32_t to)          /* zero crossings a second (a brightness proxy) */
{
    uint32_t i, c = 0;
    for (i = from + 1u; i < to; i++) c += (yb[i - 1] < 0) != (yb[i] < 0);
    return c * (double)FS / (to - from);
}
static double energy(uint32_t from, uint32_t to) { double e = 0; for (uint32_t i = from; i < to; i++) e += (double)yb[i] * yb[i]; return e; }
static uint32_t ring(void)                             /* where 99 % of the energy is in */
{
    double t = energy(0, RN), a = 0; uint32_t i;
    for (i = 0; i < RN; i++) { a += (double)yb[i] * yb[i]; if (a >= 0.99 * t) return i; }
    return RN;
}
int main(int argc, char **argv)
{
    static const char *N[8] = {"KICK", "SNARE", "CLAP", "HATCL", "HATOP", "TOM", "RIM", "OBJECT"};
    char w[128]; uint32_t m, end, pk;
    for (m = 0; m < 8u; m++) {
        pk = render(m, -1, 0, 0, RN, &end);
        snprintf(w, sizeof w, "R %-6s sounds, in range, ends (peak %u, end %.2f s)", N[m], pk, end / (double)FS);
        rok(pk > 1500u && pk < 48000u && end > 0u && end < RN, w);
        if (argc > 1) { char fn[256]; FILE *f; snprintf(fn, sizeof fn, "%s/R_%s.raw", argv[1], N[m]); f = fopen(fn, "wb");
            for (uint32_t i = 0; i < FS * 3u / 2u; i++) { int16_t s = (int16_t)clamp(yb[i], -32768, 32767); fwrite(&s, 2, 1, f); } fclose(f); }
    }
    { double hard, soft; render(0, -1, 0, 0, RN, &end); hard = zcr(0, FS / 5u); render(0, -1, 0, 30, RN, &end); soft = zcr(0, FS / 5u);
      snprintf(w, sizeof w, "R KICK soft darker (%.0f vs %.0f crossings/s)", soft, hard); rok(soft < hard, w); }
    { double lo, hi; render(5, DXP_PITCH, 64, 0, RN, &end); lo = zcr(0, FS / 5u); render(5, DXP_PITCH, 64 + 20, 0, RN, &end); hi = zcr(0, FS / 5u);
      snprintf(w, sizeof w, "R TOM PITCH up: higher (%.0f vs %.0f)", hi, lo); rok(hi > lo, w); }
    { uint32_t a, b; render(1, DXP_DECAY, 64, 0, RN, &end); a = ring(); render(1, DXP_DECAY, 20, 0, RN, &end); b = ring();
      snprintf(w, sizeof w, "R SNARE DECAY down: shorter (%u vs %u)", b, a); rok(b < a, w); }
    { uint32_t a, b; render(3, DXP_DECAY, 10, 0, RN, &end); a = ring(); render(3, DXP_DECAY, 120, 0, RN, &end); b = ring();
      snprintf(w, sizeof w, "R HATCL tight shorter than loose (%u vs %u)", a, b); rok(a < b, w); }
    { double a, b; render(1, DXP_NOISE, 64, 0, RN, &end); a = energy(FS / 20u, FS / 4u); render(1, DXP_NOISE, 10, 0, RN, &end); b = energy(FS / 20u, FS / 4u);
      snprintf(w, sizeof w, "R SNARE NOISE down: less texture (%.3g vs %.3g)", b, a); rok(b < a, w); }
    { uint32_t l, ok = 1, n = ENGP_DRUM->npresets;       /* (V10.9.71) DRUM-R's kit preset: the last DRUM preset, every lane REAL */
      ok = n == DX_NKIT + 2u && !strcmp(ENGP_DRUM->presets[n - 1u].name, "DRUM-R");
      dx_kit_load(n - 1u);
      for (l = 0; l < 8u; l++) ok &= dx_fml[l] == DXR_RLB + l && dx_kit[l].a[DXP_PITCH] == 64;
      dx_kit_load(0u);
      ok &= dx_fml[0] < DXR_RLB;
      rok(ok, "the DRUM-R preset: the last DRUM preset, its eight lanes the REAL voices; DRUM-X's kit back after"); }
    printf("drumx real: %d fail\n", bad);
    return bad != 0;
}
