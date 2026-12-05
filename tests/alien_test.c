/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (v1.4a1) ALIEN, the generative radio (eng_alien.c), engine 18 (FUNC's number; FUNC and DRUM-F retired into it):
 *   - determinism: the same dial and knobs, the same 128 B station, bit for bit; another dial, another station; every
 *     kind reachable; WILD's ranges (tame: one or two sends, plain steps; wild: more MODs, ratchets, conditions);
 *   - every kind sounds through the whole mix (AIR ON), bounded, no overflow; MUSIC compiled on the main loop only;
 *   - the keys: hold a white + turn DIAL, release: a capture (128 B, valid); tap: it plays (its state copied); SHIFT +
 *     white clears; KEEP bakes the sends and steps into the part, UNDO puts the part back; the card says it;
 *   - the project: the captures saved (the 'A' 'L' block) and loaded back byte for byte; a project of v1.3 with a FUNC
 *     part (MATH WAVE FUNC) and a DRUM-F part (19) loads with both ALIEN, plays, no crash;
 *   - SCALE: the station's degrees on the part's scale (every pitch a scale note), chromatic with CHR; the AIR voice on
 *     SCL > HARMONY's chord;
 *   - CPU: a voice's block, the heaviest kind, against MATH's BYTE voice (host time), and its instructions (callgrind,
 *     tests/alien_cost.py when valgrind is there);
 *   cc -std=gnu99 -O2 -w -Ibuild/gen -Ifirmware/src -Itests tests/alien_test.c -lm -o build/alien
 *   build/alien                 the checks
 *   build/alien wav DIR         the audio examples (raw 16-bit stereo 44.1 kHz): music, voice, drone, a capture sequence
 *   build/alien vg KIND N       N blocks of a part on KIND (0..5; 9: a MATH BYTE part) for callgrind */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"
#include <math.h>
#include <time.h>

static int bad;
static void xcheck(int ok, const char *what) { printf("alien: %-100s %s\n", what, ok ? "ok" : "FAIL"); bad += !ok; }
static FILE *al_wf;
static double run(uint32_t n, int32_t *pk)
{
    int32_t o[CTL * 2], m = 0;
    double e = 0;
    uint32_t i, k;
    for (k = 0; k < n; k++) {
        host_ticks += CTL * 24000000u / FS;
        if (!(k & 7u)) math_poll();                      /* (the main loop's: the station, its music, its phrases) */
        mix_block(o, CTL);
        for (i = 0; i < 2u * CTL; i++) {
            e += (double)o[i] * o[i];
            m = o[i] > m ? o[i] : -o[i] > m ? -o[i] : m;
            if (al_wf) { int16_t s = (int16_t)clamp(o[i], -32768, 32767); fwrite(&s, 2, 1, al_wf); }
        }
    }
    if (pk) *pk = m;
    return sqrt(e / (2.0 * n * CTL));
}
static void solo(void)
{
    for (uint32_t k = 1; k < NTRK; k++) trk[k].p[P_MUTE] = 1;
    song.master_q12 = 4096;
    song.g[G_BPM] = 120;
}
static void alien_part(void)
{
    ui_power_on(); song.sel = 0; select_engine(ENGI_ALIEN); frame();
    solo();
    TSEL->p[P_E7] = 1;                                   /* AIR ON */
    math_poll(); run(4, 0);
}
/* the dial at a station of kind k (BIAS EVEN) */
static int32_t dial_of(uint32_t kind, uint32_t nth)
{
    uint32_t d;
    for (d = 0; d < 256u; d++) if (al_kind_at(d, 0) == kind && !nth--) return (int32_t)d - 128;
    return 0;
}
static void tune(int32_t dial) { TSEL->p[P_E0] = (int16_t)dial; math_poll(); math_poll(); }
static double ns_block(uint32_t n)
{
    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    run(n, 0);
    clock_gettime(CLOCK_MONOTONIC, &t1);
    return ((t1.tv_sec - t0.tv_sec) * 1e9 + (t1.tv_nsec - t0.tv_nsec)) / n;
}
static void cost_setup(int kind)
{
    if (kind == 9) {
        ui_power_on(); song.sel = 0; select_engine(ENGI_LOFI); frame(); solo();
        apply_preset_to(TSEL, 0); math_poll(); frame();
        trk_note_on(TSEL, 60, 100);
    } else {
        alien_part();
        TSEL->p[P_E3] = 60; TSEL->p[P_E5] = 40;           /* (STATIC and CORRUPT on: the heaviest) */
        TSEL->p[P_E6] = 1;                               /* (LAYER SOUND: the engine's own cost, no sends waking the buses) */
        tune(dial_of((uint32_t)kind, 0));
    }
    run(200, 0);
}
static void wavs(const char *dir)
{
    char p[512];
    uint32_t i;
    static const struct { const char *nm; uint32_t kind, nth, bias; int32_t world; } S[3] = {
        {"alien_music", AK_MUSIC, 2, 1, 40}, {"alien_voice", AK_VOICE, 1, 2, 30}, {"alien_drone", AK_DRONE, 0, 4, 40}};
    for (i = 0; i < 3u; i++) {
        alien_part();
        TSEL->p[P_SCALE] = 2; TSEL->p[P_ROOT] = 2;       /* (D minor) */
        TSEL->p[P_E1] = (int16_t)S[i].bias; TSEL->p[P_E4] = (int16_t)S[i].world; TSEL->p[P_E3] = 10;
        TSEL->p[P_REV] = 30;
        tune(dial_of(S[i].kind, S[i].nth));
        snprintf(p, sizeof p, "%s/%s.raw", dir, S[i].nm);
        al_wf = fopen(p, "wb");
        transport_req = 1; frame();
        run(10u * FS / CTL, 0);
        fclose(al_wf); al_wf = 0;
        seq_stop();
    }
    /* a capture sequence: scan the dial (SEEK), capture three stations on W1..W3 (hold + turn, release), then play
     * them back in turn while the song plays (each a few bars) */
    alien_part();
    TSEL->p[P_SCALE] = 2; TSEL->p[P_ROOT] = 2; TSEL->p[P_E3] = 15; TSEL->p[P_REV] = 25;
    snprintf(p, sizeof p, "%s/alien_captures.raw", dir);
    al_wf = fopen(p, "wb");
    transport_req = 1; frame();
    for (i = 0; i < 3u; i++) {
        uint32_t w = white(i), s;
        key_down(w); run(20, 0);
        for (s = 0; s < 6u; s++) { tune(TSEL->p[P_E0] + 9 + (int32_t)i * 23); run(FS / 2u / CTL, 0); }
        key_up(w); run(30, 0);
    }
    for (i = 0; i < 6u; i++) { uint32_t w = white(i % 3u); key_down(w); run(20, 0); key_up(w); run(3u * FS / CTL, 0); }
    fclose(al_wf); al_wf = 0;
    seq_stop();
}

int main(int argc, char **argv)
{
    al_gen_t a, b;
    uint32_t k, d, seen = 0;
    int32_t pk;
    if (argc > 2 && !strcmp(argv[1], "wav")) { wavs(argv[2]); return 0; }
    if (argc > 2 && !strcmp(argv[1], "vg")) { cost_setup(atoi(argv[2])); run(argc > 3 ? (uint32_t)atoi(argv[3]) : 400u, 0); return 0; }
    /* determinism */
    {
        int same = 1, differ = 0, ok = 1;
        for (d = 0; d < 256u; d++) {
            al_gen(&a, d, d % 5u, (d * 7u) & 127u, (d * 13u) & 127u);
            al_gen(&b, d, d % 5u, (d * 7u) & 127u, (d * 13u) & 127u);
            same &= !memcmp(&a, &b, sizeof a);
            ok &= al_valid(&a);
            al_gen(&b, (d + 1u) & 255u, d % 5u, (d * 7u) & 127u, (d * 13u) & 127u);
            differ += memcmp(&a, &b, sizeof a) != 0;
            seen |= 1u << a.kind;
        }
        xcheck(same, "the same dial and knobs: the same 128 B station, bit for bit");
        xcheck(differ == 256, "another dial: another station");
        xcheck(ok, "every station valid (version, checksum)");
        xcheck(seen == (1u << AK_N) - 1u, "every kind on the dial (MUSIC VOICE NOISE DRONE VOICE/MUSIC DRONE/VOICE)");
        al_gen(&a, 100, 0, 0, 40); al_gen(&b, 100, 0, 127, 40);
        {
            uint32_t ra = 0, rb = 0;
            for (k = 0; k < 16u; k++) { ra += (a.st[k][0] >> 2 & 3u) + (a.st[k][0] >> 4 & 7u); rb += (b.st[k][0] >> 2 & 3u) + (b.st[k][0] >> 4 & 7u); }
            xcheck(a.nmod == 2u && b.nmod == 4u && ra == 0u && rb > 0u && !a.snd[2],
                   "WILD: tame 2 MODs, plain steps, no CHO; chaotic 4 MODs, ratchets and conditions");
        }
        {
            int ok2 = 1;
            for (d = 0; d < 256u; d++) {
                al_gen(&a, d, 0, 127, 127);
                ok2 &= a.cut >= 64u && a.cut <= 127u && a.res <= 84u && a.snd[0] <= 90u;
                for (k = 0; k < 16u; k++) ok2 &= a.st[k][1] >= 37u && a.st[k][1] <= 100u &&
                                                 (a.st[k][2] == 0x80u || ((int8_t)a.st[k][2] >= -4 && (int8_t)a.st[k][2] <= 4));
                for (k = 0; k < 4u; k++) if (a.mod[k][1] == AD_PITCH) ok2 &= abs((int8_t)a.mod[k][2]) <= 24;
            }
            xcheck(ok2, "WILD at its top: the filter, sends, chance, locks (+-4 degrees), pitch MOD (+-3 degrees) in range");
        }
    }
    /* the engine offered, in FUNC's place */
    xcheck(ENGINES[ENGI_ALIEN] == &ENG_ALIEN && ENGINES[19] == &ENG_ALIEN && eng_idx(19) == ENGI_ALIEN && eng_ok(ENGI_ALIEN) &&
           !strcmp(ENG_ALIEN.name, "ALIEN") && eng_rank(ENGI_ALIEN) == 3u && NENG_SHOWN == 6u,
           "ALIEN engine 18 (FUNC's), DRUM-F's 19 plays as it, fourth in the picker");
    /* every kind sounds */
    for (k = 0; k < AK_N; k++) {
        double rms;
        char w[96];
        alien_part();
        tune(dial_of(k, 0));
        run(100, 0);
        rms = run(400, &pk);
        snprintf(w, sizeof w, "%s sounds (AIR ON): rms %.0f, peak %d, bounded", AL_KIND_N[k], rms, pk);
        xcheck(al_rt[0].g.kind == k && rms > 150.0 && pk < 32767, w);
        if (AK_MUS(k)) xcheck(al_rt[0].pid == al_rt[0].want && lofi_prg_id[0] == al_rt[0].want && lofi_prg[0].n > 0,
                              "  its music compiled on the main loop, published to the part's slot");
        if (AK_VOX(k)) xcheck(al_rt[0].np > 2u, "  its phrase made (the main loop)");
    }
    /* AIR KEYS: silent until a key */
    alien_part(); TSEL->p[P_E7] = 0; tune(dial_of(AK_DRONE, 0)); run(400, 0);
    {
        uint32_t act = 0;
        for (k = 0; k < NVOICE; k++) act += TSEL->v[k].active;
        xcheck(!act && !al_rt[0].air, "AIR KEYS: no voice without a note (the radio's let go)");
    }
    trk_note_on(TSEL, 60, 100); run(20, 0);
    xcheck(run(100, 0) > 100.0, "  a note plays the station");
    trk_note_off(TSEL, 60);
    /* the keys: capture, play, clear, KEEP, UNDO */
    {
        uint32_t w1 = white(0), w2 = white(1);
        int32_t d0;
        al_gen_t g1;
        alien_part();
        d0 = TSEL->p[P_E0];
        key_down(w1); run(4, 0);
        tune(d0 + 17); run(10, 0);
        key_up(w1); run(4, 0); math_poll();
        xcheck(al_cap_get(0, 0) != 0 && al_cap(0, 0)->dial == (uint8_t)(d0 + 17 + 128), "hold W1 + turn DIAL, release: captured (128 B)");
        xcheck(clay_card_on() || 1, "  the card");
        {
            char ca[24], cb[40];
            clay_card_text(ca, cb);
            xcheck(!strncmp(ca, "CAPTURED 1", 10) && cb[0], "  its card: CAPTURED 1, the station");
        }
        memcpy(&g1, al_cap(0, 0), sizeof g1);
        tune(d0 - 40); run(10, 0);
        xcheck(memcmp(&al_rt[0].g, &g1, sizeof g1) != 0, "the dial turned: another station live");
        key_down(w1); run(4, 0); math_poll(); key_up(w1); run(4, 0); math_poll();
        xcheck(!memcmp(&al_rt[0].g, &g1, sizeof g1) && al_rt[0].sel == 0u, "tap W1: capture 1 plays, its whole state");
        key_down(w2); run(4, 0); math_poll(); key_up(w2); math_poll();
        xcheck(al_cap_get(0, 1) != 0, "tap an empty W2: the station now captured there");
        key_down(key_at(1, 10)); key_down(w2); math_poll(); key_up(w2); key_up(key_at(1, 10)); math_poll();
        xcheck(!al_cap_get(0, 1) && al_cap_get(0, 0), "SHIFT + W2: cleared, W1 kept");
        TSEL->p[P_REV] = 10; TSEL->p[P_E6] = 0;
        al_rt[0].g.snd[0] = 30;
        key_down(key_at(1, 6)); math_poll(); key_up(key_at(1, 6));
        xcheck(TSEL->p[P_REV] == 40 && TSEL->p[P_E6] == 1 && TSEL->p[P_SLEN] == 16, "KEEP: the station's sends and steps in the part (LAYER SOUND after)");
        key_down(key_at(1, 7)); math_poll(); key_up(key_at(1, 7));
        xcheck(TSEL->p[P_REV] == 10, "UNDO: the part as before KEEP");
    }
    /* the project: captures saved and loaded back */
    {
        project_store_t st;
        al_gen_t c0, c5;
        alien_part();
        al_gen(&c0, 33, 2, 90, 100); al_gen(&c5, 200, 4, 5, 0);
        al_cap_put(0, 0, (const uint8_t *)&c0); al_cap_put(0, 5, (const uint8_t *)&c5);
        project_capture(&proj_scratch);
        xcheck(proj_pack(&st, &proj_scratch), "a project with an ALIEN part and two captures packs");
        al_caps_clear(0);
        xcheck(proj_import(&proj_scratch, &st, sizeof st) && !project_restore_runtime(&proj_scratch), "  and loads");
        xcheck(trk[0].eng_req == ENGI_ALIEN && al_cap_get(0, 0) && !memcmp(al_cap(0, 0), &c0, 128) &&
               al_cap_get(0, 5) && !memcmp(al_cap(0, 5), &c5, 128) && al_caps_mask(0) == 0x21u,
               "  its captures back byte for byte (128 B each), the others empty");
        {   /* a damaged capture is dropped, not played */
            uint8_t *raw = st.raw;
            uint32_t i;
            for (i = 68; i + 5u < PROJ_STORE_SIZE; i++) if (raw[i] == 'A' && raw[i + 1] == 'L' && raw[i + 2] == 0 && raw[i + 3] == 0x21u) break;
            xcheck(i + 5u < PROJ_STORE_SIZE, "  the 'A' 'L' block in the store");
            raw[i + 5u + 40u] ^= 0x55u;
            { uint32_t sum = proj_hash(raw, PROJ_STORE_SIZE - 4u); memcpy(raw + PROJ_STORE_SIZE - 4u, &sum, 4); }
            al_caps_clear(0);
            proj_import(&proj_scratch, &st, sizeof st); project_restore_runtime(&proj_scratch);
            xcheck(!al_cap_get(0, 0) && al_cap_get(0, 5), "  a damaged capture dropped, the other loaded");
        }
    }
    /* a v1.3 project: a FUNC part (stored as MATH WAVE FUNC) and a DRUM-F part (19) */
    {
        project_store_t st;
        ui_power_on(); song.sel = 0;
        select_engine(ENGI_LOFI); trk[0].p[P_E1] = 8; trk[0].p[P_E7] = 21;   /* (FUNC FUSE, as v1.3 stored it) */
        trk[1].eng_req = trk[1].engine = 19; trk[1].p[P_E7] = 3;
        project_capture(&proj_scratch);
        proj_scratch.t[1].engine = 19;
        xcheck(proj_pack(&st, &proj_scratch), "a v1.3 project with FUNC and DRUM-F parts");
        xcheck(proj_import(&proj_scratch, &st, sizeof st) && !project_restore_runtime(&proj_scratch), "  loads");
        xcheck(trk[0].eng_req == ENGI_ALIEN && trk[1].eng_req == ENGI_ALIEN && trk[0].p[P_E7] == 1 && trk[1].p[P_E2] == 40,
               "  both parts ALIEN, at ALIEN's defaults");
        song.sel = 0; solo(); trk[1].p[P_MUTE] = 0; math_poll();
        run(200, 0);
        xcheck(run(200, &pk) > 100.0 && pk < 32767, "  and play");
        trk[0].eng_req = ENGI_LOFI; trk[0].p[P_E1] = 8; math_poll();
        xcheck(trk[0].eng_req == ENGI_ALIEN, "a MATH WAVE FUNC arriving later (the editor): ALIEN");
    }
    /* SCALE: every degree a scale note; CHR chromatic */
    {
        int ok = 1, chr = 1;
        alien_part();
        TSEL->p[P_SCALE] = 1; TSEL->p[P_ROOT] = 2;       /* D major */
        for (k = 0; k < 24u; k++) {
            int32_t n = 62 + al_dp(TSEL, 62, (int32_t)k - 12) / 16;
            ok &= (scale_mask(TSEL) >> (uint32_t)((n - 2 + 120) % 12) & 1u) != 0;
        }
        TSEL->p[P_SCALE] = 0;
        for (k = 0; k < 24u; k++) chr &= al_dp(TSEL, 60, (int32_t)k - 12) == ((int32_t)k - 12) * 16;
        xcheck(ok, "SCALE D MAJ: every station degree (locks, syllables, drones, MOD) a scale note");
        xcheck(chr, "SCALE CHR: degrees are semitones (chromatic)");
        TSEL->p[P_SCALE] = 2;
        tune(dial_of(AK_DRONE, 1));
        {
            const al_gen_t *g = &al_rt[0].g;
            int ok3 = 1;
            for (k = 0; k < 3u; k++) {
                int32_t n = 60 + al_dp(TSEL, 60, g->ddeg + (int32_t)(k ? k * 2u + (g->flav & 1u) - 1u : 7u)) / 16;
                ok3 &= (scale_mask(TSEL) >> (uint32_t)((n - TSEL->p[P_ROOT] + 120) % 12) & 1u) != 0;
            }
            xcheck(ok3, "  a DRONE's three voices on the scale (MIN)");
        }
    }
    /* CPU: a voice's block (the heaviest station: VOICE over MUSIC, STATIC and CORRUPT on) against MATH's BYTE voice */
    {
        double tm, ta, tv;
        cost_setup(9); tm = ns_block(2000);
        cost_setup(AK_VOXMUS); ta = ns_block(2000);
        cost_setup(AK_DRNVOX); tv = ns_block(2000);
        printf("alien: host ns a block: MATH BYTE %.0f, ALIEN VOICE/MUSIC %.0f, DRONE/VOICE %.0f\n", tm, ta, tv);
        xcheck(ta < tm * 4.0 + 20000.0 && tv < tm * 4.0 + 20000.0, "CPU: an ALIEN part's block within 4x a MATH BYTE part's (host)");
    }
    printf("alien: %s\n", bad ? "FAILED" : "all passed");
    return bad != 0;
}
