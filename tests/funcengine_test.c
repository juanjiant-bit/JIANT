/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (BYTE 0.17) FUNC as an engine of its own (eng_lofi.c ENG_FUNC): its number, its place in the picker, its pages and
 * names; a project of before it (MATH WAVE FUNC) loading as FUNC, one of it stored as MATH WAVE FUNC (a firmware without
 * it loads it); every FORM's preset sounding, none clipping, at its own knobs and at their ends; the new recipes'
 * rhythms where they are written. With a directory as its argument: a WAV of each new recipe there */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"
#include <assert.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
static project_t a, b;
static project_store_t stored;
static void wav(const char *path, const int16_t *x, uint32_t n)
{
    FILE *f = fopen(path, "wb");
    uint32_t bytes = n * 4u, v;
    assert(f);
    fwrite("RIFF", 1, 4, f); v = 36u + bytes; fwrite(&v, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    v = 16; fwrite(&v, 4, 1, f); v = 1u | 2u << 16; fwrite(&v, 4, 1, f); v = FS; fwrite(&v, 4, 1, f);
    v = FS * 4u; fwrite(&v, 4, 1, f); v = 4u | 16u << 16; fwrite(&v, 4, 1, f);
    fwrite("data", 1, 4, f); fwrite(&bytes, 4, 1, f); fwrite(x, 4, n, f); fclose(f);
}
static void setup(uint32_t preset)
{
    ui_power_on(); song.sel = 0; select_engine(ENGI_FUNC); frame();
    for (uint32_t k = 1; k < NTRK; k++) trk[k].p[P_MUTE] = 1;
    apply_preset_to(TSEL, preset); math_poll(); frame(); song.master_q12 = 4096;
    int32_t o[CTL * 2];
    for (uint32_t j = 0; j < 20; j++) mix_block(o, CTL);
}
/* the mix of the transport playing for ms: its peak and RMS (and its samples into pcm, when asked) */
static int16_t pcm[FS * 9u * 2u], dpcm[FS * 24u * 2u];
static void play(uint32_t ms, int32_t *peak, double *rms, int keep)
{
    int32_t o[CTL * 2];
    double e = 0;
    uint32_t n = FS / 1000u * ms / CTL, at = 0;
    *peak = 0;
    transport_req = 1;
    for (uint32_t j = 0; j < n; j++) {
        mix_block(o, CTL);
        for (uint32_t i = 0; i < CTL * 2u; i++) {
            int32_t v = o[i] < 0 ? -o[i] : o[i];
            if (v > *peak) *peak = v;
            e += (double)o[i] * o[i];
            if (keep && at < NELEM(pcm)) pcm[at++] = (int16_t)clamp(o[i], -32768, 32767);
        }
    }
    *rms = sqrt(e / (n * CTL * 2.0));
    transport_req = 2;
    for (uint32_t j = 0; j < FS / 4u / CTL; j++) mix_block(o, CTL);
}

/* ---- (funcplay) FUNC played live: its sections, fills, groove, layers, the keys' loop */
#define FPN (FS * 12u)
static int16_t *fa, *fbuf;
static uint32_t fpb[FPN / CTL + 4u];                   /* each block's P (Q16 beats) at its start */
typedef void (*fp_cb_t)(uint32_t blk);
static uint32_t fp_beat_blk(double beat)               /* the block whose P range holds beat */
{
    uint32_t j;
    for (j = 1; j < FPN / CTL; j++) if (fpb[j] > (uint32_t)(beat * 65536.0)) return j - 1u;
    return 0;
}
static void fp_setup(uint32_t form)
{
    setup(form - 1u);
    TSEL->p[P_DLY] = TSEL->p[P_REV] = TSEL->p[P_CHOR] = 0;
    memset(fp_st, 0, sizeof fp_st);
    memset(fp_kp[0] + 2, 0, 4u * sizeof fp_kp[0][0]); memset(fn_sg, 0, sizeof fn_sg);   /* (funcmotion: MOTION still,
                                                         * its own checks in funcmotion_test.c) */
    song.g[G_BPM] = 120;
    {   /* (the same start each time: the buses' tails out, the generators' seeds) */
        int32_t x[CTL * 2]; uint32_t j;
        for (j = 0; j < FS * 2u / CTL; j++) mix_block(x, CTL);
        rng_state = 0x1234567u; clay_rng = 1u; dx_mot_rng = 0x9E3779B9u; mod_seed = 0x2545F491u;
        ap_rng = 0x2545F491u; pfx_seed = 0x9E3779B9u; mns_clk = 0; lev_env = 0; lev_g = lev_cur = 32768; lev_dg = 0;
        memset(TSEL->v, 0, sizeof TSEL->v); TSEL->lfo_ph = 0; TSEL->lfo_val = TSEL->lfo_fade = 0; fx_trip(0, CTL); memset(&fx, 0, sizeof fx);
        tf_ic1[0] = tf_ic2[0] = 0; memset(fns, 0, sizeof fns); memset(fnb, 0, sizeof fnb); drift_clk[0] = 0; pl_g[0] = 0; dist_w[0] = 0; memset(l24_s, 0, sizeof l24_s); memset(ms_s, 0, sizeof ms_s); memset(dist_nlp, 0, sizeof dist_nlp);
    }
}
/* (v1.2) the twenty recipes draw their drums from P (no kick() snare() hat(), nothing for the sections' mask, DENSITY,
 * the fills' grid to show by): the live play's checks on v1.1's AMEN and ACID as CUSTOM texts (a part's own) */
#define FP_AMEN "func{let j=int(P*4);let m=rnd(j>>2^d);let i=((m&255)<b?m>>8&7:j>>2&7)*4+(j&3);let g=P*4%1*.25;return cr(sat(kick(g+(4227527674>>i&1)*2)+snare(g+(3178196335>>i&1)*2)*C+hat(P*2%1*.5)*A),64-int(B*60)*(m%3<1));}"
#define FP_ACID "func{let k=int(P*4);let h=rnd(k%16^d);let e=ev(P*4%1,1,2);let q=h%4==0;return th(rf(sw(n-72+\"00030<0700:50307\"[h&15]),90+e*(300+A*5000)*(1+q*C*2),.5+B*.45)*(1.4+q*C)*eu(k,d)*e*1.6);}"
static void fp_custom(const char *s)
{
    fp_setup(1);
    lyr_set(0, s); TSEL->p[P_E7] = 0; math_poll();
    assert(TSEL->eng_req == ENGI_FUNC && lofi_prg[0].func && lofi_prg[0].n);
}
#define fp_amen() fp_custom(FP_AMEN)
static int fp_stem;                                    /* (momentary MUTATE) the part's own (its stem: no master's leveler) */
/* the transport playing ms from its start, the left channel into o (fp_stem: the part's stem), a call before each block */
static void fp_play(uint32_t ms, int16_t *o, fp_cb_t cb)
{
    int32_t x[CTL * 2];
    uint32_t n = FS / 1000u * ms / CTL, j, i;
    if (fp_stem) fx_stems = 1;
    transport_req = 1;
    for (j = 0; j < n && (j + 1u) * CTL <= FPN; j++) {
        if (cb) cb(j);
        mix_block(x, CTL);
        fpb[j] = func_clock_begin;
        for (i = 0; i < CTL; i++) o[j * CTL + i] = (int16_t)clamp(fp_stem ? stem_buf[0][i] : x[2u * i], -32768, 32767);
    }
    fpb[j] = func_clock_end;
    transport_req = 2;
    for (j = 0; j < FS / 4u / CTL; j++) mix_block(x, CTL);
}
/* (each run from the same state: a child process plays it, the parent's state untouched; its output, its blocks' P
 * and its FUNC state after, shared) */
static struct { uint32_t fpb[FPN / CTL + 4u]; fp_t st; } *fp_sh;
static void fp_run(uint32_t ms, int16_t *o, fp_cb_t cb)
{
    int st = 0;
    pid_t pid;
    fflush(stdout);
    pid = fork();
    if (!pid) { fp_play(ms, o, cb); memcpy(fp_sh->fpb, fpb, sizeof fpb); fp_sh->st = fp_st[0]; _exit(0); }
    waitpid(pid, &st, 0);
    assert(WIFEXITED(st) && !WEXITSTATUS(st));
    memcpy(fpb, fp_sh->fpb, sizeof fpb);
}
static uint32_t fp_first_diff(const int16_t *a, const int16_t *b, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n && a[i] == b[i]; i++) {}
    return i;
}
static double fp_rms(const int16_t *a, uint32_t from, uint32_t to)
{
    double e = 0; uint32_t i;
    for (i = from; i < to; i++) e += (double)a[i] * a[i];
    return sqrt(e / (to > from ? to - from : 1u));
}
static void funcplay_checks(int argc, char **argv)
{
    uint32_t j, d, k, f;
    fa = mmap(0, FPN * 4u + sizeof *fp_sh, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    assert(fa != MAP_FAILED);
    fbuf = fa + FPN; fp_sh = (void *)(fbuf + FPN);
    /* 1 as written at the middles (old projects, presets): its render the old path; the live path at the middles the
     * same samples, bit for bit (a GROOVE asked: func_run runs, nothing moves) */
    for (f = 1; f < FUNC_NFORM; f++) {
        fp_setup(f);
        for (k = 0; k < 5u; k++) assert(TSEL->p[FUNC_PID[k]] == FUNC_PX[k].def);
        assert(fp_kp[0][0] == 64 && !fp_kp[0][1]);
        assert(!func_live(TSEL));
        fp_run(3000, fa, 0);
        TSEL->p[P_SLEN] = 64; fs_put(&TSEL->step[63], FE_MUTE);   /* (funcui: an event on a step not reached yet: the
                                                         * live path all along) */
        func_tick(0);                                   /* (its steps looked at) */
        assert(func_live(TSEL));
        fp_run(3000, fbuf, 0);
        fs_put(&TSEL->step[63], 0);
        d = fp_first_diff(fa, fbuf, FS * 3u);
        if (d < FS * 3u - CTL) fprintf(stderr, "FORM %u: the live path differs at %u (%d %d)\n", f, d, fa[d], fbuf[d]);
        assert(d >= FS * 3u - CTL);
    }
    puts("funcplay: every FORM at the middles: the old render, and the live path bit for bit PASS");
    /* 2 (funcui) the keys' events on the formula's time (fe_tp): a HIT the bar's eighth, stacked hits and a ratchet
     * in parts each from its start, STUT the step before, REV backwards, GLITCH inside the step; nothing: as it is */
    {
        uint32_t r, x, bar = 0x80000u, st = bar + 5u * 0x4000u, o, e;
        for (o = 0; o < 0x4000u; o += 0x111u) assert(fe_tp(st + o, 0, 1) == st + o);
        for (k = 0; k < 8u; k++)                        /* HIT k+1: what the formula plays on that eighth */
            for (o = 0; o < 0x4000u; o += 0x333u) assert(fe_tp(st + o, 1u << k, 1) == bar + k * 0x8000u + o);
        e = 1u | 4u | (2u << 16);                       /* hits 1 and 2, x3: six parts, 1 2 1 2 1 2, each from its start */
        for (j = 0; j < 6u; j++) {
            r = st + j * 0x4000u / 6u + 0x100u;
            x = fe_tp(r, e, 1);
            assert(x == bar + (j & 1u) * 0x10000u + 0x100u + (j * 0x4000u / 6u - j * (0x4000u / 6u)));
        }
        for (k = 1; k <= 6u; k++) {                     /* each ratchet: its parts, each the step's start again */
            uint32_t pr = FR_N(k), pl = 0x4000u / pr;
            assert(pr == "\1\2\3\4\5\6\10"[k]);
            for (j = 0; j < pr; j++) { x = fe_tp(st + j * 0x4000u / pr + 7u, k << 16, 1); assert(x >= st && x < st + pl); }
        }
        assert(fe_tp(st + 0x123u, FE_STUT, 1) == st - 0x4000u + 0x123u);
        assert(fe_tp(st + 0x123u, FE_REV, 1) == st + 0x3FFFu - 0x123u);
        assert(fe_tp(st + 0x123u, FE_UP, 1) == st + 0x246u && fe_tp(st + 0x2123u, FE_DOWN, 1) == st + 0x1091u);
        assert(fe_tp(st + 0x123u, FE_SWAP, 1) == ((st + 0x123u) ^ 0x90000u) && fe_tp(st + 0x123u, FE_SWAP, 0) == st + 0x123u);
        for (o = 0, k = 0; o < 0x4000u; o += 0x80u) { x = fe_tp(st + o, FE_GLITCH, 1); assert(x >= st && x < st + 0x4000u && (x & 0x3FFu) == (o & 0x3FFu)); k += x != st + o; }
        assert(k > 32u);
        /* the events as the step keeps them: hits in hit, the MODS and the ratchet in lane modes 4 .. 7 */
        {
            step_t s0; memset(&s0, 0, sizeof s0); s0.lm[0] = 0x55u; s0.lm[1] = 0x0Au;
            fs_put(&s0, 0x5A5u | 0x3u << 16 | FE_GLITCH | FE_ACC);
            assert(fs_ev(&s0) == (0x5A5u | 0x3u << 16 | FE_GLITCH | FE_ACC) && s0.lm[0] == 0x55u && (s0.lm[1] & 15u) == 0x0Au);
        }
    }
    puts("funcplay: HITS the bar's eighths, stacked with a ratchet in parts, STUT REV GLITCH on the time; kept in the step PASS");
    /* 3 every key heard on every recipe (and FUSE, CUSTOM): its event on every step changes the sound */
    {
        static const uint8_t CODES[22] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22};
        double worst = 1e9; uint32_t wf = 0, wc = 0, bad = 0;
        fp_stem = 1;
        for (f = 1; f <= FUNC_NFORM; f++) {
            if (f == FUNC_NFORM) fp_amen(); else fp_setup(f);
            fp_run(1500, fa, 0);
            for (k = 0; k < 22u; k++) {
                uint32_t i, c = CODES[k];
                double d = 0, e0 = 0;
                for (i = 0; i < NSTEP; i++) fs_put(&TSEL->step[i], fk_ev(1u << (c - 1u)));
                fp_run(1500, fbuf, 0);
                for (i = 0; i < NSTEP; i++) fs_put(&TSEL->step[i], 0);
                for (i = FS / 4u; i < FS * 3u / 2u; i++) { double q = (double)fa[i] - fbuf[i]; d += q * q; e0 += (double)fa[i] * fa[i]; }
                d = 10.0 * log10(d / (e0 + 1.0) + 1e-12);
                if (d < worst) { worst = d; wf = f; wc = c; }
                if (d < -20.0) { printf("FORM %u key code %u: %.1f dB\n", f, c, d); bad++; }
            }
        }
        fp_stem = 0;
        printf("every key on every recipe, FUSE and CUSTOM: the least change %.1f dB (FORM %u, code %u)\n", worst, wf, wc);
        fflush(stdout);
        assert(!bad);
    }
    puts("funcplay: every key's event heard on every recipe, FUSE and CUSTOM PASS");
    /* 4 the keys: held live (at once, gone when let go), OCT- LATCH (kept until pressed so again), an OCT+ tap the
     * latches off; the key map (FK_MAP: HITS on F3 .. F4, ratchets G4 .. E5, the MODS on the blacks) */
    {
        int32_t xb[CTL * 2];
        static const uint8_t WH[16] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26}, BL[11] = {1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25};
        for (k = 0; k < 8u; k++) assert(FK_MAP[WH[k]] == k + 1u);
        for (k = 0; k < 6u; k++) assert(FK_MAP[WH[8u + k]] == 9u + k);
        for (k = 0; k < 8u; k++) assert(FK_MAP[BL[k]] == 15u + k);
        assert(!FK_MAP[WH[14]] && !FK_MAP[WH[15]] && !FK_MAP[BL[8]] && !FK_MAP[BL[9]] && !FK_MAP[BL[10]]);
        for (k = 0; k < 27u; k++) { uint32_t g; const char *s = fk_txt(k, &g); assert(g < 6u && (!FK_MAP[k] || (*s && strlen(s) <= 6u))); }
        fp_setup(1); fk_oct = 0;
        for (j = 0; j < NSTEP; j++) fs_put(&TSEL->step[j], 0);
        transport_req = 1; for (j = 0; j < 20u; j++) mix_block(xb, CTL);
        fm1_in.notes = 1u << 0; mix_block(xb, CTL); assert(fk_ev(fp_st[0].held) == 1u);        /* F3: HIT 1, held */
        fm1_in.notes |= 1u << 14; mix_block(xb, CTL); assert(fk_ev(fp_st[0].held) == (1u | 1u << 16));   /* G4: x2 */
        fm1_in.notes |= 1u << 17; mix_block(xb, CTL); assert(fk_ev(fp_st[0].held) == (1u | 1u << 16 | FE_GLITCH));   /* A#4 */
        fm1_in.notes = 0; mix_block(xb, CTL); assert(!fp_st[0].held);
        fk_oct = 1;                                     /* OCT- held: LATCH */
        fm1_in.notes = 1u << 8; mix_block(xb, CTL); fm1_in.notes = 0; mix_block(xb, CTL);   /* C#4: UP */
        fm1_in.notes = 1u << 16; mix_block(xb, CTL); fm1_in.notes = 0; mix_block(xb, CTL);  /* A4: x3 */
        assert(fk_ev(fp_st[0].lat) == (FE_UP | 2u << 16) && !fp_st[0].held);
        assert(fp_ev(TSEL, &fp_st[0], 0x123456u) == (FE_UP | 2u << 16) && func_live(TSEL));
        fm1_in.notes = 1u << 8; mix_block(xb, CTL); fm1_in.notes = 0; mix_block(xb, CTL);   /* again: off */
        assert(fk_ev(fp_st[0].lat) == 2u << 16);
        fk_oct = 0; func_unlatch(0); assert(!fp_st[0].lat);
        /* the keys only the selected FUNC part's, KEYS ON, playing; else notes */
        fp_kp[0][1] = 1; fm1_in.notes = 1u << 0; mix_block(xb, CTL); fm1_in.notes = 0; mix_block(xb, CTL);
        assert(!fp_st[0].held); fp_kp[0][1] = 0;
        transport_req = 2; for (j = 0; j < 40u; j++) mix_block(xb, CTL);
        fm1_in.notes = 1u << 0; mix_block(xb, CTL); assert(!fp_st[0].held); fm1_in.notes = 0; mix_block(xb, CTL);
        assert(!func_keys_live(TSEL));
    }
    puts("funcplay: the key map; held live, OCT- LATCH, an OCT+ tap off; the selected FUNC part's alone, playing PASS");
    /* 5 recording: REC armed, playing: a key onto the step it falls in, the next one past REC Q's share (100 %: the
     * nearest); held: every step it reaches; stacked (a ratchet in its place); OCT+ held: those steps cleared; heard
     * from the steps when let go, saved with the project */
    {
        int32_t xb[CTL * 2];
        uint32_t i, s0;
        fp_setup(1); fk_oct = 0;
        for (i = 0; i < NSTEP; i++) fs_put(&TSEL->step[i], 0);
        song.rec = 1u; transport_req = 1; for (j = 0; j < 20u; j++) mix_block(xb, CTL);
        assert(rec_on(TSEL));
        /* the snap, by REC Q */
        fp_st[0].lastP = 5u * 0x4000u + 0x2800u;        /* 0.625 of step 5 */
        TSEL->p[P_HRQ] = 127; fs_rec(TSEL, &fp_st[0], 1u); assert(fs_ev(&TSEL->step[6]) == 1u && !fs_ev(&TSEL->step[5]));
        TSEL->p[P_HRQ] = 0; fs_rec(TSEL, &fp_st[0], 2u); assert(fs_ev(&TSEL->step[5]) == 2u);
        fp_st[0].lastP = 5u * 0x4000u + 0x1800u;        /* 0.375: the step itself at 100 % too */
        TSEL->p[P_HRQ] = 127; fs_rec(TSEL, &fp_st[0], 4u); assert(fs_ev(&TSEL->step[5]) == 6u);
        fs_rec(TSEL, &fp_st[0], 3u << 16); fs_rec(TSEL, &fp_st[0], 5u << 16); fs_rec(TSEL, &fp_st[0], FE_ACC);
        assert(fs_ev(&TSEL->step[5]) == (6u | 5u << 16 | FE_ACC));   /* stacked; the ratchet replaced */
        for (i = 0; i < NSTEP; i++) fs_put(&TSEL->step[i], 0);
        /* held across steps: each one it reaches */
        s0 = func_clock_end >> 14;
        fm1_in.notes = 1u << 15;                         /* G#4: REV, held */
        while ((func_clock_end >> 14) < s0 + 5u) mix_block(xb, CTL);
        fm1_in.notes = 0; mix_block(xb, CTL);
        for (i = s0 + 1u, k = 0; i < s0 + 5u; i++) k += (fs_ev(&TSEL->step[i % fs_len(TSEL)]) & FE_REV) != 0;
        printf("REV held over 5 steps: written into %u of steps %u .. %u\n", k, s0 + 1u, s0 + 4u);
        assert(k == 4u);
        /* OCT+ held: the steps it reaches cleared */
        s0 = func_clock_end >> 14;
        fk_oct = 2;
        while ((func_clock_end >> 14) < s0 + 4u) mix_block(xb, CTL);
        fk_oct = 0;
        for (i = s0 + 1u, k = 0; i < s0 + 4u; i++) k += fs_ev(&TSEL->step[i % fs_len(TSEL)]) != 0;
        assert(!k);
        song.rec = 0; transport_req = 2; for (j = 0; j < 40u; j++) mix_block(xb, CTL);
        /* saved with the project, loaded: the steps' events as they were */
        {
            project_t *pa = &a, *pb2 = &b;
            for (i = 0; i < NSTEP; i++) fs_put(&TSEL->step[i], 0);
            fs_put(&TSEL->step[3], 0x81u | FE_UP | FE_MUTE | 6u << 16);
            TSEL->step[3].note[0] = 60; TSEL->step[3].n = 1; TSEL->step[3].time = ST_NOTE;
            project_capture(pa);
            assert(proj_pack(&stored, pa) && proj_import(pb2, stored.raw, sizeof stored.raw));
            assert(fs_ev(&pb2->t[0].step[3]) == (0x81u | FE_UP | FE_MUTE | 6u << 16) && pb2->t[0].step[3].note[0] == 60);
        }
    }
    puts("funcplay: recorded onto the steps by REC Q's snap, held into each, stacked, OCT+ erased, saved with the project PASS");
    /* 6 (funcui) a note's length recorded toward the step by REC Q (seq.c rec_len), REC + C4 QUANT the same afterwards */
    {
        step_t s0;
        memset(&s0, 0, sizeof s0);
        TSEL->p[P_SGATE] = 100;
        TSEL->p[P_HRQ] = 0; rec_len(TSEL, &s0, 300, 1000); assert(CT_LEN(&s0) == 5u);
        TSEL->p[P_HRQ] = 127; rec_len(TSEL, &s0, 400, 1000); assert(CT_LEN(&s0) == 15u);   /* 6/16: the whole step */
        rec_len(TSEL, &s0, 200, 1000); assert(CT_LEN(&s0) == 8u);                        /* 3/16: half of it */
        TSEL->p[P_HRQ] = 64; rec_len(TSEL, &s0, 200, 1000); assert(CT_LEN(&s0) > 3u && CT_LEN(&s0) < 8u);
        memset(TSEL->step, 0, sizeof TSEL->step);
        TSEL->step[2].time = ST_NOTE; TSEL->step[2].n = 1; TSEL->step[2].note[0] = 60;
        TSEL->step[2].ctime = 3u << 3; ST_MICRO_SET(&TSEL->step[2], 20);
        TSEL->p[P_HRQ] = 127; rec_quant();
        assert(CT_LEN(&TSEL->step[2]) == 8u && ST_MICRO(&TSEL->step[2]) == 0);
    }
    puts("funcplay: a note's length toward the step by REC Q, recorded and by REC + C4 QUANT PASS");
    /* 4 the groove: SWING's odd 1/16 later, COMPLEX broken by its share, DENSITY thins / fills, RANGE octaves */
    {
        fp_t ff; fp_q_t q; uint32_t r, late = 0, moved, sw[3];
        memset(&ff, 0, sizeof ff);
        memset(&q, 0, sizeof q); q.ck = q.rc = ~0u; q.S = 6000u; q.r1 = (0x4000u << 16) / (0x4000u + q.S); q.r2 = (0x4000u << 16) / (0x4000u - q.S);
        for (r = 0; r < 0x10000u && func_tp(&ff, &q, r) < 0x4000u; r++) {}
        late = r;
        assert(late >= 0x4000u + 5990u && late <= 0x4000u + 6010u && func_tp(&ff, &q, 0x8000u) == 0x8000u && func_tp(&ff, &q, 0) == 0);
        for (k = 0; k <= 127u; k += 127u) {
            memset(&q, 0, sizeof q); q.ck = q.rc = ~0u; q.cpx = k; q.seed = 99u;
            for (moved = 0, r = 0; r < 64u; r++) moved += func_tp(&ff, &q, r << 14 | 0x100u) >> 14 != r;
            sw[k ? 1 : 0] = moved;
        }
        memset(&q, 0, sizeof q); q.ck = q.rc = ~0u; q.cpx = 64u; q.seed = 99u;
        for (moved = 0, r = 0; r < 64u; r++) moved += func_tp(&ff, &q, r << 14 | 0x100u) >> 14 != r;
        sw[2] = moved;
        printf("SWING 100%%: step 2 at %.4f beat; COMPLEX 0 / 50 / 100 %%: %u %u %u of 64 steps moved\n", late / 65536.0, sw[0], sw[2], sw[1]);
        assert(sw[0] == 0 && sw[2] > 16u && sw[2] < 48u && sw[1] >= 60u);
        {   /* DENSITY: AMEN's hits away at -64, fewer at -32, more at +32 (its energy); ACID's eu() steps */
            double r0, rm, rl, rp, a0, am;
            fp_amen(); fp_run(4000, fa, 0); r0 = fp_rms(fa, FS / 2u, FS * 4u);
            TSEL->p[P_FDEN] = -64; fp_run(4000, fa, 0); rm = fp_rms(fa, FS / 2u, FS * 4u);
            TSEL->p[P_FDEN] = -32; fp_run(4000, fa, 0); rl = fp_rms(fa, FS / 2u, FS * 4u);
            TSEL->p[P_FDEN] = 40; fp_run(4000, fa, 0); rp = fp_rms(fa, FS / 2u, FS * 4u);
            fp_custom(FP_ACID); fp_run(4000, fa, 0); a0 = fp_rms(fa, FS / 2u, FS * 4u);
            TSEL->p[P_FDEN] = -64; fp_run(4000, fa, 0); am = fp_rms(fa, FS / 2u, FS * 4u);
            printf("DENSITY AMEN -64 %.0f -32 %.0f 0 %.0f +40 %.0f; ACID 0 %.0f -64 %.0f\n", rm, rl, r0, rp, a0, am);
            assert(rm < r0 * 0.02 && rl < r0 && rp > r0 && am < a0 * 0.8);
        }
        {   /* RANGE: every note an octave up at +64, down at -64; the calls' pitch (fu_music) */
            fu_cx_t c = {0, 64, 0, 0, 5u};
            uint32_t P = 0x12345u, T0 = 0, x, y, i, up = 0;
            const uint32_t *ar[FA_N] = {0};
            fvm_env_t e = {{0}, {0}, 0, &c};
            ar[FA_BEAT] = &P; ar[FA_T] = &T0;
            memcpy(e.arr, ar, sizeof ar);
            for (i = 0; i < 16u; i++) { x = 60; y = 0x1000u; P = i << 14 | 0x1000u; assert(!fu_music(0, &x, &y, &e, 0)); up += x == 72u; }
            c.range = -64;
            for (i = 0; i < 16u; i++) { x = 60; y = 0x1000u; P = i << 14 | 0x1000u; assert(!fu_music(0, &x, &y, &e, 0)); assert(x == 48u); }
            c.range = 0; c.mask = 1;
            x = 0x1000u; y = 0; assert(fu_music(2, &x, &y, &e, 0) && !fu_music(0, &x, &y, &e, 0));
            assert(up == 16u);
        }
        {   /* SWING, COMPLEX, RANGE heard: the pattern moves (and back as written at their middles: part 1) */
            fp_setup(1); fp_run(3000, fa, 0);
            TSEL->p[P_FSWG] = 100; fp_run(3000, fbuf, 0); assert(fp_first_diff(fa, fbuf, FS * 3u) < FS * 3u); TSEL->p[P_FSWG] = 0;
            TSEL->p[P_FCPX] = 20; fp_run(3000, fbuf, 0); assert(fp_first_diff(fa, fbuf, FS * 3u) < FS * 3u); TSEL->p[P_FCPX] = 127;
            fp_custom("func{return note(48+sx(\"0347\",P*4),P*4%1,.5);}"); TSEL->p[P_FDEN] = 0; fp_run(3000, fa, 0);   /* (funcui: RANGE on the calls' notes; recipe 1 none) */
            TSEL->p[P_FRNG] = 50; fp_run(3000, fbuf, 0); assert(fp_first_diff(fa, fbuf, FS * 3u) < FS * 3u); TSEL->p[P_FRNG] = 0;
        }
    }
    puts("funcplay: SWING the odd 1/16s later, COMPLEX its share broken, DENSITY thins and fills, RANGE octaves PASS");
    /* 5 layers: B at BLEND 0 nothing (bit for bit), at 127 B alone (as A playing it), in the middle both */
    {
        double ra, rb, rab;
        fp_amen(); fp_run(4000, fa, 0); ra = fp_rms(fa, FS / 2u, FS * 4u);
        TSEL->p[P_FFB] = 5; fp_kp[0][0] = 0; math_poll(); assert(fp_b[0].tr == 1u && fp_b[0].form == 5u);
        fp_run(4000, fbuf, 0); assert(fp_first_diff(fa, fbuf, FS * 4u) == FS * 4u);
        fp_kp[0][0] = 127; fp_run(4000, fbuf, 0);
        TSEL->p[P_FFB] = 0; math_poll(); TSEL->p[P_E7] = 5; for (k = 0; k < 4u; k++) TSEL->p[P_E2 + k] = FUNC_PRESETS[4].e[2u + k];
        math_poll(); fp_run(4000, fa, 0); rb = fp_rms(fa, FS / 2u, FS * 4u);
        {
            int32_t mx = 0, q; uint32_t i;
            for (i = 0; i < FS * 4u; i++) { q = fa[i] - fbuf[i]; if (q < 0) q = -q; if (q > mx) mx = q; }
            printf("AMEN + ACID: BLEND 127 against ACID alone: the largest difference %d\n", mx);
            assert(mx < 16);
        }
        fp_amen(); TSEL->p[P_FFB] = 5; fp_kp[0][0] = 64; math_poll(); fp_run(4000, fbuf, 0);
        rab = fp_rms(fbuf, FS / 2u, FS * 4u);
        printf("AMEN %.0f ACID %.0f AMEN+ACID (BLEND 50 %%) %.0f\n", ra, rb, rab);
        assert(rab > ra * 0.6 && rab > rb * 0.6);
        /* B on: not A alone */
        fp_amen(); TSEL->p[P_FFB] = 17; math_poll();
        fp_run(2000, fbuf, 0);
        TSEL->p[P_FFB] = 0; fp_run(2000, fa, 0); assert(fp_first_diff(fa, fbuf, FS * 2u) < FS * 2u);
        TSEL->p[P_FFB] = 17;

        /* a third part with B: no slot (two at once), its A alone */
        for (k = 1; k < 3u; k++) { set_engine_of(&trk[k], ENGI_FUNC); trk[k].eng_req = ENGI_FUNC; trk[k].p[P_FFB] = 3; }
        math_poll();
        assert(fp_b[0].tr == 1u && fp_b[1].tr == 2u);
        trk[1].p[P_FFB] = 0; math_poll(); assert(fp_b[1].tr == 3u);
    }
    puts("funcplay: layer B blends (0 nothing, 127 B alone, between both), two slots PASS");
    /* 6 the project: a FUNC part's GROOVE (its slots), its BLEND and KEYS ('F' 'P'), saved and loaded; a project of
     * before (no 'F' 'P' block) as written whatever its slots held */
    {
        project_t *pa = &a, *pb2 = &b;
        fp_setup(1);
        TSEL->p[P_FDEN] = -20; TSEL->p[P_FSWG] = 40; TSEL->p[P_FFB] = 16; fp_kp[0][0] = 90; fp_kp[0][1] = 1;
        project_capture(pa);
        assert(pa->fpx[0] == (128u | 4u | 1u) && pa->fbl[0] == 90u);   /* (v1.2: bit 0, FUSE's numbers) */
        assert(proj_pack(&stored, pa) && proj_import(pb2, stored.raw, sizeof stored.raw) && pb2->fpx[0] == pa->fpx[0] && pb2->fbl[0] == 90u);
        fp_kp[0][0] = 64; fp_kp[0][1] = 0; TSEL->p[P_FDEN] = 0;
        assert(!project_restore_runtime(pb2));
        assert(fp_kp[0][0] == 90 && fp_kp[0][1] == 1 && TSEL->p[P_FDEN] == -20 &&
               TSEL->p[P_FSWG] == 40 && TSEL->p[P_FFB] == 16 && !fp_st[0].held);
        project_capture(pa); pa->fpx[0] = 0; pa->t[0].p[P_FFB] = 3; pa->t[0].p[P_FSWG] = 90;
        assert(proj_pack(&stored, pa) && proj_import(pb2, stored.raw, sizeof stored.raw) && !pb2->fpx[0]);
        assert(!project_restore_runtime(pb2) && TSEL->p[P_FFB] == 0 && TSEL->p[P_FSWG] == 0 && fp_kp[0][0] == 64 && !func_live(TSEL));
        /* (v1.2) a BANK part of before (no bit 0): its A B (0 .. 44, the bank's) as FUSE's 21 .. 65; a v1.2 one as stored */
        TSEL->p[P_E7] = (int16_t)FUNC_BANK; TSEL->p[P_E2] = 0; TSEL->p[P_E3] = 44;
        project_capture(pa); pa->fpx[0] = 128u;
        assert(proj_pack(&stored, pa) && proj_import(pb2, stored.raw, sizeof stored.raw) && !project_restore_runtime(pb2));
        assert(TSEL->p[P_E2] == 21 && TSEL->p[P_E3] == 65);
        project_capture(pa); assert(pa->fpx[0] & 1u);
        assert(proj_pack(&stored, pa) && proj_import(pb2, stored.raw, sizeof stored.raw) && !project_restore_runtime(pb2));
        assert(TSEL->p[P_E2] == 21 && TSEL->p[P_E3] == 65);
    }
    puts("funcplay: GROOVE, BLEND and KEYS saved in the project and loaded; an old project as written; an old BANK as FUSE PASS");
    /* 8 its pages: RECIPE KNOBS GROOVE LAYERS, FUNC's alone; the names, their help */
    {
        fp_setup(1);
        assert(nav_put(SEC_EDIT, "GROOVE") && !strcmp(nav_page_name(), "GROOVE")); frame();
        assert(nav_put(SEC_EDIT, "EXTRA") && !strcmp(nav_page_name(), "EXTRA")); frame();   /* (v1.2: was LAYERS) */
        assert(nav_put(SEC_EDIT, "LAYER") && !strcmp(nav_page_name(), "LAYER")); frame();   /* (v1.2: was LAYER B) */
        {   /* (v1.2) no two of FUNC's knobs named alike: FUSE's A B MORPH DEF, the layer's LAYER L MIX L GAIN .. */
            const char *nm[4 + NELEM(FUNC_PX)];
            TSEL->p[P_E7] = (int16_t)FUNC_BANK;
            for (k = 0; k < 4u; k++) nm[k] = track_desc(TSEL, P_E2 + k)->label;
            for (k = 0; k < NELEM(FUNC_PX); k++) nm[4u + k] = FUNC_PX[k].label;
            for (k = 0; k < NELEM(nm); k++) for (j = k + 1u; j < NELEM(nm); j++) assert(strcmp(nm[k], nm[j]));
            assert(!strcmp(nm[0], "A") && !strcmp(nm[1], "B") && !strcmp(nm[2], "MORPH") && !strcmp(FUNC_PX[4].label, "LAYER"));
            TSEL->p[P_E7] = 1;
        }
        for (k = 0; k < 4u; k++) { int16_t *vp; const param_desc_t *dd = page_desc(cur_page(), k & 3u, &vp); (void)dd; }
        for (k = 0; k < NELEM(FUNC_PX); k++) assert(strlen(FUNC_PX[k].label) + 2u + strlen(str_nth(FUNC_PXT, k)) <= 26u && func_knob_tip(&FUNC_PX[k]));
        for (k = 0; k < 5u; k++) assert(track_desc(TSEL, FUNC_PID[k]) == &FUNC_PX[k]);
        for (k = MD_FX1; k < MD_N; k++) assert(mod_dst_ok(TSEL, k) && mod_param(k) == FUNC_XDST[k - MD_FX1]);
        select_engine(ENGI_LOFI); frame();
        assert(!nav_put(SEC_EDIT, "GROOVE") && !mod_dst_ok(TSEL, MD_FX1));
    }
    puts("funcplay: GROOVE EXTRA LAYER FUNC's own pages, named (no two knobs alike), a line of help each; the matrix's DENSITY .. L MIX PASS");
    if (argc > 1) {                                     /* the demos: INTRO -> BUILD -> DROP with a ROLL; DENSITY, SWING
                                                         * swept; AMEN + ACID */
        char path[300];
        int32_t x[CTL * 2]; uint32_t n, i, at;
        for (k = 0; k < 2u; k++) {                      /* DENSITY -64 .. +64, SWING 0 .. 100 %, over 16 s */
            fp_setup(k ? 1 : 16);
            n = FS * 16u / CTL; at = 0; transport_req = 1;
            for (j = 0; j < n; j++) {
                if (k) TSEL->p[P_FSWG] = (int16_t)(j * 127u / n);
                else TSEL->p[P_FDEN] = (int16_t)((int32_t)(j * 128u / n) - 64);
                mix_block(x, CTL);
                for (i = 0; i < CTL; i++) if (at < NELEM(dpcm) / 2u) { dpcm[2u * at] = (int16_t)clamp(x[2u * i], -32768, 32767); dpcm[2u * at + 1u] = (int16_t)clamp(x[2u * i + 1u], -32768, 32767); at++; }
            }
            transport_req = 2; for (j = 0; j < 40u; j++) mix_block(x, CTL);
            snprintf(path, sizeof path, "%s/funcplay_%s.wav", argv[1], k ? "song_swing_sweep" : "amen_density_sweep");
            wav(path, dpcm, at); printf("wrote %s\n", path);
        }
        fp_amen(); TSEL->p[P_FFB] = 5; fp_kp[0][0] = 64; math_poll();
        { int32_t pk; double r; play(8000, &pk, &r, 1); }
        snprintf(path, sizeof path, "%s/funcplay_amen_acid_layers.wav", argv[1]); wav(path, pcm, FS * 8u); printf("wrote %s\n", path);
    }
}
int main(int argc, char **argv)
{
    uint32_t k, f;
    /* the engine: number 18 (appended), named, picked after MATH, a preset a FORM; MATH's WAVE without FUNC */
    assert(ENGINES[ENGI_FUNC] == &ENG_FUNC && eng_idx(ENGI_FUNC) == ENGI_FUNC && eng_ok(ENGI_FUNC) && ENGI_HIVE == 17u);
    assert(!strcmp(ENG_FUNC.name, "FUNC") && !strcmp(PN_AT(N_ENGNAME, ENGI_FUNC), "FUNC") && N_ENGNAME_N == NENGINES);
    assert(eng_vis(eng_rank(ENGI_LOFI) + 1u) == ENGI_FUNC && eng_step(ENGI_LOFI, 1) == ENGI_FUNC);
    assert(ENGINE_PC_ORDER[NENG_SHOWN - 3u] == ENGI_FUNC && ENGINE_PC_ORDER[NENG_SHOWN - 2u] == ENGI_DRUMF);   /* (v1.2b2: DRUM-F after;
                                                         * v1.3b7: EXT appended after it) */
    assert(ENG_LOFI.edit[1].max == RW_USER && ENG_FUNC.edit[1].min == RW_FUNC && ENG_FUNC.edit[1].max == RW_FUNC);
    assert(ENG_FUNC.npresets == FUNC_NFORM - 1u && FUNC_NFORM == 22u && FUNC_BANK == 21u);   /* (funcbank: BANK last) */
    for (k = 0; k < ENG_FUNC.npresets; k++) {
        const preset_t *p = &ENG_FUNC.presets[k];
        assert(p->e[1] == RW_FUNC && p->e[7] == (int)k + 1 && p->e[0] >= 4 && p->e[0] <= 6 && PR_TAG(p));
        assert(!strcmp(p->name, PN_AT(N_FUNC_FORM, k + 1u)));
    }
    for (k = 0; k < NELEM(LOFI_PRESETS); k++) assert(LOFI_PRESETS[k].e[1] != RW_FUNC);
    /* its stars in a row of their own (FM6's, retired), not past the table */
    memset(&favorites, 0, sizeof favorites);
    assert(favorite_set(ENGI_FUNC, 19, 1) && favorite_has(ENGI_FUNC, 19) && (favorites.factory[ENGI_FM6][2] & 8u));
    assert(!favorite_has(ENGI_LOFI, 19) && !favorite_has(ENGI_HIVE, 19));
    memset(&favorites, 0, sizeof favorites);
    puts("funcengine: engine 18, after MATH in the picker, a preset a FORM, MATH's WAVE without FUNC, its stars PASS");

    /* its pages: RECIPE (FORM RUN ROOT CUT) and KNOBS (A B C D by FORM), no other engine's EDIT; MATH not theirs */
    ui_power_on(); song.sel = 0; select_engine(ENGI_FUNC); frame();
    assert(TSEL->eng_req == ENGI_FUNC && TSEL->p[P_E1] == RW_FUNC && TSEL->p[P_E7] == (int)FUNC_BANK);   /* (v1.2: FUSE the default) */
    {
        uint32_t seen = 0, i;
        for (i = 0; i < NPAGES; i++) {
            if (PAGES[i].scope != SC_ENGINE || PAGES[i].fam != FAM_EDIT || !page_visible(i)) continue;
            if (PAGES[i].id[0] == P_E7) { assert(PAGES[i].id[1] == P_E0 && PAGES[i].id[2] == P_E6 && PAGES[i].id[3] == ID_FM0 + 4u); seen |= 1; }
            else { assert(PAGES[i].id[0] == P_E2 && PAGES[i].id[3] == P_E5); seen |= 2; }
            assert(!strcmp(ENG_FUNC.page_title[PG_TI(&PAGES[i])], PAGES[i].id[0] == P_E7 ? "RECIPE" : "KNOBS"));
        }
        assert(seen == 3u);
        assert(nav_put(SEC_EDIT, "EDIT 1") && cur_page()->id[0] == P_E7 && !strcmp(nav_page_name(), "RECIPE"));
        frame();
        assert(nav_put(SEC_EDIT, "EDIT 2") && cur_page()->id[0] == P_E2 && !strcmp(nav_page_name(), "KNOBS"));
        frame();
        for (f = 1; f < FUNC_NFORM; f++) {               /* the knobs by FORM's names, the cards' and the matrix's */
            TSEL->p[P_E7] = (int16_t)f;
            for (k = 0; k < 4u; k++) assert(!strcmp(track_desc(TSEL, P_E2 + k)->label, func_kn(f, k)) && track_desc(TSEL, P_E2 + k)->max == (f == FUNC_BANK && k < 2u ? (int)FU_NP : 127) &&
                                            !strcmp(func_knob_tip(track_desc(TSEL, P_E2 + k)), func_tip(f, k)));
            assert(!strcmp(track_desc(TSEL, P_E7)->label, "FORM") && !strcmp(track_desc(TSEL, P_E0)->label, "RUN"));
        }
        TSEL->p[P_E7] = 15; frame();
        select_engine(ENGI_LOFI); frame();
        for (i = 0; i < NPAGES; i++)
            if (PAGES[i].scope == SC_ENGINE && PAGES[i].fam == FAM_EDIT && page_visible(i))
                assert(PAGES[i].id[0] == P_E0 || PAGES[i].id[0] == P_E4);
    }
    /* the new FORMs' knobs named (not A B C D), a line of help each */
    {
        static const char *const N[6][4] = {{"PUMP", "BASS", "KICK", "SEED"}, {"DECAY", "TONE", "LOW", "SEED"},   /* (v1.2) */
            {"CHORD", "KICK", "SWELL", "SEED"}, {"ECHO", "FM", "BASS", "SEED"}, {"BRIGHT", "DECAY", "KICK", "SEED"},
            {"CHORD", "BASS", "DECAY", "SEED"}};
        for (f = 15; f < FUNC_BANK; f++)
            for (k = 0; k < 4u; k++) assert(!strcmp(func_kn(f, k), N[f - 15u][k]) && strlen(func_tip(f, k)) > 4u);
    }
    puts("funcengine: RECIPE and KNOBS its own EDIT pages, by their names; MATH's its own; the new FORMs' knobs named PASS");

    /* a project of before FUNC: a MATH part of WAVE FUNC loads as FUNC (its preset its FORM's), sounding */
    ui_power_on(); song.sel = 0; select_engine(ENGI_LOFI); frame();
    for (k = 1; k < NTRK; k++) trk[k].p[P_MUTE] = 1;
    TSEL->eng_req = ENGI_LOFI; TSEL->p[P_E1] = RW_FUNC; TSEL->p[P_E0] = 5; TSEL->p[P_E7] = 7; TSEL->p[P_E2] = 50; TSEL->p[P_SUS] = 127;
    TSEL->preset = 12;
    project_capture(&a);
    assert(a.t[0].engine == ENGI_LOFI && a.t[0].p[P_E1] == RW_FUNC);
    assert(proj_pack(&stored, &a) && proj_import(&b, stored.raw, sizeof stored.raw));
    assert(b.t[0].engine == ENGI_FUNC && b.t[0].preset == 6u && b.t[0].p[P_E7] == 7 && b.t[0].p[P_E2] == 50 && proj_ok(&b));
    assert(!project_restore_runtime(&b));
    assert(TSEL->eng_req == ENGI_FUNC && TSEL->p[P_E1] == RW_FUNC && TSEL->p[P_E7] == 7 && TSEL->p[P_E0] == 5);
    math_poll(); frame(); song.master_q12 = 4096;
    {
        int32_t pk; double r;
        int32_t o[CTL * 2];
        for (k = 0; k < 20u; k++) mix_block(o, CTL);
        assert(TSEL->engine == ENGI_FUNC && lofi_prg[0].func);
        play(2000, &pk, &r, 0);
        printf("old MATH FUNC HOUSE as FUNC: rms %.0f peak %d\n", r, pk);
        assert(r > 300.0);
    }
    /* .. and a FUNC part stored as MATH WAVE FUNC (MATH's FUNC SONG): what a firmware without FUNC reads as before */
    project_capture(&a);
    assert(a.t[0].engine == ENGI_LOFI && a.t[0].p[P_E1] == RW_FUNC && a.t[0].preset == 12u && a.t[0].p[P_E7] == 7);
    assert(proj_pack(&stored, &a) && proj_import(&b, stored.raw, sizeof stored.raw) && b.t[0].engine == ENGI_FUNC);
    /* .. MATH WAVE FUNC reached otherwise (the editor, a test): FUNC's at the next poll */
    select_engine(ENGI_LOFI); TSEL->p[P_E1] = RW_FUNC; TSEL->p[P_E7] = 17; math_poll();
    assert(TSEL->eng_req == ENGI_FUNC && TSEL->preset == 16u);
    puts("funcengine: a MATH WAVE FUNC project loads as FUNC and sounds; FUNC is stored as MATH WAVE FUNC PASS");

    /* every FORM's preset: sounding at its own knobs, never past full scale there or at the knobs' ends */
    for (k = 0; k < ENG_FUNC.npresets; k++) {
        int32_t pk, p0, p1; double r, r0, r1;
        setup(k);
        assert(TSEL->eng_req == ENGI_FUNC && (lofi_prg[0].func || k + 1u == FUNC_BANK) && lofi_prg[0].n <= FVM_MAXINS && math_music_cost(TSEL) <= 12u);
        play(3000, &pk, &r, 0);
        setup(k); for (f = 0; f < 4u; f++) TSEL->p[P_E2 + f] = 0; math_poll(); play(1500, &p0, &r0, 0);
        setup(k); for (f = 0; f < 4u; f++) TSEL->p[P_E2 + f] = 127; math_poll(); play(1500, &p1, &r1, 0);
        printf("FORM %2u %-8s rms %6.0f peak %6d | knobs 0: %6.0f %6d | 127: %6.0f %6d  (%u ins, cost %u)\n", k + 1u,
               PN_AT(N_FUNC_FORM, k + 1u), r, pk, r0, p0, r1, p1, lofi_prg[0].n, math_music_cost(TSEL));
        assert(r > 400.0 && pk < 32767 && p0 < 32767 && p1 < 32767 && r1 > 100.0);
    }
    puts("funcengine: every FORM's preset sounds, none past full scale at its knobs or their ends PASS");

    /* (v1.2) AMEN DUB MINIMAL JUNGLE's kick() snare() masks gone with them: the twenty recipes' drums from P (ag ev
     * du), no music call for func_peek to read */

    funcplay_checks(argc, argv);
    if (argc > 2) {                                     /* the new recipes heard: a WAV each (8 s, 120 BPM) */
        for (f = 15; f < FUNC_NFORM; f++) {
            char path[256]; int32_t pk; double r;
            setup(f - 1u);
            play(8000, &pk, &r, 1);
            snprintf(path, sizeof path, "%s/func_%02u_%s.wav", argv[1], f, PN_AT(N_FUNC_FORM, f));
            wav(path, pcm, FS * 8u);
            printf("wrote %s\n", path);
        }
    }
    puts("funcengine: FUNC its own engine, old projects as FUNC, its recipes sounding PASS");
    return 0;
}
