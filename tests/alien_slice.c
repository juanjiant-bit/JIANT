/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (v14d, the owner's "nothing sounds like its name") ALIEN's vertical slice on the host: three stations played by the
 * system's own engines (DRUM-W's kit with the SNARE layer, WAVE's factory tables, HIVE's strings) and ALIEN's choir,
 * through the parts' sends, the FX and the master as a project plays them. A listening prototype: the stations'
 * patterns are written here; inside the ALIEN part they would drive the same voices.
 *   cc -std=gnu99 -O2 -w -Ibuild/gen -Ifirmware/src -Itests tests/alien_slice.c -lm -o build/alien_slice
 *   build/alien_slice breakcore|ambient|choir SEC OUT.raw   (16-bit stereo 44.1 kHz) */
#define UI_TEST_NO_MAIN 1
#include <stdio.h>
static unsigned als_mute;
#define AL_MUTE als_mute
#include "ui_test.c"
#include <math.h>

static FILE *slf;
static double slclk;                                       /* samples rendered */
static void blocks(uint32_t n)
{
    int32_t o[CTL * 2];
    uint32_t i, k;
    for (k = 0; k < n; k++) {
        host_ticks += CTL * 24000000u / FS;
        if (!(k & 3u)) math_poll();
        mix_block(o, CTL);
        for (i = 0; i < 2u * CTL; i++) { int16_t s = (int16_t)clamp(o[i], -32768, 32767); fwrite(&s, 2, 1, slf); }
        slclk += CTL;
    }
}
/* (v14e) the cuts: the whole mix to silence (the references stop dead 5 .. 22 times a minute), the music going on */
static double cut_at[64], cut_len[64];
static uint32_t ncut;
static uint16_t mgain = 4096;
static void cut(double at, double len) { if (ncut < 64u) { cut_at[ncut] = at; cut_len[ncut] = len; ncut++; } }
static void until(double at)
{
    while (slclk + CTL <= at) {
        uint32_t k, c = 0;
        for (k = 0; k < ncut; k++) c |= slclk >= cut_at[k] * FS && slclk < (cut_at[k] + cut_len[k]) * FS;
        song.master_q12 = c ? 0 : mgain;
        blocks(1);
    }
}
static void part(uint32_t k, uint32_t e, uint32_t pi, int lvl, int rev, int dly, int cut)
{
    track_t *t = &trk[k];
    if (e == ENGI_DRUM) { host_drums(t); host_preset(t, ENGI_DRUM, pi); dx_kit_load(pi); } else host_preset(t, e, pi);
    t->p[P_MUTE] = 0; t->p[P_LEVEL] = (int16_t)lvl; t->p[P_REV] = (int16_t)rev; t->p[P_DLY] = (int16_t)dly;
    t->p[P_DIST] = 0; t->p[P_CHOR] = 0;
    if (cut >= 0) t->p[P_FCUT] = (int16_t)cut;
}
static void clean(void)
{
    uint32_t k;
    ui_power_on(); song.sel = 0;
    for (k = 0; k < NTRK; k++) { trk[k].p[P_MUTE] = 1; trk[k].p[P_REV] = trk[k].p[P_DLY] = trk[k].p[P_CHOR] = 0; }
    song.master_q12 = 4096; mgain = 4096; ncut = 0;
}
static void on(uint32_t k, int n, int v) { trk_note_on(&trk[k], n, v); }
static void off(uint32_t k, int n) { trk_note_off(&trk[k], n); }
static uint32_t k808;                                    /* (v14f breakcore: the 808 layer's part + 1) */
static uint32_t hh(uint32_t x) { x ^= x >> 16; x *= 0x7FEB352Du; x ^= x >> 15; x *= 0x846CA68Bu; return x ^ (x >> 16); }

/* ---- BREAKCORE: the amen break on DRUM-W's BREAKS kit (the SNARE layer on), chopped; an 808 under it, a pad over */
enum { K = 1, S = 2, G = 4, H = 8, O = 16, T = 32, R = 64 };   /* kick snare ghost hat open-hat tom rim */
static const uint8_t AMEN[32] = {K | H, H, K | H, H, S | H, H, H, S | G,  H, S | G, K | H, K, S | H, H, H, S | G,
                                 K | H, H, K | H, H, S | H, H, H, S | G,  H, S | G, K | H, H, G | H, S, O, S | G};
