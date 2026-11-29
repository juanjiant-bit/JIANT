/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (BYTE 0.17; v1.1b9 the redesign) HIVE: a swarm of four strings you strike or bow: what they are made of, how they are
 * tuned and infect each other, and what keeps them alive. Four waveguide strings in two pairs (root + partner, the
 * second pair's root + partner: TUNE, 5+9 the root, fifth, octave and ninth), each a delay line whose loop is a one-pole
 * low-pass (TONE), a high-pass far under its note (no DC, no rumble), STIFF's two allpasses and a saturation
 * (BITE drives into it); four pages, the signal's way:
 *   STRING  DECAY (E1: T60 0.08 s .. 20 s at every pitch, 101..127 SELF: on by itself), TONE (E6: the harmonics that
 *           survive, the level kept), STIFF (E4), BITE (E8: the saturation inside the loop, x 1 .. 8)
 *   TOUCH   STRIKE (PLUCK GRIT KNOCK NOISE FELT PULSE RAIN NONE: a bytebeat burst; PULSE again each beat, RAIN at
 *           random), BOW (E5: a continuous friction noise while held, TONE's colour), PLACE (E7: where it is struck,
 *           6 % .. 50 % of the root string: the strike's formula twice, at t and t - d), HOLD
 *   COLONY  TUNE, SWARM (E2: 0..63 the four detuned up to +-12 cents, 64..127 each pair's lengths moved by each other,
 *           as deep at any level: the howl), BLOOM (E3) and TIME: the echo (its repeats a little back into the strings)
 *   MOTION  the track's LFO RATE, LFO DEST SHAPE (DRIFT: on SWARM), LFO DEST FILTER (SHIMMER: on TONE), ENV DEST
 *           FILTER (GLOW: on TONE), by their own names: no memory of its own
 * Each string's loop gain is the decay's (2^-(9.97 / (f0 T60)) a round) over the loop's own loss at its note (the
 * low-pass, the read between two samples: |H| at f0, at most x 2 made up), and the length less their
 * delays at f0 (in tune at any TONE). The matrix's CUT moves TONE, its SHAPE SWARM.
 *   the notes   the first key held is the first pair's root, the newest the second's; one key: both pairs from it
 *   the rate    the strings at 11 kHz (the output read between their samples), at 22 kHz when a string passes ~2.2 kHz;
 *               a string too low for the line an octave up (under ~32 Hz on 5+9)
 *   the screen  each page its own picture (ui_engvis.c vx_hive)
 * Memory (no RAM of its own): the part's COMB line (voice.c comb_buf, 2 KB: a HIVE part's COMB and METAL are dry) holds
 * the four strings, laid out by their lengths; the part's DRUM-X kit row (eng_drum.c drum_kit, 896 B: a HIVE part plays no
 * kit) its state (hv_st_t) and the echo's line (HV_ES stages, a byte each, clocked as a bucket brigade past the line's
 * length: TIME sets its clock, a long time darker). Both rows cleared when the part's voice ends and when
 * the engine changes, as each owner expects them. A project or user sound of before (no 'H' 'V' / UP_HV_MARK) has its
 * knobs converted as it loads (hv_migrate). */
#define HV_N 4u
#define HV_LINE COMB_LEN                                 /* (the line the strings share) */
#define HV_MAGIC 0x48495646u
#define HV_RLG 181                                       /* (BYTE relief) the input at half the rate, x sqrt 2 (Q7) */
#define HV_GAIN 8192                                     /* the mix's level (Q12: x 2; v1.1b9 the strings kept up by their
                                                          * gain at their note, the drones x 4 into their saturation) */
typedef struct {
    uint32_t magic;                                      /* HV_MAGIC: the rows are HIVE's (else cleared at the next use) */
    uint16_t base[HV_N], cap[HV_N], w[HV_N];             /* each string's place in the line, its length, its write point */
    int16_t o[HV_N];                                     /* .. its last sample read (its partner's SWARM) */
    int32_t lp[HV_N], dc[HV_N], ge[HV_N];                /* .. its loop's low-pass and high-pass (Q8 finer), its gain's
                                                          * rounding (Q15) */
    int32_t per[HV_N];                                   /* .. its loop's length now, Q8 samples (glided to the note's) */
    int32_t ap[HV_N][2];                                 /* .. STIFF's two allpasses */
    int16_t cav[HV_N];                                   /* .. their coefficient as the last block ended (ramped) */
    uint8_t sh, ph, n1, n2;                              /* the strings' rate FS >> sh; the output's place between two of
                                                          * their samples; the pairs' notes (n2 0: both from n1) */
    uint8_t lay, duck, tn, hold;                         /* laid out; blocks of a relayout's dip; the note touched; HOLD */
    uint16_t ew, tv;                                     /* the echo's next stage; the touch's velocity */
    uint32_t eclk, tt, rng;                              /* the echo's clock (Q16), the samples since the touch, noise */
    int32_t elp, e0, e1, y0, y1, tamp;                   /* the echo's input (low-passed), its last two taps; the output's
                                                          * last two samples; the touch's level (Q23) */
    int32_t eol, bw;                                     /* the echo heard (smoothed); BOW's noise */
    int16_t sm[8];                                       /* E1..E8 as heard (Q8: each a block a quarter of the way to its
                                                          * knob, the matrix's moves too: no zipper) */
    int16_t lv[HV_N + 2u];                               /* the strings' and the echo's levels (SWARM's depth, the screen) */
    uint8_t nk, pl, smon, rl;                            /* the keys held at the last block; the transport playing; sm set;
                                                          * (BYTE relief) the strings an octave under the rate laid out */
} hv_st_t;
/* the echo's stages: a byte each (sign, 3 bits of octave, 4 of mantissa: a BBD's grain), the rest of the kit row */
#define HV_ES ((uint32_t)(sizeof drum_kit[0] - sizeof(hv_st_t)))
_Static_assert(sizeof(hv_st_t) % 4u == 0u && sizeof(hv_st_t) <= 268u && HV_ES >= 600u, "HIVE: its state and its echo in a kit row");
static hv_st_t *hv_of(uint32_t tr) { return (hv_st_t *)(void *)drum_kit[tr % NTRK]; }
static void hv_clear(uint32_t tr)
{
    memset(drum_kit[tr % NTRK], 0, sizeof drum_kit[0]);
    memset(comb_buf[tr % NTRK], 0, sizeof comb_buf[0]);
    wf[tr % NTRK].key = 0;                               /* (waveframes) a WAVE part's frames there, gone */
    wf[tr % NTRK].use = 0;
}
static hv_st_t *hv_get(uint32_t tr)
{
    hv_st_t *s = hv_of(tr);
    if (s->magic != HV_MAGIC) {
        hv_clear(tr);
        s->magic = HV_MAGIC;
        s->sh = 1;
        s->rng = 0x9E3779B9u + tr;
    }
    return s;
}

