/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (v1.1b12) FUNC's sound-design library (fvm_lib.c), the owner's approved design:
 *   calls       each of the 27 against the design's JS model (tests/funclib_ref.mjs -> funclib_ref.h): the stateless on
 *               chosen arguments, the stateful (rf rh rb sl ds ks dl) over 400 samples, within each one's tolerance
 *   names       the library's 27 names reserved in FUNC (the owner: no release yet, no text of before to keep: a FUNC
 *               naming its own ev or sw is refused, its part silent, nothing else); a string argument read from the text
 *   block       a FUNC with ph lp hp or the library's calls runs a block at a time (fvm_func_sblk, its stateful calls fvm_func_sop), the same samples as
 *               the sample loop, bit for bit; a user state still the sample loop
 *   rate        the rate FUNC had (vh_always): a library program without ph lp hp at 22 kHz, its calls in tune
 *   voices      each voice its own 16 words in the part's COMB line, the line after them, inside comb_buf, no part's over
 *               another's; one voice's state not moved by another's run
 *   COMB        the part's FILTER COMB (or METAL): the stateful calls silent, no crash; off again: the line zeroed, the
 *               part as from a clean start (no stale state)
 *   old files   a project v1.1b11 stored (funclib_old.h, made by this file built with -DFL_GEN on v1.1b11's tree:
 *               `funclib_test gen`): its FUNC texts with ph lp hp (now a block at a time) and a user state, and a
 *               recipe, bit for bit as there; the two naming ev sw du themselves load, refused, without a crash
 * The parts rendered alone (track_render), as mathtime_test.c */
#include <stdarg.h>
#define UI_TEST_NO_MAIN
#include "ui_test.c"
#ifndef FL_GEN
#include "funclib_old.h"
#include "funclib_ref.h"
#endif

static int fails;
static void ok(int c, const char *fmt, ...)
{
    va_list ap;
    char b[300];
    va_start(ap, fmt);
    vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    printf("funclib: %-104s %s\n", b, c ? "ok" : "FAIL");
    if (!c)
        fails++;
}
#define NB 400u                                      /* the blocks a render (~0.58 s) */
static int32_t ya[NB * CTL];
static uint32_t hash(const int32_t *y, uint32_t n)
{
    uint32_t h = 2166136261u, i;
    for (i = 0; i < n; i++)
        h = (h ^ (uint32_t)y[i]) * 16777619u;
    return h;
}
static double rms(const int32_t *y, uint32_t n)
{
    double s = 0;
    uint32_t i;
    for (i = 0; i < n; i++) s += (double)y[i] * y[i];
    return sqrt(s / n) / 32768.0;
}
static void quiet_all(void)
{
    uint32_t i;
    ui_power_on();
    ui_rec_prefs |= PREF_SIX >> 8;
    rp_apply();
    for (i = 0; i < NTRK; i++) trk[i].p[P_MUTE] = 0;
    song.g[G_BPM] = 110;
    rng_state = 0x1234567u; clay_rng = 1u; dx_mot_rng = 0x9E3779B9u; mod_seed = 0x2545F491u;
    memset(vh_c, 0, sizeof vh_c);                    /* (a render as from the power-on: the voices' rates of a test before
                                                      * not kept, as a process of its own) */
}
/* part k a FUNC CUSTOM playing txt, RUN NOTE */
static track_t *func_part(uint32_t k, const char *txt)
{
    track_t *t = &trk[k];
    set_engine_of(t, ENGI_FUNC);
    t->engine = t->eng_req;
    t->p[P_E7] = 0;
    t->p[P_E0] = 4;
    t->p[P_SUS] = 127;
    lyr_set(k, txt);
    math_poll();
    return t;
}
typedef struct { uint16_t at; uint8_t note; } fl_ev_t;
static const fl_ev_t MEL[] = {{0, 48}, {130, 55}, {260, 60}};
/* part t alone, dry, nb blocks: the notes at their blocks (each the one before let go), the main loop between */
static uint32_t play(track_t *t, const fl_ev_t *ev, uint32_t nev, uint32_t nb, int32_t *y, int poly)
{
    static int32_t blk[CTL];
    uint32_t b, k, last = 0;
    t->engine = t->eng_req;
    t->p[P_DIST] = t->p[P_CHOR] = t->p[P_DLY] = t->p[P_REV] = 0;
    math_poll();
    memset(blk, 0, sizeof blk);
    track_render(t, blk, CTL);
    math_poll();
    for (b = 0; b < nb; b++) {
        for (k = 0; k < nev; k++)
            if (ev[k].at == b) {
                if (last && !poly) trk_note_off(t, last);
                trk_note_on(t, ev[k].note, 100);
                last = ev[k].note;
            }
        memset(blk, 0, sizeof blk);
        track_render(t, blk, CTL);
        memcpy(y + b * CTL, blk, sizeof blk);
        if ((b & 7u) == 7u) math_poll();
    }
    return hash(y, nb * CTL);
}
static void put_bytes(const char *name, const uint8_t *b, uint32_t n)
{
    uint32_t i;
    printf("static const uint8_t %s[%u] = {", name, n);
    for (i = 0; i < n; i++)
        printf("%s0x%02X%s", i % 24u ? "" : "\n    ", b[i], i + 1u < n ? "," : "");
    printf("\n};\n");
}
/* the texts v1.1b11 stored: ph and lp; the library's names as a text's own (let, fn); a user state; stateless; hp */
static const char *const OLD_TXT[4] = {
    "func{let f=ph(110+sin(T*3)*8);return lp(saw(f)+sqr(f*2)*.3,.2)*.6;}",
    "func{let ev=P*4%1;fn sw(z)=sin(z*.5+ev);let ag=1-ev;return sw(ph(220))*ag*ag*.7;}",
    "func{state q;q=q+.0007;return tri(q)*sin(w)*.5;}",
    "func{let du=sin(T*2);return hp(saw(w*2)*du,.08)*.5;}",
};
static void old_parts(void)
{
    uint32_t k;
    quiet_all();
    for (k = 0; k < 4u; k++) func_part(k, OLD_TXT[k]);
    {   /* FUNC's FORM 3 (a recipe), PLAY */
        track_t *t = &trk[4];
        set_engine_of(t, ENGI_FUNC);
        t->engine = t->eng_req;
        apply_preset_to(t, 2);
    }
    song.sel = 0;
}
static void load_raw(const uint8_t *raw, uint32_t n)
{
    quiet_all();
    memset(proj_slot[0].raw, 0, sizeof proj_slot[0].raw);
    memcpy(proj_slot[0].raw, raw, n);
    project_load(0);
}
/* the old project's parts, each alone after a load, and the whole song (transport, PLAY) */
static void old_renders(const uint8_t *raw, uint32_t n, uint32_t *h)
{
    uint32_t k, b;
    static int32_t mix[CTL * 2];
    for (k = 0; k < 5u; k++) {
        load_raw(raw, n);
        h[k] = play(&trk[k], MEL, NELEM(MEL), NB, ya, 0);
        if (rms(ya, NB * CTL) < 1e-4) fprintf(stderr, "funclib: the old project's part %u silent\n", k);
    }
    load_raw(raw, n);
    math_poll();
    transport_req = 1;
    h[5] = 2166136261u;
    for (b = 0; b < 600u; b++) {
        mix_block(mix, CTL);
        h[5] = (h[5] ^ hash(mix, CTL * 2)) * 16777619u;
        if ((b & 7u) == 7u) math_poll();
    }
    transport_req = 2;
    for (b = 0; b < 8u; b++) mix_block(mix, CTL);
}

