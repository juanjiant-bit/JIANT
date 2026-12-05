/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (v1.2b2) DRUM-F (eng_lofi.c ENG_DRUMF): FUNC's machine as a drum machine. Its number (19, appended: every stored engine
 * number as it was), its place in the picker, its pages; every recipe sounding, none clipping; each lane heard alone,
 * its level acting, TUNE DECAY SWEEP moving it; FUNC's KEYS' events on its steps; its CPU against FUNC's (one voice each, the
 * host's time); a project of it back as it was, and one of before (DRUM-X's formula lanes' blocks in it) loading as before.
 * With a directory as its argument: a WAV of each recipe there */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"
#include <assert.h>
#include <time.h>
static project_t a, b;
static project_store_t stored;
static int bad;
static void dcheck(int ok, const char *what) { printf("drumf: %-100s %s\n", what, ok ? "ok" : "FAIL"); bad += !ok; }
static void wav(const char *path, const int16_t *x, uint32_t n)
{
    FILE *f = fopen(path, "wb");
    uint32_t bytes = n * 4u, v;
    if (!f) return;
    fwrite("RIFF", 1, 4, f); v = 36u + bytes; fwrite(&v, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    v = 16; fwrite(&v, 4, 1, f); v = 1u | 2u << 16; fwrite(&v, 4, 1, f); v = FS; fwrite(&v, 4, 1, f);
    v = FS * 4u; fwrite(&v, 4, 1, f); v = 4u | 16u << 16; fwrite(&v, 4, 1, f);
    fwrite("data", 1, 4, f); fwrite(&bytes, 4, 1, f); fwrite(x, 4, n, f); fclose(f);
}
static void setup(uint32_t eng, uint32_t preset)
{
    ui_power_on(); song.sel = 0; select_engine(eng); frame();
    for (uint32_t k = 1; k < NTRK; k++) trk[k].p[P_MUTE] = 1;
    apply_preset_to(TSEL, preset); math_poll(); frame(); song.master_q12 = 4096;
    TSEL->p[P_DLY] = TSEL->p[P_REV] = TSEL->p[P_CHOR] = 0;
    song.g[G_BPM] = 120;
    int32_t o[CTL * 2];
    for (uint32_t j = 0; j < 20; j++) mix_block(o, CTL);
}
static int16_t pcm[FS * 4u * 2u];
/* the transport playing for ms: peak and RMS (its samples into pcm when keep), the part's render's host time (ns) */
static double play(uint32_t ms, int32_t *peak, double *rms, int keep)
{
    int32_t o[CTL * 2];
    double e = 0;
    uint32_t n = FS / 1000u * ms / CTL, at = 0;
    struct timespec t0, t1;
    *peak = 0;
    transport_req = 1;
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t0);
    for (uint32_t j = 0; j < n; j++) {
        mix_block(o, CTL);
        for (uint32_t i = 0; i < CTL * 2u; i++) {
            int32_t v = o[i] < 0 ? -o[i] : o[i];
            if (v > *peak) *peak = v;
            e += (double)o[i] * o[i];
            if (keep && at < NELEM(pcm)) pcm[at++] = (int16_t)clamp(o[i], -32768, 32767);
        }
    }
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t1);
    *rms = sqrt(e / (n * CTL * 2.0));
    transport_req = 2;
    for (uint32_t j = 0; j < FS / 4u / CTL; j++) mix_block(o, CTL);
    return (t1.tv_sec - t0.tv_sec) * 1e9 + (t1.tv_nsec - t0.tv_nsec);
}
static int32_t lane_pk;
static double lane_rms(uint32_t lane, uint32_t level)   /* HOUSE, one lane up (its level), the rest at 0 */
{
    int32_t pk; double r;
    setup(ENGI_DRUMF, 0);
    for (uint32_t k = 0; k < 4u; k++) TSEL->p[P_E2 + k] = (int16_t)(k == lane ? level : 0u);
    math_poll(); frame();
    play(2000, &pk, &r, 0);
    lane_pk = pk;
    return r;
}
/* (v1.3b1) the classic drum machine: its steps the pattern, the keys its sounds, the card, recording, the knobs */
static uint32_t hsh(void) { uint32_t j, h = 0; for (j = 0; j < FS * 2u; j++) h = h * 31u + (uint16_t)pcm[j]; return h; }
static void blocks(uint32_t n) { int32_t o[CTL * 2]; while (n--) mix_block(o, CTL); }
static void key(uint32_t k, int down) { fm1_in.notes = down ? 1u << k : 0u; host_notes = fm1_in.notes; blocks(4); frame(); }
static double after_key(uint32_t k)                    /* stopped: key k struck, the next 0.4 s's peak */
{
    int32_t o[CTL * 2], pk = 0;
    key(k, 1);
    for (uint32_t j = 0; j < FS * 2u / 5u / CTL; j++) { mix_block(o, CTL); for (uint32_t i = 0; i < CTL * 2u; i++) pk = abs(o[i]) > pk ? abs(o[i]) : pk; }
    key(k, 0);
    return pk;
}
/* the probe's control: a knob none of DRUM-F's reads (FUNC's DENSITY) at its maximum, the sound as it was */
static int ctl_ok(const char *at)
{
    int32_t pk; double r; uint32_t hd, w;
    for (w = 0; w < 3u; w++) { setup(ENGI_DRUMF, 0); play(2000, &pk, &r, 1); }
    hd = hsh();
    for (w = 0; w < 3u; w++) { setup(ENGI_DRUMF, 0); TSEL->p[P_FDEN] = 63; play(2000, &pk, &r, 1); }
    printf("drumf:   ctl %s %s\n", at, hsh() == hd ? "same" : "MOVED");
    return hsh() == hd;
}
static void drumf_v13(void)
{
    int32_t pk; double r, a0, a1;
    uint32_t k, j, h0, ok, ctl = 0;
    char a[24], b[40];
    /* the steps are the pattern: none, silence; one kick, sound; each of the 8 sounds alone heard, each its own */
    setup(ENGI_DRUMF, 0);
    for (j = 0; j < NSTEP; j++) step_clear(&TSEL->step[j]);
    play(2000, &pk, &r, 0);
    ok = r < 2.0;
    printf("drumf:   no steps: rms %.1f\n", r);
    {
        uint32_t hs[8];
        for (k = 0; k < 8u; k++) {
            setup(ENGI_DRUMF, 0);
            for (j = 0; j < NSTEP; j++) step_clear(&TSEL->step[j]);
            for (j = 0; j < 16u; j += 4u) grid_hit(TSEL, j, k, 1);
            play(2000, &pk, &r, 1);
            hs[k] = hsh();
            ok &= r > 30.0 && pk < 32767;
            for (j = 0; j < k; j++) if (hs[j] == hs[k]) { ok = 0; printf("drumf:   same %u %u\n", j, k); }
            printf("drumf:   sound %u (%s) alone: rms %.0f\n", k, drum_lane_name(TSEL, k), r);
        }
    }
    dcheck(ok, "the steps the pattern: none silent; each of its 8 sounds (DRUM's lanes) heard alone, each its own");
    /* the keys: stopped, a white key sounds its sound (the voice its own), the upper row accented; the knobs follow it;
     * the card says so; a black FUNC KEYS' */
    setup(ENGI_DRUMF, 0);
    for (j = 0; j < NSTEP; j++) step_clear(&TSEL->step[j]);
    a0 = after_key(2);                                  /* G3: SNARE */
    ok = a0 > 300.0 && fp_st[0].sel == 1u && clay_ke.kind == 5u && clay_card_text(a, b) && !strcmp(a, "SNARE") && !strcmp(b, "KNOBS: SNARE");
    blocks(200);
    a1 = after_key(16);                                 /* A4: SNARE accented */
    ok &= a1 > a0 && clay_card_text(a, b) && !strcmp(a, "SNARE ACC");
    (void)after_key(4);                                 /* A3: CLAP, the knobs SNARE's */
    ok &= fp_st[0].sel == 2u && clay_card_text(a, b) && !strcmp(a, "CLAP") && !strcmp(b, "KNOBS: SNARE") &&
          drumf_sound(TSEL, 2) == P_LN5;
    printf("drumf:   keys: snare peak %.0f, accented %.0f\n", a0, a1);
    dcheck(ok, "the keys: a white its sound (stopped too), the upper row accented, SOUND's knobs its own, the card");
    /* recording: REC, playing, a sound key into its line (the accented its accent); a black's event onto the step */
    setup(ENGI_DRUMF, 0);
    for (j = 0; j < NSTEP; j++) step_clear(&TSEL->step[j]);
    song.rec = 1; transport_req = 1; blocks(40); frame();
    key(7, 1); key(7, 0);                               /* C4: HATOP */
    blocks(400);
    key(19, 1); key(19, 0);                             /* C5: HATCL accented */
    blocks(100);
    key(8, 1); blocks(200); key(8, 0);                  /* C#4: MUTE */
    {
        uint32_t ho = 0, hc = 0, ac = 0, mu = 0;
        for (j = 0; j < NSTEP; j++) {
            ho |= TSEL->step[j].hit >> 4 & 1u; hc |= TSEL->step[j].hit >> 3 & 1u; ac |= TSEL->step[j].acc >> 3 & 1u;
            mu |= (ft_ev(TSEL, &TSEL->step[j]) & FE_MUTE) != 0u;
        }
        ok = ho && hc && ac && mu;
        printf("drumf:   recorded: HATOP %u HATCL %u accented %u MUTE %u\n", ho, hc, ac, mu);
    }
    /* a knob turned recording: onto the step (motion), the sound the keys picked (SOUND: HATCL's DECAY, an ARP slot) */
    for (j = 0; j < NPAGES && !(PAGES[j].id[0] == ID_DS0); j++) {}
    ui.home = 0; ui.page = (uint8_t)j;
    edit_param(2, 12);
    {
        uint32_t n = 0;
        for (k = 0; k < motion.count; k++) n += MOTION_ID(&motion.event[k]) == P_AOCT;
        ok &= n > 0u;
        printf("drumf:   motion events of HATCL's DECAY: %u\n", n);
    }
    song.rec = 0; transport_req = 2; blocks(40);
    motion_reset(TSEL);                                 /* (the runs after: no automation of this one) */
    dcheck(ok, "recording: the keys into their lines (accent), a black's event, a SOUND knob onto the steps");
    /* the dead knobs gone: VOICES, CHORD, the RECIPE's, MOTION not shown; ENV / LFO PITCH SHAPE and TRACK PITCH none;
     * FOCUS without RUN WAVE ROOT KIT; the matrix without PITCH SHAPE L.PIT KIT */
    setup(ENGI_DRUMF, 0);
    ok = 1; h0 = 0;
    for (j = 0; j < NPAGES; j++) {
        if (!page_visible(j) || PAGES[j].scope == SC_GLOBAL) continue;
        ok &= PAGES[j].id[0] != P_VOICE && PAGES[j].id[0] != P_CHRD && PAGES[j].id[0] != P_LRTRG && PAGES[j].id[0] != ID_VMAX &&
              !(PAGES[j].fam == FAM_EDIT && PAGES[j].id[0] == ID_FM0);
        for (k = 0; k < 4u; k++) {
            int16_t *vp; uint32_t id = PAGES[j].id[k];
            if (PAGES[j].scope == SC_TRACK && PAGES[j].fam != FAM_FX && (id == P_ED_PIT || id == P_ED_SHP || id == P_LD_PIT || id == P_LD_SHP || id == P_POFS))
                ok &= !page_desc(&PAGES[j], k, &vp);
        }
        if (!ok) { printf("drumf:   page %u %s\n", j, PAGES[j].title); ok = 1; h0 = 1; }
    }
    if (h0 == 1u) ok = 0;
    printf("drumf:   focus %d%d%d%d%d%d%d%d mod %d%d%d%d%d%d%d%d\n", focus_named(0), focus_named(1), focus_named(2), focus_named(3), focus_named(4), focus_named(5), focus_named(6), focus_named(7),
           mod_dst_ok(TSEL, MD_PITCH), mod_dst_ok(TSEL, MD_SHP), mod_dst_ok(TSEL, MD_VIB), mod_dst_ok(TSEL, MD_E1 + 7u), mod_dst_ok(TSEL, MD_E1), mod_dst_ok(TSEL, MD_E1 + 6u), mod_dst_ok(TSEL, MD_E1 + 2u), mod_dst_ok(TSEL, MD_CUT));
    for (k = 0; k < 8u; k++) { ui.focus = (uint8_t)k; ok &= focus_named(k) == (k >= 2u && k <= 5u); }
    ok &= !mod_dst_ok(TSEL, MD_PITCH) && !mod_dst_ok(TSEL, MD_SHP) && !mod_dst_ok(TSEL, MD_VIB) && !mod_dst_ok(TSEL, MD_E1 + 7u) &&
          !mod_dst_ok(TSEL, MD_E1) && !mod_dst_ok(TSEL, MD_E1 + 6u) && mod_dst_ok(TSEL, MD_E1 + 2u) && mod_dst_ok(TSEL, MD_CUT);
    dcheck(ok, "its dead knobs gone (VOICES, CHORD, the recipe's ROOT RUN, MOTION, PITCH, SHAPE; FOCUS's, the matrix's)");
    /* every knob of its pages changes the sound (min or max against its default; SOUND for each of the four), KIT a kit */
    ok = 1;
    for (uint32_t pass = 0; pass < 2u; pass++)        /* (FILTER last: its TYPE / RES leave the host's filter ringing) */
    for (j = 0; j < NPAGES; j++) {
        uint32_t own;
        setup(ENGI_DRUMF, 0);
        if (!page_visible(j) || PAGES[j].fam != FAM_EDIT || PAGES[j].graph == GR_FOCUS || (PAGES[j].id[0] == P_FTYPE) != pass) continue;
        if (pass && !ctl) { ctl = 1; ok &= ctl_ok("DENSITY (FUNC's, no knob of DRUM-F's)"); }
        own = PAGES[j].id[0] == ID_DS0 ? 4u : 1u;
        for (uint32_t sel = 0; sel < own; sel++)
            for (k = 0; k < 4u; k++) {
                int16_t *vp; const param_desc_t *d; uint32_t hd, hm[2], m, w;
                static const uint8_t SEL[4] = {0, 1, 3, 7};
                setup(ENGI_DRUMF, 0); fp_st[0].sel = SEL[sel];
                d = page_desc(&PAGES[j], k, &vp);
                if (!d || !vp) continue;
                if (vp == &TSEL->p[P_E7]) {             /* KIT: a load (ui_input.c edit_param) */
                    for (w = 0; w < 3u; w++) { setup(ENGI_DRUMF, 0); play(2000, &pk, &r, 1); }
                    hd = hsh();
                    for (w = 0; w < 3u; w++) { setup(ENGI_DRUMF, 0); drumf_kit(TSEL, 10); play(2000, &pk, &r, 1); }
                    ok &= hsh() != hd;
                    continue;
                }
                for (w = 0; w < 3u; w++) { setup(ENGI_DRUMF, 0); fp_st[0].sel = SEL[sel]; play(2000, &pk, &r, 1); }
                hd = hsh();                             /* (the third: the host's state as the runs before left it) */
                {
                    int16_t was = *vp;                  /* (a sequencer's knob outlives setup: put back after) */
                    for (m = 0; m < 2u; m++) {
                        for (w = 0; w < 3u; w++) {
                            setup(ENGI_DRUMF, 0); fp_st[0].sel = SEL[sel];
                            d = page_desc(&PAGES[j], k, &vp); *vp = (int16_t)(m ? d->max : d->min); math_poll(); frame();
                            play(2000, &pk, &r, 1);
                        }
                        hm[m] = hsh();
                    }
                    *vp = was;
                }
                printf("drumf:   %-6s K%u %-7s %s\n", PAGES[j].title, k + 1u, d->label, hm[0] != hd || hm[1] != hd ? "moves" : "DEAD");
                ok &= hm[0] != hd || hm[1] != hd;
            }
    }
    dcheck(ok, "every knob on its pages (KIT SOUND x4 GROOVE BREAK FILTER MORE) changes the sound");
}
int main(int argc, char **argv)
{
    uint32_t k;
    int32_t pk;
    double r;
    /* the engine: 19, appended; named; picked after FUNC; a preset a recipe, its text in the bank */
    dcheck(ENGINES[ENGI_DRUMF] == &ENG_DRUMF && eng_idx(ENGI_DRUMF) == ENGI_DRUMF && eng_ok(ENGI_DRUMF) && NENGINES == 20u &&
          ENGINES[ENGI_FUNC] == &ENG_FUNC && ENGI_HIVE == 17u && ENGI_DRUM == 10u,
          "DRUM-F engine 19, appended (every stored number as it was)");
    dcheck(!strcmp(ENG_DRUMF.name, "DRUM-F") && !strcmp(PN_AT(N_ENGNAME, ENGI_DRUMF), "DRUM-F") && N_ENGNAME_N == NENGINES &&
          ENGINE_ORDER[NENG_SHOWN - 2u] == ENGI_DRUMF && ENGINE_PC_ORDER[NENG_SHOWN - 2u] == ENGI_DRUMF && ENG_FN(ENGI_DRUMF) &&   /* (v1.3b7: EXT after) */
          ENG_FN(ENGI_FUNC) && !ENG_FN(ENGI_LOFI) && ENG_IS_MATH(&ENG_DRUMF), "named, last in the picker, FUNC's renderer");
    {
        int ok = ENG_DRUMF.npresets == DF_NKIT;
        fvm_cc_t cc; fvm_full_t pg; fvm_err_t er;
        for (k = 0; k < ENG_DRUMF.npresets; k++) {
            const preset_t *p = &ENG_DRUMF.presets[k];
            ok &= p->e[1] == RW_FUNC && p->e[7] == (int)k + 1 && p->e[0] == 5 && PR_TAG(p) == PT_DRUM;
        }
        ok &= !fvm_compile(&cc, FVM_FULL(&pg), DRUMF_TEXT, (uint32_t)strlen(DRUMF_TEXT), &er) && pg.p.func;   /* (CUSTOM's) */
        for (k = 0; k < ENG_DRUMF.npresets; k++) {    /* (each preset's own values in its slots' ranges, its kit set) */
            const preset_t *p = &ENG_DRUMF.presets[k];
            for (const int8_t *m = p->mod; m && *m >= 0; m += 2) {
                const param_desc_t *d = param_desc_of(ENGI_DRUMF, (uint32_t)m[0]);
                ok &= d && m[1] >= d->min && m[1] <= d->max;
            }
        }
        dcheck(ok, "16 kits, a preset each (its sounds, its pattern); CUSTOM's formula compiles");
    }
    /* the slots: a DRUM-F part's own parameters where nothing else of it reads */
    {
        int ok = 1;
        static const uint8_t ID[15] = {P_LN1, P_LN2, P_LN3, P_LN4, P_LN5, P_LN6, P_ARATE, P_AOCT, P_AGATE, P_ASWING, P_APROB,
                                       P_AORDER, P_AHOLD, P_KEY, P_FRNG};
        setup(ENGI_DRUMF, 0);
        for (k = 0; k < 15u; k++) ok &= track_desc(TSEL, ID[k]) == &DRUMF_PX[k] && param_desc_of(ENGI_DRUMF, ID[k]) == &DRUMF_PX[k] &&
                                    TSEL->p[ID[k]] == DRUMF_PX[k].def;
        for (k = 0; k < 15u; k++)                        /* (none of them another of its own, nor FUNC's GROOVE) */
            for (uint32_t j = 0; j < 15u; j++) ok &= (j == k || ID[j] != ID[k]) && ID[k] != P_FDEN && ID[k] != P_FSWG && ID[k] != P_FCPX;
        ok &= TSEL->p[P_AMODE] == 0 && !FN_OK(TSEL) && TSEL->p[P_E1] == RW_FUNC;
        dcheck(ok, "its TUNE DECAY SWEEP x4, GLITCH HUMAN FILL in slots it alone reads (each its own), ARP off, FILTER 2 off");
    }
    /* every recipe sounding, none clipping */
    {
        int ok = 1;
        char path[512];
        for (k = 0; k < DF_NKIT; k++) {
            setup(ENGI_DRUMF, k);
            drumf_pat(TSEL, k + 1u);
            play(4000, &pk, &r, argc > 1);
            ok &= r > 400.0 && pk < 32767;
            printf("drumf:   %-9s rms %6.0f peak %5d\n", ENG_DRUMF.presets[k].name, r, pk);
            if (argc > 1) { snprintf(path, sizeof path, "%s/drumf_%02u.wav", argv[1], k + 1u); wav(path, pcm, FS * 4u); }
        }
        dcheck(ok, "every recipe sounding (rms > 400), none clipping");
    }
    /* each lane alone audible; its level acting */
    {
        int ok = 1;
        for (k = 0; k < 4u; k++) {
            double on = lane_rms(k, 127), pk1 = lane_pk, off = lane_rms(k, 0), half = lane_rms(k, 64);
            printf("drumf:   lane %u: rms %6.0f (peak %5.0f) at 127, %6.0f at 64, %4.0f at 0\n", k, on, pk1, half, off);
            ok &= on > 150.0 && off < 2.0 && half < on * 0.75 && half > on * 0.25;
        }
        dcheck(ok, "KICK SNARE HAT PERC each heard alone, its level (A B C D) acting");
    }
    /* TUNE DECAY SWEEP move a lane; HUMAN, ACCENT, COLOR, GLITCH, FILL move the kit */
    {
        static const struct { uint8_t lane, id; int16_t v; } MV[] = {{0, P_LN1, 12}, {0, P_LN2, 20}, {0, P_LN3, 120},
            {1, P_LN4, -12}, {1, P_LN5, 127}, {1, P_LN6, 0}, {2, P_ARATE, 12}, {2, P_AOCT, 120}, {2, P_AGATE, 127},
            {3, P_ASWING, -12}, {3, P_APROB, 20}, {3, P_AORDER, 127}};
        int ok = 1;
        for (k = 0; k < NELEM(MV); k++) {
            int32_t p1, p2; double a1, a2; uint32_t j;
            setup(ENGI_DRUMF, 0);
            for (j = 0; j < 4u; j++) TSEL->p[P_E2 + j] = (int16_t)(j == MV[k].lane ? 127 : 0);
            math_poll(); frame();
            play(2000, &p1, &a1, 1);
            int16_t x1 = pcm[FS / 2u + 77u];
            uint32_t h1 = 0; for (j = 0; j < FS * 2u; j++) h1 = h1 * 31u + (uint16_t)pcm[j];
            setup(ENGI_DRUMF, 0);
            for (j = 0; j < 4u; j++) TSEL->p[P_E2 + j] = (int16_t)(j == MV[k].lane ? 127 : 0);
            TSEL->p[MV[k].id] = MV[k].v;
            math_poll(); frame();
            play(2000, &p2, &a2, 1);
            uint32_t h2 = 0; for (j = 0; j < FS * 2u; j++) h2 = h2 * 31u + (uint16_t)pcm[j];
            (void)x1;
            ok &= h1 != h2 && a2 > 50.0 && p2 < 32767;
        }
        dcheck(ok, "each lane's TUNE DECAY SWEEP change its sound (none silent, none clipping)");
        ok = 1;
        static const uint8_t KN[4] = {P_AHOLD, P_KEY, 0, P_FRNG};
        for (k = 0; k < 5u; k++) {
            double a1; int32_t p1; uint32_t j, h1 = 0, h2 = 0;
            setup(ENGI_DRUMF, 0);
            play(2000, &p1, &a1, 1);
            for (j = 0; j < FS * 2u; j++) h1 = h1 * 31u + (uint16_t)pcm[j];
            setup(ENGI_DRUMF, 0);
            if (k == 2u) fp_kp[0][5] = 90;                 /* COLOR (MOTION's, FUNC's) */
            else if (k < 4u) TSEL->p[KN[k]] = 110;
            else fp_kp[0][FK_BTONE] = 60;                 /* ACCENT */
            play(2000, &p1, &a1, 1);
            for (j = 0; j < FS * 2u; j++) h2 = h2 * 31u + (uint16_t)pcm[j];
            ok &= h1 != h2 && a1 > 50.0 && p1 < 32767;
        }
        dcheck(ok, "GLITCH HUMAN COLOR FILL ACCENT each change the kit");
    }
    /* (v1.3b1) FUNC KEYS' events on its steps (cnm: funcplay.c ft_put): a ratchet, MUTE; its sounds follow its time */
    {
        static const uint32_t EV[2] = {3u << 16, FE_MUTE};   /* x4, MUTE */
        double q, s[2];
        for (k = 0; k < 3u; k++) {
            uint32_t j;
            setup(ENGI_DRUMF, 0);                       /* HOUSE, its SNARE alone (beats 2 and 4) */
            for (j = 0; j < 4u; j++) TSEL->p[P_E2 + j] = (int16_t)(j == 1u ? 127 : 0);
            for (j = 0; j < 16u; j++) ft_put(TSEL, &TSEL->step[j], k ? EV[k - 1u] : 0u);
            math_poll(); frame();
            play(2000, &pk, k ? &s[k - 1u] : &q, 0);
        }
        printf("drumf:   snare lane: rms %.0f as written, %.0f x4, %.0f MUTE\n", q, s[0], s[1]);
        dcheck(fabs(s[0] - q) > q * 0.1 && s[1] < q * 0.1 && q > 100.0, "the keys' events on its steps: a ratchet, MUTE (its sounds follow its time)");
    }
    drumf_v13();
    /* CPU: one FUNC voice. Each recipe's 3 s of the mix (the part alone, no sends), the host's time, the least of five
     * taken in turn with FUNC's (the host's noise out of both alike), DRUM-F's heaviest against FUNC's heaviest. (Under
     * callgrind, v1.2b2: FUNC's heaviest 139 M instructions over the mix's own, DRUM-F's (TRAP) 137 M) */
    {
        static double tf[32], td[32];
        double fmax = 0, dmax = 0, t;
        uint32_t fw = 0, dw = 0, j;
        for (j = 0; j < 5u; j++)
            for (k = 0; k < ENG_FUNC.npresets + ENG_DRUMF.npresets && k < 64u; k++) {
                uint32_t d = k >= ENG_FUNC.npresets, pi = d ? k - ENG_FUNC.npresets : k;
                double *m = d ? &td[pi % 32u] : &tf[pi % 32u];
                setup(d ? ENGI_DRUMF : ENGI_FUNC, pi);
                t = play(3000, &pk, &r, 0);
                if (!j || t < *m) *m = t;
            }
        for (k = 0; k < ENG_FUNC.npresets; k++) if (tf[k] > fmax) { fmax = tf[k]; fw = k; }
        for (k = 0; k < ENG_DRUMF.npresets; k++) if (td[k] > dmax) { dmax = td[k]; dw = k; }
        printf("drumf:   3 s of the mix: FUNC's heaviest (%s) %.1f ms, DRUM-F's heaviest (%s) %.1f ms (%.0f %%)\n",
               ENG_FUNC.presets[fw].name, fmax / 1e6, ENG_DRUMF.presets[dw].name, dmax / 1e6, dmax * 100.0 / fmax);
        dcheck(dmax <= fmax * 1.10, "DRUM-F's heaviest recipe costs no more than FUNC's heaviest (one voice each; 10 % the host's noise)");
    }
    /* a project of it: back as it was (engine 19, its lanes, ACCENT); a project of before: as before */
    {
        int ok;
        setup(ENGI_DRUMF, 9);
        TSEL->p[P_LN2] = 33; TSEL->p[P_AGATE] = -7; TSEL->p[P_AHOLD] = 70; fp_kp[0][FK_BTONE] = -20;
        project_capture(&a);
        ok = proj_pack(&stored, &a) && proj_import(&b, stored.raw, sizeof stored.raw) && b.t[0].engine == ENGI_DRUMF &&
             b.t[0].p[P_LN2] == 33 && b.t[0].p[P_AGATE] == -7 && b.t[0].p[P_AHOLD] == 70 && (b.fpx[0] & 128u);
        ui_power_on();
        ok = ok && !project_restore_runtime(&b) && trk[0].eng_req == ENGI_DRUMF && trk[0].p[P_LN2] == 33 &&
             fp_kp[0][FK_BTONE] == -20 && trk[0].p[P_E7] == 10;
        dcheck(ok, "a project of DRUM-F back as it was: engine 19, its lanes, FEEL, ACCENT");
    }
    {
        /* (an older project: DRUM-X's formula lanes' blocks with something in them, as JIANT BYTE of before wrote:
         * 'D' 'F' its forms, 'D' 'Q' its modifiers, 'D' 'U' a text; they are skipped, the rest as stored) */
        uint8_t *raw = stored.raw, tmp[sizeof stored.raw];
        uint32_t i, j, n = 0, sum, du = 0, df = 0, dq = 0;
        int ok;
        setup(ENGI_DRUM, 3);
        trk[1].eng_req = ENGI_FUNC; trk[1].p[P_E1] = RW_FUNC;
        project_capture(&a);
        assert(proj_pack(&stored, &a));
        for (i = 68u; i + 12u < PROJ_STORE_SIZE - 4u; i++) {
            if (!df && raw[i] == 'D' && raw[i + 1u] == 'F' && raw[i + 10u] == 'D' && raw[i + 11u] == 'W') df = i;
            if (!dq && raw[i] == 'D' && raw[i + 1u] == 'Q' && raw[i + 26u] == 'D' && raw[i + 27u] == 'U') dq = i;
            if (!du && raw[i] == 'D' && raw[i + 1u] == 'U' && !raw[i + 2u] && raw[i + 10u] == 'V' && raw[i + 11u] == 'L') du = i;
        }
        ok = df && dq && du;
        if (ok) {
            for (i = 0; i < 8u; i++) raw[df + 2u + i] = (uint8_t)(i + 1u);
            for (i = 0; i < 24u; i++) raw[dq + 2u + i] = (uint8_t)(i * 3u);
            for (i = 0; i < sizeof tmp; i++) tmp[i] = raw[i];
            n = du + 2u;                                   /* 'D' 'U': lane 0 "sin(w)", the rest empty */
            raw[n++] = 6u; for (j = 0; j < 6u; j++) raw[n++] = (uint8_t)"sin(w)"[j];
            for (i = du + 3u; n < PROJC_PFX_OFF; ) raw[n++] = tmp[i++];   /* (the blocks' room: the tail after it in place) */
            for (i = PROJC_PFX_OFF - 6u; i < PROJC_PFX_OFF; i++) ok &= !tmp[i];   /* (room left for 6 more) */
            sum = proj_hash(raw, PROJ_STORE_SIZE - 4u); memcpy(raw + PROJ_STORE_SIZE - 4u, &sum, 4);
            ok = ok && proj_import(&b, raw, sizeof stored.raw) && b.t[0].engine == ENGI_DRUM && b.t[1].engine == ENGI_FUNC &&
                 !memcmp(a.dx, b.dx, sizeof a.dx) && !memcmp(a.dx_snd, b.dx_snd, sizeof a.dx_snd) &&
                 !memcmp(a.t[0].p, b.t[0].p, sizeof a.t[0].p) && !memcmp(a.t[0].step, b.t[0].step, sizeof a.t[0].step) &&
                 !memcmp(a.voice_limit, b.voice_limit, sizeof a.voice_limit) && !memcmp(a.clay, b.clay, sizeof a.clay);
        }
        dcheck(ok, "a project of before (DRUM-X formula lanes' blocks filled) loads as stored, the blocks skipped");
    }
    printf("drumf: %s\n", bad ? "FAIL" : "all ok");
    return bad != 0;
}