/* N_HVTIME: core.h PNE (v1.1b7) */
static const uint16_t HV_TMS[7] = {30, 60, 120, 190, 280, 430, 650};
static const uint8_t HV_T16[6] = {1, 2, 3, 4, 6, 8};
/* N_HVPAIR (TUNE): core.h PNE. The four strings in cents from the root: the first pair's root and partner, the
 * second's (two keys: the second pair from the newest, its partner as far above it) */
static const int16_t HV_PAIR[8][HV_N] = {
    {0, 702, 1200, 1404},                                /* 5+9: root, fifth, octave, ninth */
    {0, 0, 1200, 1200},                                  /* UNI: two unisons an octave apart (SWARM beats them; was BEAT) */
    {0, 702, 500, 1700},                                 /* 4+8: root, fifth; the fourth and its octave */
    {0, 1200, 702, 1902},                                /* OCT: root, octave; fifth, twelfth */
    {0, 300, 700, 1000},                                 /* MIN7 */
    {0, 400, 700, 1100},                                 /* MAJ7 */
    {0, 600, 1100, 1700},                                /* TRI: the tritones, a howl */
    {0, 702, -1200, -498},                               /* SUB: the second pair an octave down */
};
static const int8_t HV_DT[HV_N] = {0, 64, -38, 51};     /* SWARM's detune, each string's share (Q6) */
/* N_HVTOUCH (STRIKE): core.h PNE */
enum { HT_PLUCK, HT_GRIT, HT_KNOCK, HT_NOISE, HT_FELT, HT_PULSE, HT_RAIN, HT_NONE };
/* the pages' lists (params.c track_desc: STRIKE TUNE TIME HOLD in slots a HIVE part has free, core.h P_HVTCH ..), by
 * HV_ID; MOTION's knobs keep the track's names (RATE, LFO DEST SHAPE and FILTER, ENV DEST FILTER: v1.1b9, flash) */
static const uint8_t HV_ID[4] = {P_HVTCH, P_HVPAIR, P_HVTIME, P_HVHOLD};
static const param_desc_t HV_PG3[4] = {
    {"STRIKE", F_ENUM, 0, 7, 0, N_HVTOUCH},
    {"TUNE", F_ENUM, 0, 7, 0, N_HVPAIR},
    {"TIME", F_ENUM, 0, 12, 4, N_HVTIME},
    {"HOLD", F_ENUM, 0, 1, 1, N_ONOFF},
};
/* a strike: the prototype's bytebeat ((t x m) & (t >> s)) & 255, two of them (the second pair's strings the first's
 * turned over; m0 0: noise, a hash of the time), t's multiplier and shift; a burst's length
 * in quarters of the longest string (0: RAIN's drops), its level, RAIN's fall (Q16 a sample at 11 kHz) */
static const uint8_t HV_TF[8][9] = {
    /* m0 s0 m1 s1 mul sh len lvl fall */
    {4, 5, 2, 5, 3, 0, 4, 64, 0},                        /* PLUCK */
    {3, 6, 6, 6, 5, 0, 8, 52, 0},                        /* GRIT */
    {0, 0, 0, 0, 1, 0, 1, 110, 0},                       /* KNOCK: a short loud noise, a mallet (every partial) */
    {0, 0, 0, 0, 1, 0, 3, 64, 0},                        /* NOISE */
    {1, 0, 3, 1, 1, 5, 6, 110, 0},                       /* FELT: a slow ramp, a soft hammer */
    {4, 6, 2, 6, 3, 1, 3, 72, 0},                        /* PULSE: PLUCK's kin, again each beat */
    {0, 0, 0, 0, 1, 0, 0, 0, 255},                       /* RAIN (its drops' fall) */
    {0, 0, 0, 0, 1, 0, 1, 0, 0},                         /* NONE: only the bow */
};
static const uint16_t HV_EXP16[16] = {4096, 4277, 4467, 4664, 4871, 5087, 5312, 5547,
                                      5793, 6049, 6317, 6597, 6889, 7194, 7512, 7845};   /* 2^(i/16), Q12 */
/* 2^(x / 4096) x 4096 for x >= -65536 (Q12 octaves: the table between its sixteenths) */
static int32_t hv_exp2(int32_t x)
{
    int32_t i = (x >> 8) & 15, f = x & 255, oc = x >> 12;
    int32_t a = HV_EXP16[i], b = i == 15 ? 8192 : HV_EXP16[i + 1];
    a += ((b - a) * f) >> 8;
    return oc >= 0 ? a << oc : a >> -oc;
}

/* (v1.1b9) the saturation, the strings' and the echo's: z - 1.31 z^5, flat from |z| 0.625 (0.5): straight while a
 * string decays (its loss under 0.01 % a round below 0.1, hive2's cubic's 0.85 %: DECAY's time kept at any pitch),
 * bending only near the top (SELF's level, BITE) */
static inline int32_t hv_sat5(int32_t z)
{
    int32_t z2;
    z = z > 20480 ? 20480 : z < -20480 ? -20480 : z;
    z2 = (z * z) >> 15;
    return z - (((((z2 * z2) >> 15) * z) >> 15) * 42958 >> 15);
}
typedef struct {                                         /* a block's values (hv_prep) */
    int32_t a, ein, edir, regen, ek, tk, a0, ast, dg, idg, bow, pd, pn, og, rlv;
    int32_t gk[HV_N], kh[HV_N], xk[HV_N], ca[HV_N], p0[HV_N];   /* each string's loop gain, high-pass, SWARM's crossing,
                                                          * STIFF's allpasses, its length's step a sample */
    uint32_t einc, rain, en;                             /* the echo's clock, RAIN, the echo's taps (at most HV_ES) */
    const uint8_t *F;                                    /* (the strike's row of HV_TF) */
} hv_blk_t;

/* the four strings' periods, Q8 at 22 kHz, from the notes, TUNE and SWARM's detune (dt: 1/4096 of a semitone) */
static __attribute__((noinline)) void hv_periods(const track_t *t, const voice_t *v, const vmod_t *m, const hv_st_t *s, uint32_t *P, int32_t dt)
{
    const int16_t *C = HV_PAIR[(uint32_t)clamp(t->p[P_HVPAIR], 0, 7)];
    int32_t p1 = m->pitch16 + ((int32_t)s->n1 - (int32_t)v->note) * 16, p2 = p1, c2 = C[2];
    uint32_t k;
    if (s->n2) {
        p2 = m->pitch16 + ((int32_t)s->n2 - (int32_t)v->note) * 16;
        c2 = 0;
    }
    for (k = 0; k < HV_N; k++) {
        uint32_t inc = cents_inc(k < 2u ? p1 : p2, k < 2u ? C[k] : k == 2u ? c2 : c2 + C[3] - C[2], m->fine + ((dt * HV_DT[k]) >> 6));
        P[k] = 0xFFFFFFFFu / ((inc >> 7) | 1u);
        if (P[k] < (4u << 8))
            P[k] = 4u << 8;                              /* (at most ~5.5 kHz) */
    }
}
static uint32_t hv_req(uint32_t p) { return (p >> 8) + (p >> 11) + 4u; }   /* a string's room: SWARM's swing, the read */
/* (BYTE relief) the strings to half their rate (r 1) or back (0), in their places: each line's samples by age, the
 * newest first (down: age i takes age 2i, older, not yet written over) or the oldest first (up: age i between ages i / 2
 * and i / 2 + 1, newer); their lengths and the touch's time with them: the sound goes on, no dip */