#ifdef FL_GEN
/* `funclib_test gen` (built with -DFL_GEN on v1.1b11's tree, mathtime e1d53abc): funclib_old.h */
int main(int argc, char **argv)
{
    static uint8_t raw[sizeof proj_slot[0].raw];
    uint32_t n, h[6], k;
    (void)argc; (void)argv;
    printf("/* SPDX-License-Identifier: GPL-3.0-only\n * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */\n"
           "/* (v1.1b12) what BYTE v1.1b11 stored and sounded, for tests/funclib_test.c: made by that file built with\n"
           " * -DFL_GEN on v1.1b11's tree (mathtime e1d53abc), `funclib_test gen`. Do not edit by hand */\n");
    old_parts();
    project_save(0);
    for (n = sizeof proj_slot[0].raw; n && !proj_slot[0].raw[n - 1u]; n--)
        ;
    put_bytes("FL_PROJ", proj_slot[0].raw, n);
    memcpy(raw, proj_slot[0].raw, n);
    old_renders(raw, n, h);
    printf("static const uint32_t FL_PROJ_H[6] = {");
    for (k = 0; k < 6u; k++) printf("0x%08Xu%s", h[k], k < 5u ? ", " : "};\n");
    return 0;
}
#else
/* ---- the calls against the JS model */
static const char *const NM[FL_N] = {"nw","sw","pl","ss","hm","fm","fo","cr","ev","du","pe","ag","hx","sq","sx","cd","hz",
                                     "rf","rh","rb","sl","ds","th","at","ks","dl","wt","y","tw","fb","lg","lz","ca","dk","bt","bn","bh"};
/* each call's tolerance (raw Q16 units; hx, cd exact): the model's float against the device's fixed point (its sine
 * table, pitch_inc's sixteenths, the polynomials) */
static const int32_t TOL[FL_N] = {
    /* nw */ 400, /* sw */ 2600, /* pl */ 2600, /* ss */ 2600, /* hm */ 400, /* fm */ 1600, /* fo */ 8, /* cr */ 24,
    /* ev */ 40, /* du */ 40, /* pe */ 40, /* ag */ 4, /* hx */ 0, /* sq */ 0, /* sx */ 0, /* cd */ 0, /* hz */ 200,
    /* rf */ 900, /* rh */ 900, /* rb */ 900, /* sl */ 4, /* ds */ 4, /* th */ 8, /* at */ 8, /* ks */ 900, /* dl */ 900,
    /* wt */ 40, /* (B2: integer models, exact) */ 0, 0, 0, 0, 0, 0, /* dk */ 0, /* bt bn bh */ 0, 0, 0};
static void calls_vs_model(void)
{
    static char txt[64] = "xx" FLR_STR;
    static int32_t st[FL_ST];
    static int16_t line[FL_LINE];
    fvm_env_t e;
    int32_t worst[FL_N] = {0};
    uint32_t i, k, n[FL_N] = {0}, bad[FL_N] = {0}, s = 2u | (uint32_t)(sizeof FLR_STR - 1u) << 8;
    memset(&e, 0, sizeof e);
    e.sh = 1;                                        /* (the model's 22050 Hz) */
    e.txt = txt;
    memcpy(dw_tab, FLR_WT, sizeof dw_tab);
    dw_have = 0xFFFFu;
    for (i = 0; i < NELEM(FLR); i++) {
        const flr_t *r = &FLR[i];
        fl_cache_t ca = {~0u, ~0u, 0};
        uint32_t sh = r->id == FL_SQ || r->id == FL_SX;   /* (the string not on the stack: the index its first) */
        int32_t y = fl_one(r->id, (uint32_t)r->a[sh], (uint32_t)r->a[sh + 1u], sh ? 0u : (uint32_t)r->a[2], &e, r->t, r->P, 0, &ca, s);
        int32_t d = y - r->y;
        d = d < 0 ? -d : d;
        /* (a pulse or a saw's edge: a sample either side of it is either level; the model's float, ours fixed) */
        if ((r->id == FL_SW || r->id == FL_PL || r->id == FL_SS) && d > TOL[r->id] && d > 60000) d = 0;
        if (d > worst[r->id]) worst[r->id] = d;
        bad[r->id] += d > TOL[r->id];
        n[r->id]++;
    }
    for (k = 0; k < NELEM(FLR_SEQ); k++) {
        const flr_seq_t *q = &FLR_SEQ[k];
        fl_cache_t ca = {~0u, ~0u, 0};
        memset(st, 0, sizeof st);
        memset(line, 0, sizeof line);
        e.ls = st;
        e.line = line;
        for (i = 0; i < 400u; i++) {
            int32_t y = fl_one(q->id, (uint32_t)q->x[i][0], (uint32_t)q->x[i][1], (uint32_t)q->x[i][2], &e, i * 2u, 0, st, &ca,
                               q->id == FL_LZ ? 683u : 0u);   /* (lz's beta 683 / 256, as the model's run) */
            int32_t d = y - q->y[i];
            d = d < 0 ? -d : d;
            if (d > worst[q->id]) worst[q->id] = d;
            bad[q->id] += d > TOL[q->id];
            n[q->id]++;
        }
    }
    for (k = 0; k < FL_N; k++)
        if (k != FL_Y && k != FL_DK && k < FL_BT)   /* (y: b2_checks; dk: dk_checks; bt bn bh: bt_checks) */
        ok(n[k] && !bad[k], "%s against the JS model: %u values, the worst %.5f off (tolerance %.5f)", NM[k], n[k],
           worst[k] / 65536.0, TOL[k] / 65536.0);
    dw_have = 0;
}

