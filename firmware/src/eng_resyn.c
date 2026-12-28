/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (JIANT EAR beta130) RESYN, engine 13 (ENGI_RESYN, SLICE's / ADD's old number, never EAR's). The owner: "le falta más
 * profundidad en el sound design, modos de síntesis, de resíntesis de samples, usar los samples como tablas y generar
 * sintetizadores a través de los samples, poder hacer un stretch más tipo un paulstretch". A slot made into a synth,
 * three ways (MODE), the key's pitch from the slot's own root:
 *
 *   TABLE     a cycle of the slot at POS (a period of its root) looped as a wave, its seam a crossfade (SIZE: short,
 *             raw and buzzy, to long and soft); SPEED scans POS through the slot, the wave changing as it goes; SMEAR moves each
 *             cycle's start at random (breath, grit); DETUNE a second wave beside it, apart in the field (SPREAD).
 *   STRCH     the slot stretched x1 .. x1000 (SPEED: 127 as recorded, down to a thousandth; 0 still), four long
 *             windows overlapping (SIZE 50 ms .. 1.5 s), each from POS's place give or take SMEAR, DETUNE apart: the
 *             sound a slow smeared cloud, Paulstretch's kind (its phases left, the windows' places drawn instead).
 *   SPECT     the slot heard at POS as up to 16 partials (SIZE how many) at the harmonics of its root (ROOT moves the
 *             comb), played back as sines at the key's: TILT the darker or brighter, SMEAR stretches them apart
 *             (inharmonic: bells, metal), DETUNE each its own few cents. SPEED 0: the spectrum frozen at POS; up, it
 *             follows POS as it travels (FWD or PING across RANGE), read again a partial a block.
 *
 * EDIT 1 SOURCE  SLOT, POS, MODE, SPEED       EDIT 2 COLOR  SIZE, SMEAR, TILT, DETUNE
 * EDIT 3 MOVE    RANGE, TRAVEL, ROOT, SPREAD  EDIT 4 REC    SRC, BARS, RATE, DO (a slot recorded, then made a synth)
 *
 * Each voice's state lives where GRAIN keeps a voice's grains (eng_grain.c ear_gr: a part is one engine at a time) */
static const char *const N_RS_MODE[] = {"TABLE", "STRETCH", "SPECTRAL", 0};
enum { RZ_TABLE, RZ_STRETCH, RZ_SPEC };
static const char *const N_RS_TRAVEL[] = {"FWD", "PING", 0};
static const param_desc_t RESYN_X[8] = {
    {"RANGE", F_PCT, 0, 127, 64, 0},
    {"TRAVEL", F_ENUM, 0, 1, 0, N_RS_TRAVEL},
    {"ROOT", F_SEMI, -24, 24, 0, 0},
    {"SPREAD", F_PCT, 0, 127, 64, 0},
    EAR_REC_PAGE,
};
#define RZ_P 16u                     /* SPECTRAL's partials at most */
#define RZ_G 4u                      /* STRETCH's windows */
#define RZ_N 512u                    /* SPECTRAL's analysis window, frames */
typedef struct {
    uint32_t pos, inc, age, len, wk;  /* Q16 frames; Q16 a sample; samples; the window's phase step (Q32 of a half turn) */
    srd_t r;
    int8_t pan;
    uint8_t on;
} rs_g_t;
typedef struct {
    union {
        struct {                     /* TABLE: two waves (the second DETUNE's) */
            uint32_t x[2];           /* Q16 frames into the cycle */
            uint32_t st[2];          /* the cycle's start, Q16 frames */
            uint32_t nx[2];          /* the next one's, chosen at the seam (its crossfade goes into it) */
            srd_t r[4];
        } t;
        rs_g_t g[RZ_G];              /* STRETCH */
        struct {                     /* SPECTRAL */
            uint32_t ph[RZ_P];
            uint16_t at[RZ_P];       /* the partials' levels as analysed (Q15 of the loudest) */
            uint16_t am[RZ_P];       /* .. as played, gliding to them */
            uint16_t raw[RZ_P];      /* the magnitudes of the pass under way */
            int8_t dj[RZ_P];         /* DETUNE's own per partial */
            uint8_t k, pass;         /* the next partial to analyse; passes done */
        } s;
    } u;
    int32_t lp[2];                   /* TILT's state (TABLE, STRETCH), a side */
} rs_v_t;
typedef char rs_fits[sizeof(rs_v_t) <= sizeof(grain_t) * GR_N ? 1 : -1];
#define RSV(T_, V_) ((rs_v_t *)(void *)ear_gr[(uint32_t)((T_) - trk) % NTRK][GR_VI(T_, V_) % GR_NV])