static __attribute__((noinline)) void hv_rerate(hv_st_t *s, int16_t *L, uint32_t r)
{
    uint32_t k;
    for (k = 0; k < HV_N; k++) {
        int16_t *b = L + s->base[k];
        int32_t c = s->cap[k], w = s->w[k], i;
#define HV_AT(a) b[w - (a) < 0 ? w - (a) + c : w - (a)]
        if (r)
            for (i = 1; 2 * i < c; i++)
                HV_AT(i) = HV_AT(2 * i);
        else
            for (i = c - 1; i > 1; i--)
                HV_AT(i) = (int16_t)((HV_AT(i >> 1) + HV_AT((i + 1) >> 1)) >> 1);
#undef HV_AT
        b[c] = b[0];
        s->per[k] = r ? s->per[k] >> 1 : s->per[k] << 1;
    }
    s->tt = r ? s->tt >> 1 : s->tt << 1;
    s->sh = (uint8_t)(s->sh + (r ? 1u : 0u) - (r ? 0u : 1u));
    s->rl = (uint8_t)r;
}
/* the rate and the layout for periods P (Q8 at 22 kHz; out: at the rate chosen, an octave up where none fits) */
static __attribute__((noinline)) void hv_layout(hv_st_t *s, uint32_t *P, int16_t *L)
{
    uint32_t k, sh = 2, sum = 0, req[HV_N], fit = 1, b = 0;
    for (k = 0; k < HV_N; k++)                           /* 11 kHz; 22 kHz when a string passes ~2.2 kHz (10 samples) */
        if (P[k] < (10u << 8)) sh = 1;
    for (k = 0; k < HV_N; k++) {
        P[k] >>= sh - 1u;
        sum += hv_req(P[k]);
    }
    while (sum > HV_LINE - HV_N) {                       /* (too low even at 11 kHz: the longest an octave up) */
        uint32_t j = 0;
        for (k = 1; k < HV_N; k++)
            if (P[k] > P[j]) j = k;
        sum -= hv_req(P[j]);
        P[j] >>= 1;
        sum += hv_req(P[j]);
    }
    for (k = 0; k < HV_N; k++) {
        req[k] = hv_req(P[k]);
        fit &= req[k] <= s->cap[k];
    }
    if (s->lay && sh + s->rl == s->sh && fit)
        goto relief;
    for (k = 0; k < HV_N; k++) {                         /* the spare room shared by length: a glide, a bend fit */
        uint32_t c = req[k] + (HV_LINE - HV_N - sum) * req[k] / sum;
        s->base[k] = (uint16_t)b;
        s->cap[k] = (uint16_t)c;
        s->w[k] = (uint16_t)(s->w[k] % c);
        b += c + 1u;                                     /* (and its guard: the line's first sample again) */
        s->per[k] = 0;                                   /* (the new length at once) */
    }
    if (s->lay)
        s->duck = 3;                                     /* (the lines' old contents in new places: a dip) */
    s->sh = (uint8_t)sh;
    s->rl = 0;
    s->lay = 1;
relief:                                                  /* (BYTE relief) RL_HIVE: an octave lower where every string
                                                          * keeps 10 samples (5.5 kHz; 11 kHz past ~550 Hz) */
    if (!(fit = load_rl >= RL_HIVE) && !s->rl)
        return;
    for (k = 0; k < HV_N; k++)
        fit &= P[k] >= (20u << 8);
    if (fit != s->rl)
        hv_rerate(s, L, fit);
    for (k = 0; k < HV_N; k++)
        P[k] >>= s->rl;
}
static void hv_touch(hv_st_t *s, uint32_t vel)
{
    s->tt = 0;
    s->tv = (uint16_t)vel;
    s->tamp = 0;
}
/* the block's values from the knobs (the matrix's SHAPE on SWARM, its CUT on TONE), each heard a quarter of the way
 * a block (sm: a knob, an LFO or ENV 2 on any of E1..E8 moves it without a step) */
