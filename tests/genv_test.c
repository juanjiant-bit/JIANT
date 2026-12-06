/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (JIANT FM V10.8.89's tests/genv_test.c, ported) GLO > GLOBAL ENVELOPE (params.c genv_v, mod.c genv_mod, life.c
 * life_master's mask): every knob OFF the render bit for bit what it was (nothing runs: mod_begin as before, a track's
 * parameters as they were after the knobs were turned and back); DECAY +10 (X2.06) about twice the decay on WAVE (its
 * ENV) and on a DRUM-W kit (its hits' DECAY); SUSTAIN scales the held level; the page (GLO's ENVELOPE tab after SETUP),
 * its knobs, its OFF / X2.06 / X0.25; kept with the project ('G' 'E'), none written while OFF, an older project and
 * CLEAR PROJECT OFF */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"

#include <math.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#define GN (FS * 3u)
static int32_t *ga, *gb;                                /* (shared: each render a process of its own from one state) */
static void ge_setup(uint32_t eng)
{
    unsigned k;
    ui_power_on(); set_engine_of(&trk[0], eng); trk[0].engine = trk[0].eng_req; frame();
    for (k = 1; k < NTRK; k++) trk[k].p[P_MUTE] = 1;
    trk[0].p[P_REV] = trk[0].p[P_DLY] = trk[0].p[P_CHOR] = 0;
    trk[0].p[P_ATK] = 0; trk[0].p[P_DEC] = 60; trk[0].p[P_SUS] = 0; trk[0].p[P_REL] = 60;
    song.master_q12 = 4096; song.g[G_BPM] = 120; frames(8);
    { int32_t o[CTL * 2]; for (k = 0; k < 400u; k++) mix_block(o, CTL); }   /* (the sound's load and its fade done) */
    rev_clear(); fx.rm_ph = 0; for (k = 0; k < 4u; k++) fx.rm_m[k] = fx.rm_t[k] = 0;
}
static void ge_seed(void) { rng_state = 0x1234567u; clay_rng = 1u; dx_mot_rng = 0x9E3779B9u; mod_seed = 0x2545F491u; }
static void ge_play(uint32_t eng, int32_t *y)          /* a note (a kit: its kick) from the start, its mono sum */
{
    int32_t b[CTL * 2];
    unsigned n = 0, i;
    trk_note_on(&trk[0], eng == ENGI_DRUM ? 36u : 48u, 120u);
    while (n < GN) {
        mix_block(b, CTL);
        for (i = 0; i < CTL && n < GN; i++) y[n++] = (b[2 * i] + b[2 * i + 1]) / 2;
    }
}
/* the time from the loudest 5 ms to the first 5 ms 20 dB under it, in ms */
static double ge_decay(const int32_t *y, double *peak)
{
    unsigned w = FS / 200u, i, j, at = 0;
    double pk = 0, r;
    for (i = 0; i + w <= GN; i += w) {
        for (r = 0, j = i; j < i + w; j++) r += (double)y[j] * y[j];
        r = sqrt(r / w);
        if (r > pk) pk = r, at = i;
    }
    if (peak) *peak = pk;
    for (i = at; i + w <= GN; i += w) {
        for (r = 0, j = i; j < i + w; j++) r += (double)y[j] * y[j];
        if (sqrt(r / w) < pk * 0.1) return (i - at) * 1000.0 / FS;
    }
    return 1e9;
}
static double ge_rms(const int32_t *y, unsigned a, unsigned b) { double e = 0; for (unsigned i = a; i < b; i++) e += (double)y[i] * y[i]; return sqrt(e / (b - a)); }
static void ge_set(int a, int d, int s, int r)
{
    genv_v[0] = (int16_t)a; genv_v[1] = (int16_t)d; genv_v[2] = (int16_t)s; genv_v[3] = (int16_t)r;
    life_master();                                      /* (the block's mask: macro_master's, mix_block) */
}
int main(void)
{
    int bad = 0, ok;
    static const uint32_t ENG[2] = {ENGI_WAVE, ENGI_DRUM};
    static const char *const NM[2] = {"WAVE", "DRUM-W"};
    char val[16];
    const char *unit;
    unsigned e;
    ga = mmap(0, 2u * GN * sizeof *ga, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    gb = ga + GN;
    ui_power_on();
    ok = !genv_v[0] && !genv_v[1] && !genv_v[2] && !genv_v[3] && !GENV_ON;
    bad += check("GLOBAL ENVELOPE: OFF at power-on", ok);
    for (e = 0; e < 2u; e++) {
        double t0, t1, p0, p1;
        int m, fine = 1;
        ge_setup(ENG[e]);
        for (m = 0; m < 2; m++) {                       /* (two children of this one state: the same render twice) */
            pid_t pid = (fflush(stdout), fork());
            if (pid) { int st = 0; waitpid(pid, &st, 0); fine &= WIFEXITED(st) && !WEXITSTATUS(st); continue; }
            ok = 1;
            if (m) {                                    /* (the knobs turned, a block's matrix run with them, back OFF) */
                int16_t keep[P_COUNT], b0[P_COUNT];
                int r0, n0;
                memcpy(keep, trk[0].p, sizeof keep);
                r0 = mod_begin(&trk[0]); n0 = MOD.nk;   /* (the sound's own routes, as before) */
                memcpy(b0, trk[0].p, sizeof b0);
                if (r0) mod_end(&trk[0]);
                ge_set(7, 10, -5, 19);
                ok = mod_begin(&trk[0]) && trk[0].p[P_DEC] != keep[P_DEC] &&
                     (ENG[e] != ENGI_DRUM || trk[0].p[P_E3] == keep[P_E3] + 15);
                mod_end(&trk[0]);
                ok &= !memcmp(keep, trk[0].p, sizeof keep);
                ge_set(0, 0, 0, 0);
                ok &= mod_begin(&trk[0]) == r0 && (!r0 || MOD.nk == n0) && !memcmp(b0, trk[0].p, sizeof b0);
                if (r0) mod_end(&trk[0]);
                ok &= !memcmp(keep, trk[0].p, sizeof keep);
                if (!ok) printf("  child: r0 %d n0 %d\n", r0, n0);
            }
            ge_seed(); ge_play(ENG[e], m ? gb : ga);
            fflush(stdout); _exit(!ok);
        }
        ok = fine && !memcmp(ga, gb, GN * sizeof ga[0]) && ge_rms(ga, 0, GN) > 50;
        printf("  %s: OFF render %s, energy %.0f\n", NM[e], memcmp(ga, gb, GN * sizeof ga[0]) ? "differs" : "bit for bit", ge_rms(ga, 0, GN));
        bad += check(e ? "GLOBAL ENVELOPE OFF: DRUM-W's render bit for bit, its parameters as they were" :
                         "GLOBAL ENVELOPE OFF: WAVE's render bit for bit, its parameters as they were (the matrix as before)", ok);
        t0 = ge_decay(ga, &p0);
        ge_setup(ENG[e]); ge_set(0, 10, 0, 0); ge_seed(); ge_play(ENG[e], gb);
        t1 = ge_decay(gb, &p1);
        printf("  %s: decay (-20 dB) %.1f ms -> %.1f ms with DECAY X2.06 (x%.2f), peak %.0f -> %.0f\n", NM[e], t0, t1, t1 / t0, p0, p1);
        ok = t0 > 5 && t0 < 1e8 && t1 / t0 > 1.75 && t1 / t0 < (e ? 2.7 : 2.45);   /* (v14j: alien's kit KICK, one
                                                         * swept oscillator since v14h: its -20 dB point x2.52) */
        bad += check(e ? "GLOBAL ENVELOPE DECAY X2.06: a DRUM-W kit's hit about twice as long" :
                         "GLOBAL ENVELOPE DECAY X2.06: WAVE's decay about twice as long", ok);
        ge_set(0, 0, 0, 0);
        {   /* no knob moved by it: the track's ENV and the kit's DECAY as they were after the render */
            ok = trk[0].p[P_DEC] == 60 && trk[0].p[P_ATK] == 0 && trk[0].p[P_REL] == 60;
            bad += check(e ? "GLOBAL ENVELOPE: DRUM-W's knobs never move" : "GLOBAL ENVELOPE: WAVE's knobs never move", ok);
        }
    }
    {   /* (v14j) ALIEN: its station through the shared amp envelope (voice_amp), so GLOBAL ENVELOPE reaches it: the block's
         * matrix moves its ENV, puts it back, and SUSTAIN X0.25 lowers the radio's held level */
        int16_t keep[P_COUNT];
        int32_t o[CTL * 2];
        unsigned i, k;
        double a0 = 0, a1 = 0;
        for (k = 0; k < 2u; k++) {
            ge_setup(ENGI_ALIEN); trk[0].p[P_SUS] = 100; trk[0].p[P_MUTE] = 0;
            if (k) ge_set(0, 0, -19, 0);
            ge_seed(); trk_note_on(&trk[0], 48u, 120u);
            for (i = 0; i < 1200u; i++) { mix_block(o, CTL); if (i >= 600u) for (unsigned j = 0; j < 2u * CTL; j++) *(k ? &a1 : &a0) += (double)o[j] * o[j]; }
        }
        ge_set(7, 10, -5, 19);
        memcpy(keep, trk[0].p, sizeof keep);
        ok = mod_begin(&trk[0]) && trk[0].p[P_DEC] != keep[P_DEC];
        mod_end(&trk[0]);
        ok &= !memcmp(keep, trk[0].p, sizeof keep);
        ge_set(0, 0, 0, 0);
        printf("  ALIEN: held level %.0f -> %.0f with SUSTAIN X0.25\n", sqrt(a0 / 1200 / CTL), sqrt(a1 / 1200 / CTL));
        bad += check("GLOBAL ENVELOPE reaches ALIEN: its ENV moved by the block, put back; SUSTAIN X0.25 its level lower", ok && a0 > 0 && a1 < a0 * 0.7);
    }
    {   /* SUSTAIN: the held level times its factor (X0.25 at -19), the same note */
        double s0, s1;
        ge_setup(ENGI_WAVE); trk[0].p[P_SUS] = 100; ge_seed(); ge_play(ENGI_WAVE, ga);
        ge_setup(ENGI_WAVE); trk[0].p[P_SUS] = 100; ge_set(0, 0, -19, 0); ge_seed(); ge_play(ENGI_WAVE, gb);
        s0 = ge_rms(ga, GN / 2u, GN); s1 = ge_rms(gb, GN / 2u, GN);
        printf("  WAVE: held level %.0f -> %.0f with SUSTAIN X0.25 (x%.2f)\n", s0, s1, s1 / (s0 + 1e-9));
        bad += check("GLOBAL ENVELOPE SUSTAIN X0.25: WAVE's held level lower", s0 > 50 && s1 < s0 * 0.6 && s1 > s0 * 0.05);
        ge_set(0, 0, 0, 0);
    }
    {   /* the page: GLO's ENVELOPE tab after SETUP, KNOB 1..4 the four, OFF in the middle, the factor beside it */
        const param_desc_t *d;
        int16_t *vp;
        ui_power_on(); frame();
        ok = nav_put(SEC_GLO, "SYSTEM");
        frames(320); press(B_GLO); frame();
        ok &= str_eq(cur_page()->title, "GLOBAL ENVELOPE") && cur_page()->fam == FAM_GLO;
        frames(320); press(B_GLO); frame();
        ok &= str_eq(cur_page()->title, "MIXER");       /* (round to the first group) */
        if (!ok) printf("  page: after ENVELOPE %s\n", cur_page()->title);
        bad += check("GLO: ENVELOPE a tab of its own after SETUP, GLO round to MIXER", ok);
        go_title("GLOBAL ENVELOPE"); frame();
        ok = str_eq(cur_page()->title, "GLOBAL ENVELOPE") && cur_page()->fam == FAM_GLO;
        turn(EN_K2, 10); frame();
        ok &= genv_v[1] == 10 && !genv_v[0] && !genv_v[2] && !genv_v[3] && GENV_ON;
        turn(EN_K4, -40); frame();
        ok &= genv_v[3] == -GE_MAX;
        d = page_desc(cur_page(), 1, &vp);
        ok &= vp == &genv_v[1] && str_eq(d->label, "DEC");
        param_format(d, 0, val, &unit); ok &= str_eq(val, "OFF");
        param_format(d, 10, val, &unit); ok &= str_eq(val, "X2.06");
        param_format(d, -GE_MAX, val, &unit); ok &= str_eq(val, "X0.25");
        param_format(d, 6, val, &unit); ok &= str_eq(val, "X1.55");
        param_format(d, GE_MAX, val, &unit); ok &= str_eq(val, "X3.97");
        if (!ok) {
            printf("  page: %s %d %d %d %d;", cur_page()->title, genv_v[0], genv_v[1], genv_v[2], genv_v[3]);
            for (int v = -GE_MAX; v <= GE_MAX; v += 5) { param_format(d, v, val, &unit); printf(" %d:%s", v, val); }
            printf("\n");
        }
        bad += check("GLO > GLOBAL ENVELOPE: KNOB 2 DECAY, KNOB 4 RELEASE down to X0.25; OFF, X2.06, X0.25 shown", ok);
        ge_set(0, 0, 0, 0);
    }
    {   /* a project: OFF writes no block; set, 'G' 'E' kept and back after a load; one without it: OFF; CLEAR PROJECT: OFF */
        uint32_t n0, n1;
        ui_power_on();
        project_capture(&proj_scratch);
        n0 = proj_packed_size(&proj_scratch);
        ok = !project_save(2);
        ge_set(-3, 10, 0, 19);
        project_capture(&proj_scratch);
        n1 = proj_packed_size(&proj_scratch);
        ok &= n1 == n0 + 2u + sizeof proj_scratch.ge && !project_save(1);
        if (!ok) printf("  sizes %u %u\n", n0, n1);
        ge_set(0, 0, 0, 0);
        project_load(1); frames(4);
        ok &= genv_v[0] == -3 && genv_v[1] == 10 && genv_v[2] == 0 && genv_v[3] == 19;
        project_load(2); frames(4);
        ok &= !GENV_ON;
        bad += check("GLOBAL ENVELOPE: saved with the project and loaded back; OFF writes no block, loads OFF", ok);
        ge_set(5, 5, 5, 5);
        system_init();
        bad += check("GLOBAL ENVELOPE: CLEAR PROJECT (system_init) OFF", !GENV_ON);
    }
    printf(bad ? "genv: %d FAILED\n" : "genv: all ok\n", bad);
    return bad != 0;
}
