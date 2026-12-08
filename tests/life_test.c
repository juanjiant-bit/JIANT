// Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant). All rights reserved.
/* (V10.7.62) LIFE (mod.c life_block, HOME > LIFE): all 0 runs nothing (no route, no follower asked); each knob moves the
 * tracks by the others' sound, audibly (PUMP ducks, FILTER and TIMBRE change the sound, FX sends more to the buses); a
 * project keeps it ('L' 'F') and one without it writes no block. Built and run by CI (voice-user-check.yml) */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"

#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

static double bright, side;                     /* the last render's: its slope's energy, its L - R's (over its own) */
static double rms_song(uint32_t blocks, double *diff, const int32_t *ref)
{
    static int32_t o[2 * CTL];
    double e = 0, d = 0, sd = 0, pl = 0;
    uint32_t b, i;
    (void)diff; (void)ref;
    for (b = 0; b < blocks; b++) {
        mix_block(o, CTL);
        for (i = 0; i < CTL; i++) {
            double l = o[2u * i], r = o[2u * i + 1u];
            e += l * l + r * r;
            d += (l - pl) * (l - pl);
            sd += (l - r) * (l - r);
            pl = l;
        }
    }
    bright = e > 0 ? d / e : 0;
    side = e > 0 ? sd / e : 0;
    return e;
}
static int32_t o_sil[2 * CTL];
static void duet(void)                          /* T2 and T3 a held note each, the others silent */
{
    uint32_t k;
    ui_power_on();
    for (k = 0; k < NTRK; k++) if (k != 1u && k != 2u) trk[k].p[P_MUTE] = 1;
    song.master_q12 = 2048;
    for (k = 0; k < 3000u; k++) mix_block(o_sil, CTL);   /* (the buses' tails out, the same seed: each run alike) */
    rng_state = 0x1234567u;
    trk_note_on(&trk[1], 36, 120);
    trk_note_on(&trk[2], 48, 100);
}
static void kit_duet(void)                      /* T1 a kit (a kick each 1/4 s), T3 a held note, the others silent */
{
    uint32_t k;
    ui_power_on();
    set_engine_of(&trk[0], ENGI_DRUM); trk[0].engine = trk[0].eng_req;
    for (k = 0; k < NTRK; k++) if (k != 0u && k != 2u) trk[k].p[P_MUTE] = 1;
    song.master_q12 = 2048;
    for (k = 0; k < 3000u; k++) mix_block(o_sil, CTL);
    rng_state = 0x1234567u;
    trk_note_on(&trk[2], 48, 100);
}
static double kick_song(uint32_t blocks, double *kit)   /* T3's follower summed (T1's in *kit) */
{
    static int32_t o[2 * CTL];
    double e = 0, k = 0;
    uint32_t b;
    for (b = 0; b < blocks; b++) {
        if (b % 375u == 0u) trk_note_on(&trk[0], 36, 127);
        if (b % 375u == 40u) trk_note_off(&trk[0], 36);
        mix_block(o, CTL);
        e += track_env[2];
        k += track_env[0];
    }
    *kit = k;
    return e;
}
static double kit_energy(int g)                  /* (V10.7.63) a kick on a kit alone at GAIN g */
{
    static int32_t o[2 * CTL];
    double e = 0;
    uint32_t b, j;
    ui_power_on();
    set_engine_of(&trk[0], ENGI_DRUM); trk[0].engine = trk[0].eng_req;
    for (b = 1; b < NTRK; b++) trk[b].p[P_MUTE] = 1;
    dx_gain = (int16_t)g; frames(64); song.master_q12 = 2048;
    for (b = 0; b < 3000u; b++) mix_block(o, CTL);     /* (V10.8.91: the buses' tails out, FX 100's long space before) */
    trk_note_on(&trk[0], 36, 100);
    for (b = 0; b < 600u; b++) {
        mix_block(o, CTL);
        for (j = 0; j < 2u * CTL; j++) e += (double)o[j] * o[j];
    }
    return e;
}
/* (V10.8.90) LIFE 2: GEN's groove (TECHNO, seed 3; V10.8.93: GEN2 rewrote it, seed 37 is now another groove), four tracks (5 and 6 muted), LIFE's knobs f t s x; its render's FNV
 * hash over n blocks from PLAY; each block cb (if any) after it */