static void drum(uint32_t m, int pit, int vs)
{
    trk[0].pfx_pit = (int16_t)pit;
    if (m & K) { off(0, 36); on(0, 36, 118); if (k808) { off(k808 - 1u, 28); on(k808 - 1u, 28, 120); } }
    if (m & S) { off(0, 38); on(0, 38, clamp(112 + vs, 30, 127)); }
    if (m & G) { off(0, 38); on(0, 38, 46); }
    if (m & H) { off(0, 42); on(0, 42, 58 + (int)(hh((uint32_t)slclk) % 20u)); }
    if (m & O) { off(0, 46); on(0, 46, 70); }
    if (m & T) { off(0, 45); on(0, 45, 100); }
    if (m & R) { off(0, 37); on(0, 37, 80); }
}
static void breakcore(double sec)
{
    static const int ROOT[4] = {29, 25, 32, 27};         /* F Db Ab Eb (the 808's, an octave under the kit) */
    static const int PAD[4][4] = {{53, 56, 60, 65}, {49, 53, 56, 60}, {51, 56, 60, 63}, {51, 55, 58, 63}};
    const double bpm = 174, st = FS * 60.0 / bpm / 4.0;
    uint32_t s, total = (uint32_t)(sec * FS / st), u, pk = 99;
    clean();
    part(0, ENGI_DRUM, 8, 108, 8, 0, -1);                                      /* BREAKS (the SNARE layer the kit's: BODY 58 WIRES 66) */
    part(1, ENGI_WAVE, 11, 112, 0, 0, -1);               /* 808 BOOM */
    part(2, ENGI_WAVE, 14, 46, 70, 0, 52);               /* MORPH PAD, dark, in the room */
    part(3, ENGI_WAVE, 7, 52, 60, 40, 70);               /* FORMANT: the vocal chop */
    trk[1].p[P_VOICE] = V_LEGATO;
    for (s = 0; s < total; s++) {
        uint32_t bar = s / 16u, ph = s % 32u, unit = s / 32u, m = AMEN[ph], chopped = bar >= 10u && bar < 30u, pos = s % 128u;
        int pit = 0, vs = 0;
        until(s * st);
        if (bar < 2u) m = 0;                             /* the pad and the sub first */
        else if (bar >= 10u && bar < 12u) m = (ph % 8u == 0u) ? K : 0;   /* the breakdown: a kick, the chop over the pad */
        else if (chopped) {
            uint32_t sl = ph / 4u, hsh = hh(unit * 7919u + 3u), src = (hsh >> (sl * 3u)) & 7u;
            static const uint8_t PERM[8][8] = {{0, 1, 2, 3, 4, 5, 6, 7}, {0, 1, 0, 3, 4, 5, 4, 7}, {0, 2, 1, 3, 6, 5, 2, 7},
                                               {0, 1, 2, 2, 4, 1, 6, 6}, {4, 1, 2, 3, 0, 5, 6, 3}, {0, 0, 2, 3, 4, 4, 2, 7},
                                               {0, 3, 2, 1, 4, 7, 6, 5}, {0, 1, 6, 3, 4, 1, 2, 7}};
            m = AMEN[PERM[(hsh >> 24) & 7u][sl] * 4u + ph % 4u];
            if (pos >= 120u) {                           /* the phrase's end: a snare roll, 32nds, rising */
                m = S; vs = -60 + (int)(pos - 120u) * 9; pit = ((int)(pos - 120u) - 6) * 16;
            } else if ((src == 5u || src == 6u) && (ph % 4u) == 0u && (m & S)) { pit = -16 * 7; }   /* a pitched-down hit */
            if (src == 3u && ph % 8u == 4u) {           /* a stutter: the slice's first hit again in 32nds */
                drum(m, pit, vs); until(s * st + st / 2); drum(m & (K | S) ? m & (K | S) : S, pit, vs - 30); m = 0;
            }
        }
        if (m) drum(m, pit, vs);
        if (pos >= 120u && chopped) { until(s * st + st / 2); drum(S, pit + 8, vs + 4); }   /* (the roll's 32nds) */
        if (s % 32u == 0u) {                             /* every two bars: the 808 and the pad move */
            uint32_t c = (unit) % 4u, k;
            if (pk != 99u) { off(1, ROOT[pk]); for (k = 0; k < 4u; k++) off(2, PAD[pk][k]); }
            on(1, ROOT[c], 120);
            for (k = 0; k < 4u; k++) on(2, PAD[c][k], 70);
            pk = c;
        } else if (bar >= 2u && (s % 32u == 10u || s % 32u == 26u) && !(bar >= 10u && bar < 12u)) {
            off(1, ROOT[pk]); on(1, ROOT[pk] + (s % 32u == 26u ? 12 : 0), 110);   /* (the 808 re-struck with the kick) */
        }
        if (bar >= 10u && bar < 12u && (s % 8u == 3u || s % 16u == 14u)) {   /* the vocal chop: short formant stabs */
            int n = PAD[pk][(s / 8u) % 4u] + 12;
            on(3, n, 90); until(s * st + st * 0.8); off(3, n);
        }
    }
    until(total * st + FS);
}