static __attribute__((noinline)) void hv_prep(const track_t *t, const voice_t *v, const vmod_t *m, hv_st_t *s, hv_blk_t *B)
{
    const int16_t *p = t->p;
    uint32_t P[HV_N], k, sh, lo = 0, tm = (uint32_t)clamp(p[P_HVTIME], 0, 12), form = (uint32_t)clamp(p[P_HVTCH], 0, 7), bt;
    int32_t ts, lv, dec, sw, e, st, tn, pl, bi, q, mp, bx;
    const uint8_t *F = HV_TF[form];
    for (k = 0; k < 8u; k++) {                           /* (SWARM: the matrix's SHAPE, DRIFT; TONE: its CUT, SHIMMER GLOW) */
        int32_t g = clamp((clamp(p[P_E0 + k], 0, 127) << 8) + (k == 1u ? m->shape - (64 << 8) : k == 5u ? m->cutoff : 0),
                          0, 127 << 8), d = g - s->sm[k];
        s->sm[k] = (int16_t)(!s->smon || (d < 64 && d > -64) ? g : s->sm[k] + (d >> 2));
    }
    s->smon = 1;
    dec = s->sm[0]; sw = s->sm[1]; e = s->sm[2]; st = s->sm[3]; tn = s->sm[5]; pl = s->sm[6]; bi = s->sm[7];
    hv_periods(t, v, m, s, P, ((sw > (63 << 8) ? 63 << 8 : sw) * 115) >> 16);   /* (SWARM 0..63: +-12 cents) */
    hv_layout(s, P, comb_buf[(uint32_t)(t - trk) % NTRK]);
    sh = s->sh;
    /* TONE: the loop's one pole a = 0.12 (velvet: a few partials) .. 1 (wire), 2^(-3.06 (1 - TONE)) */
    q = 32768 - (hv_exp2(-(((32512 - tn) * 12533) >> 15)) << 3);
    B->a = 32768 - q;
    /* DECAY: T60 0.08 s x 2^(DECAY / 12.5), a round of the loop 2^-(9.97 x its period / T60): mp the period's weight
     * (Q16 x 0.18); SELF above 100: x 1 .. 1.03, the saturation holds it (the key let go: the ADSR's release ends it) */
    mp = (hv_exp2(16384 - ((dec * 41943) >> 15)) * 741) >> 12;
    /* BITE: the saturation inside the loop, driven x 1 .. 8 and back (its small signal x 1: DECAY kept); SELF: driven x 4 at least (from DECAY 96 to 104: the drone held
     * near a strike's peak, not 12 dB over it) and pushed 3 % more at the top (its harmonics: TONE keeps them); the
     * strings' level made up after them, x 1 .. 2.3 as BITE drives them past SELF's (og) */
    {
        int32_t b = bi >> 8, ds = (dec >> 6) - 384, db = 256 + ((b * b * 7 * 256) >> 14);
        ds = 256 + 24 * (ds < 0 ? 0 : ds > 32 ? 32 : ds);
        bx = (b * b * 125) >> 11;
        B->dg = db > ds ? db : ds;
        B->idg = (1 << 20) / B->dg;
        B->og = HV_GAIN + (B->dg - ds) * 8;
    }
    /* each string: STIFF's two allpasses (their delay at the root 1 .. 16 samples each, a sixth of the string at most);
     * the loop's loss and delay at its note w = 2 pi / P: the low-pass's, the high-pass's (at w / 24), the read's
     * between two samples; the gain made up (at most x 2), the length less the delays (in tune) */
    {
        int32_t dd0 = 256 + (int32_t)((((uint32_t)st * (uint32_t)st >> 12) * 244u) >> 14);
        int32_t a2 = B->a * B->a >> 15, cr = sw - (64 << 8), dep = cr > 0 ? cr * cr >> 16 : 0;
#pragma clang loop unroll(disable)
        for (k = 0; k < HV_N; k++) {
            int32_t T = (int32_t)P[k], lim, dd = dd0, lmd = (int32_t)P[k] / 6, u = 26353664 / T, cl, c2, m, S, g, E, f, cs, y;
            cs = sine_i((uint32_t)u * 41722u + 0x40000000u);   /* (cos w: w = 2u, as a phase) */
            S = (32768 - cs) >> 1;                       /* (sin^2 (w / 2)) */
            if (dec > (100 << 8))
                g = 32768 + (((dec - (100 << 8)) * 36) >> 8) + bx;
            else {
                E = (((((int32_t)P[k] << sh) >> 6) * mp) >> 4);   /* (Q20 octaves a round) */
                if (E < 65536) {
                    int32_t y = E * 1420 >> 16;          /* (2^-E = e^-y, y = E ln 2 small: 1 - y + y^2 / 2) */
                    g = 32768 - y + (y * y >> 16);
                } else
                    g = E >= (15 << 20) ? 0 : hv_exp2(-(E >> 8)) << 3;
            }
            cl = ((a2 + (q * S >> 13)) << 12) / a2;      /* (Q12: the low-pass's loss^-2) */
            cl = cl > 16384 ? 16384 : cl;
            /* the high-pass (y = x - dc, dc += kh y; x (1 - kh / 2): 1 at the top) at the note x m: as low as the loop's
             * gain at the note allows (its slow mode under the note, ~x 0.36 of it, kept under 0.9: no rumble), m 0.07 ..
             * 3/4; its lead at the note ~m / 2 rad, the length longer by as much */
            m = 2294 + (((cl - 4096 + (S >> 3)) * 10813) >> 12);   /* (that gain^2 at most: the made-up losses') */
            m = m < 2294 ? 2294 : m > 24576 ? 24576 : m;
            B->kh[k] = (u * m) >> 15;
            y = (q * (int32_t)isqrt32((1u << 30) - (uint32_t)(cs * cs))) >> 15;   /* (the low-pass's phase at the note:
                                                          * q sin w = y over x = 1 - q cos w, atan2(y, x), t = y / (x +
                                                          * y): pi / 2 t - 0.757 t (1 - t) (1 - 2t), within 0.01 rad) */
            y = (y << 15) / (y + 32768 - ((q * cs) >> 15));
            y = ((y * 51472) >> 15) - (((((y * (32768 - y)) >> 15) * (32768 - 2 * y)) >> 15) * 24805 >> 15);
            T -= ((y << 7) - (m << 6)) / u;              /* (its delay there; the high-pass's lead, ~m / 2 rad) */
            if (dd > lmd) dd = lmd < 256 ? 256 : lmd;
            B->ca[k] = (int32_t)(((256 - dd) * 32768) / (256 + dd));   /* (STIFF 0: 0, two samples' delay; always on, no
                                                          * step when the matrix moves STIFF through 0) */
            {                                            /* (each's delay at the root: d / (1 + 2.76 (d^2 - 1) / P^2)) */
                int32_t d2 = ((dd * dd) >> 16) - 1, p2 = (int32_t)((P[k] >> 8) * (P[k] >> 8)) + 1;
                T -= 2 * (int32_t)(((uint32_t)dd << 12) / (uint32_t)(4096 + 11305 * d2 / p2));
            }
            T = T < (2 << 8) ? 2 << 8 : T;
            f = T & 255;                                 /* (the read's place between two samples: its loss^-2, each less
                                                          * above the note, so no harmonic gains more than it) */
            c2 = (cl << 12) / ((32768 - ((4 * f * (256 - f) * S) >> 16)) >> 3);
            c2 = c2 > 16384 ? 16384 : c2;
            /* (the high-pass's own loss at the note with its x (1 - k / 2), k = kh ~ m sin(w / 2): 1 + m^2 (1 - S) / (4 (1 -
             * k)), within a few % of it; at most x 1.6 more) */
            c2 = (c2 * (4096 + (((((m * m) >> 15) * (32768 - S)) >> 15 << 10) / (32768 - B->kh[k])))) >> 12;
            g = (g * (int32_t)isqrt32((uint32_t)c2 << 12)) >> 12;
            B->gk[k] = (g * (32768 - (B->kh[k] >> 1))) >> 15;
            lim = ((int32_t)s->cap[k] - (s->cap[k] >> 3) - 3) << 8;
            if (T > lim) T = lim;
            if (!s->per[k] || s->per[k] > lim)
                s->per[k] = T;
            {                                            /* (a new note glides there: 3 % a block at most, ramped across
                                                          * the block, hv_str: no step) */
                int32_t d = T - s->per[k], stp = (s->per[k] >> 5) + 64;
                if (d < (32 >> sh) && d > -(32 >> sh)) s->per[k] = T, d = 0;   /* (there within a step a sample: at once) */
                B->p0[k] = (d > stp ? stp : d < -stp ? -stp : d) / (int32_t)(64u >> sh);
            }
            {                                            /* SWARM 64..127: the partner's output moves the length, as deep at
                                                          * any level (its level lv), 0 .. 12 % of it, at most half of it
                                                          * or the room its line has */
                int32_t x = s->per[k] * dep / (s->lv[k ^ 1u] < 64 ? 64 : s->lv[k ^ 1u]), l;
                l = ((int32_t)s->cap[k] << 8) - s->per[k] - (8 << 8);   /* (the room the line has past the length) */
                l = l > s->per[k] >> 1 ? s->per[k] >> 1 : l < 0 ? 0 : l;
                x = ((x > 145000 ? 145000 : x) * 14746) >> 15;
                B->xk[k] = x > l ? l : x;
            }
            if ((uint32_t)s->per[k] > lo) lo = (uint32_t)s->per[k];
        }
    }
    /* BLOOM: a line of HV_ES stages, TIME long (shorter than the line: a stage a sample, its whole band; longer: clocked
     * slower, darker, a BBD); the mix x 0.25 in, its repeats back in (0.2 .. 0.75, saturating); heard up to ~ -4 dB under
     * the strings, the strings' own level untouched; a little of it into the strings (it blooms) */
    {
        int32_t u = e >> 8, u2 = u * u;
        B->edir = (u * 25756) >> 7;
        B->regen = 6554 + (u * 18022 >> 7);
        B->ein = (int32_t)(((uint32_t)u2 * 100u) >> 14) * (s->rl ? HV_RLG : 128) / 128;
    }
    bt = (uint32_t)FS * 60u / (uint32_t)clamp(song.g[G_BPM], 20, 300);   /* (a beat, samples at 44.1 kHz) */
    ts = tm < 7u ? (int32_t)(((uint32_t)FS >> sh) * HV_TMS[tm] / 1000u) : (int32_t)((bt >> sh) * HV_T16[tm - 7u] >> 2);
    ts = clamp(ts, 64, 66150 >> sh);
    B->en = (uint32_t)ts < HV_ES ? (uint32_t)ts : HV_ES;
    B->einc = (uint32_t)ts <= HV_ES ? 65536u : (HV_ES << 16) / (uint32_t)ts;
    B->ek = clamp((int32_t)(B->einc * 3u), 64, 32767);  /* (~ the clock's half: its band, no more) */
    /* STRIKE: a burst from the note (its length a share of the longest string; PULSE again each beat held), RAIN's
     * drops; PLACE: the burst less itself d later (d 6 % .. 50 % of the root string), its root's level kept (x 2 at most) */
    if (form == HT_PULSE && v->gate && (s->tt << sh) >= bt)
        hv_touch(s, s->tv);
    lv = (int32_t)(s->tv * s->tv) * 258 >> 7;            /* (the velocity squared, Q15) */
    lv = ((F[7] * lv >> 7) << 8) / 128 * (s->rl ? HV_RLG : 128);   /* (Q23; HV_RLG) */
    B->F = F;
    B->rain = form == HT_RAIN && v->gate ? 2u << (sh - 1u) : 0u;   /* (RAIN: ~20 drops a second, each a few ms) */
    B->rlv = (int32_t)(26421u * s->tv);                 /* (a drop's level, Q23) */
    if (F[6]) {
        uint32_t len = (lo >> 8) * F[6] / 4u + 16u;
        if (!s->tt)
            s->tamp = lv;
        B->tk = s->tt < len ? (int32_t)((3u << 16) / len) : 65535;
    } else
        B->tk = (int32_t)F[8] << (sh + 2u);
    {
        int32_t fr = 1966 + (int32_t)(((uint32_t)pl * 14418u) >> 15), sn = (4 * fr * (32768 - fr)) >> 15;
        B->pd = (int32_t)(((P[0] >> 8) * (uint32_t)fr) >> 15) + 1;
        B->pn = (1 << 29) / (sn < 8192 ? 8192 : sn);
    }
    /* BOW: friction noise while held (TONE's colour), as loud for any DECAY (the strings' resonance made up) */
    {
        int32_t b = s->sm[4] >> 8;
        B->bow = v->gate ? (b * b) >> 3 : 0;
    }
    {   /* the voice's amplitude ramp (vmod_t amp0 .. amp1 over CTL) at the strings' samples, x VOICE_FS, x the dip */
        int32_t gain = s->duck ? (int32_t)(4u - s->duck) * 8192 : 32768, a0 = mulq15(mulq15(m->amp0, VOICE_FS), gain);
        int32_t a1 = mulq15(mulq15(m->amp1, VOICE_FS), gain);
        B->a0 = a0 * 64;                                 /* (from the block's first sample: hive_render moves it) */
        B->ast = (a1 - a0) << sh;
    }
    if (s->duck)
        s->duck--;
}