static const preset_t RESYN_PRESETS[] = {
    /* .e: SLOT POS MODE SPEED SIZE SMEAR TILT DETUNE (SLOT 0-based: 9 PAD, 11 DRONE, 8 10 12 13 the voices, 14 15 the
     * Amens); MODS: P_LN1 RANGE, P_LN2 TRAVEL, P_LN3 ROOT, P_LN4 SPREAD */
    {.name = "WAVES", TRIM(4), .e = {9, 30, RZ_TABLE, 30, 40, 0, 0, 30}, .env = {2, 64, 127, 40}, FX(0, 10, 20, 40), .mono = TAG(KEYS)},
    {.name = "VOXSCAN", TRIM(8), .e = {8, 0, RZ_TABLE, 70, 30, 10, 10, 50}, .env = {20, 64, 127, 60}, FX(0, 20, 30, 60),
     .mono = TAG(PAD), MODS(P_LN1, 127, P_LN2, 1)},
    {.name = "VOXWAVE", TRIM(24), .e = {10, 40, RZ_TABLE, 20, 60, 0, -10, 20}, .env = {6, 64, 127, 40}, FX(0, 10, 20, 40), .mono = 1 | TAG(LEAD)},
    {.name = "GRIT", TRIM(20), .e = {14, 30, RZ_TABLE, 0, 0, 60, 20, 0}, .env = {0, 64, 127, 20}, FX(0, 0, 10, 20), .mono = 1 | TAG(BASS)},
    {.name = "PAULVOX", TRIM(14), .e = {12, 0, RZ_STRETCH, 20, 100, 30, -10, 20}, .env = {60, 64, 127, 90}, FX(0, 30, 30, 80), .mono = TAG(PAD),
     MODS(P_LN1, 127)},
    {.name = "GLACIER", TRIM(6), .e = {11, 20, RZ_STRETCH, 4, 127, 60, -20, 30}, .env = {90, 64, 127, 110}, FX(0, 40, 30, 100), .mono = TAG(PAD)},
    {.name = "AMENFOG", TRIM(14), .e = {15, 0, RZ_STRETCH, 14, 90, 40, 0, 10}, .env = {40, 64, 127, 90}, FX(0, 30, 20, 80), .mono = TAG(FX),
     MODS(P_LN1, 127)},
    {.name = "PARTIAL", TRIM(4), .e = {9, 30, RZ_SPEC, 0, 100, 0, 0, 20}, .env = {10, 64, 127, 50}, FX(0, 10, 20, 40), .mono = TAG(KEYS)},
    {.name = "BELLS", TRIM(4), .e = {11, 10, RZ_SPEC, 0, 127, 60, 20, 10}, .env = {0, 64, 60, 90}, FX(0, 20, 30, 60), .mono = TAG(BELL)},
    {.name = "MORPHER", TRIM(4), .e = {8, 0, RZ_SPEC, 40, 90, 0, -10, 30}, .env = {30, 64, 127, 70}, FX(0, 20, 30, 60), .mono = TAG(PAD),
     MODS(P_LN1, 127, P_LN2, 1)},
    {.name = "ORGANIC", TRIM(-2), .e = {13, 20, RZ_SPEC, 10, 60, 20, -20, 60}, .env = {40, 64, 127, 80}, FX(0, 30, 30, 70), .mono = TAG(PAD),
     MODS(P_LN4, 110)},
};