/* ---- AMBIENT DRONE: HIVE's bowed cello and abyss under WAVE's sweep pad, low-passed, a long room; a distant formant */
static void ambient(double sec)
{
    static const int DR[3][2] = {{38, 45}, {36, 43}, {34, 41}}, PD[3][4] = {{50, 57, 60, 64}, {48, 55, 59, 62}, {46, 53, 57, 62}};
    uint32_t c, k, prev = 99;
    double at;
    clean();
    part(0, ENGI_HIVE, 4, 104, 70, 0, 90);               /* CHELO, bowed */
    part(1, ENGI_WAVE, 13, 100, 90, 0, 80);              /* SWEEP PAD */
    part(2, ENGI_HIVE, 8, 84, 90, 0, 70);                /* ABISMO */
    part(3, ENGI_WAVE, 7, 70, 110, 50, 72);              /* FORMANT, far */
    for (k = 0; k < NTRK; k++) trk[k].p[P_SUS] = 127;
    for (c = 0, at = 0; at < sec - 4.0; c++, at += 10.0) {
        uint32_t i = c % 3u;
        until(at * FS);
        if (prev != 99u) { off(0, DR[prev][0]); off(2, DR[prev][1] - 12); for (k = 0; k < 4u; k++) off(1, PD[prev][k]); }
        on(0, DR[i][0], 96); on(2, DR[i][1] - 12, 100);
        for (k = 0; k < 4u; k++) on(1, PD[i][k], 64);
        if (c % 2u == 1u) { until((at + 4.0) * FS); on(3, PD[i][2] + 12, 60); until((at + 6.5) * FS); off(3, PD[i][2] + 12); }
        prev = i;
    }
    until(sec * FS - 3.0 * FS);
    off(0, DR[prev][0]); off(2, DR[prev][1] - 12); for (k = 0; k < 4u; k++) off(1, PD[prev][k]);
    until(sec * FS);
}

/* ---- CHOIR: ALIEN's choir alone (every section a chorus, the choir on), over HIVE's tanpura, in the room */
static void choir(double sec, uint32_t dial)
{
    uint32_t k;
    clean();
    select_engine(ENGI_ALIEN); frame();
    trk[0].p[P_MUTE] = 0;
    trk[0].p[P_E0] = (int16_t)((int)dial - 128); trk[0].p[P_E1] = 30; trk[0].p[P_E3] = 120; trk[0].p[P_E7] = 100;
    trk[0].p[P_REV] = 70;
    math_poll(); blocks(8);
    for (k = 0; k < al_rt[0].g.nsec; k++) al_rt[0].g.form[k] = (uint8_t)((al_rt[0].g.form[k] & ~15u) | SE_CHORUS);
    al_rt[0].g.fl2 |= F2_CHOIR;
    als_mute = 1u | 2u | 4u | 8u;                         /* (the choir and the voice: S) */
    part(1, ENGI_HIVE, 7, 60, 60, 0, 50);                /* TANPURA, a drone under it */
    trk[1].p[P_SUS] = 127;
    on(1, 36 + (int)al_rt[0].g.root % 12, 80);
    if (getenv("SL_DBG")) { trk[1].p[P_MUTE] = 1; for (k = 0; k < 40u; k++) { until(slclk + FS); al_ch_t *c = &AL_CH(&al_rx(al_rt[0].rx ? al_rt[0].rx - 1u : 0u)); printf("t %u rx %u n %u env %d tenv %d inc %u sec %u lay %x\n", k, al_rt[0].rx, c->n, c->env, c->tenv, c->inc[0], al_rx(0).sec, al_rx(0).lay); } }
    until(sec * FS);
}