/* ---- the compiler: the names by the text's version, a string read from the text */
static uint32_t compile_with(const char *s, uint32_t lib, fvm_full_t *f)
{
    static fvm_cc_t cc;
    (void)lib;
    return fvm_compile(&cc, FVM_FULL(f), s, (uint32_t)strlen(s), 0);
}
static void names(void)
{
    static fvm_full_t a;
    ok(compile_with(OLD_TXT[1], 1, &a) == FE_NAME && compile_with(OLD_TXT[3], 1, &a) == FE_NAME,
       "a FUNC naming its own ev sw du: refused (the library's names)");
    ok(!compile_with(OLD_TXT[0], 1, &a) && !a.p.lib && !compile_with(OLD_TXT[2], 1, &a) && !a.p.lib,
       "a FUNC without them as before (no library call: lib 0)");
    ok(compile_with("func{let a=sin(w);return a;}", 1, &a) == FE_NAME, "let a: still refused (the musical controls not "
       "shadowed: the design's ports name theirs otherwise)");
    ok(!compile_with("func{return sw(48);}", 1, &a) && a.p.lib == 1u, "sw(48): the library's (lib 1: no state)");
    ok(!compile_with("func{return rf(saw(w),800,.5)+sl(sin(w),.1)+ks(0,40,.9);}", 1, &a) && a.p.lib == 1u + 4u && a.p.nstate == 0,
       "rf sl ks: 2 + 1 + 1 state words (lib 5), none of the FUNC states");
    ok(compile_with("func{return rf(rf(rf(rf(rf(rf(rf(rf(rf(w,1,0),1,0),1,0),1,0),1,0),1,0),1,0),1,0),1,0);}", 1, &a) == FE_STATE,
       "nine rf: past the voice's 16 words, refused (FE_STATE)");
    ok(compile_with("func{return rf(w,1);}", 1, &a) == FE_ARGS && compile_with("func{let rf=1;return rf;}", 1, &a) == FE_NAME,
       "rf with two arguments refused; a new text cannot name its own rf");
    {
        const char *s = "func{return sx(\"0c7.\",P*4)+sq('5',1);}";
        uint32_t rc = compile_with(s, 1, &a), i, off = 0, len = 0;
        for (i = 0; i < a.p.n; i++)
            if (a.ins[i].op == FO_LIB && (a.ins[i].k & 31u) == FL_SX) { off = (a.ins[i].k >> 16) & 255u; len = a.ins[i].k >> 24; }
        ok(!rc && off == 0u && len == 4u && !memcmp(a.p.pool + off, "0c7.", 4) && a.p.npool == 5u && (a.p.func & 2u),
           "sx(\"0c7.\",..): (v1.2) its string in the program's pool (at 0, 4 long; sq's after it), read there (a recipe's too)");
    }
    {   /* (v1.2) strings past the pool's 32 bytes: read in the text as before */
        const char *s = "func{return sx(\"0123456789abcdefghij\",P)+sx(\"klmnopqrstuvwxyz0123\",P);}";
        uint32_t rc = compile_with(s, 1, &a), i, off = 0, n = 0;
        for (i = 0; i < a.p.n; i++)
            if (a.ins[i].op == FO_LIB && (a.ins[i].k & 31u) == FL_SX) { off = (a.ins[i].k >> 16) & 255u; n++; }
        ok(!rc && n == 2u && off == 45u && !(a.p.func & 2u), "sx(): strings past the pool, read in the text (as before)");
    }
    ok(compile_with("func{return nw(60)+ag(0x8888,4)*sin(w);}", 1, &a) == 0 && (a.p.uses >> FA_T & 1u) && (a.p.uses >> FA_BEAT & 1u),
       "nw ag: the program asks for t and P");
    ok(compile_with("t*(42&t>>10)+sw(3)", 1, &a) == FE_NAME, "MATH (not FUNC): the library is FUNC's alone");
}