static uint32_t rs_slot(const track_t *t) { return (uint32_t)clamp(t->p[P_E0], 0, SMP_N - 1); }
/* the slot's root as a phase a frame (Q32), ROOT semitones off it */
static uint32_t rs_root_q(const track_t *t, const smp_t *s)
{
    int32_t p = (int32_t)s->root * 16 + s->tn + ear_x(t, RESYN_X, 2) * 16;
    return pitch_inc((uint32_t)clamp(p, 0, 127 * 16)) << s->sh;
}
/* SPEED as Q16 frames a block: 127 as recorded, every 7 down half as fast (x1000 near 1); 0 none */
static uint32_t rs_move(int32_t sp, uint32_t n, uint32_t sh)
{
    uint32_t st, q;
    if (sp <= 0)
        return 0;
    st = (uint32_t)(127 - sp) * 120u / 126u;           /* semitones under real time */
    q = (65536u >> (st / 12u));
    q = (uint32_t)(umul64(q, ear_ratio(-(int32_t)(st % 12u) * 16)) >> 16);
    return (q * n) >> sh;
}
static uint32_t isqrt32(uint32_t v)
{
    uint32_t r = 0, b = 1u << 30;
    while (b > v)
        b >>= 2;
    while (b) {
        if (v >= r + b) { v -= r + b; r = (r >> 1) + b; }
        else r >>= 1;
        b >>= 2;
    }
    return r;
}
/* SPECTRAL: partial k (harmonic k + 1 of q) over RZ_N frames from i0, its magnitude (~ 2^16 full scale) */
static uint32_t rs_goertzel(const smp_t *s, uint32_t i0, uint32_t q, uint32_t k)
{
    srd_t r = {0};
    uint64_t fq = umul64(q, k + 1u);
    int32_t c, s1 = 0, s2 = 0;
    uint32_t n, pw;
    int64_t p;
    if (fq >= 0x80000000u)                              /* (over the slot's Nyquist) */
        return 0;
    c = sine_i((uint32_t)fq + 0x40000000u);             /* 2 cos, Q14 */
    for (n = 0; n < RZ_N; n++) {
        int32_t x = i0 + n < s->fr ? srd_at(&r, s, i0 + n) : 0, y;
        x = (x * (int32_t)(n < RZ_N / 2u ? n : RZ_N - 1u - n)) >> 12;   /* a triangle (Bartlett) window; 12 bits */
        y = x + (int32_t)(mul64(c, s1) >> 14) - s2;
        s2 = s1;
        s1 = y;
    }
    p = mac2_64(s1, s1, s2, s2) - mul64((int32_t)(mul64(c, s1) >> 14), s2);
    if (p <= 0)
        return 0;
    for (pw = 0; (p >> pw) > 0xFFFFFFFFll; pw += 2)
        ;
    return isqrt32((uint32_t)(p >> pw)) << (pw / 2u);
}
static void rs_pass_done(rs_v_t *R)                    /* a pass's magnitudes as levels: the loudest Q15 */
{
    uint32_t k, mx = 1;
    for (k = 0; k < RZ_P; k++)
        if (R->u.s.raw[k] > mx) mx = R->u.s.raw[k];
    for (k = 0; k < RZ_P; k++)
        R->u.s.at[k] = (uint16_t)((uint32_t)R->u.s.raw[k] * 32767u / mx);
    R->u.s.pass++;
}
static void resyn_note_on(struct track *t, voice_t *v)
{
    ear_v_t *ev = EV(t, v);
    rs_v_t *R;
    const smp_t *s = smp_get(rs_slot(t));
    uint32_t ti = (uint32_t)(t - trk) % NTRK, k;
    memset(ev, 0, sizeof *ev);
    if (GR_VI(t, v) >= GR_NV || !s || !s->fr) {
        ev->done = 1;
        return;
    }
    R = RSV(t, v);
    memset(R, 0, sizeof *R);
    ev->slot[0] = (uint8_t)rs_slot(t);
    ev->pos[0] = (uint32_t)clamp(t->p[P_E1], 0, 127) * s->fr / 128u << 16;
    for (k = 0; k < RZ_P; k++)
        R->u.s.dj[k] = (int8_t)((int32_t)(ear_rand(ti) >> 25) - 64);
    for (k = 0; k < 2u; k++)
        R->u.t.st[k] = ev->pos[0];
    ear_last_note[ti] = v->note;
    ear_fs[ti].age = 0;                                 /* (beta133) FAT's PUNCH and SNAP: from this note */
}

/* the voice's place: FWD or PING across RANGE from POS, mv Q16 frames a block */
static void rs_travel(const track_t *t, ear_v_t *ev, const smp_t *s, uint32_t mv)
{
    uint32_t fr = s->fr, lo = (uint32_t)clamp(t->p[P_E1], 0, 127) * fr / 128u;
    uint32_t w = (uint32_t)ear_x(t, RESYN_X, 0) * (fr - lo) / 127u, L, H, pos = ev->pos[0];
    if (w < 64u) w = 64u;
    L = lo << 16;
    H = (lo + w > fr ? fr : lo + w) << 16;
    if (!mv) { if (pos < L || pos >= H) ev->pos[0] = L; return; }
    if (pos < L || pos >= H) pos = L;
    if (!ear_x(t, RESYN_X, 1) || !ev->dir) {
        pos += mv;
        if (pos >= H) {
            if (ear_x(t, RESYN_X, 1)) { pos = H - 65536u; ev->dir = 1; }
            else pos = L + (pos - H) % (H - L);
        }
    } else if (pos < L + mv) { pos = L; ev->dir = 0; }
    else pos -= mv;
    ev->pos[0] = pos;
}
/* TABLE's next cycle: where the voice is now, on whole cycles (a slot that holds its root scans in phase, no pitch
 * drift), SMEAR off it at random (up to ~4 cycles); never before X (the seam reads that far back) */