/* ======== v14e: the four stations rebuilt against the owner's references (alien_design/ref_analysis.md) ======== */
static void pan(uint32_t k, int p) { trk[k].p[P_PAN] = (int16_t)p; }
static void hit(uint32_t lane, int v) { static const uint8_t N[8] = {36, 38, 39, 42, 46, 45, 37, 56}; off(0, N[lane]); on(0, N[lane], clamp(v, 1, 127)); }
static void note(uint32_t k, int *held, int n, int v) { if (*held >= 0) off(k, *held); if (n >= 0) on(k, n, v); *held = n; }

/* (v14f) the kicks, as measured on the references (ref_analysis.md "Kicks"): DRUM-W's kick lane set per station;
 * breakcore's a punchy click over a deep 808 layer (WAVE 808 BOOM on part 5, E1, struck with it) */
static void kick_lane(int pitch, int pmod, int decay, int noise)
{
    dx_lane_t *L = &dx_kit[DV_KICK];
    L->a[DXP_PITCH] = L->b[DXP_PITCH] = (uint8_t)pitch; L->a[DXP_PMOD] = L->b[DXP_PMOD] = (uint8_t)pmod;
    L->a[DXP_DECAY] = L->b[DXP_DECAY] = (uint8_t)decay; L->a[DXP_NOISE] = L->b[DXP_NOISE] = (uint8_t)noise;
}
static int kclick[3] = {8, 0, 0}, kdrive[3] = {0, 80, 0};   /* (v14g: the KICK page's CLICK and DRIVE per station) */
static void kick_kd(uint32_t w) { uint8_t k[2]; k[0] = (uint8_t)(getenv("SL_V14F") ? 0 : kclick[w]); k[1] = (uint8_t)(getenv("SL_V14F") ? 0 : kdrive[w]); dw_kck_set(k); }
static void kick_breakcore(void) { kick_lane(12, 20, 70, 92); part(5, ENGI_WAVE, 11, 127, 0, 0, -1); k808 = 6; kick_kd(0); }
static void kick_gabber(void) { kick_lane(10, 127, getenv("SL_V14F") ? 66 : 92, getenv("SL_V14F") ? 127 : 0); trk[0].p[P_DIST] = getenv("SL_V14F") ? 60 : 30; kick_kd(1); }
static void kick_idm(void) { kick_lane(18, 30, 50, 110); kick_kd(2); }
static void sidechain(int depth, int rel, uint32_t keep)   /* (the firmware's DUCK: G_DUCK G_DREL; keep: parts left alone) */
{
    song.g[G_DUCK] = (int16_t)depth; song.g[G_DREL] = (int16_t)rel; duck_sk = (uint8_t)keep;
    memset(duck_dp, 0, sizeof duck_dp);
}
static void duck_parts(int rel, const int8_t *dp)        /* (v14g) each part's own depth (-1: none) */
{
    uint32_t k;
    if (getenv("SL_V14F")) return;
    song.g[G_DUCK] = 0; song.g[G_DREL] = (int16_t)rel; duck_sk = 0;
    for (k = 0; k < NTRK; k++) duck_dp[k] = (uint8_t)(dp[k] < 0 ? 0 : dp[k] + 1);
}