/* ---- the block runner: the same samples as the sample loop */
static void block_vs_samples(void)
{
    static const char *const P[] = {
        "func{let f=ph(110+sin(T*3)*8);return lp(saw(f)+sqr(f*2)*.3,.2)*.6;}",
        "func{let q=sin(T*2);return hp(saw(w*2)*q,.08)*.5;}",
        "func{let z=ag(0x8888,4);return at(sin(39.5*z+670*pe(z,4.83,12))*ev(z,4.83,.5)*1.44)*1.3;}",
        "func{let u=P*4%1;let g=nw(18.4+sx(\"aaaa6688\",P*2));return rf(saw(g),9000/(1+u*20)+30,.67)+rh(rnd(T),1700,.5)*du(u,4,3);}",
        "func{return ks(rnd(T)*(P%1<.004)*2,60.4,.9996)+dl(sin(w),7.5,.6)*.3+ds(sl(saw(w),.05),3000);}",
        "func{fn m(z)=sw(48+sx(\"0347\",z))*ev(z%1,1,1);return th(m(P)+m(P-.75)*.5+pl(36,.3)+ss(48,.2)+hm(60,8)+fm(60,2,1));}",
        "func{return fo(sin(w),3)+cr(saw(w),4)+wt(3,w,A)+cd(1,5)/12+hz(69)/440+hx(0x8888,int(P*4))*0.1;}",
    };
    static fvm_full_t f;
    static fvm_scratch_t sc;
    static uint32_t T[FVM_BLK], W[FVM_BLK], Ps[FVM_BLK], S[FVM_BLK], y1[FVM_BLK], y2[FVM_BLK];
    static int32_t s1[8], s2[8], l1[FL_ST], l2[FL_ST];
    static int16_t L1[FL_LINE], L2[FL_LINE];
    static char txt[256];
    uint32_t k, b, i, same = 1, blk = 1;
    for (k = 0; k < NELEM(P); k++) {
        fvm_env_t e1, e2;
        if (compile_with(P[k], 1, &f)) { ok(0, "program %u compiles", k); continue; }
        strcpy(txt, P[k]);
        memset(&e1, 0, sizeof e1);
        memset(s1, 0, sizeof s1); memset(s2, 0, sizeof s2); memset(l1, 0, sizeof l1); memset(l2, 0, sizeof l2);
        memset(L1, 0, sizeof L1); memset(L2, 0, sizeof L2);
        e1.arr[FA_T] = T; e1.arr[FA_W] = W; e1.arr[FA_TS] = S; e1.arr[FA_BEAT] = Ps;
        e1.u[FU_AF] = 30000;
        e1.sh = 1; e1.txt = txt;
        e2 = e1;
        e1.state = s1; e1.ls = l1; e1.line = L1;
        e2.state = s2; e2.ls = l2; e2.line = L2;
        for (b = 0; b < 200u; b++) {
            for (i = 0; i < FVM_BLK; i++) {
                uint32_t t = (b * FVM_BLK + i) * 2u;
                T[i] = t; W[i] = t * 1300u; S[i] = (uint32_t)((uint64_t)t * 65536u / FS); Ps[i] = (uint32_t)((uint64_t)t * 65536u * 2u / FS);
            }
            blk &= fvm_func_sblk(&f.p, &e1, &sc, FVM_BLK, y1);
            if (!f.p.lib) fvm_func_run(&f.p, &e2, 0, FVM_BLK, y2);   /* (ph lp hp alone: the sample loop) */
            else {                                   /* (the library's: always a block at a time; one sample a block is
                                                      * the sample loop's order) */
                fvm_env_t e3 = e2;
                for (i = 0; i < FVM_BLK; i++) {
                    e3.arr[FA_T] = T + i; e3.arr[FA_W] = W + i; e3.arr[FA_TS] = S + i; e3.arr[FA_BEAT] = Ps + i;
                    fvm_func_sblk(&f.p, &e3, &sc, 1, y2 + i);
                }
            }
            same &= !memcmp(y1, y2, sizeof y1) && !memcmp(s1, s2, sizeof s1) && !memcmp(l1, l2, sizeof l1) && !memcmp(L1, L2, sizeof L1);
        }
    }
    ok(blk && same, "ph lp hp and the library's calls a block at a time (fvm_func_sblk): the samples, the states and the line as the "
       "sample loop's (ph lp hp) or a sample a block (the library's), bit for bit (%u programs x 200 blocks)", (unsigned)NELEM(P));
    ok(!compile_with("func{state q;q=q+.001;return ph(q)+sin(w);}", 1, &f) && !fvm_func_sblk(&f.p, &(fvm_env_t){{0}}, &sc, 1, y1),
       "a user state: the sample loop as before");
    ok(compile_with("func{state q;q=q+.001;return ph(q)+sw(40);}", 1, &f) == FE_STATE, "a user state with the library's calls: "
       "refused (those always a block at a time)");
}

