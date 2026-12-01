/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (JIANT FM's step-RAMP fix, on BYTE) the MOD source RAMP (mod.c MS_RAMP, seq.c ramp_src): a step's RAMP with no lock
 * drives it 0 -> 1 along the step's CURVE over its LENGTH (FROM OPP: 1 -> 0), back to 0 after, again each time the step
 * plays; 0 stopped; a step with a lock glides the lock as before (the source 0, the lock's values the same as without a
 * MOD slot on RAMP); no MOD slot on RAMP: nothing runs (as before); SEQ > COMP's card and hint, LFO > MATRIX's names.
 *   cc -O2 -w -Ibuild/gen -Ifirmware/src -Itests tests/step_ramp_test.c -lm -o build/step_ramp */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"

static int bad;
static void ck(const char *what, int ok)
{
    printf("step_ramp: %-92s %s\n", what, ok ? "ok" : "FAIL");
    bad += !ok;
}
/* track 1: WAVE, 16 steps of 1/16, a note each; step 0 a RAMP of VALUE v, LENGTH l (clen); a LOCK of F.CUT `to` on it
 * when lock; SRC 1 RAMP -> F.CUT (AMT 64) when slot */
static track_t *pat(uint32_t v, uint32_t l, int lock, int16_t to, int slot)
{
    track_t *t;
    uint32_t i;
    ui_power_on();
    song.sel = 0;
    select_engine(ENGI_WAVE);
    frame();
    t = TSEL;
    track_defaults_steps(t);
    t->p[P_SLEN] = 16; t->p[P_SDIV] = 2; t->p[P_SGATE] = 64; t->p[P_SSWING] = 0; song.g[G_SWING] = 0;
    for (i = 0; i < 16u; i++) t->step[i] = (step_t){{(uint8_t)(48 + (i % 4u) * 3u)}, 1, ST_NOTE, 0, 100};
    t->step[0].comp = CO_MAKE(CA_RAMP, CC_ALWAYS); t->step[0].carg = (uint8_t)v; t->step[0].clen[0] = (uint8_t)l;
    for (i = 0; i < 12u; i++) t->p[P_M1SRC + i] = 0;
    if (slot) { t->p[P_M1SRC] = MS_RAMP; t->p[P_M1DST] = MD_FCUT; t->p[P_M1AMT] = 64; }
    motion_clear(t);
    if (lock) ck("  the lock set", !motion_set_lock(t, 0, P_FCUT, to));
    return t;
}
/* steps steps: the source (sv) and F.CUT (cv) at the end of each */
static void run(track_t *t, uint32_t steps, int32_t *sv, int16_t *cv)
{
    uint32_t s, per = div_samples((uint32_t)t->p[P_SDIV]), done = 0;
    for (s = 0; s < steps; s++) {
        for (; done + CTL <= (s + 1u) * per; done += CTL)
            seq_tick(t, CTL);
        if (sv) sv[s] = mod_tsrc(t, MS_RAMP, 0);
        if (cv) cv[s] = t->p[P_FCUT];
    }
}
int main(void)
{
    int32_t sv[48], s2[48];
    int16_t cv[48], c2[48];
    uint32_t i;
    int ok;
    track_t *t;
    {   /* lockless, LIN, 4 steps: 0 -> 1 over steps 0..3, 0 after, again at step 16; F.CUT's knob untouched */
        int16_t knob;
        t = pat(0, 3, 0, 0, 1);
        knob = t->p[P_FCUT];
        seq_start();
        run(t, 40, sv, cv);
        printf("step_ramp:   LIN by step:"); for (i = 0; i < 20u; i++) printf(" %d", (int)sv[i]); printf("\n");
        ok = sv[0] > 6000 && sv[0] < 10500 && sv[1] > 14000 && sv[1] < 18500 && sv[2] > 22500 && sv[2] < 26500 && sv[3] >= 32000;
        for (i = 5; i < 16u; i++) ok &= sv[i] == 0;
        ok &= sv[16] == sv[0] && sv[17] == sv[1] && sv[19] == sv[3] && sv[32] == sv[0] && sv[21] == 0;
        for (i = 0; i < 40u; i++) ok &= cv[i] == knob;
        ck("no lock, LIN over 4 steps: 0 -> 1 along the step, 0 after it, again each time the step plays; the knob kept", ok);
        seq_tick(t, CTL);
        seq_stop();
        ck("stopped: 0", mod_tsrc(t, MS_RAMP, 0) == 0);
        seq_start();
        run(t, 2, sv, 0);
        ok = sv[0] > 0 && sv[1] > sv[0];
        seq_stop();
        for (i = 0; i < 20u; i++) seq_tick(t, CTL);
        ck("PLAY again: from 0 at step 0; STOP mid-way: 0 at once and stays 0", ok && mod_tsrc(t, MS_RAMP, 0) == 0);
    }
    {   /* FROM OPP: 1 -> 0; EXP: slow first; LENGTH in bars: 1 bar = 16 steps */
        t = pat(6u, 3, 0, 0, 1);
        seq_start();
        run(t, 6, sv, 0);
        ok = sv[0] > 22500 && sv[0] < 26500 && sv[1] < sv[0] && sv[2] < sv[1] && sv[3] < 600 && sv[5] == 0;
        t = pat(1u, 3, 0, 0, 1);
        seq_start();
        run(t, 6, s2, 0);
        ok &= s2[1] < 8192 / 2 && s2[3] >= 30000 && s2[5] == 0;     /* (EXP: x^3, half way ~1/8) */
        printf("step_ramp:   OPP LIN:"); for (i = 0; i < 6u; i++) printf(" %d", (int)sv[i]);
        printf("  EXP:"); for (i = 0; i < 6u; i++) printf(" %d", (int)s2[i]); printf("\n");
        t = pat(CV_RAMP_BARS, 0, 0, 0, 1);
        t->p[P_SLEN] = 12;
        seq_start();
        run(t, 26, sv, 0);
        printf("step_ramp:   1 BAR on 12:"); for (i = 0; i < 26u; i++) printf(" %d", (int)sv[i]); printf("\n");
        ok &= sv[7] > 14000 && sv[7] < 18500 && sv[12] > sv[11] && sv[15] >= 32000 && sv[17] == 0 && sv[24] > 0 && sv[24] < 4000;
        ck("FROM OPP 1 -> 0; CURVE EXP slow first; LENGTH 1 BAR over a pattern of 12: no restart at 12, again at 24", ok);
    }
    {   /* the source into the matrix: F.CUT moved by mod_begin, put back by mod_end */
        int16_t knob, lo, hi;
        t = pat(0, 3, 0, 0, 1);
        t->p[P_FCUT] = 0;
        knob = t->p[P_FCUT];
        seq_start();
        run(t, 1, 0, 0);
        mod_begin(t); lo = t->p[P_FCUT]; mod_end(t);
        run(t, 3, 0, 0);
        mod_begin(t); hi = t->p[P_FCUT]; mod_end(t);
        printf("step_ramp:   F.CUT through the matrix: %d then %d (knob %d)\n", lo, hi, knob);
        ck("LFO > MATRIX: SRC RAMP -> F.CUT, AMT 64: the cutoff opens with the ramp, the knob's value after the block",
           lo > knob && hi > lo && t->p[P_FCUT] == knob);
        t->p[P_M1AMT] = -64;
        mod_begin(t); lo = t->p[P_FCUT]; mod_end(t);
        ck("  AMT negative: the other way", lo <= knob);
        seq_stop();
    }
    {   /* a lock on the step: the lock glides as before, the source 0; the same values with or without a slot on RAMP */
        t = pat(0, 3, 1, 100, 0);
        t->p[P_FCUT] = 20;
        seq_start();
        run(t, 24, 0, c2);
        seq_stop();
        t = pat(0, 3, 1, 100, 1);
        t->p[P_FCUT] = 20;
        seq_start();
        run(t, 24, sv, cv);
        seq_stop();
        printf("step_ramp:   F.CUT locked:"); for (i = 0; i < 20u; i++) printf(" %d", cv[i]); printf("\n");
        ok = !memcmp(cv, c2, sizeof cv[0] * 24u) && cv[0] > 20 && cv[3] >= 95 && cv[6] == 20 && cv[16] == cv[0];
        for (i = 0; i < 24u; i++) ok &= sv[i] == 0;
        ck("a LOCK on the step: it glides as before (identical with a MOD slot on RAMP), the source stays 0", ok);
    }
    {   /* no MOD slot reads RAMP: a lockless RAMP runs nothing (as before) */
        t = pat(0, 3, 0, 0, 0);
        seq_start();
        run(t, 6, 0, 0);
        ck("no lock and no MOD slot on RAMP: nothing runs (the per-track state idle, as before)", !rmp[0].id);
        seq_stop();
    }
    {   /* the names: SRC RAMP (the last, 32), STEP RAMP in full, the route "STEP RAMP > .." */
        char b[28], w[40];
        mod_full(TSEL, 1u, MS_RAMP, b, sizeof b, w, sizeof w);
        printf("step_ramp:   [%s] [%s] short %s\n", b, w, PN_AT(N_MSRC, MS_RAMP));
        ok = MS_RAMP == 32 && MS_N == 33 && !strcmp(PN_AT(N_MSRC, MS_RAMP), "RAMP") && !strcmp(b, "STEP RAMP") && w[0];
        ok &= !MS_BIPOLAR(MS_RAMP) && !MS_VOICE(MS_RAMP);
        ck("LFO > MATRIX: SRC 32 RAMP, in full STEP RAMP, unipolar, per track", ok);
    }
    {   /* SEQ > COMP: KNOB 1 to RAMP on a step with no lock: the hint, KNOB 4's card MOD 0>1 / MOD 1>0 */
        uint32_t a;
        t = pat(0, 0, 0, 0, 0);
        t->step[0].comp = t->step[0].carg = t->step[0].clen[0] = 0;
        go_page(GR_COMP); cursor_set(0); frame();
        for (a = 0; a < 40u && comp_view() != CA_RAMP; a++) turn(EN_K1, 1);
        frame();
        printf("step_ramp:   hint [%s] card [%s]\n", ui.msg, ui.col[3]);
        ok = comp_view() == CA_RAMP && t->step[0].clen[0] == 15u && !strcmp(ui.msg, "LOCK A PARAM OR MATRIX>RAMP");
        ok &= !strncmp(ui.col[3], "MOD 0>1|LIN|", 12);
        turn(EN_K4, 7); frame();                        /* OPP EXP */
        ok &= !strncmp(ui.col[3], "MOD 1>0|EXP|", 12);
        motion_set_lock(t, 0, P_FCUT, 100);
        ui.force = 1; frame();
        ok &= !strncmp(ui.col[3], "OPP|EXP|", 8);
        ck("SEQ > COMP: RAMP with no lock, the hint LOCK A PARAM OR MATRIX>RAMP, KNOB 4 MOD 0>1 / MOD 1>0; locked OPP", ok);
    }
    printf(bad ? "step_ramp: %d FAILED\n" : "step_ramp: all ok\n", bad);
    return bad != 0;
}
