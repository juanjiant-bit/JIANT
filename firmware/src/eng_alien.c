/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (v1.4a1, the owner's approved design: "the ALIEN radio, a whole 128 B state") ALIEN, engine 18 (FUNC's number; FUNC
 * and DRUM-F retired into it): one continuous dial, a radio. Each dial position's seed (with BIAS, WILD and WORLD)
 * builds a whole STATION: its sound (MUSIC, a hybrid of MATH's bank formulas compiled on the main loop; VOICE, formant
 * speech of nonsense words in an earthly-like or invented language; NOISE, static, numbers-station beeps, data bursts;
 * DRONE; or a mixture: a voice over music, a drone with a voice bleeding in), its filter and envelope, its FX sends,
 * 2..4 MOD routes, 1..2 motion lanes and a 16-step pattern with components (chance, ratchet, conditions, RAMP, degree
 * locks). WILD runs it from tame to chaotic, always in musical ranges. All pitched material is in scale DEGREES: with a
 * SCALE (or SCL > HARMONY's chord on the AIR voice) it follows it; with none (CHR) it is chromatic. Noise stays unpitched.
 *
 * The keys: the 16 whites play the CAPTURES (hold a white + turn DIAL = tune, release = capture; tap = play), SHIFT +
 * white clears one. The blacks: SEEK< SEEK> BLEED CORRUPT FREEZE EVOLVE KEEP UNDO BIAS< BIAS> SHIFT.
 *
 * A capture is the station's whole state, 128 B (al_gen_t), not its seed: an update of the generator never changes an
 * old capture. The 16 of a part live in its COMB line (voice.c comb_buf: 2 KB, an ALIEN part's COMB and METAL dry, as
 * HIVE's) and in the project ('A' 'L', project.c). A capture LAYERS on the part: the part's own settings are the base,
 * the station adds its sends and MOD to them (mod.c mod_begin: al_mod, held only for the block), its filter and steps
 * inside its voice; KEEP bakes the layer into the part (undo: UNDO, the project's own undo).
 *
 * Where it runs: the station's generation, the phrases, the music's compile: the main loop (al_poll, from math_poll);
 * the audio only reads (al_block per part per block, al_render per voice); nothing is generated or compiled there. */

#define AL_VER 1u                                       /* the generator's version (al_gen_t ver) */
#define AL_USED 0xA5u
#define AL_NCAP 16u
enum { AK_MUSIC, AK_VOICE, AK_NOISE, AK_DRONE, AK_VOXMUS, AK_DRNVOX, AK_N };
#define AK_MUS(k) ((k) == AK_MUSIC || (k) == AK_VOXMUS)
#define AK_VOX(k) ((k) == AK_VOICE || (k) == AK_VOXMUS || (k) == AK_DRNVOX)
#define AK_DRN(k) ((k) == AK_DRONE || (k) == AK_DRNVOX)
/* the station's MOD sources and destinations (its own, beside the part's matrix) */
enum { AS_LFO, AS_TRI, AS_RND, AS_ENV, AS_STEP, AS_N };
enum { AD_CUT, AD_PITCH, AD_LEVEL, AD_TIMBRE, AD_PAN, AD_REV, AD_DLY, AD_CORR, AD_N };
/* LAYER bits: what of the station applies on the part */
enum { AL_LSND = 1, AL_LFX = 2, AL_LMOD = 4, AL_LMOT = 8, AL_LSTP = 16 };
typedef struct {                 /* a station, 128 B: a capture as stored (project 'A' 'L') */
    uint32_t seed;               /* 0: the dial's seed */
    uint8_t dial, ver, kind, flav;   /* 4: the dial (0..255), AL_VER, AK_*, the kind's flavour */
    uint8_t wild, world, bias, layer;   /* 8: the knobs it was made with; LAYER's bits at capture */
    uint8_t evo, sum, used, rsv; /* 12: EVOLVE's count, the checksum (sum of bytes 16..127, ver), AL_USED */
    uint8_t fa, fb, fc, op;      /* 16: MUSIC: bank formulas A B C (BYTE 0..47), the hybrid's operator */
    uint8_t sh, wq, mlev, vlev;  /* 20: its shift, warp; the music's and the voice's levels */
    uint8_t lang[6];             /* 24: the language: profile, mutation, F1 / F2 shift, quirks, rate */
    int8_t vdeg, ddeg;           /* 30: the voice's and the drone's base degree */
    uint8_t cut, res, atk, dec, envamt, drive;   /* 32: the station's filter and envelope */
    uint8_t snd[3];              /* 38: REV DLY CHO sends (added to the part's) */
    uint8_t nmod;                /* 41: MOD routes */
    uint8_t mod[4][3];           /* 42: src | rate << 3, dst, amt (int8) */
    uint8_t mdst[2];             /* 54: the motion lanes' destinations (0xFF: none) */
    uint8_t mot[2][8];           /* 56: 16 values a lane, 4 bits each */
    uint8_t st[16][3];           /* 72: steps: [0] on 1, acc 2, ratchet - 1 << 2 (2 bits), cond << 4 (3 bits), ramp 128;
                                  * [1] chance 1..100; [2] lock (int8 degrees, -128 none) */
    uint8_t phr[8];              /* 120: the phrases' seed (4), words, gap, contour, numbers */
} al_gen_t;
_Static_assert(sizeof(al_gen_t) == 128u, "a capture is 128 B");
_Static_assert(AL_NCAP * sizeof(al_gen_t) <= sizeof comb_buf[0], "the captures in the part's COMB line");
#define AL_NPH 24u
typedef struct {                 /* a part's ALIEN state (the pool's, zeroed at boot) */
    al_gen_t g;                  /* the station playing (the dial's, or a capture's copy) */
    uint8_t ph[AL_NPH];          /* the phrase: phonemes (0x3F: a pause), the main loop's */
    int8_t pp[AL_NPH];           /* .. each one's degree (intonation, tones) */
    volatile uint8_t np, need;   /* its length; the audio asks the next one (the main loop clears it) */
    uint8_t init, sel, hold, turned, shift, fx;   /* sel: the capture playing (0xFF the dial's); hold: 1 + the white held */
    uint8_t phk, kw, gver, cur, air;  /* the phrase's number, the music's id counter, the station's version, the phoneme, AIR on */
    uint8_t lstep, rn, ri, airn; /* steps: the last, the ratchet's hits, which */
    int8_t lock, pdeg;           /* the step's lock, the syllable's degree */
    uint16_t pt, gap, pid;       /* blocks into the phoneme, of pause left; the music program's id */
    uint16_t want;               /* .. the one wanted */
    int16_t f[3], av, an;        /* formants (Hz), voiced and noise amplitudes (Q15), glided a block at a time */
    int16_t c1[3], c2[3], gn[3]; /* the formants' coefficients (Q14), the block's */
    int32_t env, envt, gain;     /* the station's envelope (Q15), its target; the level (Q15) */
    int16_t mv[AD_N];            /* the MOD and motion on each destination this block (Q15) */
    int32_t vs[2][8];            /* per voice: the formants' states (6), the filter's (2) */
    uint8_t ev[4], evn;          /* the keys' events for the main loop */
    uint32_t knobs;              /* the dial and knobs the station was made with */
} al_rt_t;
static al_rt_t al_rt[NTRK] __attribute__((section(".pool")));

/* ---- the language bank: phonemes as formant targets (F1 F2 in 10 Hz, F3 in 20 Hz; type, length) */
enum { PHT_V, PHT_N, PHT_F, PHT_S };                        /* vowel, nasal / liquid / glide, fricative, stop */
#define PH(f1, f2, f3, ty, vo, no, du) {(uint8_t)((f1) / 10), (uint8_t)((f2) / 10), (uint8_t)((f3) / 20), \
                                        (uint8_t)((ty) | (vo) << 2 | (no) << 3 | (du) << 5)}
static const uint8_t AL_PH[34][4] = {
    PH(730, 1090, 2440, PHT_V, 1, 0, 5), PH(530, 1840, 2480, PHT_V, 1, 0, 5), PH(270, 2290, 3010, PHT_V, 1, 0, 4),
    PH(570, 840, 2410, PHT_V, 1, 0, 5), PH(300, 870, 2240, PHT_V, 1, 0, 4), PH(500, 1500, 2500, PHT_V, 1, 0, 3),
    PH(250, 1750, 2150, PHT_V, 1, 0, 4), PH(320, 1250, 2300, PHT_V, 1, 0, 4), PH(600, 1700, 2500, PHT_V, 1, 0, 5),
    PH(640, 920, 2450, PHT_V, 1, 0, 5),
    PH(280, 1000, 2200, PHT_N, 1, 0, 3), PH(280, 1600, 2600, PHT_N, 1, 0, 3), PH(280, 2100, 2700, PHT_N, 1, 0, 3),
    PH(360, 1300, 2700, PHT_N, 1, 0, 2), PH(450, 1300, 1700, PHT_N, 1, 0, 1), PH(280, 2200, 3000, PHT_N, 1, 0, 2),
    PH(300, 700, 2200, PHT_N, 1, 0, 2),
    PH(400, 1800, 4500, PHT_F, 0, 3, 4), PH(400, 1800, 2700, PHT_F, 0, 3, 4), PH(400, 1100, 2400, PHT_F, 0, 1, 3),
    PH(400, 1400, 2300, PHT_F, 0, 2, 3), PH(500, 1500, 2500, PHT_F, 0, 1, 2), PH(300, 1800, 4500, PHT_F, 1, 2, 3),
    PH(300, 1100, 2400, PHT_F, 1, 1, 3),
    PH(400, 800, 2200, PHT_S, 0, 3, 2), PH(400, 1700, 2600, PHT_S, 0, 3, 2), PH(400, 1900, 2300, PHT_S, 0, 3, 2),
    PH(300, 800, 2200, PHT_S, 1, 2, 2), PH(300, 1700, 2600, PHT_S, 1, 2, 2), PH(300, 1900, 2300, PHT_S, 1, 2, 2),
    PH(400, 900, 2300, PHT_S, 0, 3, 2), PH(700, 1100, 2500, PHT_F, 0, 2, 3), PH(400, 1700, 1900, PHT_S, 0, 3, 2),
    PH(400, 2500, 4000, PHT_S, 0, 3, 1)};
#undef PH
/* their letters (romanised on the panel): a e i o u schwa y ... the click ! */
static const char AL_PHN[] = "aeiouEyUeOmnNlrjwsSfxhzvptkbdgqHT!";
#define AL_NV 10u                                       /* vowels 0..9, consonants 10.. */
#define AL_PAUSE 0x3Fu
/* the earthly-like profiles: vowel mask (10 bits), consonant mask (24 bits, phoneme 10 + i), shapes (bit 0 CV, 1 CVC,
 * 2 CCV, 3 V, 4 CVN), words' syllables min | max << 4, quirks (1 tones, 2 long vowels) */
static const struct { uint16_t v; uint32_t c; uint8_t sh, wl, q; char nm[9]; } AL_LANG[8] = {
    {0x01F, 0x0EB7DA5u, 0x0B, 0x32, 0, "SPANISH"}, {0x09F, 0x03C7DDBu, 0x19, 0x42, 2, "JAPANESE"},
    {0x05F, 0x03FFFFFu, 0x07, 0x31, 0, "SLAVIC"},  {0x015, 0x1BB7EA7u, 0x02, 0x32, 2, "ARABIC"},
    {0x03F, 0x05E7FA7u, 0x03, 0x32, 0, "HINDI"},   {0x07F, 0x0DE47B1u, 0x11, 0x21, 1, "MANDARIN"},
    {0x01F, 0x0CB7FC7u, 0x09, 0x42, 0, "SWAHILI"}, {0x15F, 0x04B6EA3u, 0x03, 0x42, 2, "FINNISH"}};
static const char *const AL_KIND_N[AK_N] = {"MUSIC", "VOICE", "NOISE", "DRONE", "VOICE/MUSIC", "DRONE/VOICE"};
static const uint16_t AL_KIND_C[AK_N] = {0xFE60u, 0xF8B6u, 0xA514u, 0x3E7Fu, 0xFB2Fu, 0x9C9Fu};   /* (the panel's colours) */
/* the knobs' names */
static const char *const AL_BIAS_N[] = {"EVEN", "MUSIC+", "VOICE+", "NOISE+", "DRONE+"};
static const char *const AL_LAYER_N[] = {"ALL", "SOUND", "SND+FX", "SND+MD", "NO MOT", "NO STP", "FX+MOD", "STEPS"};
static const uint8_t AL_LAYER_M[8] = {31, 1, 3, 5, 23, 15, 7, 17};
static const char *const AL_AIR_N[] = {"KEYS", "ON"};

/* ---- the deterministic generator (main loop): a station from (dial, BIAS, WILD, WORLD) */
static uint32_t al_h(uint32_t x) { x ^= x >> 16; x *= 0x7FEB352Du; x ^= x >> 15; x *= 0x846CA68Bu; return x ^ (x >> 16); }
static uint32_t al_r(uint32_t *s) { *s = *s * 1664525u + 1013904223u; return al_h(*s); }
static uint32_t al_n(uint32_t *s, uint32_t n) { return n ? al_r(s) % n : 0u; }
static uint8_t al_sum(const al_gen_t *g)
{
    const uint8_t *b = (const uint8_t *)g;
    uint32_t k, s = g->ver;
    for (k = 16; k < sizeof *g; k++) s = s * 31u + b[k];
    return (uint8_t)((s ^ s >> 8 ^ s >> 16) | 1u);
}
static int al_valid(const al_gen_t *g) { return g->used == AL_USED && g->ver == AL_VER && g->kind < AK_N && g->sum == al_sum(g); }
/* the kind at dial d for BIAS b (the panel's strip, SEEK: cheap) */
static uint32_t al_kind_at(uint32_t d, uint32_t b)
{
    static const uint8_t W[5][AK_N] = {{40, 10, 18, 20, 7, 5}, {80, 5, 8, 10, 5, 2}, {10, 45, 5, 5, 20, 15},
                                       {12, 5, 60, 10, 8, 5}, {10, 5, 8, 60, 2, 15}};
    uint32_t r = al_h(d * 2654435761u ^ 0xA11Eu) % 100u, k;
    for (k = 0; k + 1u < AK_N && r >= W[b % 5u][k]; k++) r -= W[b % 5u][k];
    return k;
}
C2_FN static void al_gen(al_gen_t *g, uint32_t dial, uint32_t bias, uint32_t wild, uint32_t world)   /* (the second segment:
                                                         * al_poll calls it after bt_hw_seg()) */
{
    uint32_t s, k, w = wild & 127u, dens;
    memset(g, 0, sizeof *g);
    g->dial = (uint8_t)dial; g->ver = AL_VER; g->wild = (uint8_t)w; g->world = (uint8_t)world; g->bias = (uint8_t)bias;
    g->seed = al_h(dial * 2654435761u ^ 0x5EEDu);
    s = g->seed ^ w * 0x9E3779B9u;
    g->kind = (uint8_t)al_kind_at(dial, bias);
    g->flav = (uint8_t)al_n(&s, 4);
    /* the sound: three bank formulas and the hybrid's way (its neighbours share A: turning is a gradual walk) */
    g->fa = (uint8_t)(al_h(dial >> 2 ^ 0xF0u) % FVM_NBYTE);
    g->fb = (uint8_t)(al_h(dial >> 2 ^ 0x0Fu) % FVM_NBYTE);
    g->fc = (uint8_t)al_n(&s, FVM_NBYTE);
    g->op = (uint8_t)(dial & 3u ? al_n(&s, w > 40u ? 8u : 5u) : 0u);
    g->sh = (uint8_t)(1u + al_n(&s, 5)); g->wq = (uint8_t)al_n(&s, 4);
    g->mlev = (uint8_t)(g->kind == AK_VOXMUS ? 60 : 110); g->vlev = (uint8_t)(g->kind == AK_DRNVOX ? 70 : 115);
    g->lang[0] = (uint8_t)al_n(&s, 8);                  /* the profile */
    g->lang[1] = (uint8_t)world;                        /* how far from it (WORLD) */
    g->lang[2] = (uint8_t)(al_n(&s, 1u + world) - world / 2u + 128u);   /* F1 / F2 moved (x 4 Hz) */
    g->lang[3] = (uint8_t)(al_n(&s, 1u + world * 2u) - world + 128u);
    g->lang[4] = (uint8_t)(al_r(&s) & (world > 64u ? 15u : world > 32u ? 3u : 0u));   /* quirks: clicks whisper tones robot */
    g->lang[5] = (uint8_t)(3u + al_n(&s, 3));           /* the rate */
    g->vdeg = (int8_t)(al_n(&s, 5) - 2); g->ddeg = (int8_t)(al_n(&s, 3) - 7);
    /* the filter and envelope: musical, WILD opens the ranges */
    g->cut = (uint8_t)(64u + al_n(&s, 30u + w / 4u)); g->res = (uint8_t)al_n(&s, 20u + w / 2u);
    if (AK_VOX(g->kind)) g->cut = (uint8_t)(g->cut / 4u + 96u);   /* (a voice: the formants heard, its filter open) */
    g->atk = (uint8_t)al_n(&s, 4u + w / 16u); g->dec = (uint8_t)(20u + al_n(&s, 60));
    g->envamt = (uint8_t)al_n(&s, 20u + w / 3u); g->drive = (uint8_t)al_n(&s, 1u + w / 2u);
    /* the sends: one when tame, all three wild */
    g->snd[0] = (uint8_t)(10u + al_n(&s, 40u + w / 4u));
    g->snd[1] = (uint8_t)(w > 20u || al_n(&s, 2) ? al_n(&s, 20u + w / 3u) : 0u);
    g->snd[2] = (uint8_t)(w > 60u ? al_n(&s, 10u + w / 3u) : 0u);
    /* 2..4 MOD routes: their depth with WILD, pitch moves in degrees */
    g->nmod = (uint8_t)(2u + (w * 3u) / 128u);
    for (k = 0; k < 4u; k++) {
        uint32_t d = al_n(&s, AD_N);
        int32_t a = (int32_t)(8u + al_n(&s, 16u + w / 3u));
        if (d == AD_PITCH) a = (int32_t)(1u + w / 50u) * 8;   /* (+-1 .. 3 degrees) */
        if (al_r(&s) & 1u) a = -a;
        g->mod[k][0] = (uint8_t)(al_n(&s, AS_N) | al_n(&s, 32) << 3);
        g->mod[k][1] = (uint8_t)d;
        g->mod[k][2] = (uint8_t)(k < g->nmod ? a : 0);
    }
    /* 1..2 motion lanes: a walk of 16 values */
    for (k = 0; k < 2u; k++) {
        uint32_t i, v = 8u;
        g->mdst[k] = (uint8_t)(k && w < 64u ? 0xFFu : al_n(&s, AD_N));
        if (g->mdst[k] == AD_PITCH) g->mdst[k] = AD_CUT;
        for (i = 0; i < 16u; i++) {
            v = (uint32_t)clamp((int32_t)v + (int32_t)al_n(&s, 5u + w / 32u) - (int32_t)(2u + w / 64u), 0, 15);
            g->mot[k][i >> 1] |= (uint8_t)(v << (i & 1u) * 4u);
        }
    }
    /* the steps: density by kind, components by WILD */
    dens = g->kind == AK_DRONE || g->kind == AK_DRNVOX ? 25u : g->kind == AK_NOISE ? 45u : 60u;
    for (k = 0; k < 16u; k++) {
        uint32_t on = (k & 3u) == 0 || al_n(&s, 100) < dens, b = on;
        if (on && al_n(&s, 100) < 20u + w / 4u) b |= 2u;                        /* accent */
        if (on && al_n(&s, 128) < w / 2u) b |= (al_n(&s, 3) + 1u) << 2;          /* ratchet x2 .. x4 */
        if (on && al_n(&s, 128) < w / 3u) b |= (1u + al_n(&s, 4)) << 4;        /* a condition */
        if (on && al_n(&s, 128) < w / 4u) b |= 128u;                           /* RAMP */
        g->st[k][0] = (uint8_t)b;
        g->st[k][1] = (uint8_t)(w < 24u ? 100u : 100u - al_n(&s, 1u + w / 2u)); /* chance */
        g->st[k][2] = (uint8_t)(on && al_n(&s, 128) < 16u + w / 2u ? (uint8_t)(int8_t)((int32_t)al_n(&s, 9) - 4) : 0x80u);
    }
    for (k = 0; k < 4u; k++) g->phr[k] = (uint8_t)(al_r(&s) >> 8);
    g->phr[4] = (uint8_t)(2u + al_n(&s, 3)); g->phr[5] = (uint8_t)(g->kind == AK_VOICE ? 20u + al_n(&s, 60) : 120u + al_n(&s, 200));
    g->phr[6] = (uint8_t)al_n(&s, 4);
    g->layer = 31;
    g->used = AL_USED;
    g->sum = al_sum(g);
}
/* the language's invented name (its first syllables), for the panel */
static void al_lang_name(const al_gen_t *g, char *o)
{
    uint32_t s = g->seed ^ 0x1A46u, n = 0, k;
    for (k = 0; k < 3u; k++) {
        o[n++] = (char)("PTKMNSLVRDGZBQ"[al_n(&s, 14)]);
        o[n++] = (char)("AEIOUY"[al_n(&s, 6)]);
    }
    if (al_n(&s, 2)) o[n++] = (char)("NLQXR"[al_n(&s, 5)]);
    o[n] = 0;
}
/* a phrase (main loop): words of the language's syllables, the intonation in degrees */
static uint32_t al_pick(uint32_t *s, uint32_t mask, uint32_t base, uint32_t n, uint32_t wild)
{
    uint32_t k, c = 0, i;
    if (al_n(s, 128) < wild / 2u) return base + al_n(s, n);   /* (WORLD: from anywhere) */
    for (k = 0; k < n; k++) c += mask >> k & 1u;
    i = al_n(s, c ? c : 1u);
    for (k = 0; k < n; k++) if (mask >> k & 1u && !i--) return base + k;
    return base;
}
static void al_phrase(al_rt_t *r)
{
    const al_gen_t *g = &r->g;
    uint32_t s = (uint32_t)g->phr[0] | (uint32_t)g->phr[1] << 8 | (uint32_t)g->phr[2] << 16 | (uint32_t)g->phr[3] << 24;
    uint32_t L = g->lang[0] & 7u, m = g->lang[1], nw, n = 0, w, syl = 0;
    int32_t deg = 2 + (int32_t)(g->phr[6] & 1u);
    s ^= (uint32_t)r->phk * 0x9E3779B9u ^ (uint32_t)g->evo * 0x85EBCA77u;
    nw = 2u + al_n(&s, g->phr[4]);
    for (w = 0; w < nw && n + 6u < AL_NPH; w++) {
        uint32_t ns = (AL_LANG[L].wl & 15u) + al_n(&s, 1u + (AL_LANG[L].wl >> 4) - (AL_LANG[L].wl & 15u)), y;
        for (y = 0; y < ns && n + 5u < AL_NPH; y++, syl++) {
            uint32_t sh, k, t = AL_LANG[L].sh, q = AL_LANG[L].q | (g->lang[4] & 4u ? 1u : 0u);
            for (k = 0, sh = 0; k < 5u; k++) if (t >> k & 1u && !al_n(&s, 2u)) sh = k;
            if (!(t >> sh & 1u)) for (sh = 0; !(t >> sh & 1u) && sh < 4u; sh++) {}
            if ((g->lang[4] & 1u) && !al_n(&s, 6)) { r->pp[n] = (int8_t)deg; r->ph[n++] = 33; }   /* (a click) */
            if (sh != 3u) { r->pp[n] = (int8_t)deg; r->ph[n++] = (uint8_t)al_pick(&s, AL_LANG[L].c, AL_NV, 24, m); }
            if (sh == 2u) { r->pp[n] = (int8_t)deg; r->ph[n++] = (uint8_t)(al_n(&s, 2) ? 14 : 13); }   /* (C + r / l) */
            r->pp[n] = (int8_t)deg;
            r->ph[n++] = (uint8_t)al_pick(&s, AL_LANG[L].v, 0, AL_NV, m) | (q & 2u && !al_n(&s, 3) ? 0x40u : 0u);
            if (sh == 1u) { r->pp[n] = (int8_t)deg; r->ph[n++] = (uint8_t)al_pick(&s, AL_LANG[L].c, AL_NV, 24, m); }
            if (sh == 4u) { r->pp[n] = (int8_t)deg; r->ph[n++] = 11; }
            /* the contour: a statement falls, a question (contour 2) rises at the end, tones jump */
            deg += q & 1u ? (int32_t)al_n(&s, 5) - 2 : (syl & 1u) ? -1 : 0;
            deg = clamp(deg, -3, 5);
        }
        r->pp[n] = (int8_t)deg;
        r->ph[n++] = AL_PAUSE;
    }
    if ((g->phr[6] & 3u) == 2u && n > 2u) r->pp[n - 2u] = (int8_t)(r->pp[n - 2u] + 3);
    r->np = (uint8_t)n;
}

/* ---- the music: a hybrid of the bank's formulas as text (main loop), compiled, judged, published to the part's slot */
static uint32_t al_subst(char *o, uint32_t cap, const char *s, const char *with)   /* each lone `t` -> with */
{
    uint32_t n = 0;
    const char *p, *w;
    for (p = s; *p && n + 1u < cap; p++) {
        int lone = *p == 't' && (p == s || !gq_word(p[-1])) && !gq_word(p[1]);
        if (lone) for (w = with; *w && n + 1u < cap; w++) o[n++] = *w;
        else o[n++] = *p;
    }
    o[n] = 0;
    return !*p;
}
static void al_cat(char *o, uint32_t cap, const char *a) { str_cat(o, a, cap - str_len(o)); }
#define AL_SCRATCH 968u                                 /* (al_text's room: A, B, the cross-fed text, the result) */
static void al_text(const al_gen_t *g, char *o, uint32_t cap, char *sc)   /* sc: 712 B of scratch */
{
    char *A = sc, *B = sc + 256;
    char w[48];
    uint32_t op = g->op & 7u, n;
    n = fvm_bank_to(g->fa % FVM_NBYTE, A); A[n] = 0;
    n = fvm_bank_to((op == 6u ? g->fc : g->fb) % FVM_NBYTE, B); B[n] = 0;
    o[0] = 0;
    if (op == 0u || str_len(A) + str_len(B) + 16u >= cap) { str_cpy(o, A, cap); return; }
    if (op == 5u) {                                     /* a time warp */
        str_cpy(w, "(t*", sizeof w); fmt_cat(w, 3 + (int32_t)g->wq); al_cat(w, sizeof w, ">>");
        fmt_cat(w, 1 + (int32_t)(g->wq & 1u)); al_cat(w, sizeof w, ")");
        if (!al_subst(o, cap, A, w)) str_cpy(o, A, cap);
        return;
    }
    if (op == 6u) {                                     /* t cross-fed by C */
        if (str_len(A) * 2u + str_len(B) + 20u >= cap) { str_cpy(o, A, cap); return; }
        str_cpy(w, "(t^((", sizeof w);
        n = 0;
        {
            char *T = sc + 512;
            str_cpy(T, w, 200); al_cat(T, 200, B); al_cat(T, 200, ")&");
            fmt_cat(T, 8 << (g->wq & 3u)); al_cat(T, 200, "))");
            if (!al_subst(o, cap, A, T)) str_cpy(o, A, cap);
        }
        return;
    }
    al_cat(o, cap, "("); al_cat(o, cap, A); al_cat(o, cap, ")");
    al_cat(o, cap, op == 1u ? "^" : op == 2u ? "|" : op == 3u ? "+" : op == 4u ? "^" : "-");
    al_cat(o, cap, "(("); al_cat(o, cap, B); al_cat(o, cap, ")");
    if (op == 2u || op == 4u) { al_cat(o, cap, ">>"); fmt_cat(o + str_len(o), (int32_t)g->sh); }
    al_cat(o, cap, ")");
}
/* compile and judge the station's music into w (0: refused); the judge: some variety over a stretch of t */
static int al_compile(gq_work_t *w, const char *s)
{
    uint32_t T[32], Y[32], k, d = 0, a, b;
    fvm_env_t en;
    if (fvm_compile(&w->cc, FVM_FULL(&w->pg), s, str_len(s), 0) || w->pg.p.nstate > LOFI_NSTATE) return 0;
    if (w->pg.p.ty == FT_FIX) return 0;                 /* (BYTE's: a byte a sample) */
    memset(&en, 0, sizeof en); memset(w->st, 0, sizeof w->st);
    for (k = 0; k < 32u; k++) T[k] = k * 997u + 4096u;
    en.arr[FA_T] = T; en.state = w->st;
    formula_run_r(&w->pg.p, &en, &w->sc, 32, Y);       /* (through a register: its reach) */
    a = Y[0] & 255u; b = a;
    for (k = 1; k < 32u; k++) { uint32_t y = Y[k] & 255u; d += y != (Y[k - 1u] & 255u); a = y < a ? y : a; b = y > b ? y : b; }
    return d >= 6u && b - a >= 24u;
}
static void al_music(gq_work_t *w, uint32_t tr)
{
    al_rt_t *r = &al_rt[tr];
    char *sc = (char *)(void *)(w + 1), *txt = sc + 712;   /* (the project scratch past the compiler's work: project.c) */
    al_text(&r->g, txt, 256, sc);
    if (!al_compile(w, txt)) {                          /* refused: A alone, else a plain saw */
        uint32_t n = fvm_bank_to(r->g.fa % FVM_NBYTE, txt); txt[n] = 0;
        if (!al_compile(w, txt)) { str_cpy(txt, "t*(t>>10&5)", 256); if (!al_compile(w, txt)) return; }
    }
    MATH_PUBLISH_LOCK();
    {
        fvm_prog_t *d = lofi_slot(tr);
        fvm_ins_t *ins = d->ins;
        memcpy(ins, w->pg.ins, w->pg.p.n * sizeof *ins);
        *d = w->pg.p; d->ins = ins; d->cap = FVM_MAXINS;
        lofi_prg_id[tr] = r->want;
        r->pid = r->want;
    }
    MATH_PUBLISH_UNLOCK();
}

/* ---- the captures: the part's COMB line */
static al_gen_t *al_cap(uint32_t tr, uint32_t k) { return (al_gen_t *)(void *)comb_buf[tr % NTRK] + k % AL_NCAP; }
static const uint8_t *al_cap_get(uint32_t tr, uint32_t k) { return al_valid(al_cap(tr, k)) ? (const uint8_t *)al_cap(tr, k) : 0; }
static void al_cap_put(uint32_t tr, uint32_t k, const uint8_t *b)
{
    al_gen_t *g = al_cap(tr, k);
    if (b) memcpy(g, b, sizeof *g);
    if (!b || !al_valid(g)) memset(g, 0, sizeof *g);
}
static void al_caps_clear(uint32_t tr) { memset(comb_buf[tr % NTRK], 0, AL_NCAP * sizeof(al_gen_t)); }
static uint32_t al_caps_mask(uint32_t tr)
{
    uint32_t k, m = 0;
    for (k = 0; k < AL_NCAP; k++) m |= (uint32_t)(al_cap_get(tr, k) != 0) << k;
    return m;
}

/* ---- the keys (seq.c key_on / key_off through clay.c clay_kb): the selected ALIEN part's. A white: its capture chosen
 * (the note plays it: tap = play), the release the main loop's (capture); a black: an action, no note */
enum { AE_SEEKD = 1, AE_SEEKU, AE_BLEED, AE_CORR, AE_FREEZE, AE_EVOLVE, AE_KEEP, AE_UNDO, AE_BIASD, AE_BIASU, AE_SHIFT };
static const uint8_t AL_BK[27] = {0, AE_SEEKD, 0, AE_SEEKU, 0, AE_BLEED, 0, 0, AE_CORR, 0, AE_FREEZE, 0, 0, AE_EVOLVE, 0,
                                  AE_KEEP, 0, AE_UNDO, 0, 0, AE_BIASD, 0, AE_BIASU, 0, 0, AE_SHIFT, 0};
static int al_kb(uint32_t k, track_t *t, int op)
{
    uint32_t tr = song.sel % NTRK, b;
    al_rt_t *r = &al_rt[tr];
    if (t != &trk[tr] || t->eng_req != ENGI_ALIEN || song.grid || k >= 27u)
        return 0;
    b = AL_BK[k];
    if (!b) {                                           /* a white */
        uint32_t wi = key_place(k);
        if (op && r->shift) { if (r->evn < 4u) r->ev[r->evn++] = (uint8_t)(0x40u | wi); kb_on[k] = 1; return 1; }   /* (clear) */
        if (op) { r->hold = (uint8_t)(wi + 1u); r->turned = 0; if (r->evn < 4u) r->ev[r->evn++] = (uint8_t)(0x20u | wi); }
        else if (r->hold == wi + 1u && r->evn < 4u) r->ev[r->evn++] = (uint8_t)(0x30u | wi);
        if (t->p[P_E7]) { kb_on[k] = (uint8_t)op; kb_sn[k] = 0; return 1; }   /* (AIR: the radio sounds, no note) */
        return 0;
    }
    kb_on[k] = (uint8_t)op;
    kb_sn[k] = 0;
    if (b == AE_SHIFT) r->shift = (uint8_t)op;
    else if (b == AE_BLEED || b == AE_CORR || b == AE_FREEZE) r->fx = (uint8_t)(op ? r->fx | 1u << (b - AE_BLEED) : r->fx & ~(1u << (b - AE_BLEED)));
    if (op && r->evn < 4u) r->ev[r->evn++] = (uint8_t)b;
    if (op) clay_kev(tr, 6u, b, r->sel, 1u);
    else if (clay_ke.kind == 6u) clay_ke.held = 0;
    return 1;
}
/* the card: what the key did (clay.c clay_card_text) */
static const char *const AL_ACT_N[] = {"", "SEEK <", "SEEK >", "BLEED", "CORRUPT", "FREEZE", "EVOLVE", "KEEP", "UNDO",
                                      "BIAS <", "BIAS >", "SHIFT", "CAPTURED", "PLAY", "CLEARED", "EMPTY"};
static int al_card(char *a, char *b)
{
    const al_rt_t *r = &al_rt[clay_ke.tr % NTRK];
    uint32_t c = clay_ke.a % 16u;
    char nm[10];
    str_cpy(a, AL_ACT_N[c], 24);
    if (c >= 12u) { str_cat(a, " ", 24 - str_len(a)); fmt_cat(a, (int32_t)clay_ke.b + 1); }
    if (c == 9u || c == 10u) { str_cat(a, " ", 24 - str_len(a)); str_cat(a, AL_BIAS_N[clamp(trk[clay_ke.tr % NTRK].p[P_E1], 0, 4)], 24 - str_len(a)); }
    str_cpy(b, AL_KIND_N[r->g.kind % AK_N], 40);
    if (AK_VOX(r->g.kind)) { al_lang_name(&r->g, nm); str_cat(b, " \xB7 ", 40 - str_len(b)); str_cat(b, nm, 40 - str_len(b)); }
    if (c == 12u) str_cat(b, " \xB7 128 B", 40 - str_len(b));
    if (c == 7u) str_cpy(b, "THE LAYER BAKED IN THE PART", 40);
    return 1;
}

/* ---- KEEP: the station's layer baked into the part (sends, filter, MOD routes, steps); UNDO the project's undo */
/* the project's undo (project.c; a build without it, a host test's: none) */
static void (*const al_undo_mark)(void);
static int (*const al_undo_do)(void);
static int32_t al_deg(const track_t *t, int32_t n, int32_t d) { return d ? clamp(scale_steps(t, n, d), 0, 127) : n; }
static void al_keep(track_t *t, al_rt_t *r)
{
    static const uint8_t MSRC[AS_N] = {MS_LFO, MS_LFO, MS_NOISE, MS_ENV, MS_STEP};
    static const uint8_t MDST[AD_N] = {MD_CUT, MD_PITCH, MD_AMP, MD_SHP, MD_PAN, MD_REV, MD_DLY, MD_E1 + 5u};
    const al_gen_t *g = &r->g;
    uint32_t k, j = 0, lay = AL_LAYER_M[clamp(t->p[P_E6], 0, 7)] & g->layer;
    if (al_undo_mark) al_undo_mark();
    MATH_PUBLISH_LOCK();
    if (lay & AL_LFX)
        for (k = 0; k < 3u; k++) t->p[P_REV - (k == 1u) - 2 * (k == 2u)] =
            (int16_t)clamp(t->p[P_REV - (k == 1u) - 2 * (k == 2u)] + g->snd[k], 0, 127);
    t->p[P_FCUT] = (int16_t)g->cut; t->p[P_FRES] = (int16_t)g->res;
    if (lay & AL_LMOD)
        for (k = 0; k < g->nmod && k < 4u && j < 4u; k++) {
            uint32_t sl;
            for (sl = 0; sl < 4u && t->p[P_M1SRC + 3u * sl]; sl++) {}
            if (sl == 4u || !g->mod[k][2]) continue;
            t->p[P_M1SRC + 3u * sl] = MSRC[g->mod[k][0] % AS_N];
            t->p[P_M1DST + 3u * sl] = MDST[g->mod[k][1] % AD_N];
            t->p[P_M1AMT + 3u * sl] = (int16_t)(int8_t)g->mod[k][2];
            j++;
        }
    if (lay & AL_LSTP)
        for (k = 0; k < 16u; k++) {
            step_t *s = &t->step[k];
            const uint8_t *q = g->st[k];
            memset(s, 0, sizeof *s);
            if (!(q[0] & 1u)) { s->time = ST_REST; continue; }
            s->n = 1; s->time = ST_NOTE; s->vel = (uint8_t)(q[0] & 2u ? 120 : 96);
            s->note[0] = (uint8_t)al_deg(t, 60 + clamp(t->p[P_ROOT], 0, 11), q[2] == 0x80u ? 0 : (int8_t)q[2]);
            s->flags = (uint8_t)((q[0] & 2u ? SF_ACCENT : 0u) | (uint32_t)(q[0] >> 2 & 3u) << SF_RATCH_SH);
            s->probability = (uint8_t)(q[1] >= 100u ? 0u : q[1]);
        }
    if (lay & AL_LSTP) t->p[P_SLEN] = 16;
    t->p[P_E6] = 1;                                     /* (LAYER SOUND: what is baked not doubled) */
    MATH_PUBLISH_UNLOCK();
}

/* ---- the main loop's ALIEN work (engines.c math_poll_ws) */
static void al_from_func(track_t *t)                    /* a MATH WAVE FUNC (a store's, the editor's): ALIEN */
{
    uint32_t k;
    MATH_PUBLISH_LOCK();
    t->eng_req = ENGI_ALIEN;
    t->preset = 0;
    for (k = 0; k < 8u; k++) t->p[P_E0 + k] = ENG_ALIEN.edit[k].def;
    MATH_PUBLISH_UNLOCK();
}
static void al_from_func_p(int16_t *p) { for (uint32_t k = 0; k < 8u; k++) p[P_E0 + k] = ENG_ALIEN.edit[k].def; }
static void al_take(uint32_t tr, al_rt_t *r)            /* the station now in r->g: its phrase from the start, its music */
{
    r->gver++;
    r->phk = 0;
    al_phrase(r);
    r->cur = 0; r->pt = 0; r->gap = 8; r->need = 0;
    r->want = (uint16_t)(0x800u | (++r->kw & 0x3FFu));
    (void)tr;
}
static __attribute__((noinline)) void al_poll(gq_work_t *w)
{
    uint32_t tr;
    if (!bt_hw_seg()) return;                           /* (the generator in the second segment: none without it) */
    for (tr = 0; tr < NTRK; tr++) {
        track_t *t = &trk[tr];
        al_rt_t *r = &al_rt[tr];
        uint32_t d, b, wi, wo, kd, e, i;
        if (t->eng_req != ENGI_ALIEN) { r->init = 0; continue; }
        d = (uint32_t)(t->p[P_E0] + 128) & 255u; b = (uint32_t)clamp(t->p[P_E1], 0, 4);
        wi = (uint32_t)clamp(t->p[P_E2], 0, 127); wo = (uint32_t)clamp(t->p[P_E4], 0, 127);
        kd = d | b << 8 | wi << 11 | wo << 18;
        if (!r->init) {                                 /* (a part becoming ALIEN: its state from zero, the dial's station) */
            MATH_PUBLISH_LOCK();
            fvm_asks[NTRK + tr].pg = 0;
            MATH_PUBLISH_UNLOCK();
            memset(r, 0, sizeof *r);
            r->init = 1; r->sel = 0xFFu;
            al_gen(&r->g, d, b, wi, wo);
            al_take(tr, r);
            r->knobs = kd;                              /* (the knobs it was made with) */
        }
        for (i = 0; i < r->evn && i < 4u; i++) {      /* the keys' events */
            e = r->ev[i];
            if (e >= 0x20u) {
                uint32_t k = e & 15u;
                if ((e & 0xF0u) == 0x40u) { al_cap_put(tr, k, 0); clay_kev(tr, 6u, 14u, k, 0u); if (r->sel == k) r->sel = 0xFFu; }
                else if ((e & 0xF0u) == 0x20u) {       /* white down: its capture plays (a copy) */
                    if (al_cap_get(tr, k)) { memcpy(&r->g, al_cap(tr, k), sizeof r->g); r->sel = (uint8_t)k; al_take(tr, r); }
                } else {                                /* white up: tuned while held, or an empty slot: captured */
                    if (r->turned || !al_cap_get(tr, k)) {
                        r->g.layer = AL_LAYER_M[clamp(t->p[P_E6], 0, 7)];
                        r->g.sum = al_sum(&r->g);
                        al_cap_put(tr, k, (const uint8_t *)&r->g);
                        r->sel = (uint8_t)k;
                        clay_kev(tr, 6u, 12u, k, 0u);
                    } else clay_kev(tr, 6u, 13u, k, 0u);
                    r->hold = 0;
                }
                continue;
            }
            if (e == AE_SEEKD || e == AE_SEEKU) {       /* the next station of the kind BIAS favours (any, EVEN) */
                uint32_t want = b ? (b == 1u ? AK_MUSIC : b == 2u ? AK_VOICE : b == 3u ? AK_NOISE : AK_DRONE) : 0xFFu, n;
                for (n = 1; n < 256u; n++) {
                    uint32_t x = (d + (e == AE_SEEKU ? n : 256u - n)) & 255u, kk = al_kind_at(x, b);
                    if (want == 0xFFu ? kk != r->g.kind : kk == want || (want == AK_VOICE && AK_VOX(kk))) { t->p[P_E0] = (int16_t)((int32_t)x - 128); break; }
                }
            } else if (e == AE_EVOLVE) { r->g.evo++; r->g.op = (uint8_t)((r->g.op + 1u) & 7u); r->g.sum = al_sum(&r->g); al_take(tr, r); }
            else if (e == AE_KEEP) al_keep(t, r);
            else if (e == AE_UNDO && al_undo_do) (void)al_undo_do();
            else if (e == AE_BIASD || e == AE_BIASU) t->p[P_E1] = (int16_t)clamp(t->p[P_E1] + (e == AE_BIASU ? 1 : -1), 0, 4);
        }
        r->evn = 0;
        d = (uint32_t)(t->p[P_E0] + 128) & 255u; b = (uint32_t)clamp(t->p[P_E1], 0, 4);
        kd = d | b << 8 | wi << 11 | wo << 18;
        if (kd != r->knobs) {                           /* the dial turned (or a knob): back to the radio, a new
                                                         * station; a white held: it is that key's to capture */
            if (r->hold) r->turned = 1;
            r->sel = 0xFFu;
            al_gen(&r->g, d, b, wi, wo);
            al_take(tr, r);
        }
        r->knobs = kd;
        if (r->need) { r->phk++; al_phrase(r); r->need = 0; }
        if (AK_MUS(r->g.kind) && (r->pid != r->want || lofi_prg_id[tr] != r->want)) al_music(w, tr);
    }
}

/* ---- the audio: once a block a part (the engine's block hook), before its voices */
static __attribute__((noinline)) void al_block(track_t *t)
{
    uint32_t tr = (uint32_t)(t - trk) % NTRK, k, lay, P, rate, stp;
    al_rt_t *r = &al_rt[tr];
    const al_gen_t *g = &r->g;
    int32_t src[AS_N], m[AD_N] = {0};
    if (!r->init || g->used != AL_USED) { al_on &= (uint8_t)~(1u << tr); return; }
    lay = AL_LAYER_M[clamp(t->p[P_E6], 0, 7)] & (g->layer | AL_LSND);
    P = lofi_sync(&rate);
    stp = P >> 11 & 15u;
    /* the steps: the station's envelope (a hit at each step that plays, its ratchets, chance, conditions, RAMP, lock) */
    if ((lay & AL_LSTP) && song.playing) {
        uint32_t bar = P >> 15, sub = P & 2047u;
        if (stp != r->lstep) {
            const uint8_t *q = g->st[stp];
            uint32_t h = al_h(g->seed ^ (bar * 16u + stp) * 2654435761u), c = q[0] >> 4 & 7u, ok = q[0] & 1u;
            r->lstep = (uint8_t)stp;
            if (ok && q[1] < 100u && h % 100u >= q[1]) ok = 0;
            if (c == 1u) ok &= !(bar & 1u); else if (c == 2u) ok &= bar & 1u; else if (c == 3u) ok &= !(bar & 3u);
            else if (c == 4u) ok &= (bar & 3u) == 3u;
            r->rn = (uint8_t)(ok ? (q[0] >> 2 & 3u) + 1u : 0u); r->ri = 0;
            r->lock = (int8_t)(q[2] == 0x80u ? r->lock : (int8_t)q[2]);
        }
        if (r->ri < r->rn && sub >= r->ri * 2048u / r->rn) {   /* a hit (each ratchet's), RAMP: rising */
            const uint8_t *q = g->st[stp];
            int32_t v = q[0] & 2u ? 32767 : 24000;
            if (q[0] & 128u) v = v * (int32_t)(r->ri + 1u) / (int32_t)r->rn;
            r->envt = v; r->env = r->env > v / 4 ? r->env : v / 4; r->ri++;
        }
        r->envt -= mulq15(r->envt, (20 + (127 - g->dec) * 3) >> (AK_MUS(g->kind) || g->kind == AK_NOISE ? 0 : 1));
        if (AK_VOX(g->kind) || AK_DRN(g->kind)) r->envt = r->envt > 9000 ? r->envt : 9000;   /* (a voice, a drone: never
                                                         * gone between the hits, the radio on underneath) */
        r->env += (r->envt - r->env) >> (1 + g->atk / 4);
    } else {
        r->lstep = 0xFF; r->envt = 32767;
        r->env += (32767 - r->env) >> 3;
        if (!(lay & AL_LSTP)) r->lock = 0;
    }
    /* the MOD routes and the motion lanes (their sources from the song's clock: no state) */
    src[AS_LFO] = sine_i(mns_clk * (uint32_t)(1u + (g->mod[0][0] >> 3)) << 21);
    src[AS_TRI] = osc_tri(mns_clk * (uint32_t)(1u + (g->mod[1][0] >> 3)) << 20);
    src[AS_RND] = drift_noise(g->seed, mns_clk, 6u);
    src[AS_ENV] = r->env;
    src[AS_STEP] = (int32_t)stp * 4369 - 32767;
    if (lay & AL_LMOD)
        for (k = 0; k < 4u; k++) {
            int32_t a = (int8_t)g->mod[k][2];
            if (a) m[g->mod[k][1] % AD_N] += (src[g->mod[k][0] % AS_N] * a) >> 6;
        }
    if (lay & AL_LMOT)
        for (k = 0; k < 2u; k++)
            if (g->mdst[k] < AD_N) m[g->mdst[k]] += ((int32_t)(g->mot[k][stp >> 1] >> (stp & 1u) * 4u & 15u) - 8) * 3072;
    for (k = 0; k < AD_N; k++) r->mv[k] = (int16_t)clamp(m[k], -32767, 32767);
    al_on = (uint8_t)((al_on & ~(1u << tr)) | (lay & (AL_LFX | AL_LMOD | AL_LMOT) ? 1u << tr : 0u));
    r->gain = clamp(32767 + r->mv[AD_LEVEL] / 2, 0, 32767);
    /* the voice: its phrase, a phoneme at a time, the formants glided (coarticulation); CORRUPT jitters them */
    if (AK_VOX(g->kind)) {
        uint32_t corr = (uint32_t)clamp(t->p[P_E5] + (r->fx & 2u ? 90 : 0) + r->mv[AD_CORR] / 400, 0, 127), p = AL_PAUSE, ty = 0;
        int32_t tf[3] = {500, 1500, 2500}, tav = 0, tan_ = 0, sp;
        if (r->gap) {
            if (--r->gap == 0 && r->need) r->gap = 1;  /* (the next phrase not yet made) */
        } else if (r->np) {
            p = r->ph[r->cur % AL_NPH];
            if (!(r->fx & 4u) && ++r->pt >= (uint32_t)((AL_PH[p & 63u][3] >> 5) + (p & 0x40u ? 4u : 1u)) * g->lang[5] * 4u / (p == AL_PAUSE ? 1u : 2u)) {
                r->pt = 0;
                if (++r->cur >= r->np) { r->cur = 0; r->gap = (uint16_t)(g->phr[5] * 6u); r->need = 1; }
            }
        }
        if (p != AL_PAUSE && !r->gap) {
            const uint8_t *q = AL_PH[p & 63u];
            ty = q[3] & 3u;
            tf[0] = q[0] * 10 + ((int32_t)g->lang[2] - 128) * 4 * (ty == PHT_V);
            tf[1] = q[1] * 10 + ((int32_t)g->lang[3] - 128) * 4 * (ty == PHT_V);
            tf[2] = q[2] * 20;
            tav = q[3] & 4u ? (ty == PHT_V ? 26000 : ty == PHT_N ? 16000 : 9000) : 0;
            tan_ = (int32_t)(q[3] >> 3 & 3u) * 6000;
            if (ty == PHT_S && r->pt < 2u) tav = tan_ = 0;   /* (a stop: closed, then the burst) */
            if (g->lang[4] & 2u) { tan_ += tav / 3; tav = tav / 3; }   /* (whispered) */
            r->pdeg = (int8_t)(r->pp[r->cur % AL_NPH] + g->vdeg);
        }
        if (corr && (al_h(mns_clk ^ g->seed) & 127u) < corr) { tf[0] ^= 0x60; tf[1] ^= (int32_t)(al_h(mns_clk) & 0x3F0u); }
        sp = ty == PHT_V ? 2 : 1;
        for (k = 0; k < 3u; k++) {
            int32_t f = clamp(tf[k] + (k ? r->mv[AD_TIMBRE] / 40 : 0), 150, 5200), r2, cw;
            uint32_t inc;
            r->f[k] = (int16_t)(r->f[k] + ((f - r->f[k]) >> sp));
            inc = (uint32_t)r->f[k] * 97391u;             /* (2^32 / 44100: Hz to a phase step) */
            cw = sine_i(inc + 0x40000000u);              /* cos */
            r2 = 16384 - (int32_t)((70u + 40u * k) * 1167u >> 10);   /* r = 1 - pi B / FS (Q14), B 70 .. 150 Hz */
            r->c1[k] = (int16_t)((r2 * cw) >> 14);                 /* 2 r cos (Q14: r Q14 x cos Q15 / 2^14) */
            r->c2[k] = (int16_t)((r2 * r2) >> 14);                 /* r^2 */
            r->gn[k] = (int16_t)((16384 - r2) * (k ? 2 : 3));
        }
        r->av = (int16_t)(r->av + ((tav - r->av) >> sp));
        r->an = (int16_t)(r->an + ((tan_ - r->an) >> sp));
    }
    /* AIR: the radio always on (a voice of its own at the root, held), off: let go */
    if (t->p[P_E7] && !t->p[P_MUTE]) {
        uint32_t any = 0;
        for (k = 0; k < NVOICE; k++) any |= t->v[k].active && t->v[k].gate;
        if (!any) { r->airn = (uint8_t)(60 + clamp(t->p[P_ROOT], 0, 11)); r->air = 1; trk_note_on(t, r->airn, 100); }
    } else if (r->air) { r->air = 0; trk_note_off(t, r->airn); }
}

/* the part's station layer in the matrix (mod.c mod_begin, held for the block): its sends added to the part's, its
 * MOD and motion on the part's CUTOFF and PAN */
static void al_off(track_t *t, mod_t *mp, int32_t *off, uint32_t id, int32_t x)
{
    uint32_t j;
    for (j = 0; j < mp->nk && mp->kid[j] != id; j++) {}
    if (j == mp->nk) {
        if (j >= NMSLOT + 9u) return;                   /* (full: the slots, LIFE's, CLAY's took them) */
        mp->kid[j] = (uint8_t)id; mp->keep[j] = t->p[id]; off[j] = 0; mp->nk++;
    }
    off[j] += x;
}
static void al_mod(track_t *t, mod_t *mp, int32_t *off)
{
    uint32_t tr = (uint32_t)(t - trk) % NTRK, lay;
    const al_rt_t *r = &al_rt[tr];
    if (t->engine != ENGI_ALIEN) { al_on &= (uint8_t)~(1u << tr); return; }
    lay = AL_LAYER_M[clamp(t->p[P_E6], 0, 7)] & r->g.layer;
    if (lay & AL_LFX) {
        al_off(t, mp, off, P_REV, r->g.snd[0] + (r->mv[AD_REV] >> 9));
        al_off(t, mp, off, P_DLY, r->g.snd[1] + (r->mv[AD_DLY] >> 9));
        if (r->g.snd[2]) al_off(t, mp, off, P_CHOR, r->g.snd[2]);
    }
    if (r->mv[AD_PAN]) al_off(t, mp, off, P_PAN, r->mv[AD_PAN] >> 9);
    mp->cut += r->mv[AD_CUT] >> 3;
}

/* ---- a voice */
static void al_note_on(track_t *t, voice_t *v)
{
    uint32_t tr = (uint32_t)(t - trk) % NTRK, vi = (uint32_t)(v - t->v) & 1u;
    v->ph[0] = v->ph[1] = 0; v->ph[2] = 0x1234567u + (uint32_t)(v - t->v) * 977u;
    memset(v->s, 0, sizeof v->s);
    memset(al_rt[tr].vs[vi] + 0, 0, sizeof al_rt[tr].vs[vi]);
}
/* degree d over note n onto the part's scale (CHR: semitones), as a 1/16-semitone offset */
static int32_t al_dp(const track_t *t, int32_t n, int32_t d) { return (al_deg(t, n, d) - n) * 16; }
static void al_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    uint32_t tr = (uint32_t)(t - trk) % NTRK, vi = (uint32_t)(v - t->v) & 1u, i, kind, vinc = 0, lf = v->ph[2] | 1u;
    al_rt_t *r = &al_rt[tr];
    const al_gen_t *g = &r->g;
    int32_t *vs = r->vs[vi], base = v->note, p16 = m->pitch16, dp, ic1, ic2, st = clamp(t->p[P_E3], 0, 127), cw;
    int32_t env = mulq15(r->env, r->gain), corr = clamp(t->p[P_E5] + (r->fx & 2u ? 90 : 0), 0, 127);
    int32_t y = v->s[4], nz = v->s[5], Y[LOFI_N], dinc[3] = {0, 0, 0};
    uint32_t ph1 = v->ph[1];
    tsvf_t f;
    if (!r->init || g->used != AL_USED || !n) return;
    if (n > LOFI_N) n = LOFI_N;
    kind = g->kind;
    if (r->air && v->note == r->airn && hm_on(t)) base = hm_move(t, base, hm_shift(t));   /* (AIR: SCL > HARMONY's chord) */
    dp = al_dp(t, base, r->lock + (r->mv[AD_PITCH] >> 13)) + (base - v->note) * 16;   /* (the lock, the MOD: degrees) */
    cw = (g->cut << 8) + m->cutoff - (64 << 8) + (r->mv[AD_CUT] >> 2) + (((r->env * g->envamt) >> 15) << 8);
    tsvf_coef(&f, clamp(cw, 20 << 8, 127 << 8), g->res);
    ic1 = vs[6]; ic2 = vs[7];
    /* MUSIC: the formula at the note's pitch (its t ~8 kHz at C4), a byte a sample, smoothed (FREEZE: its time held;
     * CORRUPT: bits flipped now and then) */
    if (AK_MUS(kind) && lofi_prg_id[tr] == r->pid && lofi_prg[tr].n) {
        uint32_t T[LOFI_N], tq = (uint32_t)v->s[2], tinc = pitch_inc((uint32_t)clamp(p16 + dp, 0, 2047)) >> 11, x = 0;
        fvm_env_t en = {{T, 0, 0, 0, 0}, {0}, &v->s[6]};
        if (r->fx & 4u) tinc = 0;
        for (i = 0; i < n; i++) { T[i] = tq >> 16; tq += tinc; }
        if (corr && (al_h(tq >> 14 ^ g->seed) & 127u) < (uint32_t)corr) x = al_h(tq >> 13) & 0x8Fu;
        en.u[FU_NOTE] = v->note; en.u[FU_VEL] = v->vel;
        lofi_run(lofi_slot(tr), &en, &lofi_work[MC_CPU() & 1u], n, (uint32_t *)Y);
        for (i = 0; i < n; i++) {
            y += ((int32_t)((((uint32_t)Y[i] ^ x) & 255u) * 256u) - 32640 - y) >> 1;
            Y[i] = (y * g->mlev) >> 7;
        }
        v->s[2] = (int32_t)tq;
    } else
        memset(Y, 0, n * sizeof *Y);
    if (AK_VOX(kind)) {                                 /* the syllable's degree over the step's */
        int32_t q = r->pdeg && !(g->lang[4] & 8u) ? al_dp(t, base, r->pdeg + r->lock) - al_dp(t, base, r->lock) : 0;   /* (robot: flat) */
        vinc = cents_inc(p16 + dp + q, 0, 0);
    }
    if (AK_DRN(kind))                                   /* three voices on the scale's degrees: root, third / fourth, fifth */
        for (i = 0; i < 3u; i++)
            dinc[i] = (int32_t)pitch_inc((uint32_t)clamp(p16 + dp + al_dp(t, base, g->ddeg + (int32_t)(i ? i * 2u + (g->flav & 1u) - 1u : 7u)) +
                                                         (int32_t)i * 2 + r->mv[AD_TIMBRE] / 4096, 0, 2047));
    for (i = 0; i < n; i++) {
        int32_t s = Y[i];
        if (AK_VOX(kind) && (r->av | r->an)) {          /* the voice: a glottal pulse and noise through three formants */
            int32_t gl, ex, o = 0, k2;
            ph1 += vinc;
            gl = ph1 < 0xB0000000u ? (int32_t)(ph1 >> 20) - 1408 : -1408;
            lf ^= lf << 13; lf ^= lf >> 17; lf ^= lf << 5;
            ex = (gl * r->av + ((int32_t)(lf >> 21) - 1024) * r->an) >> 15;
            for (k2 = 0; k2 < 3; k2++) {
                int32_t y0 = (r->gn[k2] * ex + r->c1[k2] * vs[2 * k2] - r->c2[k2] * vs[2 * k2 + 1]) >> 14;
                y0 = clamp(y0, -60000, 60000);
                vs[2 * k2 + 1] = vs[2 * k2]; vs[2 * k2] = y0;
                o += y0 >> k2;
            }
            s += (o * g->vlev) >> 4;
        }
        if (AK_DRN(kind)) {
            uint32_t a = v->ph[0] += (uint32_t)dinc[0], b = (uint32_t)(v->s[0] += dinc[1]), c = (uint32_t)(v->s[1] += dinc[2]);
            s += (osc_tri(a) + (osc_tri(b) >> 1) + (osc_tri(c) >> 1) + (((int32_t)(a >> 16) - 32768) >> 3)) >> 2;
        }
        if (kind == AK_NOISE) {
            int32_t nn;
            lf ^= lf << 13; lf ^= lf >> 17; lf ^= lf << 5;
            nn = (int32_t)(lf >> 17) - 16384;
            if ((g->flav & 3u) == 0u) { nz += (nn - nz) >> 2; s += nz + ((lf & 0xFFF0u) == 0u ? 20000 : 0); }   /* static */
            else if ((g->flav & 3u) == 1u) {            /* numbers-station beeps on the scale's degrees */
                v->ph[0] += (uint32_t)dinc[0] ? (uint32_t)dinc[0] : pitch_inc((uint32_t)clamp(p16 + dp + 192, 0, 2047));
                s += ((al_h(mns_clk >> 5 ^ g->seed) & 1u) ? sine_i(v->ph[0]) >> 1 : 0) + (nn >> 4);
            } else if ((g->flav & 3u) == 2u) {          /* data: frequency-shift bursts (unpitched) */
                v->ph[0] += (lf >> 28 & 1u) ? 1u << 25 : 7u << 23;
                s += (al_h(mns_clk >> 4 ^ g->seed) & 3u) ? (int32_t)(v->ph[0] >> 31) * 18000 - 9000 : nn >> 3;
            } else {                                    /* a shortwave sweep */
                v->ph[0] += (1u << 24) + ((mns_clk & 255u) << 18);
                s += (sine_i(v->ph[0]) >> 2) + (nn >> 2);
            }
        }
        if (st) {                                       /* STATIC: noise in the band, crackle; QSB fading */
            lf ^= lf << 13; lf ^= lf >> 17; lf ^= lf << 5;
            nz += (((int32_t)(lf >> 18) - 8192) - nz) >> 1;
            s = mulq15(s, 32767 - st * 90 * ((sine_i(mns_clk << 22) >> 15) + 1)) + ((nz * st) >> 6) +
                ((lf & 0xFFFE0u) == 0u ? st * 120 : 0);
        }
        if (r->fx & 1u) s += sine_i(ph1 * 3u + (mns_clk << 24)) >> 3;   /* BLEED: the neighbour's whistle */
        s = tsvf_lp(&f, s >> 1, &ic1, &ic2) << 1;
        out[i] += voice_amp(soft_knee(mulq15(s, env), 16000), m, i);
    }
    v->ph[1] = ph1; v->ph[2] = lf; v->s[4] = y; v->s[5] = nz; vs[6] = ic1; vs[7] = ic2;
}

/* ---- the engine. EDIT 1 TUNE: DIAL (87.5 .. 113.0, params.c param_format) BIAS WILD STATIC; EDIT 2 STATION: WORLD
 * CORRUPT LAYER AIR (KEYS: the keys and steps play it; ON: the radio always on, a voice of its own at the root) */
static const preset_t AL_PRESETS[] = {
    {"RADIO", {0, 0, 40, 25, 40, 0, 0, 1}, {0, 0, 127, 30}, 0, TAG(FX), FX(0, 0, 0, 0)},
    {"VOICES", {-40, 2, 30, 15, 20, 0, 0, 1}, {0, 0, 127, 30}, 0, TAG(VOX), FX(0, 0, 0, 0)},
    {"ALIENS", {77, 2, 60, 20, 120, 25, 0, 1}, {0, 0, 127, 30}, 0, TAG(VOX), FX(0, 0, 0, 0)},
    {"MUSIC", {12, 1, 50, 0, 40, 0, 0, 0}, {0, 10, 110, 40}, 0, TAG(LEAD), FX(0, 0, 0, 0)},
    {"DRONES", {-90, 4, 20, 10, 40, 0, 1, 1}, {20, 0, 127, 60}, 0, TAG(PAD), FX(0, 0, 0, 0)},
    {"NUMBERS", {101, 3, 30, 35, 60, 10, 0, 1}, {0, 0, 127, 30}, 0, TAG(FX), FX(0, 0, 0, 0)},
    {"CHAOS", {55, 0, 127, 40, 100, 60, 0, 1}, {0, 0, 127, 30}, 0, TAG(FX), FX(0, 0, 0, 0)},
    {"TAME", {-12, 1, 0, 0, 0, 0, 0, 0}, {0, 20, 100, 30}, 0, TAG(KEYS), FX(0, 0, 0, 0)},
};
static const engine_t ENG_ALIEN = {
    .poly = 2,                                          /* (the radio's voices: two, its CPU bounded) */
    .name = "ALIEN",
    .page_title = {"TUNE", "STATION"},
    .edit = {
        {"DIAL", F_INT, -128, 127, 0, 0},
        {"BIAS", F_ENUM, 0, 4, 0, AL_BIAS_N},
        {"WILD", F_PCT, 0, 127, 40, 0},
        {"STATIC", F_PCT, 0, 127, 20, 0},
        {"WORLD", F_PCT, 0, 127, 40, 0},
        {"CORRUPT", F_PCT, 0, 127, 0, 0},
        {"LAYER", F_ENUM, 0, 7, 0, AL_LAYER_N},
        {"AIR", F_ENUM, 0, 1, 1, AL_AIR_N},
    },
    .presets = AL_PRESETS,
    .npresets = NELEM(AL_PRESETS),
    .note_on = al_note_on,
    .render = al_render,
    .block = al_block,
    .knob = {P_E0, P_E1, P_E2, P_E4},
};