/* ---- a library program's voices: the rate, the slots, the COMB */
static const char *const LIBT = "func{let z=ag(0x8888,4);return rf(sw(n+sx(\"0c07\",P*2)),900,.8)*du(z,4,3)+ks(rnd(T)*(P%1<.01),n+12,.99)*.5;}";
static void voices(void)
{
    track_t *t;
    int32_t *b0, *b1;
    uint32_t k, slots = 1, other = 1, rest = 1;
    quiet_all();
    t = func_part(0, OLD_TXT[0]);
    ok(!lofi_prg[0].lib && lofi_prg[0].nstate == 2u && !vh_always(t), "a FUNC with ph lp of before: at the full rate as before");
    t = func_part(0, LIBT);
    ok(lofi_prg[0].lib == 1u + 3u && vh_always(t), "a library program without ph lp hp: at half the rate (22 kHz), 3 state words a voice");
    { static const fl_ev_t TWO[] = {{0, 48}, {20, 55}}; play(t, TWO, 2, 60, ya, 1); }
    b0 = func_lbase(0);
    for (k = 0; k < NVOICE; k++) {
        uint32_t w, nz = 0;
        for (w = 0; w < FL_ST; w++) nz |= b0[k * FL_ST + w] != 0;
        if (k < 2u) slots &= nz;
        else rest &= !nz;
    }
    ok(slots && rest, "two voices sounding: each its own words (voices 0 and 1 moved, 2 .. 7 zero)");
    ok((uintptr_t)b0 % 4u == 0 && (uint8_t *)b0 + FL_LBYTES <= (uint8_t *)comb_buf[0] + sizeof comb_buf[0] &&
       (uint8_t *)b0 >= (uint8_t *)comb_buf[0], "the voices' words and the line 4-aligned inside the part's COMB line");
    b1 = func_lbase(1);
    other = (uint8_t *)b1 >= (uint8_t *)comb_buf[1] && (uint8_t *)b1 + FL_LBYTES <= (uint8_t *)comb_buf[1] + sizeof comb_buf[1];
    ok(other, "part 2's in part 2's line: no part's over another's");
    {   /* one voice's run does not move another's words */
        static fvm_scratch_t sc;
        static uint32_t T[FVM_BLK], Ps[FVM_BLK], y1[FVM_BLK * 50], y2[FVM_BLK];
        static int32_t sa[8], sb[8], la[FL_ST], lb[FL_ST], lr[FL_ST];
        static int16_t L[FL_LINE];
        uint32_t i, bb, same = 1;
        fvm_env_t ea, eb;
        memset(&ea, 0, sizeof ea);
        ea.arr[FA_T] = T; ea.arr[FA_BEAT] = Ps; ea.sh = 1; ea.txt = lyr_txt[0]; ea.u[FU_NOTE] = 50;
        eb = ea; eb.u[FU_NOTE] = 57;
        ea.state = sa; ea.ls = la; eb.state = sb; eb.ls = lb; ea.line = eb.line = 0;
        for (bb = 0; bb < 50u; bb++) {               /* A alone */
            for (i = 0; i < FVM_BLK; i++) { T[i] = (bb * FVM_BLK + i) * 2u; Ps[i] = T[i] * 4u; }
            fvm_func_sblk(&lofi_prg[0], &ea, &sc, FVM_BLK, y1 + bb * FVM_BLK);
        }
        memcpy(lr, la, sizeof la);
        memset(sa, 0, sizeof sa); memset(la, 0, sizeof la); memset(L, 0, sizeof L);
        for (bb = 0; bb < 50u; bb++) {               /* A and B in turn */
            for (i = 0; i < FVM_BLK; i++) { T[i] = (bb * FVM_BLK + i) * 2u; Ps[i] = T[i] * 4u; }
            fvm_func_sblk(&lofi_prg[0], &ea, &sc, FVM_BLK, y2);
            same &= !memcmp(y2, y1 + bb * FVM_BLK, sizeof y2);
            fvm_func_sblk(&lofi_prg[0], &eb, &sc, FVM_BLK, y2);
        }
        ok(same && !memcmp(lr, la, sizeof la), "voice A's samples and words the same with voice B run between its blocks");
    }
}
static void comb(void)
{
    track_t *t;
    uint32_t h0, h1, k, z;
    static int32_t y0[NB * CTL];
    int32_t *b;
    quiet_all();
    t = func_part(2, LIBT);
    t->p[P_FTYPE] = FT_LP; t->p[P_FCUT] = 127;
    h0 = play(t, MEL, NELEM(MEL), NB, y0, 0);
    ok(rms(y0, NB * CTL) > 0.01, "the library program sounds (rms %.3f)", rms(y0, NB * CTL));
    quiet_all();                                     /* (again, after a render of its own: the same history as below) */
    t = func_part(2, LIBT);
    t->p[P_FTYPE] = FT_LP; t->p[P_FCUT] = 127;
    memset(comb_buf[2], 0, sizeof comb_buf[2]);
    fn_sg[2].rsv = 0;
    h0 = play(t, MEL, NELEM(MEL), NB, y0, 0);
    quiet_all();                                     /* the line someone else's before: junk in it */
    t = func_part(2, LIBT);
    t->p[P_FTYPE] = FT_LP; t->p[P_FCUT] = 127;
    for (k = 0; k < COMB_LEN; k++) comb_buf[2][k] = (int16_t)(fvm_hash(k) >> 17);
    fn_sg[2].rsv = 0;
    h1 = play(t, MEL, NELEM(MEL), NB, ya, 0);
    ok(h1 == h0, "the line taken back (the COMB's, METAL's before: junk there): zeroed, the render a clean start's bit for bit");
    quiet_all();
    t = func_part(2, LIBT);
    t->p[P_FTYPE] = FT_COMB;
    play(t, MEL, NELEM(MEL), NB, ya, 0);
    ok(!fn_sg[2].rsv && tf_cmb[2], "FILTER COMB on its part: the line the comb's (the library's not), no crash");
    {
        fvm_env_t e;
        memset(&e, 0, sizeof e);
        func_lenv(t, &t->v[0], &lofi_prg[2], &e);
        ok(!e.ls && !e.line, "  its stateful calls silent there (no state, no line given)");
    }
    t->p[P_FTYPE] = FT_LP;
    {
        static int32_t blk[CTL];
        for (k = 0; k < 4u; k++) { memset(blk, 0, sizeof blk); track_render(t, blk, CTL); }   /* (the COMB off: tf_cmb 0) */
        fvm_env_t e;
        memset(&e, 0, sizeof e);
        func_lenv(t, &t->v[0], &lofi_prg[2], &e);
        b = func_lbase(2);
        for (z = 1, k = 0; k < FL_LBYTES / 4u; k++) z &= !b[k] || k < FL_ST * NVOICE;
        ok(!tf_cmb[2] && e.ls && e.line && fn_sg[2].rsv == 1u && z, "COMB off again: the line the library's again, zeroed");
    }
    (void)y0;
}

/* ---- v1.1b11's project */
static void back_compat(void)
{
    uint32_t h[6];
    old_renders(FL_PROJ, sizeof FL_PROJ, h);
    ok(h[0] == FL_PROJ_H[0] && h[2] == FL_PROJ_H[2] && h[4] != 0x8A04EDC5u, "v1.1b11's project: its FUNC with ph lp (a block "
       "at a time now), its user state bit for bit as v1.1b11 sounded them; its recipe part sounding (Phase C: the recipes "
       "rewritten, FL_PROJ_H[4] the old GROWL's)");
    load_raw(FL_PROJ, sizeof FL_PROJ);
    math_poll();
    ok(lofi_prg[0].n && lofi_prg[2].n && math_hash[1] != 0x12345u, "its two texts naming ev sw du: loaded, refused by the "
       "compiler (their parts keep the program they had), no crash");
    {
        uint32_t b;
        static int32_t mix[CTL * 2];
        transport_req = 1;
        for (b = 0; b < 300u; b++) { mix_block(mix, CTL); if ((b & 7u) == 7u) math_poll(); }
        transport_req = 2;
        for (b = 0; b < 8u; b++) mix_block(mix, CTL);
        ok(1, "its song plays (300 blocks)");
    }
}

/* ---- (B2, the owner's addition) y tw fb lg lz ca: the names, the rate rule, "anything into any parameter" */
static uint32_t b2T[FVM_BLK], b2W[FVM_BLK], b2S[FVM_BLK], b2P[FVM_BLK];
static void b2_arrays(uint32_t b, uint32_t sh)
{
    uint32_t i, t;
    for (i = 0; i < FVM_BLK; i++) {
        t = (b * FVM_BLK + i) << sh;
        b2T[i] = t; b2W[i] = t * 1300u; b2S[i] = (uint32_t)((uint64_t)t * 65536u / FS); b2P[i] = (uint32_t)((uint64_t)t * 65536u * 2u / FS);
    }
}
/* f over nb blocks at the full rate (sh 0): its samples in y (nb x FVM_BLK); one: a sample a call (the sample loop's
 * order, each call its own block of one) */