static int32_t l2_off[MD_MASTER_END - MD_CLIP];         /* (life_block's: macro_master's offsets) */
static uint32_t l2_bar;                                 /* (the groove's bar in blocks, at the tempo GEN gave it) */
static void l2_groove(int f, int t, int s, int x)
{
    uint32_t k;
    ui_power_on(); go_home(); frames(4);
    ui_rec_prefs |= PREF_SIX >> 8; rp_apply();
    song.master_q12 = 4096;
    gp.genre = 4; gp.seed = 3; gp.energy = 60; gp.form = 0;
    for (k = 0; k < GP_N; k++) gp.amt[k] = 60;
    gp.complex = 50; gp.swing = GA_AUTO; gp.human = 30;
    gen_go();
    l2_bar = 4u * FS * 60u / (uint32_t)song.g[G_BPM] / CTL;
    for (k = 4; k < NTRK; k++) trk[k].p[P_MUTE] = 1;
    life_block(l2_off);                                 /* (off first: the next block on again, no memory of before) */
    life_v[0] = (int16_t)f; life_v[1] = (int16_t)t; life_v[2] = (int16_t)s; life_v[3] = (int16_t)x;
    rng_state = 0x1234567u; mod_seed = 0x2545F491u;
}
static uint64_t l2_play(uint32_t n, void (*cb)(uint32_t))
{
    static int32_t o[2 * CTL];
    uint64_t h = 1469598103934665603ull;
    uint32_t b, i;
    seq_start(); song.playing = 1;
    for (b = 0; b < n; b++) {
        mix_block(o, CTL);
        for (i = 0; i < 2u * CTL; i++) h = (h ^ (uint32_t)o[i]) * 1099511628211ull;
        if (cb) cb(b);
    }
    seq_stop(); song.playing = 0;
    return h;
}
#define L2_BAR l2_bar                                   /* (V10.8.93: GEN2's seed 37 is 124 BPM, no longer 121: read) */
static int32_t l2_lo, l2_hi, l2_min, l2_max;
static uint32_t l2_n;
static uint8_t l2_ring[64][NTRK];
static uint32_t l2_at[64];
static double l2_bx[40];
static void l2_reach(uint32_t b)                       /* T1 (a kit: its CUTOFF) as LIFE leaves it in a part's block */
{
    track_t *t = &trk[0];
    const param_desc_t *pd = mod_track_desc(t, P_FCUT);
    (void)b;
    if (mod_begin(t)) {
        l2_lo = t->p[P_FCUT] < l2_lo ? t->p[P_FCUT] : l2_lo;
        l2_hi = t->p[P_FCUT] > l2_hi ? t->p[P_FCUT] : l2_hi;
        mod_end(t);
    }
    l2_min = pd->min; l2_max = pd->max;
}
static void l2_rings(uint32_t b)                       /* each change of the ring: the block, the ring */
{
    if (l2_n < 64u && (!l2_n || memcmp(l2_ring[l2_n - 1u], lf.pv, NTRK))) {
        memcpy(l2_ring[l2_n], lf.pv, NTRK);
        l2_at[l2_n++] = clk_n;
    }
    (void)b;
}
static void l2_bars(uint32_t b)                        /* T3's LIFE source summed by bar */
{
    if (b / L2_BAR < 40u) l2_bx[b / L2_BAR] += life_x[2] < 0 ? -life_x[2] : life_x[2];
}
/* each test of LIFE 2 from the state at the program's start (a child of its own: none of it left for the others) */
static uint64_t *l2_h;
static int life2(void)
{
    int bad = 0, ok;
    static const uint64_t L0 = 0x03b5b45ac34ba3c9ull;   /* (GEN3's groove, recorded again: this tree with 6115d1a9's gen.c, gen_tables.c and gen_loop.c renders fda0aebca55b162f; V10.8.89's render of this groove, LIFE off, cc -O1; GEN2's groove:
                                                         * V10.8.92's mix with GEN2 renders the same, its old groove the old) */
    uint32_t i, k, mid = 0;
    double first, later;
    for (k = 0; k < 2u; k++) {                          /* (two children of one state: off, and on a block then off) */
        pid_t pid = (fflush(stdout), fork());
        if (pid) { int st = 0; waitpid(pid, &st, 0); continue; }
        l2_groove(k ? 100 : 0, k ? 100 : 0, k ? 100 : 0, k ? 100 : 0);
        if (k) {
            life_block(l2_off);
            life_v[0] = life_v[1] = life_v[2] = life_v[3] = 0;
        }
        l2_h[k] = l2_play(4u * L2_BAR, 0);
        l2_h[2 + k] = life_on;
        _exit(0);
    }
    printf("  LIFE 0 groove hash %016llx\n", (unsigned long long)l2_h[0]);
    bad += check("LIFE 2: all 0 the groove bit for bit as V10.8.89's, also after it ran", l2_h[0] == l2_h[1] &&
                 l2_h[0] == L0 && !l2_h[2] && !l2_h[3]);
    for (k = 0; k < 2u; k++) {                          /* FILTER 60 (as before: within the range) and 100 (both ends) */
        l2_groove(k ? 100 : 60, 0, 0, 0);
        l2_lo = 1 << 20; l2_hi = -(1 << 20);
        l2_play(8u * L2_BAR, l2_reach);
        printf("  FILTER %d: T1's CUTOFF %d..%d of %d..%d\n", k ? 100 : 60, l2_lo, l2_hi, l2_min, l2_max);
        if (k)
            bad += check("LIFE 2: FILTER 100 drives the filter fully closed and fully open", l2_lo == l2_min && l2_hi == l2_max);
        else
            mid = (uint32_t)(l2_hi - l2_lo);
    }
    bad += check("LIFE 2: FILTER 60 moves it, less than the whole range", mid > 0u && mid < (uint32_t)(l2_max - l2_min));
    l2_groove(50, 0, 0, 0);                             /* (the memory: the same bars, the source grows over them) */
    memset(l2_bx, 0, sizeof l2_bx);
    l2_play(4u * L2_BAR, l2_bars);
    first = l2_bx[0]; later = l2_bx[3];
    printf("  FILTER 50: T3's source bar 1 %.0f, bar 4 %.0f (x%.2f)\n", first / L2_BAR, later / L2_BAR, later / first);
    bad += check("LIFE 2: the memory: bar 4 moves the tracks more than bar 1 (the same pattern)", later > first * 1.15);
    for (k = 0; k < 2u; k++) {                          /* (the ring: twice the same) */
        static uint8_t r0[64][NTRK];
        static uint32_t a0[64], n0;
        if (k) { memcpy(r0, l2_ring, sizeof r0); memcpy(a0, l2_at, sizeof a0); n0 = l2_n; }
        l2_groove(50, 0, 50, 0);
        l2_n = 0;
        l2_play(17u * L2_BAR, l2_rings);
        if (k) {
            ok = n0 == l2_n && !memcmp(r0, l2_ring, sizeof r0) && !memcmp(a0, l2_at, n0 * sizeof *a0);
            bad += check("LIFE 2: the ring's changes the same on every play (its order from the bar count)", ok);
        }
    }
    for (i = 0; i < l2_n; i++)
        printf("  ring at 1/16 %3u: %u %u %u %u\n", l2_at[i], l2_ring[i][0], l2_ring[i][1], l2_ring[i][2], l2_ring[i][3]);
    ok = l2_n >= 3u && l2_ring[0][0] == 3u && l2_ring[0][1] == 0u && l2_ring[0][2] == 1u && l2_ring[0][3] == 2u;
    for (i = 1; i < l2_n; i++) ok &= (l2_at[i] & 63u) == 0u;
    bad += check("LIFE 2: the ring the tracks' own for 4 bars, then a new one only on a 4-bar line", ok);
    {   /* (stopped: free, on the tempo) */
        static int32_t o[2 * CTL];
        uint8_t r[NTRK];
        uint32_t c = 0;
        l2_groove(50, 0, 0, 0);
        for (i = 0; i < 2u; i++) mix_block(o, CTL);
        memcpy(r, lf.pv, NTRK);
        for (i = 0; i < 20u * L2_BAR && !c; i++) { mix_block(o, CTL); c = memcmp(r, lf.pv, NTRK) != 0; }
        printf("  stopped: the ring changed after %.1f bars\n", (double)i / L2_BAR);
        bad += check("LIFE 2: stopped, the ring changes on its own (4 bars on the tempo)", c && i > 3u * L2_BAR);
    }
    return bad;
}
/* (V10.8.91, the owner: "fx ... mas dinamico, cortar colas, activar reverb en un golpe, tener mas espacio, estirar
 * secuencias de sends") LIFE's FX: the same groove, FX alone (or with FILTER 50: FX 0 as V10.8.90's) */