/* BREAKCORE: ~162 BPM, the amen and a half-time break on BREAKS (the SNARE layer), the sub carrying a moving line (an
 * octave's leaps, glides), a reese over it, sections of very different density, a stop at many phrase ends */
static void breakcore2(double sec)
{
    static const int BL[16] = {32, 44, 39, 27, 35, 47, 30, 42, 32, 37, 44, 25, 35, 30, 39, 34};   /* G# minor, half-bar notes */
    static const uint8_t HALF[16] = {K | H, 0, H, 0, H, 0, H, K, S | H, 0, H, 0, H, K, H, G};
    const double bpm = 162, st = FS * 60.0 / bpm / 4.0;
    uint32_t s, total = (uint32_t)(sec * FS / st);
    int hb = -1, hr = -1, hp[4] = {-1, -1, -1, -1};
    clean(); k808 = 0;
    mgain = 3400;
    part(0, ENGI_DRUM, 8, 127, 12, 0, -1); trk[0].p[P_DXIMG] = 100;
    dx_snd[DV_SNARE] = (uint8_t)(3u << 6 | 22u);
    part(1, ENGI_WAVE, 4, 98, 0, 0, 40); trk[1].p[P_VOICE] = V_LEGATO; trk[1].p[P_GLIDE] = 18;   /* SUB BASS */
    if (getenv("SL_V14E") == 0) { static const int8_t DP[6] = {-1, -1, 50, 50, 40, -1}; kick_breakcore(); sidechain(30, 10, 1u << 5); duck_parts(25, DP); }
    part(2, ENGI_WAVE, 8, 38, 0, 0, 50); trk[2].p[P_VOICE] = V_LEGATO; trk[2].p[P_CHOR] = 40;   /* REESE */
    part(3, ENGI_WAVE, 14, 36, 80, 0, 56); pan(3, -40); trk[3].p[P_CHOR] = 60;   /* MORPH PAD */
    part(4, ENGI_WAVE, 7, 50, 60, 40, 70); pan(4, 25);                  /* FORMANT chops */
    for (s = 0; s < 64u; s++) if (hh(s * 31u + 7u) % 100u < 55u) cut(((s + 1u) * 32u - (hh(s) & 1u ? 4u : 2u)) * st / FS, (hh(s) & 1u ? 4 : 2) * st / FS);
    for (s = 0; s < total; s++) {
        uint32_t bar = s / 16u, ph = s % 32u, sect = bar < 4u ? 0u : bar < 12u ? 1u : bar < 16u ? 2u : bar < 28u ? 3u : 4u, m = 0;
        int pit = 0, vs = 0;
        until(s * st);
        if (sect == 0u || sect == 4u) m = HALF[s % 16u];
        else if (sect == 1u) m = AMEN[ph];
        else if (sect == 2u) m = (s % 16u == 0u) ? K : 0;
        else {
            uint32_t sl = ph / 4u, hsh = hh((s / 32u) * 7919u + 3u);
            static const uint8_t PERM[4][8] = {{0, 1, 0, 3, 4, 5, 4, 7}, {0, 2, 1, 3, 6, 5, 2, 7}, {4, 1, 2, 3, 0, 5, 6, 3}, {0, 0, 2, 3, 4, 4, 2, 7}};
            m = AMEN[PERM[hsh & 3u][sl] * 4u + ph % 4u];
            if (s % 64u >= 56u) { m = S; vs = -50 + (int)(s % 64u - 56u) * 8; pit = ((int)(s % 64u) - 60) * 12; }
            else if (((hsh >> (sl * 2u)) & 3u) == 1u && (m & S)) pit = -16 * 5;
        }
        if (m) drum(m, pit, vs);
        if (sect == 3u && (s % 64u >= 56u || ((hh(s) & 15u) == 3u && (m & (K | S))))) { until(s * st + st / 2); drum(m ? m & (K | S | G) : S, pit, vs - 20); }
        if (s % 8u == 0u) {                               /* the sub's line, half a bar a note; the reese with it */
            int n = BL[(s / 8u) % 16u];
            note(1, &hb, sect == 2u ? -1 : n - 12 * (n > 40), 127);
            note(2, &hr, sect == 3u ? n + 12 : -1, 90);
        }
        if (s % 64u == 0u) {                              /* the pad: G#m, E, B, F# over four bars */
            static const int PC[4][4] = {{56, 59, 63, 68}, {52, 56, 59, 64}, {54, 59, 63, 66}, {54, 58, 61, 66}};
            uint32_t c = (s / 64u) % 4u, k;
            for (k = 0; k < 4u; k++) note(3, &hp[k], sect == 1u ? -1 : PC[c][k], 70);
        }
        if (sect == 2u && (s % 8u == 3u || s % 16u == 14u)) { int n = 68 + (int)(hh(s) % 3u) * 3; on(4, n, 92); until(s * st + st * 0.7); off(4, n); }
    }
    until(total * st + FS / 2);
}