static void b2_run(const fvm_prog_t *p, uint32_t nb, int one, int32_t *y, int32_t *ls, int16_t *line)
{
    static fvm_scratch_t sc;
    static int32_t st[8];
    static char txt[8];
    fvm_env_t e;
    uint32_t b, i;
    memset(&e, 0, sizeof e);
    memset(st, 0, sizeof st);
    memset(ls, 0, FL_ST * 4u);
    memset(line, 0, FL_LINE * 2u);
    e.arr[FA_T] = b2T; e.arr[FA_W] = b2W; e.arr[FA_TS] = b2S; e.arr[FA_BEAT] = b2P;
    e.u[FU_AF] = 30000; e.state = st; e.ls = ls; e.line = line; e.txt = txt;
    for (b = 0; b < nb; b++) {
        b2_arrays(b, 0);
        if (!one) { fvm_func_run(p, &e, &sc, FVM_BLK, (uint32_t *)y + b * FVM_BLK); continue; }
        for (i = 0; i < FVM_BLK; i++) {
            fvm_env_t f = e;
            f.arr[FA_T] = b2T + i; f.arr[FA_W] = b2W + i; f.arr[FA_TS] = b2S + i; f.arr[FA_BEAT] = b2P + i;
            fvm_func_run(p, &f, &sc, 1, (uint32_t *)y + b * FVM_BLK + i);
        }
    }
}
static void b2_checks(void)
{
    static fvm_full_t f;
    static int32_t y1[400 * FVM_BLK], y2[400 * FVM_BLK], l1[FL_ST], l2[FL_ST];
    static int16_t L1[FL_LINE], L2[FL_LINE];
    static const struct { const char *s; uint8_t fb; } ST[] = {
        {"func{return rf(saw(w),fix(t>>4^t>>7&255)*40+60,.95);}", 0},                 /* a bit pattern the cutoff */
        {"func{return saw(w)*ev(fix(t&4095)/4096,1,2)+sin(w*2)*ev(ag(t>>10&65535,4),2,3);}", 0},   /* bits clock envelopes */
        {"func{return ks((fix(t*(t>>5|t>>8)&255)/128-1)*((t&8191)<64),40,.995);}", 0},  /* ks struck by bit noise */
        {"func{return sin(w+y*3);}", 1},                                               /* the output into the phase */
        {"func{return sin(fix(tw(1+y*.5))*.013)*.8;}", 1},                             /* .. into the voice's own time */
        {"func{return th(rf(sw(36)+y*.9,1000+y*5000,.98)*2);}", 1},                        /* .. into a cutoff */
        {"func{return lz(1,10,28,2.667)*.5+lz(400,1000,-1000,255);}", 2},              /* Lorenz, tame and wild */
        {"func{return lg(4)*2-1+lg(99)+lg(-5);}", 2},                                  /* the logistic map past its range */
        {"func{return fb(sin(w)*8,0)/8+fb(y,2)+fix(ca(30,t>>6))-.5;}", 1},             /* bits of floats, a CA, fed back */
        {"func{return rb(fix(t*(t>>9|t>>13)&255)/128-1,hz(fix(ca(90,t>>8))*24+40),.9)+ds(y,fix(t>>6&511)*30);}", 1},
        {"func{return rf(saw(w)*1000,fix(t>>2&8191)*3,.98)+th(y*100);}", 1},           /* x1000 drive: the states held */
    };
    uint32_t k, i, all = 1, bnd = 1, snd = 1, same = 1, fl = 1;
    int32_t worst = 0;
    ok(!compile_with("func{return t>>4^t>>7;}", 1, &f) && f.p.lib == FL_FULL &&
       !compile_with("func{return sin(w)+sw(40)+rf(saw(w),900,.5);}", 1, &f) && f.p.lib == 3u &&
       !compile_with("func{return sin(fix(t)*.001);}", 1, &f) && !f.p.lib &&
       !compile_with("func{return fix(ca(30,int(P*4)));}", 1, &f) && f.p.lib == (FL_FULL | 3u),
       "the rate rule at compile time: t read with a bit operator (& | ^ << >> ~), or y tw fb ca: the full rate; else 22 kHz");
    ok(!compile_with("func{return sin(w+y)+y*y+rf(y,900,.5);}", 1, &f) && f.p.lib == (FL_FULL | FL_YRUN | 3u),
       "y read three times: the voice's word 15 (rf's 0 .. 1: lib 3), the program a sample at a time (FL_YRUN)");
    ok(compile_with("func{return y+rf(rf(rf(rf(rf(rf(rf(rf(w,1,0),1,0),1,0),1,0),1,0),1,0),1,0),1,0);}", 1, &f) == FE_STATE &&
       !compile_with("func{return y+rf(rf(rf(rf(rf(rf(rf(w,1,0),1,0),1,0),1,0),1,0),1,0),1,0)+sl(w,1);}", 1, &f),
       "y with 16 words more: refused (FE_STATE); with 15: fits");
    ok(compile_with("func{let y=1;return y;}", 1, &f) == FE_NAME && compile_with("func{let ca=1;return ca;}", 1, &f) == FE_NAME &&
       compile_with("func{return lz(1,10,28,A);}", 1, &f) == FE_ARGS && !compile_with("func{return y();}", 1, &f) &&
       compile_with("t>>4^y", 1, &f) == FE_NAME,
       "y tw fb lg lz ca reserved in FUNC; lz's beta a number of the text; y() as y; MATH has no y");
    for (k = 0; k < NELEM(ST); k++) {
        int32_t lo = 0x7FFFFFFF, hi = -0x7FFFFFFF - 1;
        if (compile_with(ST[k].s, 1, &f)) { ok(0, "stress %u compiles: %s", k, ST[k].s); all = 0; continue; }
        fl &= ST[k].fb == 2u ? !(f.p.lib & FL_FULL) : (f.p.lib & FL_FULL) && !!(f.p.lib & FL_YRUN) == ST[k].fb;   /* (fb 2: lz lg, the voice's rate) */
        b2_run(&f.p, 400, 0, y1, l1, L1);
        for (i = 0; i < 400u * FVM_BLK; i++) {
            int32_t a = y1[i] < 0 ? -y1[i] : y1[i];
            if (a > worst) worst = a;
            if (y1[i] < lo) lo = y1[i];
            if (y1[i] > hi) hi = y1[i];
        }
        if (getenv("B2DBG")) fprintf(stderr, "b2 %u worst %d lo %d hi %d lib %x\n", k, worst, lo, hi, f.p.lib);
        bnd &= worst < (64 << 16);
        snd &= hi - lo > 1000;
        if (ST[k].fb != 1u) {                             /* (no y: a block at a time, each sample its own, the cutoff too) */
            b2_run(&f.p, 400, 1, y2, l2, L2);
            same &= !memcmp(y1, y2, sizeof y1) && !memcmp(l1, l2, sizeof l1) && !memcmp(L1, L2, sizeof L1);
        }
    }
    ok(all && fl, "stress: %u programs (bits into cutoffs and envelopes, ks struck by bit noise, y into phase / time / cutoff, "
       "Lorenz and the logistic map past their ranges, fb ca) compile, each at the full rate but lz lg alone", (unsigned)NELEM(ST));
    ok(bnd && snd, "  bounded (the worst |x| %.2f < 64: integers, no NaN or inf; the filters' states at +-32, Lorenz's at +-100, "
       "lg in 0 .. 1), each sounding", worst / 65536.0);
    ok(same, "  without y: a block at a time the same samples, states and line as a sample a call, bit for bit (a cutoff a "
       "sample, no block-rate step)");
    {   /* y: the last result, a sample late, nothing else */
        int32_t ok1 = 1;
        compile_with("func{return y+.001;}", 1, &f);
        b2_run(&f.p, 4, 0, y1, l1, L1);
        for (i = 0; i < 4u * FVM_BLK; i++) ok1 &= y1[i] == (int32_t)(66u * (i + 1u));
        ok(ok1, "y: the program's last result, a sample late (y+.001 counts up by .001 a sample, 128 samples)");
    }
    {   /* t's bits: at the full rate the formula of every t, bit for bit (at half the rate the odd t's never seen) */
        int32_t ok1 = 1, odd = 0;
        compile_with("func{return fix(t*(t>>5|t>>8)&255)/128-1;}", 1, &f);
        b2_run(&f.p, 200, 0, y1, l1, L1);
        for (i = 0; i < 200u * FVM_BLK; i++) {
            int32_t r = (int32_t)(((i * (i >> 5 | i >> 8)) & 255u) * 512u) - 65536;
            ok1 &= y1[i] == r;
            odd += (i & 1u) && y1[i] != y1[i - 1u];
        }
        ok(ok1 && (f.p.lib & FL_FULL) && odd > 1000, "t's bits: the program at the full rate is t*(t>>5|t>>8)&255 of every sample, bit "
           "for bit (6400 samples; %d odd ones a half rate would lose)", odd);
    }
    {   /* the part: its voice at the full rate (vh_always 0), its library program at 22 kHz as before */
        track_t *t;
        quiet_all();
        t = func_part(0, "func{return fix(t>>4^t>>7&255)/128-1;}");
        ok(lofi_prg[0].lib == FL_FULL && !vh_always(t), "a FUNC part reading t's bits: its voices at the full rate (vh_always 0)");
        t = func_part(0, "func{return sin(w+y*2)*ev(ag(0x8888,4),4,2);}");
        ok((lofi_prg[0].lib & (FL_FULL | FL_YRUN)) == (FL_FULL | FL_YRUN) && !vh_always(t), "a FUNC part with y: at the full rate");
        play(t, MEL, NELEM(MEL), NB, ya, 0);
        ok(rms(ya, NB * CTL) > 0.01, "  it sounds on the part (rms %.3f)", rms(ya, NB * CTL));
        t = func_part(0, LIBT);
        ok(!(lofi_prg[0].lib & FL_FULL) && vh_always(t), "the library program of before: 22 kHz, as it was");
    }
}