/* an echo stage: a byte (sign, octave 0..7, 4 bits of mantissa) */
static inline uint32_t hv_enc(int32_t x)
{
    uint32_t sg = x < 0 ? 0x80u : 0u, a = (uint32_t)(x < 0 ? -x : x), e = 0;   /* (|x| < 2^15: the echo's saturation) */
    while (a >> (e + 8u)) e++;                           /* (at most 7: a tick a sample at most) */
    return sg | e << 4 | (a >> (e ? e + 3u : 4u) & 15u);
}
static inline int32_t hv_dec(uint32_t c)
{
    uint32_t e = c >> 4 & 7u, m = c & 15u;
    int32_t a = e ? (int32_t)(((m | 16u) << (e + 3u)) + (1u << (e + 2u))) : (int32_t)(m << 4);
    return c & 0x80u ? -a : a;
}
/* a strike's two bytes at time t (b0 | b1 << 8): the bytebeat, or (m0 0) noise, a hash of the time (PLACE reads it
 * twice) */
static __attribute__((noinline)) uint32_t hv_bb(const uint8_t *F, uint32_t t)
{
    if (!F[0])
        return (t * 2654435761u) >> 16;
    t = t * F[4] >> F[5];
    return ((t * F[0] & t >> F[1]) & 255u) | ((t * F[2] & t >> F[3]) & 255u) << 8;
}
/* a strike byte less itself d later (PLACE), x its root's make-up pn (Q15), x the level ta (Q15), within +-16000 */
static __attribute__((noinline)) int32_t hv_db(uint32_t X, uint32_t D, int32_t pn, int32_t ta)
{
    int32_t b = (((((int32_t)(X & 255u) - (int32_t)(D & 255u)) * pn) >> 15) * ta) >> 7;
    return b > 16000 ? 16000 : b < -16000 ? -16000 : b;
}
/* the strings' samples: ni of them into Y (Q15). Three passes: the echo's taps (its stages read are older than any
 * block: HV_ES of its clock ticks, a tick at most a sample) and the touch, into each string's input; each pair of
 * strings over the block (a pair's two strings sample by sample: each reads its partner); then the echo's input */
#define HV_NI (CTL / 2u + 1u)
#define HV_SB 8u
/* one string over m samples: read (its length moved by its partner's outputs pm), heard into mx, its outputs into om
 * (the four's state two loads a sub-block: no spills a sample); low-pass, high-pass, its gain, its input in, STIFF's
 * allpasses, BITE into the saturation and back, write */