/* GABBER: 180 BPM, a long distorted kick on every beat (INDUSTRIAL's kick, its decay long, the part's DIST high), the
 * open hat on the off-beats, a supersaw riff; the first 8 s low-passed (no low end), long stops */
static void gabber2(double sec)
{
    static const int RIFF[16] = {56, -1, 56, 59, -1, 56, 63, -1, 56, -1, 61, 59, -1, 56, 54, -1};
    const double bpm = 180, st = FS * 60.0 / bpm / 4.0;
    uint32_t s, total = (uint32_t)(sec * FS / st), l;
    int hr = -1;
    clean();
    mgain = 1500;
    if (getenv("SL_V14E")) { part(0, ENGI_DRUM, 4, 104, 6, 0, 20); trk[0].p[P_DIST] = 80; }
    else { static const int8_t DP[6] = {-1, 60, 40, -1, -1, -1}; part(0, ENGI_DRUM, 1, 116, 6, 0, 20); kick_gabber(); sidechain(40, 0, 0); duck_parts(15, DP); }
    part(2, ENGI_WAVE, 4, 127, 0, 0, -1);                /* SUB BASS under the kick */
    if (getenv("SL_V14E")) for (l = 0; l < 2u; l++) { dx_kit[DV_KICK].a[DXP_DECAY] = dx_kit[DV_KICK].b[DXP_DECAY] = 96; dx_kit[DV_KICK].a[DXP_PITCH] = dx_kit[DV_KICK].b[DXP_PITCH] = 6; }
    part(1, ENGI_WAVE, 17, 84, 30, 0, 127); trk[1].p[P_VOICE] = V_LEGATO; trk[1].p[P_DIST] = 60;   /* SUPERSAW */
    cut(24.6, 0.8); cut(32.0, 0.5); cut(40.4, 1.9); cut(50.2, 0.6);
    for (s = 0; s < total; s++) {
        double t = s * st / FS;
        uint32_t beat = s % 4u == 0u, sect = t < 8.5 ? 0u : t < 24.0 ? 1u : t < 33.0 ? 2u : 3u;
        until(s * st);
        trk[0].p[P_FCUT] = (int16_t)(sect ? 127 : 20 + (int)(t * 6));
        if (beat) hit(0, 124);
        if (s % 64u == 0u) { off(2, 33); off(2, 32); if (sect && sect != 2u) on(2, getenv("SL_V14E") ? 32 : 33, 127); }   /* (v14f: A, the kick's tail) */
        if (s % 4u == 2u && sect) hit(4, 104);
        if (sect >= 2u && s % 8u == 4u) hit(2, 100);
        if (sect == 3u && s % 32u >= 28u) hit(1, 70 + (int)(s % 4u) * 15);   /* (a roll into the next phrase) */
        if (sect != 2u && RIFF[s % 16u] >= 0) note(1, &hr, RIFF[s % 16u] + (s % 64u >= 32u ? 2 : 0), 100);
        else if (RIFF[s % 16u] < 0 || sect == 2u) note(1, &hr, -1, 0);
    }
    until(total * st + FS / 2);
}

/* IDM: ~82 BPM (16ths at 164), broken beats with ghosts and 32nd/64th ratchets on a 909, an acid line moving, FM bell
 * fragments through the delay, glass chords in some sections; sections of very different weight; many stops */