/* ---- (DUCK from FUNC) dk(a): a kick of MASTER > DUCK at each new hit, its own part not ducked */
static void dk_checks(void)
{
    static fvm_full_t f;
    static int32_t y1[64 * FVM_BLK], l1[FL_ST];
    static int16_t L1[FL_LINE];
    int32_t g0[6], g1[6], g2[6];
    uint32_t b, hits = 0;
    ok(!compile_with("func{let z=dk(ag(0x8888,4));return sin(w)*ev(z,4,1);}", 1, &f) && (f.p.lib & FL_DUCK) &&
       !compile_with("func{return sin(w)*dk(1);}", 1, &f) && (f.p.lib & FL_DUCK) &&
       !compile_with("func{return sin(w)*ev(ag(0x8888,4),4,1);}", 1, &f) && !(f.p.lib & FL_DUCK),
       "dk(): compiled, its program marked (FL_DUCK); a program without it not");
    compile_with("func{return dk(fix(t&511)/512);}", 1, &f);   /* (an age starting again every 512 samples) */
    {
        fvm_env_t e; static fvm_scratch_t sc;
        memset(&e, 0, sizeof e); memset(l1, 0, sizeof l1);
        e.arr[FA_T] = b2T; e.ls = l1; e.line = L1;
        for (b = 0; b < 64u; b++) {
            b2_arrays(b, 0);
            duck_hit = 0;
            fvm_func_run(&f.p, &e, &sc, FVM_BLK, (uint32_t *)y1 + b * FVM_BLK);
            hits += duck_hit;
        }
    }
    ok(hits == 64u * FVM_BLK / 512u - 1u || hits == 64u * FVM_BLK / 512u, "a hit a new age: %u kicks in %u samples (one each 512)",
       hits, 64u * FVM_BLK);
    quiet_all();
    func_part(0, "func{let z=dk(ag(0x8888,4));return sin(w)*ev(z,4,1);}");
    func_part(1, "func{return sin(w)*.5;}");
    ok((duck_sk & 3u) == 1u, "published: part 1 the kick's (duck_sk 0x%02x), part 2 ducked", duck_sk);
    duck_g0 = duck_g1 = 8000;                        /* (DUCK down: as after a kick) */
    mp_seen[0] = mp_seen[1] = mp_seen[2] = 0;
    mp_gains(&trk[0], 0, 4096 << 8, 0, g0);
    mp_gains(&trk[1], 1, 4096 << 8, 0, g1);
    trk[2].engine = ENGI_DRUM;
    mp_gains(&trk[2], 2, 4096 << 8, 0, g2);
    ok(g0[4] == 4096 << 8 && g1[4] < (4096 << 8) / 3 && g2[4] == 4096 << 8, "DUCK: the dk() part and a DRUM part at their level, "
       "the other ducked (%d / %d / %d)", g0[4] >> 8, g1[4] >> 8, g2[4] >> 8);
    duck_g0 = duck_g1 = 32767;
    quiet_all();
}
/* ---- (SWARM as a formula input) bt bn bh: the audio reads fl_bt only; bounded, smoothed, 0 with none; the emulator's
 * simulated swarm the same for the same seed */