static __attribute__((noinline)) void hv_str(hv_st_t *s, int16_t *L, uint32_t k, const int16_t *pm, int16_t *om,
                                             const int16_t *in, uint32_t m, const hv_blk_t *B, int32_t *mx)
{
    int16_t *b = L + s->base[k];
    int32_t c = s->cap[k], w = s->w[k], l = s->lp[k], dc = s->dc[k], p = s->per[k], x = B->xk[k], g = B->gk[k] - 32768;
    int32_t a = B->a, kh = B->kh[k], dg = B->dg, idg = B->idg, ge = s->ge[k];
    int32_t o = s->o[k], n = (int32_t)m, ca = s->cav[k], s1 = s->ap[k][0], s2 = s->ap[k][1];
    int32_t cst = (B->ca[k] - ca) / (int32_t)m, ps = B->p0[k];   /* (STIFF: to this block's over the sub-block) */
    while (n > 0) {                                      /* (up to the line's end, then from its start: no wrap a sample) */
        int32_t e = c - w < n ? c - w : n, j;
        for (j = 0; j < e; j++) {
            int32_t r = ((w + j) << 8) - p - ((pm[j] * x) >> 15), i0, z, h, q;
            if (r < 0) r += c << 8;
            i0 = r >> 8;
            o = b[i0] + (((b[i0 + 1] - b[i0]) * (r & 255)) >> 8);   /* (b[c]: b[0] again) */
            om[j] = (int16_t)o;
            mx[j] += o;
            p += ps;
            l += ((o - (l >> 8)) * a) >> 7;              /* (Q8 finer: no dead band, no tone stuck in a dark tail) */
            h = (l >> 8) - (dc >> 8);
            dc += (h * kh) >> 7;
            q = h * g + ge;                              /* (its gain less 1, its rounding carried to the next sample: */
            ge = q & 32767;                              /* a slow decay as slow in a quiet tail, no tone left in it) */
            z = h + (q >> 15) + in[j];
            if (ca | cst) {                              /* (STIFF: y = c x + s, s = x - c y, twice) */
                int32_t y = ((ca * z) >> 15) + s1;
                s1 = z - ((ca * y) >> 15);
                z = ((ca * y) >> 15) + s2;
                s2 = y - ((ca * z) >> 15);
                ca += cst;
            } else {                                     /* (cpupass: STIFF 0, c 0: the two a sample's delay each) */
                int32_t y = s1;
                s1 = z;
                z = s2;
                s2 = y;
            }
            b[w + j] = (int16_t)((hv_sat5((z * dg) >> 8) * idg) >> 12);
        }
        pm += e; om += e; in += e; mx += e; n -= e;
        w += e;
        if (w == c) w = 0;
        b[c] = b[0];
    }
    s->per[k] = p; s->w[k] = (uint16_t)w; s->lp[k] = l; s->o[k] = (int16_t)o; s->dc[k] = dc; s->ge[k] = ge;
    s->ap[k][0] = s1; s->ap[k][1] = s2; s->cav[k] = (int16_t)B->ca[k];
}
static __attribute__((noinline)) void hv_run(hv_st_t *s, int16_t *L, uint8_t *E, int32_t *Y, uint32_t ni, const hv_blk_t *B)
{
    uint32_t j, k, ew = s->ew, er, eclk = s->eclk, tt = s->tt, rng = s->rng, tch = (uint32_t)(s->tamp | B->bow | (int32_t)B->rain);
    int32_t e0 = s->e0, e1 = s->e1, tamp = s->tamp, eol = s->eol, og = B->og;
    int16_t eo[HV_NI], in[HV_N][HV_NI];
    int16_t mo[HV_N][HV_SB + HV_NI];                     /* (each string's outputs, after its last HV_SB of the block before) */
    int32_t mx[HV_NI];                                   /* (the four heard) */
    uint32_t j0;
    er = ew + HV_ES - B->en;                             /* (the tap: TIME's stages behind the next written) */
    if (er >= HV_ES) er -= HV_ES;
    for (j = 0; j < ni; j++) {                           /* the echo heard (eo) and into the strings */
        int32_t x = e0 + (((e1 - e0) * (int32_t)(eclk >> 1)) >> 15);
        eol += ((x - eol) * B->ek) >> 15;
        eo[j] = (int16_t)eol;
        in[0][j] = (int16_t)((eol * B->ein) >> 15);
        mx[j] = 0;
        eclk += B->einc;
        if (eclk >> 16) {
            eclk &= 0xFFFFu;
            e0 = e1;
            e1 = hv_dec(E[er]);
            er = er + 1u == HV_ES ? 0u : er + 1u;
        }
    }
    if (tch) {                                           /* the strike (and PLACE: less itself d later), the bow */
        const uint8_t *F = B->F;
        uint32_t dq = (uint32_t)B->pd << s->sh;
        int32_t bw = s->bw;
        for (j = 0; j < ni; j++) {
            uint32_t tq = (tt + j) << s->sh, X, D;
            int32_t ta, f = in[0][j], b0 = 0, b1 = 0;
            if ((rng >> 21) < B->rain)                   /* (RAIN: a drop) */
                tamp = B->rlv;
            if ((ta = tamp >> 8)) {
                X = hv_bb(F, tq);
                D = tq >= dq ? hv_bb(F, tq - dq) : 0x8080u;
                b0 = hv_db(X, D, B->pn, ta);
                b1 = hv_db(X >> 8, D >> 8, B->pn, ta);
                tamp -= mulq16(tamp, (uint32_t)B->tk);
                if (tamp < (64 << 8))
                    tamp = 0;
            }
            if (B->bow) {                                /* (the bow: the noise through TONE's pole, its change: none under
                                                          * the strings' notes, no rumble) */
                int32_t b = bw;
                bw += ((((int32_t)rng >> 17) - bw) * B->a) >> 15;
                f += ((bw - b) * B->bow) >> 14;
            }
            in[0][j] = (int16_t)(f + b0); in[1][j] = (int16_t)(f + b1);   /* (the second pair: the first's, over) */
            in[2][j] = (int16_t)(f - b1); in[3][j] = (int16_t)(f - b0);
            rng = rng * 1664525u + 1013904223u;
        }
        s->bw = bw;
    }
    for (k = 0; k < HV_N; k++)                           /* (the outputs before this block: the last one's, held) */
        for (j = 0; j < HV_SB; j++) mo[k][j] = s->o[k];
    for (j0 = 0; j0 < ni; j0 += HV_SB) {                 /* a pair a sub-block: the first string moved by its partner's
                                                          * sub-block before (HV_SB samples late), the partner by the first's
                                                          * own (the prototype's order: 0 then 1) */
        uint32_t m = ni - j0 < HV_SB ? ni - j0 : HV_SB;
        for (k = 0; k < HV_N; k++)
            hv_str(s, L, k, mo[k ^ 1u] + (k & 1u) * HV_SB + j0, mo[k] + HV_SB + j0, (tch ? in[k] : in[0]) + j0, m, B, mx + j0);
    }
    {
        int32_t elp = s->elp;
        eclk = s->eclk;
        for (j = 0; j < ni; j++) {                       /* the echo: the mix x 0.25 in, its stages clocked */
            int32_t mix = mx[j];
            elp += (((mix >> 2) - elp) * B->ek) >> 15;
            eclk += B->einc;
            if (eclk >> 16) {
                eclk &= 0xFFFFu;
                E[ew] = (uint8_t)hv_enc(hv_sat5((elp + ((eo[j] * B->regen) >> 15)) >> 1) * 2);   /* (saturating) */
                ew = ew + 1u == HV_ES ? 0u : ew + 1u;
            }
            mix = soft_knee((((mix >> 1) * og) >> 11) + ((eo[j] * B->edir) >> 13), 24000);   /* the mix, the echo heard */
            Y[j] = mulq15(mix, (B->a0 + (int32_t)j * B->ast) >> 6);   /* (its level: the ramp at the sample, x VOICE_FS) */
        }
        s->elp = elp;
    }
    s->ew = (uint16_t)ew; s->eclk = eclk; s->tt = tt + ni; s->rng = rng;
    s->e0 = e0; s->e1 = e1; s->tamp = tamp; s->eol = eol;
    for (k = 0; k <= HV_N; k++) {                        /* (the strings' and the echo's levels, rough: SWARM, the screen) */
        int32_t v = k < HV_N ? (s->o[k] + L[s->base[k] + (s->cap[k] >> 1)]) >> 1 : eol;
        s->lv[k] = (int16_t)((s->lv[k] * 7 + (v < 0 ? -v : v)) >> 3);
    }
}