static uint32_t rs_next(const ear_v_t *ev, const smp_t *s, uint32_t Lw, uint32_t X, int32_t smear, uint32_t ti)
{
    uint32_t st = ev->pos[0] / Lw * Lw, fr = s->fr;
    if (smear) {
        int32_t jt = (int32_t)(ear_rand(ti) >> 20) - 2048;   /* +-2048 */
        int32_t span = (int32_t)(Lw >> 16) * smear * smear / 4000;
        int32_t f0 = ((int32_t)(st >> 16) + jt * span / 2048) % (int32_t)fr;
        st = (uint32_t)(f0 < 0 ? f0 + (int32_t)fr : f0) << 16;
    }
    if (st < X + 65536u)
        st = X + 65536u;
    return st;
}
/* TILT on TABLE's and STRETCH's sound: down a low-pass, up the highs over it */
static inline int32_t rs_tilt(int32_t *lp, int32_t x, int32_t tl)
{
    if (!tl)
        return x;
    if (tl < 0) {
        *lp += ((x - *lp) * (1200 + (64 + tl) * (64 + tl) * 7)) >> 15;
        return *lp;
    }
    *lp += ((x - *lp) * 3000) >> 15;                    /* (~650 Hz) */
    return x + (((x - *lp) * tl) >> 5);
}

