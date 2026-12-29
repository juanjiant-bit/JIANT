/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* STRING (JIANT 0.9.9-snd5): a plucked, struck or bowed string, Karplus-Strong. A delay line a period long, filled
 * with the EXCITE at the note (noise, a plucked noise, a pick's triangle, a hammer's or a mallet's bump, at POS along
 * the string), read back through a two-point average, a one-pole low-pass (BRIGHT: the loss of the highs each pass)
 * and an allpass (STRETCH: a stiff string's partials sharpened, a piano's, a bar's), times the loop's gain (DECAY:
 * its T60, 50 ms .. 13 s, the same whatever the note). BOW feeds noise into the loop while the key is held (a bowed
 * or blown string's sustain); BODY / SIZE a resonant band (70 .. 800 Hz: a box under the string) mixed in.
 *
 * Memory: none of its own. The lines are the COMB filter's (voice.c comb_buf: 1024 samples a part, in the pool), cut
 * in NVOICE lines of 128; a note lower than ~350 Hz runs its loop at a half, a quarter, ... of the rate (DECIM: 2^d
 * samples a pass of the loop, the line still 128 long: down to ~22 Hz), its output interpolated (a string that low has
 * nothing above a few kHz). So a STRING part has no COMB filter: string_block turns a COMB TYPE into BP (the body's
 * band again). The voice's state: ph[0] the noise, ph[1] the line's write index (and the loop's sample count << 8),
 * ph[2] the output's DC blocker; s[0]
 * the low-pass, s[1] the average's last input, s[2] s[3] the allpass, s[4] s[5] the last two loop outputs, s[6] s[7]
 * the body's band (low, band). LFO / ENV -> SHAPE move BRIGHT. Cost: ~30 operations a sample at the top rate, fewer
 * below (a pass every 2^d samples). */
#define ST_SL 128u                                       /* a voice's line: comb_buf[part] / NVOICE */
#define ST_MAXP ((ST_SL - 6u) << 8)                      /* the longest period a line holds (Q8) */
static int16_t comb_buf[NTRK][1024] __attribute__((section(".pool")));   /* (voice.c: the COMB's lines, COMB_LEN) */
/* (V10.8.72) N_STR_EXC: core.h PNE (packed, str_nth) */   /* (five letters: a knob's cell) */
enum { SX_NOISE, SX_PLUCK, SX_PICK, SX_HAMMER, SX_MALLET, SX_FDBK, SX_N };
/* (V10.9.68, the owner: "un bajo y una guitarra eléctrica más realistas") ELÉCTRICA (FELUCCA_ELEC): two more EXCITEs,
 * E.BASS (fingers) and E.GTR (a pick), the string an electric one's. Its loss darker as it rings (a string's highs die
 * first), its pitch a touch sharp while loud (the tension's curve), played into a pickup (the string heard at the
 * pickup's place: a comb, a coil's soft asymmetry, its resonance at 2.4 / 3.6 kHz) and an amp (a triode's soft clip
 * into a cabinet: 4x10 / 1x12 as four biquads; the bass with its DI under it). Chords strummed: the notes struck
 * together come one after the other (STRUM: 0 together .. ~25 ms a string), down and up in turn. The BODY page the
 * amp's: DRIVE, TONE (the cabinet's top), STRUM. State its own (elec_z: ~2.3 KB, when built) */
#ifndef FELUCCA_ELEC
#define FELUCCA_ELEC 0
#endif
#define SX_EB SX_N
#define SX_EG (SX_N + 1)
#define SX_NE (SX_N + 2 * FELUCCA_ELEC)                  /* (the EXCITEs there are) */
#if FELUCCA_ELEC
static const char *const N_STR_EXC_E[] = {"NOISE", "PLUCK", "PICK", "HAMMR", "STICK", "FDBK", "EBASS", "EGTR"};   /* (pointers: a packed list must be PNB's or PNE's, params.c desc_nm) */
/* the pickup's resonance, then the cabinet (Q28 b0 b1 b2 a1 a2, 44.1 kHz) */
static const int32_t ELEC_BQ[2][5][5] = {
    {{6781786, 13563572, 6781786, -441432402, 200124089}, {269098957, -534571597, 265503162, -534571597, 266166663}, {266810923, -525265858, 258935116, -525265858, 257310583}, {271155024, -497943721, 236861399, -497943721, 239580966}, {16954595, 33909189, 16954595, -322478010, 121860933}},   /* bass: lp 2400 Hz Q1.15 +0.0 dB; pk 75 Hz Q1.00 +4.0 dB; pk 300 Hz Q1.20 -3.0 dB; pk 1400 Hz Q1.60 +1.5 dB; lp 4200 Hz Q0.75 +0.0 dB */
    {{14234338, 28468675, 14234338, -385530608, 174032502}, {269160786, -533288980, 264193695, -533288980, 264919025}, {264841529, -516467818, 252552357, -516467818, 248958430}, {274543426, -483883220, 225700335, -483883220, 231808305}, {20978035, 41956070, 20978035, -289237274, 104713959}},   /* gtr: lp 3600 Hz Q1.15 +0.0 dB; pk 110 Hz Q1.00 +3.0 dB; pk 420 Hz Q1.00 -4.0 dB; pk 1800 Hz Q1.50 +2.5 dB; lp 4800 Hz Q0.72 +0.0 dB */
};
typedef struct { int16_t z[5][4]; int32_t sag, di, tl, age, strum; } elec_t;   /* (z: each biquad's x1 x2 y1 y2, at half
                                                          * scale: the pool's room) */
static elec_t elec_z[NTRK][6] __attribute__((section(".pool")));   /* (the RAM is full: the pool's; six voices, as the lines) */
static uint8_t elec_dir[NTRK] __attribute__((section(".pool")));                           /* (the strum's direction, turned each chord) */
/* (V10.9.69, the owner: "OCT- debería activar/desactivar momentáneamente el release ... staccato o notas abiertas")
 * OCT- on an ELÉCTRICA track a palm mute: held, every string damped (its loss up, its highs down) in ~12 ms, open again
 * when let go; seq.c kx_block its ramp (0..65535, OCT-'s, no vibrato there), ui_input.c oct_key the key */
static uint16_t elec_pm[NTRK] __attribute__((section(".pool")));
static inline int elec_trk(const track_t *t) { return t->engine == ENGI_STRING && t->p[P_E0] >= SX_EB && t->p[P_E0] < SX_NE; }
static inline int32_t elec_bq(int16_t *z, const int32_t *c, int32_t x)   /* (x, y at half scale, int16) */
{
    int32_t y = (int32_t)((mac2_64(c[0], x, c[1], z[0]) + mac2_64(c[2], z[1], -c[3], z[2]) - mul64(c[4], z[3])) >> 28);   /* (V10.9.76: in pairs) */
    y = clamp(y, -32767, 32767);
    z[1] = z[0]; z[0] = (int16_t)clamp(x, -32767, 32767); z[3] = z[2]; z[2] = (int16_t)y;
    return y;
}
/* (V10.9.76, PSn: "DRUM-R and the guitar thing is taking a loot of cpu") the guitar's cabinet and TONE, linear, once a
 * part on its strings' sum (voice.c track_render): a strummed chord's six cabinets one; its states the part's, at full
 * scale (32-bit: the sum's room); the bass keeps its own (its DI under the cab) */
#ifndef ELEC_CBK
#define ELEC_CBK 48000                                  /* (the old per-string cabinet's int16 ceiling, 65534, at a voice's level: x 0.733) */
#endif
static struct { int32_t z[4][4], tl, dc; } elec_cb[NTRK] __attribute__((section(".pool")));
static __attribute__((noinline)) void elec_bus(const track_t *t, int32_t *out, uint32_t n)
{
    __typeof__(&elec_cb[0]) B = &elec_cb[(uint32_t)(t - trk) % NTRK];
    int32_t et = (clamp(t->p[P_E6], 0, 127) - 64) * 512, tl = B->tl, dc = B->dc;
    uint32_t i, q;
    for (i = 0; i < n; i++) {
        int32_t x = out[i];
        for (q = 0; q < 4u; q++) {
            const int32_t *c = ELEC_BQ[1][q + 1u];
            int32_t *z = B->z[q], y = (int32_t)((mac2_64(c[0], x, c[1], z[0]) + mac2_64(c[2], z[1], -c[3], z[2]) - mul64(c[4], z[3])) >> 28);
            y = clamp(y, -ELEC_CBK, ELEC_CBK);      /* (each section at one string's old ceiling: its grit kept) */
            z[1] = z[0]; z[0] = x; z[3] = z[2]; z[2] = y; x = y;
        }
        tl += (int32_t)(mul64(x - tl, 9000) >> 15);     /* TONE: under 64 darker, over it brighter (~2 kHz) */
        x += (int32_t)(mul64(x - tl, et) >> 15);
        x = clamp(x, -ELEC_CBK, ELEC_CBK);               /* (the old string's clamp after its cabinet) */
        dc += ((x << 12) - dc) >> 10;                    /* (the DC blocked here: ~7 Hz) */
        out[i] = x - ((dc + 2048) >> 12);
    }
    B->tl = tl; B->dc = dc;
}
static inline int32_t elec_sat(int32_t x)               /* tanh within ~2 % (a clamped Pade: x (27 + x^2) / (27 + 9 x^2)), Q15 */
{
    int32_t x2;
    x = clamp(x, -3 * 32768, 3 * 32768);
    x2 = (int32_t)(mul64(x, x) >> 15);
    return x * ((27 * 32768 + x2) >> 7) / ((27 * 32768 + 9 * x2) >> 7);   /* (32-bit: no 64-bit division here) */
}
static const param_desc_t STR_ELEC[3] = {
    {"DRIVE", F_PCT, 0, 127, 40, 0}, {"TONE", F_PCT, 0, 127, 64, 0}, {"STRUM", F_PCT, 0, 127, 40, 0}};
#else
#define elec_trk(t) 0
#endif
/* (p10) FDBK: a guitar's feedback. Plucked as PLUCK, then an amp hears the string and plays it back into it: the BODY
 * page becomes the amp's. GAIN how much comes back, DIST the amp's drive (a soft clip: the loop's own limiter),
 * SPEAKR where along the period the speaker's sound meets the string (which harmonic it blooms into), BLOOM how slowly
 * the feedback grows while the key is held. BRIGHT stays the tone. No memory more: the speaker's tap is the line. */
static const param_desc_t STR_AMP[5] = {
    {"MOVE", F_PCT, 0, 127, 28, 0},                /* (par12) POS: the guitar swayed before the amp */
    {"GAIN", F_PCT, 0, 127, 64, 0}, {"DIST", F_PCT, 0, 127, 50, 0},   /* (V10.23: heard at once, as FEEDBACK) */
    {"SPEAKR", F_PCT, 0, 127, 40, 0}, {"BLOOM", F_PCT, 0, 127, 40, 0}};
static const param_desc_t *string_desc(const track_t *t, uint32_t k)
{
#if FELUCCA_ELEC
    if (k >= 5u && t->p[P_E0] >= SX_EB) return &STR_ELEC[k - 5u];   /* (V10.9.68) ELÉCTRICA: the BODY page the amp's */
#endif
    return k >= 3u && t->p[P_E0] == SX_FDBK ? &STR_AMP[k - 3u] : 0;
}

/* (V10.9.68) a voice's line: 128 (eight voices), ELÉCTRICA's 168 (six: 1008 of the part's 1024; a seventh and eighth
 * voice share the first two's), its strings at the full or half rate down to ~130 Hz */
static uint32_t str_sl(const track_t *t)
{
#if FELUCCA_ELEC
    if (t->p[P_E0] >= SX_EB) return 168u;
#endif
    (void)t; return ST_SL;
}
static int16_t *str_line(const track_t *t, const voice_t *v)
{
    uint32_t sl = str_sl(t);
    return comb_buf[(uint32_t)(t - trk) % NTRK] + ((uint32_t)(v - t->v) % (sl == ST_SL ? NVOICE : 6u)) * sl;
}
/* 2^-x, x Q8 (0 .. 16 octaves), Q16 (a quadratic between the octaves: 0.3 % at worst) */
static uint32_t str_exp2n(uint32_t x)
{
    uint32_t i = x >> 8, f = (x & 255u) << 8, y;
    if (i >= 16u)
        return 0;
    y = 65536u - ((f * 43024u) >> 16) + ((((f * f) >> 16) * 10256u) >> 16);
    return y >> i;
}
/* the loop's period (Q8, in the loop's samples) at phase increment inc, and its rate's shift (a pass every 2^d) */
static uint32_t str_period(uint32_t inc, uint32_t *d, uint32_t sl)
{
    const uint32_t ST_MAXP_ = (sl - 6u) << 8;
    uint32_t per = 0xFFFFFFFFu / ((inc >> 8) | 1u), k = 0;
    while (per > ST_MAXP_ && k < 5u) {
        per >>= 1;
        k++;
    }
    *d = k;
    return per > ST_MAXP_ ? ST_MAXP_ : per;
}
/* the loop's gain (Q15) for a T60 of 50 ms x 2^(DECAY / 16) at a period of real Q8 samples: g = 2^-(9.97 T / T60) */
static int32_t str_gain(uint32_t real, int32_t decay)
{
    uint32_t x = ((real >> 4) * 296u) >> 4;              /* 9.97 / (44100 x 0.05) a sample, Q16 */
    x = ((x >> 4) * (str_exp2n((uint32_t)clamp(decay, 0, 127) * 2048u / 127u) >> 4)) >> 8;
    x >>= 8;                                             /* (Q8 octaves) */
    return clamp((int32_t)(str_exp2n(x) >> 1), 0, 32740);
}

/* the EXCITE's sample i of n (z a noise sample, lp PLUCK's low-pass state, k its coefficient) */
static int32_t str_exc(uint32_t mode, uint32_t i, uint32_t n, uint32_t pp, uint32_t wd, int32_t z, int32_t *lp, int32_t k)
{
    int32_t dx;
    switch (mode) {
    case SX_NOISE: return z;
    case SX_PLUCK: *lp += ((z - *lp) * k) >> 15; return *lp * 2;
    case SX_PICK:                                        /* the string pulled aside at POS, let go: a triangle */
        return (i < pp ? (int32_t)(i * 16384u / pp) : (int32_t)((n - i) * 16384u / (n - pp + 1u))) + (z >> 3);
    default:                                             /* HAMMER MALLET: a raised cosine at POS, its width */
        dx = (int32_t)i - (int32_t)pp;
        dx = dx < 0 ? -dx : dx;
        return dx < (int32_t)wd ? (16384 + sine_i(0x40000000u + (uint32_t)dx * (0x80000000u / wd))) >> 1 : 0;
    }
}
static void string_note_on(track_t *t, voice_t *v)
{
    const int16_t *p = t->p;
    int16_t *b = str_line(t, v);
    const uint32_t SL = str_sl(t);
    uint32_t d, per = str_period(pitch_inc((uint32_t)clamp(v->pitch16, 0, 2047)), &d, SL), n = per >> 8, mode = (uint32_t)p[P_E0] % SX_NE;
    uint32_t i, w, pp, wd;
    int32_t pos = clamp(p[P_E3], 0, 127);
#if FELUCCA_ELEC
    if (mode >= SX_EB) {                                 /* (V10.9.68) ELÉCTRICA: fingers (a soft bump), a pick (its
                                                          * triangle); strummed after the notes struck with it */
        uint32_t tk = (uint32_t)(t - trk) % NTRK, vi = (uint32_t)(v - t->v) % 6u, j, rank = 0;
        elec_t *e = &elec_z[tk][vi];
        for (j = 0; j < 6u; j++)
            if (j != vi && t->v[j].active && elec_z[tk][j].age == 0) rank++;
        if (!rank) elec_dir[tk] ^= 1u;                   /* (a chord's first: down, then up, in turn) */
        if (!v->env) memset(e, 0, sizeof *e);
        {   /* (V10.9.76) the part silent: its cabinet from rest */
            uint32_t j, any = 0;
            for (j = 0; j < NVOICE; j++) any |= (uint32_t)(t->v[j].active && t->v[j].env && &t->v[j] != v);
            if (!any) memset(&elec_cb[tk], 0, sizeof elec_cb[0]);
        }
        e->age = 0;
        e->strum = (int32_t)rank * clamp(p[P_E7], 0, 127) * (elec_dir[tk] ? 9 : 6);   /* (~25 / 17 ms a string at 127) */
        mode = mode == SX_EB ? SX_MALLET : SX_PICK;
    }
#endif
    if (mode == SX_FDBK) {                               /* (p10) plucked; the feedback grows again from 0 */
        mode = SX_PLUCK;
        v->s[6] = 0;
        pos = 24;                                        /* (par12: POS is MOVE; plucked near the bridge) */
    }
    int32_t nz = (int32_t)(v->note * 2654435761u + 0x9E37u) | 1, nz2, lp = 0, lp2 = 0, amp = 9000 + v->vel * 90, sum = 0, k, mean;
    int32_t br = clamp(p[P_E2] + v->vel / 4 - 16, 0, 127);
    if (!v->env) {                                       /* (from silence: the line and the loop at rest) */
        for (i = 0; i < SL; i++)
            b[i] = 0;
        for (i = 0; i < 8u; i++)
            v->s[i] = 0;
        v->ph[1] = 0;
        v->ph[2] = 0;
    } else
        nz = (int32_t)v->ph[0] | 1;
    if (n < 2u)
        n = 2;
    pp = 2u + (n * (uint32_t)pos) / 256u;
    wd = mode == SX_HAMMER ? n / 8u + 1u : n / 3u + 1u;
    k = 4000 + br * 225;                                 /* (PLUCK's noise low-passed, brighter with BRIGHT and the velocity) */
    nz2 = nz;
    w = (v->ph[1] & 255u) % SL;
    for (i = 0; i < n; i++) {                            /* (the noises at POS: less what a pick there leaves, the same
                                                         * noise POS samples behind: a comb, without a buffer) */
        uint32_t q = (w + SL - n + i) % SL;
        int32_t e = str_exc(mode, i, n, pp, wd, (int32_t)(noise32(&nz) >> 17) - 16384, &lp, k);
        if (mode <= SX_PLUCK && pos && i >= pp)
            e -= str_exc(mode, i - pp, n, pp, wd, (int32_t)(noise32(&nz2) >> 17) - 16384, &lp2, k);
        e = (e * amp) >> 14;
        sum += e;
        b[q] = (int16_t)clamp((b[q] >> 1) + e, -32767, 32767);   /* (struck again: what rings halved) */
    }
    mean = sum / (int32_t)n;                             /* (no DC in the loop) */
    for (i = 0; i < n; i++) {
        uint32_t q = (w + SL - n + i) % SL;
        b[q] = (int16_t)clamp(b[q] - mean, -32767, 32767);
    }
    v->ph[0] = (uint32_t)nz;
}

static void string_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    int16_t *b = str_line(t, v);
    const uint32_t SL = str_sl(t);
    uint32_t d, per = str_period(m->inc, &d, SL), D = 1u << d, i, w = (v->ph[1] & 255u) % SL, cnt = (v->ph[1] >> 8) & 63u;
    int32_t lp = v->s[0], r1 = v->s[1], apx = v->s[2], apy = v->s[3], y0 = v->s[4], y1 = v->s[5], bl = v->s[6], bb = v->s[7];
    int32_t dc = (int32_t)v->ph[2], nst = (int32_t)v->ph[0] | 1, bow = v->gate ? clamp(p[P_E7], 0, 127) : 0, body = clamp(p[P_E5], 0, 127), bf;
    int32_t fb = p[P_E0] == SX_FDBK, fk = 0, fdr = 0, fdo = 0, fol = 0, fz0 = 0, mvo = 0;
#if FELUCCA_ELEC
    int32_t el = p[P_E0] >= SX_EB && p[P_E0] < SX_NE, eb = p[P_E0] == SX_EB, edrv = 0, etone = 0, ptap = 0;
    elec_t *e = &elec_z[(uint32_t)(t - trk) % NTRK][(uint32_t)(v - t->v) % 6u];
    if (el) {
        bow = 0; body = 0;
        edrv = 4096 + clamp(p[P_E5], 0, 127) * (eb ? 160 : 1100);   /* (Q12: x1 .. x6 a bass, x1 .. x35 a guitar) */
        etone = clamp(p[P_E6], 0, 127);
    }
#else
    const int32_t el = 0;
#endif
    uint32_t ft = 0, mv = v->ph[0];
#if FELUCCA_ELEC
    const int32_t pm = el ? (int32_t)elec_pm[(uint32_t)(t - trk) % NTRK] : 0;   /* (V10.9.69: the palm mute, 0..65535) */
#endif
    int32_t br = clamp(p[P_E2] + ((m->shape - (64 << 8)) >> 8), 0, 127), a;
#if FELUCCA_ELEC
    if (el) br = clamp(br - (int32_t)(e->age >> 13), 0, 127);   /* (its highs die first: BRIGHT down ~5 a second) */
#endif
    a = 5000 + br * 218;
#if FELUCCA_ELEC
    if (el) a = 22000 + br * 84;                         /* (a steel string: bright, its loss a pass far less than a nylon's) */
    if (pm) a -= (int32_t)(((int64_t)(a - 12000) * pm) >> 16);   /* (muted: the palm on it, darker) */
#endif
    int32_t s15 = clamp(p[P_E4], 0, 127) * 193, comp, dly, di, fr, g, pk = 0;
    if (fb) {                                            /* (p10) FDBK: the BODY page is the amp's */
        int32_t mk = clamp(p[P_E3], 0, 127), dv = clamp(p[P_E5], 0, 127);
        if (v->gate)                                     /* BLOOM: 6 ms .. 6 s up (par11: a harder hit blooms sooner); (par12)
                                                         * let go, it stays: the ADSR's RELEASE is the feedback's */
            bl += 8192 >> (clamp(p[P_E7] - v->vel / 4, 0, 127) / 12);
        bl = clamp(bl, 0, 32767);
        fk = (clamp(p[P_E4], 0, 127) * (bl >> 7)) >> 2;    /* GAIN x the bloom (Q15 / 4: a quarter at most a pass) */
        fdr = 256 + dv * 24;                               /* DIST: x1 .. x13 into the clip */
        fdo = 256 + ((dv * dv) >> 2);                      /* (par12) and the amp heard: x1 .. x17 into a fuzz */
        fol = 8192 + 24576 * 256 / fdo;
        fol = (fol * (32 - ((bl * 26) >> 15))) >> 5; /* one gain per block, not a second gain per sample */                    /* (its level kept: -11 dB at the most) */
        fz0 = clamp(fdo * 3, -32767, 32767);
        fz0 = (3 * fz0 - ((((fz0 * fz0) >> 15) * fz0) >> 15)) >> 1;
        mv += (uint32_t)(mk * mk) << 10;                   /* (par12) MOVE: ~0.07 .. 2.7 Hz, two sines: the speaker's
                                                         * distance swaying (+-48 of SPEAKR at the most) */
        mvo = ((sine_i(mv) + (sine_i(mv * 3u + 0x40000000u) >> 1)) * mk) >> 17;
        s15 = 0;
        bow = 0;
        body = 0;
    }
    comp = 128 + ((32768 - a) << 8) / a + ((32768 + s15) << 8) / (32768 - s15);   /* the average's, the low-pass's, the allpass's delays */
    dly = (int32_t)per - comp;
#if FELUCCA_ELEC
    if (el) {                                            /* (the tension's curve: a touch sharp while loud, ~10 / 20 cents) */
        dly -= (int32_t)(mul64(dly, (int32_t)(v->ph[1] >> 16)) >> (eb ? 22 : 23));
        ptap = clamp((int32_t)(((per >> 8) * (eb ? 46u : 31u)) >> 8), 1, (int32_t)SL - 2);   /* (the pickup: 0.18 / 0.12 of the string) */
    }
#endif
    if (dly < (2 << 8))
        dly = 2 << 8;
    di = dly >> 8;
    fr = dly & 255;
    ft = 1u + (((uint32_t)di * (12u + 2u * (uint32_t)clamp(p[P_E6] + mvo + (fb ? (m->shape - (64 << 8)) >> 8 : 0), 0, 127))) >> 8);
    /* SPEAKR: 0.05 .. 1 period back; (par11) LFO / ENV -> SHAPE move it too: the guitar walked to and from the amp, the
     * feedback jumping from harmonic to harmonic */
    if (ft > SL - 2u)
        ft = SL - 2u;
    g = str_gain(per << d, p[P_E1]);
    if (!v->gate && !fb) {                               /* (p5) let go: RELEASE the damper (FDBK: the ADSR's) (low: a palm mute; high: it
                                                         * rings its DECAY out) */
        g = (g * str_gain(per << d, p[P_REL])) >> 15;   /* (both < 2^15: in 32 bits) */
        if ((v->ph[1] >> 16) < 512u)                     /* (under ~-36 dB: damped out, no limit cycle left ringing) */
            g = (g * 29000) >> 15;
    }
#if FELUCCA_ELEC
    if (pm) {                                            /* (V10.9.69) the palm mute: the string's decay ~0.2 s */
        int32_t gm = (g * str_gain(per << d, 30)) >> 15;
        g += (int32_t)(((int64_t)(gm - g) * pm) >> 16);
    }
#endif
    uint32_t vsh = VH_SH(), st;                         /* (V10.7.56, voice.c voice_half: half 2) at half the rate the loop
                                                         * still runs on the full rate's time (its line, its period, no
                                                         * resampling at a change of rate: in tune, seamless); each output
                                                         * sample two of its steps on, BODY's and the DC block's Hz kept */
    bf = (int32_t)((327u * str_exp2n(2048u - (uint32_t)clamp(p[P_E6], 0, 127) * 896u / 127u)) >> 8) << vsh;   /* (2 sin(pi f / FS), Q15: 70 .. 790 Hz) */
    if (n > CTL)
        n = CTL;
    for (st = 0; st < (n << vsh); st++) {              /* (st: the full rate's samples; i the output's) */
        int32_t s;
#if FELUCCA_ELEC
        if (el && e->strum > 0) { e->strum--; continue; }   /* (strummed: this string's turn not yet) */
#endif
        if (++cnt >= D) {                                /* a pass of the loop */
            int32_t x0 = b[(w + SL - (uint32_t)di) % SL], x1 = b[(w + SL - (uint32_t)di - 1u) % SL];
            int32_t r = x0 + (((x1 - x0) * fr) >> 8), x, yy;
            x = el ? (r * 3 + r1) >> 2 : (r + r1) >> 1;   /* (V10.9.68 ELÉCTRICA: a lighter average, a steel string's highs) */
            r1 = r;
            if (bow)                                     /* BOW (p5): noise into the loop before its low-pass, so what
                                                         * sounds is the string, not a layer of noise over it */
                x += (((int32_t)(noise32(&nst) >> 20) - (int32_t)(noise32(&nst) >> 20)) * bow) >> 7;
            if (fk) {                                    /* the amp: the string heard SPEAKR back, driven into a soft
                                                         * clip (3x - x^3) / 2, played back into the string */
                int32_t c = b[(w + SL - ft) % SL];
                bb += (c - bb) >> 5;                     /* (its DC tracked and taken out: none builds up in the loop) */
                c = clamp(((c - bb) * fdr) >> 8, -32767, 32767);
                c = (3 * c - ((((c * c) >> 15) * c) >> 15)) >> 1;
                x += (c * fk) >> 15;
            }
            lp += ((x - lp) * a) >> 15;
            yy = ((-s15 * (lp - apy)) >> 15) + apx;      /* (the allpass, its coefficient -STRETCH) */
            apx = lp;
            apy = clamp(yy, -32767, 32767);
            yy = apy * g / 32768;                        /* (towards 0: no limit cycle left ringing) */
            yy = clamp(yy, -32767, 32767);
            b[w] = (int16_t)yy;
            w = (w + 1u) % SL;
            y0 = y1;
            y1 = yy;
            cnt = 0;
        }
        if ((st & vsh) != vsh)                           /* (at half the rate: every other one heard) */
            continue;
        i = st >> vsh;
        s = y0 + (((y1 - y0) * (int32_t)cnt) >> d);
        if (body) {                                      /* BODY: a band at SIZE under the string */
            int32_t hi;
            bl += (bf * bb) >> 15;
            hi = s - bl - ((10900 * bb) >> 15);
            bb += (bf * hi) >> 15;
            bb = clamp(bb, -65536, 65536);
            s += (bb * body) >> 8;
        }
        if (fb) {                                        /* (par12) the amp heard: the string into a fuzz ((3x - x^3) / 2,
                                                         * biased: a tube's even harmonics), its level kept; the loop
                                                         * rides at the clip: -15 dB once bloomed, beside a pluck */
            int32_t c = clamp(((s * fdo) >> 8) + fdo * 3, -32767, 32767);
            c = ((3 * c - ((((c * c) >> 15) * c) >> 15)) >> 1) - fz0;   /* (less the bias's own: no step at the note) */
            s = (c * fol) >> 15;                         /* (V10.23, a tester: "FDBK barely heard": the bloom's
                                                         * level was taken twice, here and in fol, -15 dB more) */
        }
#if FELUCCA_ELEC
#ifndef ELEC_NOPOST
#define ELEC_NOPOST 0
#endif
        if (el && !ELEC_NOPOST) {                       /* the pickup, the amp, the cabinet */
            const int32_t (*C)[5] = ELEC_BQ[!eb];
            int32_t c = (s - b[(w + SL - (uint32_t)ptap) % SL]) >> 1, x, lv;   /* (half scale: the int16 states) */
            c += (int32_t)(mul64((int32_t)(mul64(c, c) >> 14), 11469) >> 15);   /* (a coil's asymmetry: + 0.35 x^2) */
            c = elec_bq(e->z[0], C[0], c);                /* (its resonance) */
            x = (int32_t)(mul64(c, edrv) >> 11);         /* (back to full scale, driven) */
            x = clamp(x, -(1 << 21), 1 << 21);              /* (not +-2^22: -2^22 reads as a ROM address to the build's check) */
            x = x > 0 ? (x << 7) / ((32768 + x) >> 8) : (x << 7) / ((32768 - (x * 3 >> 2)) >> 8);   /* (a triode: soft, uneven; 32-bit) */
            lv = x < 0 ? -x : x;
            e->sag += (int32_t)(mul64(lv - e->sag, lv > e->sag ? 98 : 7) >> 15);   /* (the supply sagging: ~7 ms in, ~150 ms out) */
            x = elec_sat(((x * 3 >> 1) << 10) / ((32768 + (e->sag * clamp(p[P_E5], 0, 127) >> 9)) >> 5));   /* (its sag: down to -4 dB driven hard) */
            if (eb) {                                    /* (the bass: its own cabinet, TONE and DI) */
                x >>= 1;
                for (uint32_t q = 1; q < 5u; q++) x = elec_bq(e->z[q], C[q], x);   /* (the cabinet, half scale) */
                x <<= 1;
                e->tl += (int32_t)(mul64(x - e->tl, 9000) >> 15);   /* TONE: under 64 darker, over it brighter (~2 kHz) */
                x += (int32_t)(mul64(x - e->tl, (etone - 64) * 512) >> 15);
                e->di += (int32_t)(mul64(s - e->di, 6554) >> 15); x = (int32_t)(mac2_64(x, 19661, e->di, 18022) >> 15);   /* (the bass's DI under the cab) */
            }                                            /* (the guitar: its cabinet and TONE the part's, elec_bus) */
            s = clamp(x, -65536, 65536);
        }
#endif
        dc += ((s << 12) - dc) >> (10u - vsh);                    /* (the output's DC blocked: ~7 Hz; Q12, what sticks under a
                                                         * quarter of a step: rounded away) */
        {
            int32_t sb = s - ((dc + 2048) >> 12);
            pk = sb > pk ? sb : -sb > pk ? -sb : pk;
#if FELUCCA_ELEC
            if (el && !eb) sb = s;                       /* (V10.9.76: the guitar's DC with it into the part's cabinet, as
                                                         * into its own before: elec_bus blocks it after) */
#endif
            out[i] += voice_amp(sb, m, i);
        }
    }
#if FELUCCA_ELEC
    if (el) e->age += n << vsh;                          /* (its samples rung) */
#endif
    v->ph[0] = fb ? mv : (uint32_t)nst;
    v->ph[1] = w | cnt << 8 | (uint32_t)(pk > 65535 ? 65535 : pk) << 16;   /* (p5: the block's peak, string_done) */
    v->ph[2] = (uint32_t)dc;
    v->s[0] = lp; v->s[1] = r1; v->s[2] = apx; v->s[3] = apy; v->s[4] = y0; v->s[5] = y1; v->s[6] = bl; v->s[7] = bb;
}
/* (par12) the amplitude: FDBK the ADSR (ATTACK fades it in, RELEASE the feedback's), the other EXCITEs their own (the
 * ADSR held at full: the string rings past the step, RELEASE its damper) */
static int32_t string_amp(track_t *t, voice_t *v, int32_t adsr)
{
    if (t->p[P_E0] == SX_FDBK || v->stage == 4u)
        return adsr;
    v->env = 1 << 24;
    return 32767;
}
/* (p5) the string its own amplitude (ownenv): the voice ends once let go and silent (its last block's peak ~-66 dB) */
static int string_done(track_t *t, voice_t *v)
{
    (void)t;
    return !v->gate && (v->ph[1] >> 16) < 16u;
}
/* the part's FILTER: its COMB lines are the strings, so a COMB TYPE plays as BP (the body's band) */
static void string_block(track_t *t)
{
    if (FT_IS_COMB(ft_of(t->p)))
        t->p[P_FTYPE] = FT_BP;
}

/* {EXCITE, DECAY, BRIGHT, POS, STRETCH, BODY, SIZE, BOW (FDBK: GAIN DIST SPEAKR BLOOM)}, {A D S R}, fenv, mono */
static const preset_t STRING_PRESETS[] = {
    /* (V10.6i, reworked in place: the stored numbers kept, PROGRAM CHANGE too; browsed in STRING_ORDER) the string's
     * own envelope: RELEASE its damper (FDBK: the whole ADSR); SHP moves BRIGHT (FDBK: SPEAKR), CUT the part's FILTER;
     * ENV 2 -> AMP swells a bowed note in */
    {"NYLON", {SX_PLUCK, 72, 52, 28, 0, 60, 40, 0}, {0, 64, 127, 104}, 0, TAG(PLUCK), FX(0, 0, 0, 30), PAT(3), .mod = R_PLUCKED},                                                  /* softer is darker */
    {"STEEL GTR", {SX_PICK, 86, 88, 24, 6, 40, 52, 0}, {0, 64, 127, 104}, 0, TAG(PLUCK), FX(0, 15, 0, 30), PAT(3), .mod = R_PLUCKED},
    {"HARP", {SX_PLUCK, 96, 62, 64, 0, 30, 30, 0}, {0, 64, 127, 112}, 0, TAG(PLUCK), FX(0, 0, 10, 55), PAT(6),
     MODS(MMOD(1, PS_RAND, PD_PAN, 20), P_FCUT, 78, MMOD(2, PS_VEL, PD_CUT, 62))},                   /* the strings across the harp */
    {"KOTO", {SX_PICK, 78, 98, 14, 16, 30, 62, 0}, {0, 64, 127, 104}, 0, TAG(PLUCK), FX(0, 0, 15, 40), PAT(5),
     MODS(MMOD(1, PS_AT, PD_PITCH, 11), P_FCUT, 78, MMOD(2, PS_VEL, PD_CUT, 62))},                   /* AT presses it up ~2 st */
    {"BANJO", {SX_PICK, 52, 112, 10, 4, 90, 92, 0}, {0, 64, 127, 96}, 0, TAG(PLUCK), FX(0, 0, 0, 20), PAT(4), .mod = R_PLUCKED},
    {"PIANO", {SX_HAMMER, 104, 76, 18, 42, 20, 22, 0}, {0, 64, 127, 92}, 0, TAG(KEYS), FX(0, 0, 0, 35), PAT(6),
     MODS(P_FCUT, 78, MMOD(1, PS_VEL, PD_CUT, 62), MMOD(2, PS_KEY, PD_E(1), -20))},                  /* the low notes ring longer */
    {"DULCIMER", {SX_HAMMER, 92, 100, 20, 26, 36, 60, 0}, {0, 64, 127, 108}, 0, TAG(PLUCK), FX(0, 10, 10, 40), PAT(5), .mod = R_PLUCKED},
    {"MARIMBA", {SX_MALLET, 56, 40, 64, 72, 80, 70, 0}, {0, 64, 127, 80}, 0, TAG(BELL), FX(0, 0, 0, 30), PAT(5), .mod = R_PLUCKED},
    {"PLUCK BASS", {SX_PLUCK, 62, 36, 20, 0, 50, 10, 0}, {0, 64, 127, 80}, 0, 1 | TAG(BASS), FX(0, 0, 0, 5), PAT(2),
     MODS(P_GLIDE, 8, MMOD(1, PS_VEL, PD_SHP, 30))},                                      /* legato: a slide */
    {"BOWED", {SX_NOISE, 118, 46, 30, 0, 50, 40, 70}, {30, 64, 127, 96}, 0, TAG(PAD), FX(0, 20, 10, 60), PAT(5),
     MODS(MENV2(50, 64, 127, 70), MMOD(1, PS_ENV2, PD_AMP, 63), P_LRATE, 86, P_LD_PIT, 1,
          MMOD(2, PS_AT, PD_E(7), 30))},                                                  /* swells in; AT: the bow */
    {"INIT STRING", {SX_PLUCK, 72, 60, 28, 0, 40, 40, 0}, {0, 64, 127, 90}, 0, TAG(PLUCK), FX(0, 0, 0, 0)},
    {"METAL STR", {SX_NOISE, 100, 120, 10, 112, 0, 0, 0}, {0, 64, 127, 104}, 0, TAG(PLUCK), FX(0, 0, 20, 45), PAT(3),
     MODS(MENV2(0, 30, 0, 20), MMOD(1, PS_ENV2, PD_PITCH, 8), MMOD(2, PS_RAND, PD_PAN, 35))},   /* each hit falls */
    {"FEEDBACK", {SX_FDBK, 90, 70, 24, 60, 70, 40, 60}, {0, 64, 127, 90}, 0, TAG(LEAD), FX(30, 0, 30, 30), PAT(5),
     MODS(MMOD(1, PS_MODW, PD_E(4), 30), MMOD(2, PS_AT, PD_E(6), 30))},                  /* MODW GAIN, AT SPEAKR */
    {"SHOEGAZE", {SX_FDBK, 110, 50, 30, 55, 100, 90, 70}, {40, 64, 127, 112}, 0, TAG(PAD), FX(20, 30, 30, 70), PAT(5),
     MODS(P_LWAVE, LW_DRIFT, P_LRATE, 30, P_LD_SHP, 20)},   /* the amp wanders */
    {"SQUEAL", {SX_FDBK, 80, 96, 16, 70, 110, 12, 30}, {0, 64, 127, 80}, 0, TAG(LEAD), FX(40, 0, 30, 25), PAT(4),
     MODS(P_LWAVE, LW_SH, P_LRATE, -11, P_LD_SHP, 30, MMOD(1, PS_MODW, PD_E(5), 40))},   /* harmonics jump */
    {"EBOW", {SX_FDBK, 127, 44, 40, 50, 20, 64, 90}, {20, 64, 67, 100}, 0, TAG(LEAD), FX(0, 20, 30, 40), PAT(5),
     MODS(P_LRATE, 84, P_LD_PIT, 1, P_LFADE, 80, MMOD(1, PS_AT, PD_E(4), 25))},
#if FELUCCA_ELEC
    /* (V10.9.68) ELÉCTRICA: DRIVE TONE STRUM on the BODY page */
    {"E.BASS", {SX_EB, 86, 70, 40, 4, 30, 60, 0}, {0, 64, 127, 100}, 0, 1 | TAG(BASS), FX(0, 0, 0, 10), PAT(1)},
    {"E.BASS DRIVE", {SX_EB, 82, 80, 30, 4, 100, 70, 0}, {0, 64, 127, 96}, 0, 1 | TAG(BASS), FX(0, 0, 0, 10), PAT(1)},
    {"E.GTR CLEAN", {SX_EG, 98, 80, 28, 6, 8, 64, 40}, {0, 64, 127, 104}, 0, TAG(PLUCK), FX(0, 25, 10, 30), PAT(3)},
    {"E.GTR CRUNCH", {SX_EG, 100, 78, 24, 6, 70, 60, 50}, {0, 64, 127, 94}, 0, TAG(PLUCK), FX(0, 10, 20, 25), PAT(3)},
    {"E.GTR LEAD", {SX_EG, 112, 74, 20, 8, 118, 70, 0}, {0, 64, 127, 92}, 0, TAG(LEAD), FX(0, 10, 35, 30), PAT(4)},
#endif
};
/* (V10.6i) the browsing order: to play, then the experiments, then INIT */
static const uint8_t STRING_ORDER[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9,   /* to play */
#if FELUCCA_ELEC
                                       16, 17, 18, 19, 20,             /* (V10.9.68) ELÉCTRICA */
#endif
                                       15, 12, 13, 14, 11,             /* experiments */
                                       10};                            /* INIT */
_Static_assert(sizeof STRING_ORDER == NELEM(STRING_PRESETS), "STRING's browsing order: every preset once");

static const engine_t ENG_STRING = {
    .name = "STRING",
    .page_title = {"STRING", "BODY"},
    .edit = {
#if FELUCCA_ELEC
        {"EXCITE", F_ENUM, 0, SX_NE - 1, SX_PLUCK, N_STR_EXC_E},   /* (V10.9.68: E.BASS, E.GTR) */
#else
        {"EXCITE", F_ENUM, 0, SX_N - 1, SX_PLUCK, N_STR_EXC},
#endif
        {"DECAY", F_PCT, 0, 127, 72, 0},
        {"BRIGHT", F_PCT, 0, 127, 60, 0},
        {"POS", F_PCT, 0, 127, 28, 0},
        {"STRETCH", F_PCT, 0, 127, 0, 0},
        {"BODY", F_PCT, 0, 127, 40, 0},
        {"SIZE", F_PCT, 0, 127, 40, 0},
        {"BOW", F_PCT, 0, 127, 0, 0},
    },
    .presets = STRING_PRESETS,
    .npresets = NELEM(STRING_PRESETS),
    .keep = 0xF3u,                                       /* (s[0] s[1] s[4..7]: struck again, the loop rings on) */
    .note_on = string_note_on,
    .render = string_render,
    .half = 2,                   /* (V10.7.56) it sees CTL / 2 samples: the loop on the full rate's time (string_render) */
    .knob = {P_E0, P_E1, P_E2, P_E3},
    .block = string_block,
    .ownenv = 1,                                         /* (p5: RELEASE its damper; the sequencer's short gates let it ring) */
    .done = string_done,
    .desc = string_desc,
    .amp = string_amp,
};