static void hive_note_on(track_t *t, voice_t *v)
{
    hv_st_t *s = hv_get((uint32_t)(t - trk));
    if (!t->nmono || t->nmono > 7u) {                    /* (POLY: the note both pairs'; MONO: hv_notes, the keys) */
        s->n1 = v->note;
        s->n2 = 0;
    }
    s->tn = v->note;
    hv_touch(s, v->vel);
}
static __attribute__((noinline)) void hv_notes(const track_t *t, const voice_t *v, hv_st_t *s)
{
    if (t->nmono >= 2u && t->nmono <= 7u) {              /* the first key held the first pair, the newest the second */
        s->n1 = t->mono_stack[0];
        s->n2 = t->mono_stack[t->nmono - 1u];
    } else if (t->nmono == 1u && v->gate) {              /* one key: both from it (a key of the two held: they stay) */
        uint32_t k = t->mono_stack[0];
        if (!(s->n2 && (k == s->n1 || k == s->n2))) {
            s->n1 = (uint8_t)k;
            s->n2 = 0;
        }
    }
    if (!s->n1)
        s->n1 = v->note;
    if (s->n2 == s->n1)
        s->n2 = 0;
    if (v->note != s->tn) {                              /* a key more (LEGATO, HOLD's glide): a touch; a key let go */
        if (t->nmono > s->nk || hv_hold(t))              /* back to one held: none */
            hv_touch(s, v->vel);
        s->tn = v->note;
    }
    s->nk = t->nmono;
}
static void hive_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    uint32_t tr = (uint32_t)(t - trk) % NTRK, i, j = 0, ph, sh, i0, ni;
    hv_st_t *s = hv_get(tr);
    hv_blk_t B;
    int32_t Y[CTL / 2u + 1u], y0, y1;
    if (n > CTL)
        n = CTL;
    hv_notes(t, v, s);
    hv_prep(t, v, m, s, &B);                             /* (the rate and the layout first: i0 from them) */
    sh = s->sh;
    ph = s->ph & ((1u << sh) - 1u);
    i0 = ph ? (1u << sh) - ph : 0u;                      /* (the first new string sample at i0, then every 2^sh) */
    ni = i0 < n ? 1u + ((n - 1u - i0) >> sh) : 0u;
    B.a0 += (B.ast >> sh) * (int32_t)i0;                 /* (the ramp from the first new sample) */
    hv_run(s, comb_buf[tr], (uint8_t *)(void *)(s + 1), Y, ni, &B);
    y0 = s->y0; y1 = s->y1;
    for (i = 0; i < n; i++) {                            /* up to 44.1 kHz: a line between the strings' samples, a new one
                                                          * every 2^sh */
        if (!ph) {
            y0 = y1;
            y1 = Y[j++];
        }
        out[i] += y0 + (((y1 - y0) * (int32_t)(ph + 1u)) >> sh);
        ph = (ph + 1u) & ((1u << sh) - 1u);
    }
    s->y0 = y0; s->y1 = y1; s->ph = (uint8_t)ph;
    if (t->xf_on && t->xf == 1u && eng_idx(t->eng_req) != ENGI_HIVE)
        hv_clear(tr);                                    /* (the engine's last block: the rows back to their owners) */
}
/* the loudness the strings' own: velocity is the touch's strength (the ADSR still shapes it) */
static int32_t hive_amp(track_t *t, voice_t *v, int32_t adsr)
{
    (void)t;
    return v->vel ? clamp(adsr * 127 / v->vel, 0, 32767) : adsr;
}
/* a block of the part, sounding or not: nothing sounding, the rows cleared (DRUM-X's kit and the COMB find theirs);
 * HOLD turned off with no key down: what it held lets go */
static void hive_block(track_t *t)
{
    uint32_t tr = (uint32_t)(t - trk) % NTRK, i, any = 0;
    hv_st_t *s = hv_of(tr);
    if (s->magic != HV_MAGIC)
        return;
    for (i = 0; i < NVOICE; i++)
        any |= t->v[i].active;
    if (!any) {
        hv_clear(tr);
        return;
    }
    if (s->hold && ((!t->p[P_HVHOLD] && !t->nmono) || t->p[P_MUTE] || (s->pl && !song.playing)))
        drone_let(t, 255u);                              /* (HOLD off with no key down, MUTE, STOP: as DRONE's) */
    s->hold = t->p[P_HVHOLD] > 0;
    s->pl = song.playing;
}
/* (v1.1b9) a HIVE part's knobs of before the redesign (a project without 'H' 'V', a user sound without UP_HV_MARK):
 * FEEDBK DECAY, CROSS SWARM (halved: the old was faint), ECHO BLOOM, STIFF and POS PLACE as they were; BODY gone (BOW 0,
 * TONE a little darker for it), BRIGHT TONE, DRIVE BITE x 0.7; TOUCH BOW and SWELL: NONE and the bow (64, 48); PAIR
 * BEAT: UNI with SWARM 30 at least; the matrix on BODY on TONE. e: the part's engine (HIVE's alone), p: its parameters */
static void hv_migrate(uint32_t e, int16_t *p)
{
    uint32_t k;
    if (e != ENGI_HIVE)
        return;
    p[P_E1] = (int16_t)(p[P_E1] / 2);
    p[P_E5] = (int16_t)clamp(p[P_E5] - p[P_E4] / 8, 0, 127);
    p[P_E7] = (int16_t)(p[P_E7] * 179 / 256);
    p[P_E4] = 0;
    if (p[P_HVTCH] == 4 || p[P_HVTCH] == 7) {
        p[P_E4] = (int16_t)(p[P_HVTCH] == 4 ? 64 : 48);
        p[P_HVTCH] = HT_NONE;
    }
    if (p[P_HVPAIR] == 1 && p[P_E1] < 30)
        p[P_E1] = 30;
    for (k = 0; k < 4u; k++)
        if (p[P_M1DST + 3u * k] == PD_E(4))
            p[P_M1DST + 3u * k] = PD_E(5);
}