static void resyn_render(struct track *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    ear_v_t *ev = EV(t, v);
    rs_v_t *R;
    const int16_t *p = t->p;
    uint32_t ti = (uint32_t)(t - trk) % NTRK, i, k, off = ear_off(), mode = (uint32_t)clamp(p[P_E2], 0, 2);
    const smp_t *s = smp_get(ev->slot[0]);
    uint32_t base, F, fr;
    int32_t sp = clamp(p[P_E3], 0, 127), size = clamp(p[P_E4], 0, 127), smear = clamp(p[P_E5], 0, 127);
    int32_t tilt = clamp(p[P_E6], -64, 63), det = clamp(p[P_E7], 0, 127), spread = ear_x(t, RESYN_X, 3);
    if (GR_VI(t, v) >= GR_NV) { ev->done = 1; return; }
    if (!s || !s->fr)
        return;
    R = RSV(t, v);
    fr = s->fr;
    F = fr << 16;
    base = ear_rate(m->inc, s, 0);
    rs_travel(t, ev, s, rs_move(sp, n, s->sh));

    if (mode == RZ_TABLE) {
        uint32_t q = rs_root_q(t, s), per, Lw, X, kx, b2, j;
        per = 0xFFFFFFFFu / ((q >> 16) | 1u);           /* a period at the root, Q16 frames */
        Lw = per;                                       /* one cycle: the key's pitch whatever the slot holds */
        if (Lw > F / 2u) Lw = F / 2u;
        if (Lw < (8u << 16)) Lw = 8u << 16;
        X = (Lw >> 7) * (uint32_t)(4 + size * 3 / 4);   /* SIZE: the seam 1/32 (raw, buzzy) .. 3/4 of the cycle (soft) */
        kx = (32768u << 8) / ((X >> 8) | 1u);           /* the seam's crossfade: Q15 a (Q16 >> 8) frame */
        b2 = det ? (uint32_t)(umul64(base, ear_ratio(det * 24 / 127 + 1)) >> 16) : 0u;   /* (up to ~0.2 semitone) */
        for (i = 0; i < n; i++) {
            int32_t o[2] = {0, 0};
            for (j = 0; j < (b2 ? 2u : 1u); j++) {
                uint32_t x = R->u.t.x[j], st = R->u.t.st[j], a = st + x, ia = a < F ? a : a - F;
                int32_t y = srd_lerp(&R->u.t.r[j * 2u], s, ia, 1);
                if (x >= Lw - X) {                      /* the seam: into the next cycle, from as far before its start */
                    uint32_t bq, f = (((x - (Lw - X)) >> 8) * kx) >> 8;
                    int32_t z;
                    if (!R->u.t.nx[j])
                        R->u.t.nx[j] = rs_next(ev, s, Lw, X, smear, ti);
                    bq = R->u.t.nx[j] + x - Lw;
                    z = srd_lerp(&R->u.t.r[j * 2u + 1u], s, bq < F ? bq : bq - F, 1);
                    if (f > 32767u) f = 32767u;
                    y += (int32_t)(((z - y) * (int32_t)f) >> 15);
                }
                o[j] = y;
                x += j ? b2 : base;
                if (x >= Lw) {                          /* a cycle round: on into the next (the seam chose it) */
                    x -= Lw;
                    if (x >= Lw) x = 0;
                    R->u.t.st[j] = R->u.t.nx[j] ? R->u.t.nx[j] : rs_next(ev, s, Lw, X, smear, ti);
                    R->u.t.nx[j] = 0;
                }
                R->u.t.x[j] = x;
            }
            {
                int32_t c = b2 ? (o[0] + o[1]) >> 1 : o[0], a = voice_amp(26000, m, i) >> 3, l, r;
                c = rs_tilt(&R->lp[0], c, tilt);
                out[i] += (c * a) >> 12;
                if (b2 && spread) {                     /* (the two waves apart: each a side) */
                    l = ((o[0] - o[1]) >> 1) * spread >> 7;
                    dx_sl[off + i] += (l * a) >> 12;
                    r = -l;
                    dx_sr[off + i] += (r * a) >> 12;
                }
            }
        }
        return;
    }

    if (mode == RZ_STRETCH) {
        uint32_t len = 2205u + (uint32_t)(size * size) * 64000u / 16129u, every = len / RZ_G;   /* 50 ms .. 1.5 s */
        int32_t gain = 15000;
        for (i = 0; i < n; i++) {
            int32_t acc = 0, al = 0, ar = 0;
            if (ev->td.hold <= 0) {                     /* a window due: the free one (four overlapping) */
                rs_g_t *g = 0;
                for (k = 0; k < RZ_G && !g; k++)
                    if (!R->u.g[k].on) g = &R->u.g[k];
                ev->td.hold = (int32_t)every;
                if (g) {
                    uint32_t r = ear_rand(ti), pos = ev->pos[0], iv = base;
                    if (smear) {                        /* SMEAR: its place off the voice's, up to two windows */
                        int32_t jt = (int32_t)(r >> 20) - 2048, span = (int32_t)(len >> s->sh) * smear / 64;
                        int32_t f0 = (int32_t)(pos >> 16) + jt * (span / 2048 + 1);
                        f0 %= (int32_t)fr;
                        pos = (uint32_t)(f0 < 0 ? f0 + (int32_t)fr : f0) << 16;
                    }
                    if (det) {                          /* DETUNE: up to half a semitone either way */
                        int32_t dj = (int32_t)((r >> 4) % (uint32_t)(2 * det / 16 + 1)) - det / 16;
                        iv = (uint32_t)(umul64(iv, ear_ratio(dj)) >> 16);
                    }
                    g->pos = pos;
                    g->inc = iv;
                    g->age = 0;
                    g->len = len;
                    g->wk = 0x80000000u / len;
                    g->pan = (int8_t)(((int32_t)((r >> 24) & 127u) - 64) * spread / 127);
                    g->r.ok = 0;
                    g->on = 1;
                }
            }
            ev->td.hold--;
            for (k = 0; k < RZ_G; k++) {
                rs_g_t *g = &R->u.g[k];
                int32_t x, w;
                if (!g->on)
                    continue;
                x = srd_lerp(&g->r, s, g->pos, 1);
                w = sine_i(g->age * g->wk);
                w = (w * w) >> 15;                      /* Hann */
                x = (x * w) >> 15;
                g->pos += g->inc;
                if (g->pos >= F) g->pos -= F;
                if (++g->age >= g->len)
                    g->on = 0;
                acc += x;
                if (g->pan > 0) al += x * g->pan;
                else if (g->pan < 0) ar -= x * g->pan;
            }
            if (acc | al | ar) {
                int32_t a = voice_amp(gain, m, i) >> 3;
                acc = rs_tilt(&R->lp[0], acc, tilt);
                out[i] += (acc * a) >> 12;
                if (al) dx_sl[off + i] += ((al >> 6) * a) >> 12;
                if (ar) dx_sr[off + i] += ((ar >> 6) * a) >> 12;
            }
        }
        return;
    }

    {   /* SPECTRAL */
        uint32_t q = rs_root_q(t, s), np = 2u + (uint32_t)size * 14u / 127u, inc[RZ_P], sum = 0, g;
        int32_t w[RZ_P];
        uint32_t todo = !R->u.s.pass || (sp && (R->u.s.pass + R->u.s.k + ti) & 1u) ? 1u : 0u;   /* (a partial a block the
                                                         * first pass; then, while it moves, one every other block) */
        uint32_t i0 = (ev->pos[0] >> 16) > RZ_N / 2u ? (ev->pos[0] >> 16) - RZ_N / 2u : 0u;
        while (todo--) {
            uint32_t mg = rs_goertzel(s, i0, q, R->u.s.k) >> 4;
            R->u.s.raw[R->u.s.k] = (uint16_t)(mg > 65535u ? 65535u : mg);
            if (++R->u.s.k >= np) { R->u.s.k = 0; rs_pass_done(R); }
        }
        for (k = 0; k < np; k++) {
            uint64_t fq = umul64(q, k + 1u);
            uint32_t f = (uint32_t)(umul64(base, (uint32_t)(fq > 0xFFFFFFFFu ? 0xFFFFFFFFu : fq)) >> 16);
            int32_t wt = 32768 + tilt * 512 * (int32_t)k / (int32_t)np * 2;   /* TILT: -64 the top gone .. 63 x2 */
            f += (f >> 10) * (uint32_t)(smear * (int32_t)k * 34 / 127);      /* SMEAR: up to +50 % at 16 */
            f = (uint32_t)((int32_t)f + (int32_t)(f >> 13) * R->u.s.dj[k] * det / 127);   /* DETUNE: +-14 cents */
            inc[k] = f >= 0x7FFFFFFFu || fq >= 0x80000000u ? 0u : f;       /* (over Nyquist: silent) */
            R->u.s.am[k] = (uint16_t)(R->u.s.am[k] + ((int32_t)R->u.s.at[k] - (int32_t)R->u.s.am[k]) / 4);
            w[k] = inc[k] ? (int32_t)(((uint32_t)R->u.s.am[k] * (uint32_t)(wt < 0 ? 0 : wt)) >> 15) : 0;
            sum += (uint32_t)w[k];
        }
        g = sum > 32767u ? (32767u << 15) / (sum >> 0 | 1u) * 2u : 65535u;   /* (the sum held near full scale) */
        if (g > 65535u) g = 65535u;
        for (k = 0; k < np; k++)
            w[k] = (int32_t)(((uint32_t)w[k] * g) >> 16);
        for (i = 0; i < n; i++) {
            int32_t acc = 0, al = 0, ar = 0, a;
            for (k = 0; k < np; k++) {
                int32_t x;
                if (!w[k])
                    continue;
                R->u.s.ph[k] += inc[k];
                x = (sine_i(R->u.s.ph[k]) * w[k]) >> 15;
                acc += x;
                if (spread) { if (k & 1u) al += x; else ar += x; }
            }
            a = voice_amp(24000, m, i) >> 3;
            out[i] += (acc * a) >> 12;
            if (spread) {
                dx_sl[off + i] += ((((al - ar) >> 1) * spread >> 7) * a) >> 12;
                dx_sr[off + i] += ((((ar - al) >> 1) * spread >> 7) * a) >> 12;
            }
        }
    }
}
static void resyn_block(struct track *t)
{
    if (ear_x(t, RESYN_X, 3))
        ear_sides();
}

static const engine_t ENG_RESYN = {
    .name = "RESYN",
    .page_title = {"SOURCE", "COLOR", "MOVE", "REC"},
    .edit = {
        {"SLOT", F_ENUM, 0, 15, 9, N_EAR_SLOT},
        {"POS", F_PCT, 0, 127, 20, 0},
        {"MODE", F_ENUM, 0, 2, RZ_TABLE, N_RS_MODE},
        {"SPEED", F_PCT, 0, 127, 30, 0},
        {"SIZE", F_PCT, 0, 127, 40, 0},
        {"SMEAR", F_PCT, 0, 127, 0, 0},
        {"TILT", F_BIPCT, -64, 63, 0, 0},
        {"DETUNE", F_PCT, 0, 127, 20, 0},
    },
    .xd = RESYN_X,
    .nx = 8,
    .presets = RESYN_PRESETS,
    .npresets = sizeof RESYN_PRESETS / sizeof RESYN_PRESETS[0],
    .knob = {P_E1, P_E3, P_E4, P_E5},
    .poly = GR_NV,
    .sampled = 1,
    .note_on = resyn_note_on,
    .render = resyn_render,
    .block = resyn_block,
};