static uint32_t l3_up, l3_full, l3_back, l3_pcg, l3_shut, l3_open, l3_odd[64], l3_four[64], l3_chg[64];
static int32_t l3_rev[NTRK], l3_wmax, l3_wshut, l3_jcut, l3_jall, l3_last, l3_spmax, l3_szmax, l3_fbmax;
static uint8_t l3_cls[NTRK];
static void l3_watch(uint32_t b)                       /* each block: the sends, the throws, the cut, the slots */
{
    uint32_t i, k, e = clk_n >> 6;
    int32_t d;
    (void)b;
    for (k = 0; k < 4u; k++) {
        track_t *t = &trk[k];
        uint32_t c = (lf.tk[k] >> 2) & 3u;
        if (mod_begin(t)) {
            int32_t r = t->p[P_REV];
            l3_rev[k] = r > l3_rev[k] ? r : l3_rev[k];   /* (its top) */
            mod_end(t);
        }
        if (c != l3_cls[k] && e < 64u) {               /* (a slot's class changed: on a 1/16 off the beat, or on beats) */
            l3_chg[e]++;
            l3_odd[e] += (clk_n & 3u) != 0u && k == 0u;
            l3_four[e] += (clk_n & 3u) == 0u && k == 0u;
        }
        l3_cls[k] = (uint8_t)c;
        l3_full += lf.tg[k] == 255u && !((l3_up >> k) & 1u);   /* (a throw at its top, and back down) */
        l3_back += lf.tg[k] == 0u && ((l3_up >> k) & 1u);
        l3_up = lf.tg[k] == 255u ? l3_up | 1u << k : lf.tg[k] ? l3_up : l3_up & ~(1u << k);
    }
    for (i = 0; i < CTL; i++) {                        /* the return: its peak, shut; its steps (ramping or not) */
        int32_t w = fx_wet[i] < 0 ? -fx_wet[i] : fx_wet[i];
        d = fx_wet[i] - l3_last;
        d = d < 0 ? -d : d;
        l3_last = fx_wet[i];
        if (lf.cg == 255u && l3_pcg == 255u)
            l3_wshut = w > l3_wshut ? w : l3_wshut;
        else
            l3_wmax = w > l3_wmax ? w : l3_wmax;
        if (lf.cg != 0u && lf.cg != 255u)
            l3_jcut = d > l3_jcut ? d : l3_jcut;
        else
            l3_jall = d > l3_jall ? d : l3_jall;
    }
    l3_pcg = lf.cg;
    l3_shut += lf.cg == 255u;
    l3_open += lf.cg == 0u;
    l3_spmax = lf.sp > l3_spmax ? lf.sp : l3_spmax;
    l3_szmax = GFX(GF_RSIZE) > l3_szmax ? GFX(GF_RSIZE) : l3_szmax;
    l3_fbmax = GFX(GF_DFDBK) > l3_fbmax ? GFX(GF_DFDBK) : l3_fbmax;
}
static void l3_zero(void)
{
    l3_up = l3_full = l3_back = l3_pcg = l3_shut = l3_open = 0;
    l3_wmax = l3_wshut = l3_jcut = l3_jall = l3_last = l3_spmax = l3_szmax = l3_fbmax = 0;
    memset(l3_odd, 0, sizeof l3_odd); memset(l3_four, 0, sizeof l3_four); memset(l3_chg, 0, sizeof l3_chg);
    memset(l3_rev, 0, sizeof l3_rev); memset(l3_cls, 0, sizeof l3_cls);
}
static int life3(void)
{
    int bad = 0, ok;
    static const uint64_t F50 = 0x62eb9efef1d1792aull;  /* (GEN3's groove, recorded again: with 6115d1a9's generator a58deaa445b5c6f4; V10.8.90's render of this groove, FILTER 50 FX 0, cc -O1; GEN2's
                                                         * groove, recorded as L0) */
    uint32_t th[3], k, e, st = 0, fo = 0;
    uint64_t h[2];
    l2_groove(50, 0, 0, 0);
    h[0] = l2_play(4u * L2_BAR, 0);
    printf("  FILTER 50 FX 0 groove hash %016llx\n", (unsigned long long)h[0]);
    bad += check("LIFE FX: 0 the groove bit for bit as V10.8.90's (LIFE on, FILTER 50)", h[0] == F50);
    for (k = 0; k < 3u; k++) {                          /* FX 25 50 100: the throws grow */
        static const int X[3] = {25, 50, 100};
        l2_groove(0, 0, 0, X[k]);
        l3_zero();
        l2_play(16u * L2_BAR, l3_watch);
        th[k] = l3_full;
        printf("  FX %3d: %3u throws (%u back down), T1..T4's REV send up to %d %d %d %d; cut %u blocks of %u; space %d, "
               "SIZE <= %d, FEEDBK <= %d\n", X[k], l3_full, l3_back, l3_rev[0], l3_rev[1], l3_rev[2], l3_rev[3], l3_shut,
               l3_shut + l3_open, l3_spmax, l3_szmax, l3_fbmax);
        if (k == 2u) {
            printf("  FX 100: the return's peak %d open, %d shut; its biggest step %d cutting, %d else\n", l3_wmax, l3_wshut,
                   l3_jcut, l3_jall);
            bad += check("LIFE FX 100: the cut shuts the return (under 1/200 of its peak) and it opens again",
                         l3_shut > 0u && l3_wshut * 200 < l3_wmax && l3_open > l3_shut);
            bad += check("LIFE FX 100: no click: the return's steps while the cut ramps no bigger than the music's",
                         l3_jcut <= l3_jall);
            bad += check("LIFE FX 100: the space opens (SIZE up to 118, FEEDBK up to 90, never a runaway)",
                         l3_spmax > 60000 && l3_szmax <= 118 && l3_fbmax <= 90 && l3_fbmax > 80);
            for (e = 0; e < 4u; e++) {                  /* (T1's slots: some 4 bars on 1/16s, some on 1/4s only) */
                printf("  4 bars %u: T1's slot changes off the beat %u, on it %u\n", e, l3_odd[e], l3_four[e]);
                st += l3_odd[e] > 0u;
                fo += !l3_odd[e] && l3_four[e] > 2u;
            }
            bad += check("LIFE FX 100: the send sequence stretches (1/16 slots in some 4 bars, 1/4 in others)", st && fo);
        }
    }
    ok = th[0] > 0u && th[0] < th[1] && th[1] < th[2] && l3_back + 2u >= l3_full;
    bad += check("LIFE FX: throws at 25, more at 50, many at 100, each back down", ok);
    for (k = 0; k < 2u; k++) {                          /* (each a child of this state: the buses' tails the same) */
        pid_t pid = (fflush(stdout), fork());
        if (pid) { int w = 0; waitpid(pid, &w, 0); h[k] = l2_h[0]; continue; }
        l2_groove(0, 0, 0, 100);
        l2_h[0] = l2_play(8u * L2_BAR, 0);
        _exit(0);
    }
    bad += check("LIFE FX 100: the same song plays the same (its throws, cuts and sequences from the song)", h[0] == h[1]);
    return bad;
}
int main(void)
{
    int bad = 0, ok, q;
    double e0, e1;
    static const char *const NM[4] = {"FILTER", "TIMBRE", "STEREO", "FX"};
    ok = !life_on && !life_v[0] && !life_v[1] && !life_v[2] && !life_v[3];
    bad += check("LIFE: off at power-on (nothing runs)", ok);
    {   /* (V10.8.90, the owner: "la modulacion cruzada en 100 sea extrema", evolving) LIFE 2, in a child of its own */
        pid_t pid;
        int st = 0;
        l2_h = mmap(0, 4u * sizeof *l2_h, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
        pid = (fflush(stdout), fork());
        if (!pid) { int r = life2(); fflush(stdout); _exit(r); }
        waitpid(pid, &st, 0);
        bad += WIFEXITED(st) ? WEXITSTATUS(st) : 1;
    }
    {   /* (V10.8.91) LIFE's FX, in a child of its own */
        pid_t pid;
        int st = 0;
        pid = (fflush(stdout), fork());
        if (!pid) { int r = life3(); fflush(stdout); _exit(r); }
        waitpid(pid, &st, 0);
        bad += WIFEXITED(st) ? WEXITSTATUS(st) : 1;
    }
    {   /* (the yardstick: the voices' free phases move a render a few %: four runs, their spread) */
        double ea, br0 = 0, sd0 = 0, lo = 1e30, hi = 0;
        e0 = 0;
        for (q = 0; q < 4; q++) {
            duet();
            ea = rms_song(600, 0, 0);
            e0 += ea / 4.0; br0 += bright / 4.0; sd0 += side / 4.0;
            lo = ea < lo ? ea : lo; hi = ea > hi ? ea : hi;
        }
        printf("  off: energy %.1f%% run to run, slope %.4f, side %.4f\n", 100.0 * (hi - lo) / e0, br0, sd0);
        bad += check("LIFE: off, no follower asked for it", !life_on && !(track_follow_mask & 6u));
        for (q = 0; q < 4; q++) {
            char what[120];
            double r;
            {
                double br1 = 0, sd1 = 0, ex;
                int u;
                e1 = 0;
                for (u = 0; u < 4; u++) {               /* (four runs, as the yardstick's) */
                    duet();
                    life_v[q] = 100;
                    ex = rms_song(600, 0, 0);
                    e1 += ex / 4.0; br1 += bright / 4.0; sd1 += side / 4.0;
                }
                r = q == 0 ? br1 / br0 : q >= 2 ? sd1 / sd0 : e1 / e0;   /* (V10.8.64: STEREO, the side too) */
            }   /* (FILTER: brighter; FX: wider; TIMBRE: its
                                                         * shape, the energy) */
            snprintf(what, sizeof what, "LIFE %s 100: the tracks move each other (%s x%.2f)", NM[q],
                     q == 0 ? "slope" : q >= 2 ? "side" : "energy", r);
            bad += check(what, life_on && fabs(r - 1.0) > 0.1);
            life_v[q] = 0;
        }
    }
    /* (V10.8.64) PUMP gone: STEREO (above, the side wider) */
    /* (V10.8.99) SCENE led by a track: gone with SCENE */
    {   /* (V10.7.63) the chord SETS (SCL > CHORD past POWER): each degree its colour, in the key (C major) */
        track_t *t = &trk[0];
        uint8_t o[KB_CH + 1];
        uint32_t n1, n2, n3;
        ui_power_on();
        set_engine_of(t, ENGI_ANALOG); t->engine = t->eng_req; t->p[P_VOICE] = V_POLY; t->p[P_SCALE] = 1; t->p[P_ROOT] = 0;
        t->p[P_CVOI] = 0; chord_nlast[0] = 0;
        t->p[P_CHRD] = CD_SET0;                         /* POP */
        n1 = chord_build(t, 60, o);
        ok = n1 == 4u && o[0] == 60 && o[1] == 64 && o[2] == 67 && o[3] == 74;   /* I: ADD9 */
        n2 = chord_build(t, 62, o);
        ok &= n2 == 4u && o[0] == 62 && o[1] == 65 && o[2] == 69 && o[3] == 72;  /* ii: 7TH */
        t->p[P_CHRD] = CD_SET0 + 1;                     /* JAZZ */
        n3 = chord_build(t, 67, o);
        ok &= n3 == 4u && o[0] == 67 && o[1] == 71 && o[2] == 77 && o[3] == 81;  /* V: 9TH (no fifth) */
        t->p[P_CHRD] = CD_SET0 + 4;                     /* QUART */
        ok &= chord_build(t, 64, o) == 3u && o[0] == 64 && o[1] == 69 && o[2] == 74;   /* iii: fourths */
        bad += check("CHORD SETS: POP I add9, ii 7th; JAZZ V 9th; QUART fourths, all in the key", ok);
        t->p[P_CHRD] = 0;
    }
    {   /* (V10.7.63) a kit's GAIN (KIT 2 KNOB 4): the kit louder (its DRIVE off the panel, still playing), kept with the
         * project ('K' 'G') */
        project_t p;
        double e0g, e1g;
        (void)kit_energy(0);                            /* (V10.8.64: the kit once first, as PUMP's kit test left it) */
        e0g = kit_energy(0); e1g = kit_energy(12);
        ok = e1g > e0g * 3.0;                           /* (+12 dB: x16 in power, the knee taking its top) */
        dx_gain = 7;
        project_capture(&p);
        ok &= p.dx_gain == 7u && !project_save(1);
        dx_gain = 0;
        project_load(1); frames(4);
        ok &= dx_gain == 7;
        if (!ok) printf("  gain: energy %g -> %g, loaded %d\n", e0g, e1g, dx_gain);
        bad += check("DRUM-X GAIN: +12 dB the kit louder; saved with the project and back", ok);
        dx_gain = 0;
    }
    {   /* (V10.7.64, the owner: GAIN in the engines, DIST the SENDS' only) a track's GAIN: louder on its level, kept
         * ('T' 'G'); the pages: FILTER TYPE CUT RES IMAGE, PLAY POLY GLIDE UNISON VEL, ANALOG's MORE its GAIN */
        project_t p;
        static int32_t o[2 * CTL];
        double e[2] = {0, 0};
        uint32_t b, j, r, fi = NPAGES, pi = NPAGES;
        for (r = 0; r < 2u; r++) {
            ui_power_on();
            for (b = 1; b < NTRK; b++) trk[b].p[P_MUTE] = 1;
            trk_gain[0] = (int16_t)(r ? 12 : 0); frames(64); song.master_q12 = 1024;
            trk_note_on(&trk[0], 60, 100);
            for (b = 0; b < 400u; b++) { mix_block(o, CTL); for (j = 0; j < 2u * CTL; j++) e[r] += (double)o[j] * o[j]; }
            trk_note_off(&trk[0], 60);
        }
        ok = e[1] > e[0] * 4.0;
        trk_gain[0] = 0; trk_gain[2] = 9;
        project_capture(&p);
        ok &= p.tgain[2] == 9u && !project_save(1);
        trk_gain[2] = 0;
        project_load(1); frames(4);
        ok &= trk_gain[2] == 9 && !trk_gain[0];
        trk_gain[2] = 0;
        for (j = 0; j < NPAGES; j++) {
            if (str_eq(PAGES[j].title, "FILTER") && PAGES[j].id[1] == P_FCUT) fi = j;
            if (str_eq(PAGES[j].title, "PLAY")) pi = j;
        }
        ok &= fi < NPAGES && PAGES[fi].id[3] == P_SIMG && pi < NPAGES && PAGES[pi].id[2] == P_DETUNE && PAGES[pi].id[3] == P_TVEL;
        if (!ok) printf("  track gain: energy %g -> %g; tg %u / %d %d; fi %u pi %u\n", e[0], e[1], p.tgain[2], trk_gain[2], trk_gain[0], fi, pi);
        bad += check("GAIN in the engines: a track +12 dB louder, saved and back; FILTER's IMAGE, PLAY's UNISON VEL", ok);
    }
    {   /* a project: LIFE off writes no block; on, 'L' 'F' kept and back after a load */
        uint32_t n0, n1;
        project_t p;
        ui_power_on();
        project_capture(&p);
        n0 = proj_packed_size(&p);
        life_v[0] = 40; life_v[2] = 77;
        project_capture(&p);
        n1 = proj_packed_size(&p);
        ok = n1 == n0 + 2u + sizeof p.lf && !project_save(1);
        if (!ok) printf("  sizes %u %u\n", n0, n1);
        life_v[0] = life_v[2] = 0;
        project_load(1); frames(4);
        ok &= life_v[0] == 40 && life_v[1] == 0 && life_v[2] == 77 && life_v[3] == 0;
        bad += check("LIFE: saved with the project and loaded back; off writes no block", ok);
    }
    printf(bad ? "life: %d FAILED\n" : "life: all ok\n", bad);
    return bad != 0;
}