/* a preset's lists (STRIKE TUNE TIME HOLD) and MOTION (RATE DRIFT SHIMMER GLOW: the LFO and ENV DEST's) in its MODS
 * (each 0 left out: PLUCK 5+9 30MS OFF) */
static const preset_t HIVE_PRESETS[] = {
    /* name, {DECAY SWARM BLOOM STIFF, BOW TONE PLACE BITE}, {ATK DEC SUS REL}; MODS(..); MONO: the keys held make the
     * pairs */
    {"DRONE QUINTA", {106, 18, 70, 10, 0, 70, 20, 10}, {8, 64, 127, 80}, 0, 1 | TAG(PAD), FX(0, 0, 0, 40), PAT(5),
     MODS(P_HVTIME, 4, P_HVHOLD, 1, P_LRATE, 20, P_LD_SHP, 10)},
    /* VIDRIO: a glass harmonica, bowed, no strike; ENV 2 swells the bow */
    {"VIDRIO", {110, 12, 70, 40, 50, 118, 20, 0}, {30, 64, 127, 90}, 0, 1 | TAG(PAD), FX(0, 0, 0, 45), PAT(5),
     MODS(P_HVTCH, HT_NONE, P_HVPAIR, 3, P_HVTIME, 10, P_HVHOLD, 1, P_LRATE, 24, P_LD_FLT, 12, MMOD(1, PS_ENV2, PD_E(4), 40),
          P_E2ATK, 90, P_E2SUS, 100)},
    {"KOTO", {55, 4, 30, 8, 0, 96, 18, 0}, {0, 64, 127, 50}, 0, 1 | TAG(PLUCK), FX(0, 0, 20, 30), PAT(3),
     MODS(P_HVPAIR, 3, P_HVTIME, 8, P_ED_FLT, 20, MMOD(1, PS_VEL, PD_E(5), 20))},
    {"CAMPANA", {80, 8, 50, 120, 0, 110, 40, 0}, {0, 64, 127, 70}, 0, 1 | TAG(BELL), FX(0, 0, 10, 40), PAT(3),
     MODS(P_HVTCH, HT_KNOCK, P_HVTIME, 10, P_ED_FLT, 10)},
    /* CHELO: the bow with a body's growl, no strike */
    {"CHELO", {70, 18, 25, 6, 80, 60, 30, 40}, {20, 64, 127, 60}, 0, 1 | TAG(LEAD), FX(0, 10, 20, 30), PAT(4),
     MODS(P_HVTCH, HT_NONE, P_HVPAIR, 3, P_HVTIME, 2, P_LRATE, 12, P_LD_SHP, 20, MMOD(1, PS_ENV2, PD_E(4), 30),
          P_E2ATK, 40, P_E2SUS, 110)},
    /* COLMENA, the hive: rain on four unisons, swarming */
    {"COLMENA", {112, 70, 60, 20, 20, 70, 64, 30}, {10, 64, 127, 90}, 0, 1 | TAG(PAD), FX(0, 0, 0, 45), PAT(5),
     MODS(P_HVTCH, HT_RAIN, P_HVPAIR, 1, P_HVTIME, 9, P_HVHOLD, 1, P_LRATE, 30, P_LD_SHP, 30)},
    /* AULLIDO: the strings crossed all the way, MOD WHEEL howls */
    {"AULLIDO", {124, 118, 40, 0, 0, 100, 30, 90}, {0, 64, 127, 30}, 0, 1 | TAG(LEAD), FX(10, 0, 30, 20), PAT(4),
     MODS(P_HVTCH, HT_NOISE, P_HVPAIR, 6, P_HVTIME, 7, MMOD(1, PS_MODW, PD_E(1), 30), P_GLIDE, 12)},
    /* TANPURA: a pulse each beat near the bridge */
    {"TANPURA", {108, 14, 20, 10, 0, 90, 8, 20}, {8, 64, 127, 80}, 0, 1 | TAG(PAD), FX(0, 0, 0, 40), PAT(5),
     MODS(P_HVTCH, HT_PULSE, P_HVTIME, 10, P_HVHOLD, 1, P_LRATE, 8, P_LD_FLT, 10)},
    /* ABISMO: low, growling, breathing; the bow swelling */
    {"ABISMO", {115, 30, 90, 0, 40, 22, 40, 60}, {70, 64, 127, 100}, 0, 1 | TAG(PAD), FX(0, 0, 0, 50), PAT(8),
     MODS(P_HVTCH, HT_NONE, P_HVPAIR, 7, P_HVTIME, 6, P_HVHOLD, 1, P_LRATE, 6, P_LD_FLT, 20, MMOD(1, PS_ENV2, PD_E(4), 40),
          P_E2ATK, 110, P_E2SUS, 110)},
    /* PLACA: a struck sheet, the tritones */
    {"PLACA", {90, 40, 40, 90, 0, 120, 90, 50}, {0, 64, 127, 70}, 0, 1 | TAG(FX), FX(0, 0, 10, 35), PAT(3),
     MODS(P_HVTCH, HT_GRIT, P_HVPAIR, 6, P_HVTIME, 5, P_ED_FLT, 30)},
    /* SITAR: the bridge's buzz */
    {"SITAR", {75, 6, 20, 4, 0, 110, 6, 70}, {0, 64, 127, 50}, 0, 1 | TAG(PLUCK), FX(0, 0, 15, 30), PAT(3),
     MODS(P_HVPAIR, 3, P_HVTIME, 8)},
    {"LLUVIA", {85, 20, 80, 10, 0, 100, 50, 0}, {20, 64, 127, 90}, 0, 1 | TAG(FX), FX(0, 0, 0, 45), PAT(5),
     MODS(P_HVTCH, HT_RAIN, P_HVPAIR, 5, P_HVTIME, 11, P_HVHOLD, 1, P_LRATE, 10, P_LD_FLT, 15)},
};

static const engine_t ENG_HIVE = {
    .name = "HIVE",
    .page_title = {"STRING", "TOUCH"},                   /* (v1.1b9: COLONY and MOTION the third and fourth, params.c) */
    .edit = {
        {"DECAY", F_PCT, 0, 127, 106, 0},                /* (101 .. 127 SELF: 80 % and up) */
        {"SWARM", F_PCT, 0, 127, 18, 0},
        {"BLOOM", F_PCT, 0, 127, 70, 0},
        {"STIFF", F_PCT, 0, 127, 10, 0},
        {"BOW", F_PCT, 0, 127, 0, 0},
        {"TONE", F_PCT, 0, 127, 70, 0},
        {"PLACE", F_PCT, 0, 127, 20, 0},
        {"BITE", F_PCT, 0, 127, 10, 0},
    },
    .presets = HIVE_PRESETS,
    .npresets = NELEM(HIVE_PRESETS),
    .poly = 1,                                           /* (one voice: the part's four strings are its) */
    .note_on = hive_note_on,
    .render = hive_render,
    .amp = hive_amp,
    .block = hive_block,
    .knob = {P_E0, P_E5, P_E1, P_E2},                    /* (HOME: DECAY TONE SWARM BLOOM) */
};
