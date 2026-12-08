/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (v1.4b2) DRUM-W's SNARE layer (drumx_voice.c dw_snr: BODY TUNE WIRES LENGTH, the SNARE page) and its pads' SENDs:
 *   - BODY 0 WIRES 0: the kit as before, bit for bit (a groove's hash, the firmware before's: DWS_GOLD);
 *   - BODY: the snare's low band up; WIRES: its 3 .. 8 kHz band up and its tail longer; a ghost mostly wires; the kick
 *     rattles the wires a little; the layer rung out, the voice ends;
 *   - the project: 'D' 'Y' saved and read back; absent (a project of before): 0 0; the factory kits and GEN give it;
 *   - SEND (each pad's own bus and amount, eng_drum.c dx_snd): the snare's REVERB alone, the kick's dry;
 *   - CPU: the snare's block with the layer against without (host)
 *   cc -std=gnu99 -O2 -w -Ibuild/gen -Ifirmware/src -Itests tests/drumw_snare_test.c -lm -o build/drumw_snare
 *   (DWS_HASH=1: print the 0 0 groove's hash only, to make DWS_GOLD from the firmware before) */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"
#include <math.h>
#include <time.h>

#ifndef DW_SNR                                          /* (the firmware before: no layer) */
static uint8_t dw_snr[4];
static void dw_snr_set(const uint8_t *s) { (void)s; }
#endif
#define DWS_GOLD 0x7ffc731du                           /* (DWS_HASH=1 on 5126dd8b, v1.4b1: 0xbc88d20d; v14h: the factory
                                                         * KICK pad one oscillator, no sub-octave FM: with the old pad, still 0xbc88d20d;
                                                         * v14h .. v14j 0xfd40a569; tailfix: the hits' low bit, the noise
                                                         * filter rounded: within 27 LSB of it, rms 5.8, peak 65078) */
static int bad;
static void xcheck(int ok, const char *what) { printf("drumw_snare: %-96s %s\n", what, ok ? "ok" : "FAIL"); bad += !ok; }
#define NS (FS / 2u)
static double ya[NS];
static void kit(void)
{
    memset(trk, 0, sizeof trk);
    host_tracks_init();
    host_drums(&trk[0]);
    trk[0].p[P_DIST] = trk[0].p[P_CHOR] = trk[0].p[P_DLY] = trk[0].p[P_REV] = 0;
}
static void snr(uint32_t b, uint32_t t, uint32_t w, uint32_t l)
{
    uint8_t s[4] = {(uint8_t)b, (uint8_t)t, (uint8_t)w, (uint8_t)l};
    dw_snr_set(s);
}
static void hit(uint32_t lane, uint32_t vel, double *y)  /* a lane hit, NS samples of the part */
{
    static int32_t blk[CTL];
    uint32_t got = 0, k;
    trk_note_on(&trk[0], DRUM_LANE_NOTE[lane], (int)vel);
    while (got < NS) {
        track_render(&trk[0], blk, CTL);
        for (k = 0; k < CTL && got < NS; k++) y[got++] = blk[k] / 32768.0;
    }
    trk_note_off(&trk[0], DRUM_LANE_NOTE[lane]);
}
static uint32_t groove(void)                             /* a bar of kick, snare, ghosts, hats: the part's samples' hash */
{
    static const uint8_t L[16] = {0, 3, 3, 1, 1, 3, 0, 3, 0, 3, 1, 3, 1, 3, 3, 4}, V[16] = {120, 70, 60, 40, 118, 70, 100, 60,
                                                                                         120, 70, 35, 60, 118, 70, 30, 90};
    static int32_t blk[CTL];
    uint32_t h = 2166136261u, s, b, k;
    kit();
    for (s = 0; s < 32u; s++) {
        trk_note_on(&trk[0], DRUM_LANE_NOTE[L[s & 15u]], V[s & 15u]);
        for (b = 0; b < 12u; b++) {
            track_render(&trk[0], blk, CTL);
            for (k = 0; k < CTL; k++) h = (h ^ (uint32_t)blk[k]) * 16777619u;
        }
        trk_note_off(&trk[0], DRUM_LANE_NOTE[L[s & 15u]]);
    }
    return h;
}
static double band(const double *y, uint32_t n, double lo, double hi)   /* the energy in lo .. hi Hz (two one-poles) */
{
    double a = 0, b = 0, e = 0, ka = 1.0 - exp(-2 * M_PI * hi / FS), kb = 1.0 - exp(-2 * M_PI * lo / FS);
    uint32_t i;
    for (i = 0; i < n; i++) { a += ka * (y[i] - a); b += kb * (a - b); e += (a - b) * (a - b); }
    return e;
}
static double tail(const double *y)                      /* the energy 60 .. 250 ms after the hit */
{
    double e = 0;
    uint32_t i;
    for (i = FS * 60u / 1000u; i < FS / 4u; i++) e += y[i] * y[i];
    return e;
}
static double db(double a, double b) { return 10.0 * log10((a + 1e-12) / (b + 1e-12)); }
int main(void)
{
    uint32_t h0;
    snr(0, 64, 0, 0);
    h0 = groove();
    if (getenv("DWS_HASH")) { printf("drumw_snare: hash %08x\n", h0); return 0; }
    if (getenv("DWS_WAV")) {                             /* the clip: the snare alone 0 0, BODY, WIRES, both; then a groove
                                                          * 0 0 and both (s16 stereo raw) */
        static const uint8_t P[16] = {0, 0, 0, 0, 120, 0, 0, 30, 0, 40, 0, 0, 120, 0, 35, 0};
        static const uint8_t L[16] = {0, 3, 3, 1, 1, 3, 0, 3, 0, 3, 1, 3, 1, 3, 3, 4}, V[16] = {120, 70, 60, 40, 118, 70, 100, 60,
                                                                                             120, 70, 35, 60, 118, 70, 30, 90};
        static int32_t blk[CTL];
        FILE *f = fopen(getenv("DWS_WAV"), "wb");
        uint32_t m, st, b, k, sp = FS * 60u / 100u / 4u / CTL;
        for (m = 0; m < 6u; m++) {
            uint32_t g = m >= 4u, both = m == 5u || m == 3u;
            kit(); snr(m == 1u || both ? 60 : 0, 64, m == 2u || both ? 66 : 0, 50);
            for (st = 0; st < (g ? 64u : 32u); st++) {
                uint32_t ln = g ? L[st & 15u] : 1u, v = g ? V[st & 15u] : P[st & 15u];
                if (v) trk_note_on(&trk[0], DRUM_LANE_NOTE[ln], (int)v);
                for (b = 0; b < (g ? sp * 100u / 124u : sp); b++) {
                    track_render(&trk[0], blk, CTL);
                    for (k = 0; k < CTL; k++) { int16_t a = (int16_t)clamp(blk[k] / 2, -32768, 32767); fwrite(&a, 2, 1, f); fwrite(&a, 2, 1, f); }
                }
                if (v) trk_note_off(&trk[0], DRUM_LANE_NOTE[ln]);
            }
        }
        fclose(f);
        return 0;
    }
    printf("drumw_snare: the groove at BODY 0 WIRES 0: %08x (the firmware before: %08x)\n", h0, DWS_GOLD);
    xcheck(h0 == DWS_GOLD, "BODY 0 WIRES 0: the kit as before, bit for bit (a groove of 32 steps, ghosts and hats)");
    {
        double lo[4], hi[4], tl[4], gw, gb;
        uint32_t m;
        for (m = 0; m < 4u; m++) {
            kit(); snr(m & 1u ? 70 : 0, 64, m & 2u ? 70 : 0, 50);
            hit(1, 118, ya);
            lo[m] = band(ya, NS, 120, 400); hi[m] = band(ya, NS, 3000, 8000); tl[m] = tail(ya);
        }
        printf("drumw_snare: SNARE vs 0 0: BODY %+.1f dB 120-400 Hz, WIRES %+.1f dB 3-8 kHz, tail %+.1f dB; both %+.1f / %+.1f dB\n",
               db(lo[1], lo[0]), db(hi[2], hi[0]), db(tl[2], tl[0]), db(lo[3], lo[0]), db(hi[3], hi[0]));
        xcheck(db(lo[1], lo[0]) > 3.0 && db(hi[1], hi[0]) < 2.0, "BODY: the snare's low band up (its tone), its top as it was");
        xcheck(db(hi[2], hi[0]) > 3.0 && db(tl[2], tl[0]) > 2.0 && db(lo[2], lo[0]) < 2.0, "WIRES: its 3 .. 8 kHz up, its tail longer");
        xcheck(db(lo[3], lo[0]) > 3.0 && db(hi[3], hi[0]) > 3.0, "both: both");
        kit(); snr(70, 64, 70, 50); hit(1, 30, ya); gb = band(ya, NS, 120, 400); gw = band(ya, NS, 3000, 8000);
        kit(); snr(0, 64, 0, 50); hit(1, 30, ya);
        printf("drumw_snare: a ghost (vel 30): body %+.1f dB, wires %+.1f dB\n", db(gb, band(ya, NS, 120, 400)), db(gw, band(ya, NS, 3000, 8000)));
        xcheck(db(gw, band(ya, NS, 3000, 8000)) > db(gb, band(ya, NS, 120, 400)), "  a ghost: mostly wires");
        kit(); snr(0, 64, 70, 50); hit(0, 120, ya); gw = band(ya, NS, 3000, 8000);
        kit(); snr(0, 64, 0, 50); hit(0, 120, ya);
        printf("drumw_snare: the kick with WIRES 70: %+.1f dB 3-8 kHz (the rattle)\n", db(gw, band(ya, NS, 3000, 8000)));
        xcheck(db(gw, band(ya, NS, 3000, 8000)) > 0.5, "  a kick rattles the wires");
        {
            double a0, a1;
            kit(); snr(90, 30, 0, 50); hit(1, 118, ya); a0 = db(band(ya, NS, 60, 120), band(ya, NS, 250, 500));
            kit(); snr(90, 100, 0, 50); hit(1, 118, ya); a1 = db(band(ya, NS, 60, 120), band(ya, NS, 250, 500));
            printf("drumw_snare: TUNE 30 vs 100: 60-120 Hz over 250-500 Hz %+.1f dB vs %+.1f dB\n", a0, a1);
            xcheck(a0 - a1 > 3.0, "TUNE moves the body");
        }
        {
            uint32_t i, live = 0;
            double p = 0, p0 = 0;
            kit(); snr(0, 64, 0, 0); hit(1, 127, ya);
            for (i = 0; i < NS; i++) p0 = fabs(ya[i]) > p0 ? fabs(ya[i]) : p0;
            kit(); snr(127, 64, 127, 127); hit(1, 127, ya);
            for (i = 0; i < NS; i++) p = fabs(ya[i]) > p ? fabs(ya[i]) : p;
            for (i = 0; i < 1500u; i++) { static int32_t blk[CTL]; track_render(&trk[0], blk, CTL); }
            live = drum_kit[0][1].x.live;
            printf("drumw_snare: all up: peak %.3f (the snare alone %.3f), live %u\n", p, p0, live);
            xcheck(p < p0 * 2.0 && !live, "all up: bounded, and the voice ends once the layer rang out");
        }
    }
    {   /* (v14g) the KICK's CLICK and DRIVE */
        double c0, c1, h0, h1;
        uint8_t kk[2] = {0, 0};
        static double yc[NS];
        uint32_t i;
        kit(); snr(0, 64, 0, 0); dw_kck_set(kk); hit(0, 60, yc); hit(0, 120, ya); h0 = band(ya, NS, 200, 2000);
        kk[0] = 127; kit(); dw_kck_set(kk); hit(0, 60, ya);
        for (i = 0, c0 = c1 = 0; i < FS / 80u; i++) { c0 += yc[i] * yc[i]; c1 += (ya[i] - yc[i]) * (ya[i] - yc[i]); }   /* (the click: what it adds) */
        kk[0] = 0; kk[1] = 100; kit(); dw_kck_set(kk); hit(0, 120, ya); h1 = band(ya, NS, 200, 2000);
        printf("drumw_snare: KICK CLICK 127: the added sound %+.1f dB against the kick in its first 12 ms; DRIVE 100: %+.1f dB at 200 Hz - 2 kHz\n", db(c1, c0), db(h1, h0));
        xcheck(db(c1, c0) > -20.0, "KICK CLICK: a click added to the attack");
        xcheck(db(h1, h0) > 3.0, "KICK DRIVE: the body's harmonics up (a hard clip)");
        kk[1] = 0; dw_kck_set(kk);
    }
    {   /* (v14g) a part's own DUCK depth: 0 MASTER's (as before), set: that part ducked on its own */
        static int32_t o[CTL * 2];
        double e0 = 0, e1 = 0;
        uint32_t b, i, r;
        for (r = 0; r < 2u; r++) {
            ui_power_on(); song.sel = 0; song.g[G_DUCK] = 0; memset(duck_dp, 0, sizeof duck_dp);
            host_preset(&trk[1], ENGI_WAVE, 13); trk[1].p[P_MUTE] = 0; trk[1].p[P_SUS] = 127; trk[1].p[P_LEVEL] = 100;
            song.master_q12 = 4096;
            trk[1].p[P_REV] = trk[1].p[P_DLY] = trk[1].p[P_CHOR] = 0;
            if (r) duck_dp[1] = 81;                      /* (80 %) */
            trk_note_on(&trk[1], 60, 100);
            for (b = 0; b < 300u; b++) { host_ticks += CTL * 24000000u / FS; if (!(b & 3u)) math_poll(); mix_block(o, CTL); }
            duck_hit = 1;
            for (b = 0; b < 20u; b++) { host_ticks += CTL * 24000000u / FS; mix_block(o, CTL); for (i = 0; i < 2u * CTL; i++) { if (r) e1 += (double)o[i] * o[i]; else e0 += (double)o[i] * o[i]; } }
        }
        printf("drumw_snare: a kick's DUCK on a pad: MASTER 0 %.0f, the part's own 80 %% %.0f (energy, 20 blocks)\n", e0, e1);
        xcheck(e1 < e0 * 0.5, "a part's own DUCK depth ducks it with MASTER's DUCK at 0");
        memset(duck_dp, 0, sizeof duck_dp);
    }
    {   /* the project */
        project_store_t st;
        uint8_t *raw = st.raw;
        uint32_t i, at = 0;
        ui_power_on(); song.sel = 0;
        snr(0, 64, 0, 0); system_init();                 /* (a new project, as the device's power-on makes it) */
        xcheck(dw_snr[0] && dw_snr[2] && !dw_kck[0] && !dw_kck[1], "a new project: the factory kit's SNARE layer, no KICK CLICK / DRIVE");
        snr(51, 70, 61, 33);
        { uint8_t kk[2] = {90, 40}; dw_kck_set(kk); duck_dp[2] = 61; }
        project_capture(&proj_scratch); xcheck(proj_pack(&st, &proj_scratch), "a project with a SNARE layer packs");
        for (i = 68; i + 6u < PROJ_STORE_SIZE; i++) if (raw[i] == 'D' && raw[i + 1] == 'Y' && raw[i + 2] == 51 && raw[i + 3] == 70) at = i;
        xcheck(at != 0u, "  its 'D' 'Y' block");
        snr(0, 64, 0, 0); { uint8_t kz[2] = {0, 0}; dw_kck_set(kz); duck_dp[2] = 0; }
        xcheck(proj_import(&proj_scratch, &st, sizeof st) && !project_restore_runtime(&proj_scratch) &&
               dw_kck[0] == 90 && dw_kck[1] == 40 && duck_dp[2] == 61 &&
               dw_snr[0] == 51 && dw_snr[1] == 70 && dw_snr[2] == 61 && dw_snr[3] == 33, "  loads back as it was");
        for (i = 68; i + 4u < PROJ_STORE_SIZE; i++)    /* (a project of before: no 'D' 'Y', 'D' 'K', 'D' 'P') */
            if (raw[i] == 'D' && (raw[i + 1] == 'K' || raw[i + 1] == 'P') && i > at) { memset(raw + i, 0, raw[i + 1] == 'K' ? 4u : 2u + NTRK); }
        memset(raw + at, 0, 6u);
        { uint32_t sum = proj_hash(raw, PROJ_STORE_SIZE - 4u); memcpy(raw + PROJ_STORE_SIZE - 4u, &sum, 4); }
        xcheck(proj_import(&proj_scratch, &st, sizeof st) && !project_restore_runtime(&proj_scratch) && !dw_snr[0] && !dw_snr[2],
               "a project without it (of before): BODY 0 WIRES 0, its snare as it was");
        snr(0, 64, 0, 0);
        project_capture(&proj_scratch); proj_pack(&st, &proj_scratch);
        for (i = 68, at = 0; i + 6u < PROJ_STORE_SIZE; i++) if (raw[i] == 'D' && raw[i + 1] == 'Y') at = i;
        (void)at;
        for (i = 0; i < 12u; i++) {
            uint32_t ok;
            dx_kit_load(i);
            ok = dw_snr[0] >= 20u && dw_snr[2] >= 20u;
            if (!ok) { xcheck(0, "every factory kit a SNARE layer"); break; }
        }
        if (i == 12u) xcheck(1, "every factory kit a SNARE layer (BODY, WIRES)");
    }
    {   /* SEND: each pad its own (the snare's REVERB, the kick dry) */
        dx_core_t *dc = &DXC;
        int32_t g[4], *bus = 0, amt = 0;
        uint32_t ok;
        kit();
        memset(dx_snd, 0, sizeof dx_snd);
        dx_snd[DV_SNARE] = (uint8_t)(3u << 6 | 40u);
        dc->xon = 0;
        ok = drum_side_of(dc, DV_SNARE, drum_send(&trk[0], DV_SNARE), g, &bus, &amt) && amt == 40 && bus == dc->sb[2];
        dc->xon = 0;
        ok &= !drum_send(&trk[0], DV_KICK);
        xcheck(ok, "SEND: the snare's own bus (REVERB 40), the kick's none (eng_drum.c dx_snd, SEND page)");
    }
    {   /* CPU */
        struct timespec t0, t1;
        double a, b;
        uint32_t k;
        static int32_t blk[CTL];
        kit(); snr(0, 64, 0, 0); trk_note_on(&trk[0], DRUM_LANE_NOTE[1], 120);
        clock_gettime(CLOCK_MONOTONIC, &t0); for (k = 0; k < 200u; k++) track_render(&trk[0], blk, CTL); clock_gettime(CLOCK_MONOTONIC, &t1);
        a = (t1.tv_sec - t0.tv_sec) * 1e9 + (t1.tv_nsec - t0.tv_nsec);
        kit(); snr(70, 64, 70, 127); trk_note_on(&trk[0], DRUM_LANE_NOTE[1], 120);
        clock_gettime(CLOCK_MONOTONIC, &t0); for (k = 0; k < 200u; k++) track_render(&trk[0], blk, CTL); clock_gettime(CLOCK_MONOTONIC, &t1);
        b = (t1.tv_sec - t0.tv_sec) * 1e9 + (t1.tv_nsec - t0.tv_nsec);
        printf("drumw_snare: host ns a block, a ringing snare: %.0f without the layer, %.0f with\n", a / 200, b / 200);
        xcheck(b < a * 2.5 + 2000.0, "CPU: the layer within 2.5x the snare's own (host)");
    }
    printf("drumw_snare: %s\n", bad ? "FAILED" : "all passed");
    return bad != 0;
}