static void idm2(double sec)
{
    static const int AB[8] = {45, 48, 43, 52, 41, 47, 45, 40};   /* A minor */
    const double bpm = 82, st = FS * 60.0 / bpm / 4.0;
    uint32_t s, total = (uint32_t)(sec * FS / st);
    int ha = -1, hbl = -1, hp[3] = {-1, -1, -1};
    clean();
    mgain = 6800;
    part(0, ENGI_DRUM, 1, 112, 14, 6, -1); pan(0, -10);  /* 909 CLUB */
    if (!getenv("SL_V14E")) { static const int8_t DP[6] = {-1, 80, 50, 70, -1, -1}; kick_idm(); sidechain(30, 8, 0); duck_parts(37, DP); }
    part(1, ENGI_WAVE, 9, 92, 0, 0, 70); trk[1].p[P_VOICE] = V_LEGATO; trk[1].p[P_GLIDE] = 10;   /* ACID BASS */
    part(2, ENGI_WAVE, 6, 60, 40, 60, 90); pan(2, 55);   /* FM BELL */
    part(3, ENGI_WAVE, 15, 52, 90, 0, 64); pan(3, -55); trk[3].p[P_CHOR] = 70;   /* GLASS PAD */
    for (s = 0; s < 40u; s++) if (hh(s * 13u + 1u) % 100u < 50u) { double at = (s + 1u) * 1.25 - 0.3 - (hh(s) % 5u) * 0.1; cut(at, 0.25 + (hh(s + 9u) % 6u) * 0.1); }
    for (s = 0; s < total; s++) {
        uint32_t bar = s / 16u, sect = (bar / 4u) % 3u, h = hh(s * 2654435761u ^ bar * 97u), k;
        until(s * st);
        if (s % 32u == 0u) { static const int PC[3][3] = {{57, 60, 64}, {55, 59, 62}, {53, 57, 60}}; for (k = 0; k < 3u; k++) note(3, &hp[k], sect == 0u ? -1 : PC[(s / 32u) % 3u][k], 64); }
        if (sect == 1u && bar % 4u < 3u) {             /* (the quiet section: the bell and the pad alone, far) */
            if ((h >> 12) % 4u == 0u) note(2, &hbl, 69 + (int)((h >> 16) % 5u) * 3, 96);
            continue;
        }
        if (s % 16u == 0u || (s % 16u == 10u && sect != 1u) || (h % 9u == 0u && sect == 2u)) hit(0, 120);
        if (s % 16u == 8u || (s % 16u == 14u && sect == 2u)) hit(1, 116);
        else if (h % 5u == 0u) hit(1, 34 + (int)(h % 20u));   /* ghosts */
        if (sect != 1u && (s % 2u == 0u || h % 3u == 0u)) hit(3, 40 + (int)(h % 40u));
        if (h % 11u == 0u || (sect == 2u && s % 16u == 15u)) {   /* ratchets: 3 or 7 hits inside the step (32nds / 64ths) */
            uint32_t r = h % 4u ? 3u : 5u, j;
            for (j = 1; j <= r; j++) { until(s * st + st * j / (r + 1u)); hit(h % 4u ? 6 : 1, 50 + (int)j * 8); }
        }
        if (s % 2u == 0u && sect != 1u) note(1, &ha, (h % 3u) ? AB[(s / 8u + (h >> 8) % 3u) % 8u] - 12 + (int)((h >> 4) % 2u) * 12 : -1, 100);
        if (sect == 1u && s % 4u == 0u) note(1, &ha, AB[(s / 16u) % 8u] - 12, 110);
        if ((h >> 12) % 7u == 0u) { note(2, &hbl, 69 + (int)((h >> 16) % 5u) * 3, 80); }
        (void)k;
    }
    until(total * st + FS / 2);
}

/* DRONE AMBIENT: E minor; HIVE's cello and the fifths drone wide apart, glass pad in chorus and a long room, a sub E
 * from 40 s on (the second part), a far formant; quiet (-20 LUFS), its silences */