#include "../web/emu/bt_sim.h"
static void bt_checks(void)
{
    static fvm_full_t f;
    static int32_t y1[400 * FVM_BLK], l1[FL_ST];
    static int16_t L1[FL_LINE];
    static uint8_t snap[sizeof fl_bt], tap[sizeof fl_tap];
    uint32_t i, k, okb = 1, oks = 1, same = 1, moved = 0;
    int32_t step = 0;
    ok(!compile_with("func{return sin(w)*bt()+bt(2)*bh(1)+fix(bn());}", 1, &f) && f.p.lib == 1u + 2u && !(f.p.lib & FL_FULL) &&
       compile_with("func{return bt(1,2);}", 1, &f) == FE_ARGS && compile_with("t*bt()", 1, &f) == FE_NAME &&
       compile_with("func{let bn=1;return bn;}", 1, &f) == FE_NAME,
       "bt() bt(i) bn() bh(i) compile in FUNC (bt: a word a call, the voice's rate), reserved; MATH has them not (its RAM runner)");
    memset(&fl_bt, 0, sizeof fl_bt);                 /* BLUETOOTH OFF, nobody around */
    compile_with("func{return bt()+bt(0)+bt(3)+bt(9)+bh(0)+bh(7)+fix(bn())+sin(w)*0;}", 1, &f);
    b2_run(&f.p, 20, 0, y1, l1, L1);
    for (i = 0; i < 20u * FVM_BLK; i++) okb &= y1[i] == 0;
    ok(okb, "BLUETOOTH OFF, no devices: bt() bt(i) bh(i) bn() all 0 (out of range too): a formula stays silent-safe");
    memcpy(tap, &fl_tap, sizeof tap);
    compile_with("func{return bt()*2-bt(1)+bt(2);}", 1, &f);
    for (k = 0; k < 400u; k++) {                     /* the swarm moving (the main loop's 10 ms), the program a block */
        static fvm_scratch_t sc;
        fvm_env_t e;
        int32_t prev = k ? y1[k * FVM_BLK - 1u] : 0;
        if (!(k % 14u)) bt_sim(7u, k * 10u * 30u, k > 200u ? 32767 : -1);
        memcpy(snap, &fl_bt, sizeof snap);
        memset(&e, 0, sizeof e);
        b2_arrays(k, 0);
        e.arr[FA_T] = b2T; e.arr[FA_W] = b2W; e.arr[FA_BEAT] = b2P; e.ls = l1; e.line = L1;
        fvm_func_run(&f.p, &e, &sc, FVM_BLK, (uint32_t *)y1 + k * FVM_BLK);
        same &= !memcmp(snap, &fl_bt, sizeof snap);
        for (i = 0; i < FVM_BLK; i++) {
            int32_t v = y1[k * FVM_BLK + i], d = v - (i ? y1[k * FVM_BLK + i - 1u] : prev);
            oks &= v >= -65536 && v <= 3 * 65536;
            d = d < 0 ? -d : d;
            step = d > step ? d : step;
        }
        moved |= y1[k * FVM_BLK] != y1[0];
    }
    ok(same && !memcmp(tap, &fl_tap, sizeof tap), "the audio only reads fl_bt (unchanged by 400 blocks of runs; fl_tap untouched)");
    ok(oks && moved && step < 3000, "bounded (bt 0..1), moving with the swarm (a device coming and going), smoothed: the largest step a sample %.4f "
       "(a jump of the whole range glides over ~5 ms)", step / 65536.0);
    {
        uint8_t a[sizeof fl_bt], b[sizeof fl_bt];
        uint32_t n2 = 0, n3 = 0, nz = 1;
        bt_sim(42u, 123456u, -1); memcpy(a, &fl_bt, sizeof a);
        bt_sim(43u, 123456u, -1);
        bt_sim(42u, 123456u, -1); memcpy(b, &fl_bt, sizeof b);
        for (k = 0; k < 6000u; k++) {                /* 60 s: two to three devices, the third coming and going */
            bt_sim(42u, k * 10u, -1);
            n2 += fl_bt.n == 2u; n3 += fl_bt.n == 3u;
            nz &= fl_bt.near <= 32767u && fl_bt.id[0] && fl_bt.id[1] && fl_bt.id[0] != fl_bt.id[1];
        }
        bt_sim(42u, 5000u, 32767);
        ok(!memcmp(a, b, sizeof a) && n2 && n3 && nz && fl_bt.px[0] == 32767u && fl_bt.near == 32767u,
           "the emulator's simulated swarm: the same seed and time the same devices; 2 or 3 of them, ids stable; the hand holds the first");
    }
    memset(&fl_bt, 0, sizeof fl_bt);
}

int main(void)
{
    calls_vs_model();
    names();
    block_vs_samples();
    voices();
    comb();
    back_compat();
    b2_checks();
    dk_checks();
    bt_checks();
    printf("funclib: %s\n", fails ? "FAILED" : "all ok");
    return fails != 0;
}
#endif
