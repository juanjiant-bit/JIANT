/* SPDX-License-Identifier: GPL-3.0-only */
/* (v1.2) MATH BYTE's and FLOAT's MORPH (eng_lofi.c lofi_mb, lofi_mix): ALGO B (P_UGB) and MORPH (P_UGM) on their own
 * page (EDIT > MORPH: ALGO, ALGO B, MORPH), USER's SEED B and MUTA as before. MORPH 0: A alone, bit for bit whatever
 * ALGO B; BYTE's B a plain crossfade (MORPH 127: B's bytes); FLOAT's B one sample in 8, between them on the line (B the
 * same formula as A, MORPH 127: its outline, bounded), FEEDBK A's alone */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"
static int bad;
#define OK(c, s) do { bad += check(s, c); } while (0)
#define BN 8192u
static int32_t a[BN], b[BN], c[BN];
static double delta(const int32_t *x, const int32_t *y)
{
    double d = 0, e = 0;
    for (unsigned i = 0; i < BN; i++) { double z = x[i] - y[i]; d += z * z; e += (double)x[i] * x[i]; }
    return sqrt(d / (e + 1));
}
static void math(int wave, int algo, int algob, int morph, int fbk, int32_t *y)
{
    track_t *t = &trk[0];
    uint32_t n, k;
    ui_power_on(); song.sel = 0; select_engine(ENGI_LOFI); frame(); t->engine = t->eng_req; t->xf_on = 0;
    t->p[P_E1] = (int16_t)wave; t->p[P_E2] = (int16_t)algo; t->p[P_E3] = 0; t->p[P_E5] = (int16_t)fbk; t->p[P_E6] = 0; t->p[P_E7] = 0;
    t->p[P_UGB] = (int16_t)algob; t->p[P_UGM] = (int16_t)morph; t->p[P_CAOS] = 0;
    for (k = 0; k < 8u; k++) { memset(y, 0, CTL * sizeof *y); track_render(t, y, CTL); fvm_host_serve(); }   /* (A and B compiled) */
    trk_note_on(t, 60, 110);
    for (k = 0; k < 4u; k++) { memset(y, 0, CTL * sizeof *y); track_render(t, y, CTL); fvm_host_serve(); }
    trk_all_off(t); for (k = 0; k < NVOICE; k++) memset(&t->v[k], 0, sizeof t->v[k]);
    trk_note_on(t, 60, 110);
    memset(y, 0, BN * sizeof *y);
    for (n = 0; n < BN; n += CTL) track_render(t, y + n, CTL);
}
int main(void)
{
    /* BYTE */
    math(RW_BYTE, 40, 0, 0, 0, a); math(RW_BYTE, 40, 100, 0, 0, b);
    OK(!memcmp(a, b, sizeof a), "BYTE MORPH 0: A alone, bit for bit, whatever ALGO B");
    math(RW_BYTE, 40, 100, 64, 0, b); math(RW_BYTE, 40, 100, 127, 0, c);
    printf("BYTE A 10 -> B 25: MORPH 64 %.3f, 127 %.3f from A\n", delta(a, b), delta(a, c));
    OK(delta(a, b) > 0.05 && delta(a, c) > delta(a, b) * 0.8, "BYTE MORPH: B heard, more of it at 127");
    OK(wave_id_b[0] == (0x4000u | 25u) && wave_prg_b[0].n, "BYTE's B compiled in the part's second program (wave_prg_b)");
    /* FLOAT: B the same formula as A, MORPH 127: within a hair of A (one in 8, the line between); another B: heard */
    math(RW_FLOAT, 40, 0, 0, 0, a); math(RW_FLOAT, 40, 40, 127, 0, b); math(RW_FLOAT, 40, 120, 64, 0, c);
    printf("FLOAT B = A at MORPH 127 %.3f from A; another B at 64 %.3f\n", delta(a, b), delta(a, c));
    {   /* (B one sample in 8, between them on the line: a pitched floatbeat's B its slow outline, bounded) */
        int32_t pk = 0; for (unsigned i = 0; i < BN; i++) { int32_t q = b[i] < 0 ? -b[i] : b[i]; if (q > pk) pk = q; }
        OK(delta(a, b) > 0.01 && pk < 32767 * 2, "FLOAT MORPH 127, B = A one sample in 8: its own outline, bounded");
    }
    OK(delta(a, c) > 0.05, "FLOAT MORPH: another B heard");
    math(RW_FLOAT, 40, 120, 0, 0, b);
    OK(!memcmp(a, b, sizeof a), "FLOAT MORPH 0: A alone, bit for bit");
    math(RW_FLOAT, 40, 120, 64, 60, b);
    OK(delta(a, b) > 0.05, "FLOAT MORPH with FEEDBK: sounding (FEEDBK A's alone)");
    /* the page: ALGO, ALGO B, MORPH on BYTE and FLOAT; USER's SEED B and MUTA as before */
    {
        int16_t *vp;
        ui_power_on(); song.sel = 0; select_engine(ENGI_LOFI); frame();
        TSEL->p[P_E1] = RW_FLOAT; frame();
        OK(nav_put(SEC_EDIT, "MORPH") && !strcmp(nav_page_name(), "MORPH"), "FLOAT: EDIT > MORPH");
        OK(!strcmp(page_desc(cur_page(), 1, &vp)->label, "ALGO B") && !strcmp(page_desc(cur_page(), 2, &vp)->label, "MORPH"), "MORPH: ALGO B, MORPH");
        TSEL->p[P_E1] = RW_USER; frame();
        OK(!nav_put(SEC_EDIT, "MORPH") && nav_put(SEC_EDIT, "USER"), "USER: no MORPH page, its USER page");
        OK(!strcmp(track_desc(TSEL, P_UGB)->label, "SEED B"), "USER: SEED B as before");
    }
    printf("math_morph: %s\n", bad ? "FAIL" : "all ok");
    return bad != 0;
}