static void drone2(double sec)
{
    static const int CH[4][4] = {{52, 55, 59, 64}, {48, 55, 59, 64}, {45, 52, 57, 60}, {47, 54, 59, 62}};
    uint32_t c, k;
    int hc = -1, hq = -1, hs = -1, hp[4] = {-1, -1, -1, -1};
    double at;
    clean();
    mgain = 2300;
    part(0, ENGI_HIVE, 4, 100, 40, 0, 96); pan(0, -64); trk[0].p[P_CHOR] = 80;   /* CHELO */
    part(1, ENGI_HIVE, 0, 96, 40, 0, 100); pan(1, 63); trk[1].p[P_CHOR] = 80;    /* DRONE QUINTA */
    part(2, ENGI_WAVE, 15, 70, 110, 0, 84); trk[2].p[P_CHOR] = 70;   /* GLASS PAD */
    part(3, ENGI_WAVE, 4, 110, 10, 0, -1);                /* SUB BASS */
    part(4, ENGI_WAVE, 7, 56, 120, 60, 72); pan(4, -30);   /* FORMANT, far */
    for (k = 0; k < NTRK; k++) trk[k].p[P_SUS] = 127;
    cut(4.4, 0.25); cut(6.4, 0.5); cut(8.1, 0.7); cut(38.8, 0.8); cut(39.9, 0.4); cut(48.4, 0.3); cut(49.9, 0.6);
    for (c = 0, at = 0; at < sec - 3.0; c++, at += 8.0) {
        uint32_t i = c % 4u;
        until(at * FS);
        note(0, &hc, at < 40.0 ? CH[i][0] - 12 : -1, 92);
        note(1, &hq, CH[i][1] - 12, 90);
        for (k = 0; k < 4u; k++) note(2, &hp[k], CH[i][k] + (at >= 40.0 ? 12 : 0), 60);
        note(3, &hs, at >= 40.0 ? 28 : -1, 110);
        if (c % 2u == 1u) { until((at + 3.0) * FS); on(4, CH[i][2] + 12, 60); until((at + 5.5) * FS); off(4, CH[i][2] + 12); }
    }
    until(sec * FS);
}

/* (v14f) our kicks only, one station's after another: breakcore (click + 808), gabber, IDM; 8 hits each, 0.5 s apart */
static void kicks(uint32_t which)
{
    uint32_t w, k;
    clean(); k808 = 0;
    for (w = 0; w < 3u; w++) {
        if (which < 3u && w != which) continue;
        part(0, ENGI_DRUM, w == 2u ? 1u : w == 1u ? 1u : 8u, 116, 0, 0, -1);
        if (getenv("SL_CLICK")) kclick[w] = atoi(getenv("SL_CLICK"));
        if (getenv("SL_DRIVE")) kdrive[w] = atoi(getenv("SL_DRIVE"));
        if (w == 0u) kick_breakcore(); else if (w == 1u) kick_gabber(); else kick_idm();
        for (k = 0; k < 8u; k++) { until(slclk + 0.5 * FS); drum(K, 0, 0); }
        until(slclk + 1.0 * FS);
        if (k808) { trk[k808 - 1u].p[P_MUTE] = 1; k808 = 0; }
        trk[0].p[P_DIST] = 0;
    }
}

int main(int argc, char **argv)
{
    double sec;
    if (argc < 4) return 1;
    sec = atof(argv[2]);
    slf = fopen(argv[3], "wb");
    if (!strcmp(argv[1], "breakcore")) breakcore(sec);
    else if (!strcmp(argv[1], "ambient")) ambient(sec);
    else if (!strcmp(argv[1], "choir")) choir(sec, argc > 4 ? (uint32_t)atoi(argv[4]) : 22u);
    else if (!strcmp(argv[1], "breakcore2")) breakcore2(sec);
    else if (!strcmp(argv[1], "gabber2")) gabber2(sec);
    else if (!strcmp(argv[1], "idm2")) idm2(sec);
    else if (!strcmp(argv[1], "drone2")) drone2(sec);
    else if (!strcmp(argv[1], "kicks")) kicks(argc > 4 ? (uint32_t)atoi(argv[4]) : 9u);
    fclose(slf);
    return 0;
}
