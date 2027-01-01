// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
// What JIANT's engines ask of the machine they run on, in plain 32-bit C++. By JIANT, 2026.
#pragma once
#include "tables.h"
#include <opxy/core/Types.hpp>
#include <opxy/hardware/AudioFormat.hpp>
#include <opxy/time/Transport.hpp>
#include <opxy/math/Exp.hpp>

namespace jiantdrumx {
namespace dsp {
using int8_t = opxy::i8;
using uint8_t = opxy::u8;
using int16_t = opxy::i16;
using uint16_t = opxy::u16;
using int32_t = opxy::i32;
using uint32_t = opxy::u32;
using fract32 = opxy::i32;

constexpr int N = 64;
constexpr fract32 kOne = 0x7fffffff;

static inline int32_t clampi(int32_t x, int32_t lo, int32_t hi) { return x < lo ? lo : x > hi ? hi : x; }
static inline int32_t norm32(int32_t x) { return x ? __builtin_clz(static_cast<uint32_t>(x < 0 ? ~x : x) | 1u) - 1 : 31; }
static inline fract32 add_q31(fract32 a, fract32 b)
{
    const int32_t r = static_cast<int32_t>(static_cast<uint32_t>(a) + static_cast<uint32_t>(b));
    return ((a ^ r) & (b ^ r)) < 0 ? (a < 0 ? -kOne - 1 : kOne) : r;
}
static inline fract32 sub_q31(fract32 a, fract32 b)
{
    const int32_t r = static_cast<int32_t>(static_cast<uint32_t>(a) - static_cast<uint32_t>(b));
    return ((a ^ b) & (a ^ r)) < 0 ? (a < 0 ? -kOne - 1 : kOne) : r;
}
static inline fract32 shl_q31(fract32 x, int k)
{
    const int32_t top = kOne >> k;
    return x > top ? kOne : x < -top - 1 ? -kOne - 1 : static_cast<int32_t>(static_cast<uint32_t>(x) << k);
}
static inline fract32 abs_q31(fract32 x) { return x < 0 ? (x == -kOne - 1 ? kOne : -x) : x; }
// two Q15 halves, Q31
static inline fract32 mul16(int32_t a, int32_t b)
{
    const int32_t p = static_cast<int32_t>(static_cast<int16_t>(a)) * static_cast<int16_t>(b);
    return p == 0x40000000 ? kOne : p * 2;
}
// a times the Q15 k
static inline fract32 mx(fract32 a, int32_t k)
{
    const int32_t q = static_cast<int16_t>(k);
    return static_cast<int32_t>(static_cast<uint32_t>((a >> 16) * q) * 2u) + (static_cast<int32_t>(static_cast<uint32_t>(a & 0xffff) >> 1) * q >> 14);
}
static inline fract32 mx2(fract32 a, int32_t k, fract32 b, int32_t j) { return add_q31(mx(a, k), mx(b, j)); }
static inline fract32 mul_q31(fract32 a, fract32 b)
{
    const int32_t ah = a >> 16, bh = b >> 16;
    const int32_t al = static_cast<int32_t>(static_cast<uint32_t>(a & 0xffff) >> 1), bl = static_cast<int32_t>(static_cast<uint32_t>(b & 0xffff) >> 1);
    const int32_t h = ah * bh;
    return add_q31(h == 0x40000000 ? kOne : h * 2, (ah * bl >> 14) + (bh * al >> 14));
}
static inline uint32_t mul_u32_shr16(uint32_t a, uint32_t b)
{
    const uint32_t al = a & 0xffffu, ah = a >> 16, bl = b & 0xffffu, bh = b >> 16;
    return (ah * bh << 16) + ah * bl + al * bh + (al * bl >> 16);
}
static inline uint32_t mul_u32_shr16_sat(uint32_t a, uint32_t b)
{
    const uint32_t ah = a >> 16, bh = b >> 16, hh = ah * bh;
    if (hh >= 0x8000u) return 0x7fffffffu;
    const uint32_t t = ah * (b & 0xffffu) + (a & 0xffffu) * bh + ((a & 0xffffu) * (b & 0xffffu) >> 16);
    return t > 0x7fffffffu - (hh << 16) ? 0x7fffffffu : (hh << 16) + t;
}
static inline fract32 velocity_q31(uint8_t) { return kOne; }                         // (the machine it runs on has its own)
static inline uint32_t div_one_by(uint32_t n) { return n <= 1u ? 0x7fffffffu : 0x80000000u / n; }
static inline uint32_t exp2_q16(int32_t x) { return x <= -(16 << 16) ? 0u : opxy::math::exp2Q16(x); }
static inline uint32_t note_inc(int note) { return mul_u32_shr16_sat(42852281u >> 4, exp2_q16((clampi(note, 0, 127) - 69) * 5461 + 0x40000)); }
static inline int32_t sine_at(uint32_t phase) { return kSine[phase >> 19]; }          // Q15
static inline int32_t sin15(uint32_t phase) { return kSine[phase >> 19]; }
static inline int32_t sinq(uint32_t phase) { return kSine[phase >> 19]; }
static inline uint32_t fold_phase(int32_t x, int32_t k8) { return (static_cast<uint32_t>(x) * static_cast<uint32_t>(k8)) << 7; }
// a band-limited saw: its corner rounded over a sample each side. recip: 2^31 / inc, Q16
static inline uint32_t saw_recip(uint32_t inc)
{
    inc = inc < 0x10000u ? 0x10000u : inc > 0x7fffffffu ? 0x7fffffffu : inc;
    const int k = 16 - norm32(static_cast<int32_t>(inc));                   // the shift that leaves inc 15 bits
    const uint32_t s = k > 0 ? static_cast<uint32_t>(k) : 0u, r = (0x80000000u / (inc >> s)) >> 2;
    return s << 16 | (r > 32767u ? 32767u : r);
}
static inline fract32 saw(uint32_t p, uint32_t inc, uint32_t r)
{
    int32_t y = static_cast<int32_t>(p ^ 0x80000000u);
    if (__builtin_expect(p + inc < 2u * inc, 0)) {
        const int32_t m = static_cast<int32_t>(p) >> 31;
        int32_t t = 32767 - (mul16(static_cast<int32_t>((p ^ static_cast<uint32_t>(m)) >> (r >> 16)), static_cast<int16_t>(r)) >> 15);
        t = mul16(t, t);
        y = static_cast<int32_t>(static_cast<uint32_t>(y) + static_cast<uint32_t>((t ^ m) - m));
    }
    return y;
}
// a cubic saturation: flat from +-half scale in, a quarter of full scale out
static inline fract32 sat3(fract32 x) { const int32_t a = shl_q31(x, 1) >> 16; return mul16(a, 12288 - (mul16(a, a) >> 19)); }
static inline void clear(void* p, uint32_t bytes) { uint32_t* w = static_cast<uint32_t*>(p); for (uint32_t i = 0; i < bytes / 4u; ++i) w[i] = 0; }

// What the panel and the song say this block: eight knobs, 0 .. 255, their positions in a list, the tempo and the place.
struct Panel {
    int32_t k[8];
    int32_t bpm, playing, step, tick;
    uint32_t raw[8];
    Panel(opxy::Parameters p, opxy::Transport t)
        : bpm(clampi(static_cast<int32_t>((t.bpm_x10 ? t.bpm_x10 : 1200u) / 10u), 40, 240)), playing(t.playing), step(static_cast<int32_t>(t.ticks96 / 24u)),
          tick(static_cast<int32_t>(t.ticks96 % 24u))
    {
        for (int i = 0; i < 8; ++i) { raw[i] = static_cast<uint32_t>(p[i] < 0 ? 0 : p[i]); k[i] = static_cast<int32_t>(raw[i] >> 23); }
    }
    int32_t pick(int i, uint32_t n) const { const uint32_t c = (raw[i] >> 15) * n >> 16; return static_cast<int32_t>(c < n ? c : n - 1u); }
};
// a patch's own value under a knob: nothing at the bottom, as made in the middle, all of it at the top
static inline int32_t turned(int32_t own, int32_t knob, int32_t top = 255) { return knob < 128 ? own * knob >> 7 : own + ((top - own) * (knob - 128) / 127); }

// The block b (a voice's peak about a quarter) at the level amp, through the drive.
static inline void leave(int32_t* out, const int32_t* b, fract32 amp, int32_t drive)
{
    const int32_t g = amp >> 16;
    if (drive > 2) {
        const int32_t k = 2730 + drive * 60;
        for (int i = 0; i < N; ++i) {
            const int32_t a = shl_q31(mul16(b[i] >> 16, k), 5) >> 16;
            out[i] = mx(mul16(a, 12288 - (mul16(a, a) >> 19)), g);
        }
    } else
        for (int i = 0; i < N; ++i) out[i] = mx(b[i], g);
}
}
}

// DRUM-X, the drum synthesizer of JIANT FM and of JIANT 0piZ: nine kits of eight sounds, none of them a sample.
namespace jiantdrumx {
namespace dsp {
#define HN 32           /* a block at half rate (22 kHz), as DRUM-X runs on the FM-1 */

static inline int32_t within(int32_t x, int32_t least, int32_t most) { if (x > most) x = most; if (x < least) x = least; return x; }
/* 16 x 16 fractional multiply (truncated, saturating): one instruction on the Blackfin, the same bits on the host */
static inline int32_t M16(int32_t a, int32_t b)
{
    int32_t p = ((int32_t)(int16_t)a * (int16_t)b) >> 15;
    return p > 32767 ? 32767 : p;
}
static inline int32_t M32(int32_t a, int32_t b)
{
    int32_t p = (int32_t)(int16_t)a * (int16_t)b;
    return p == 0x40000000 ? 0x7fffffff : p * 2;
}
#define ABS(x) ((x) < 0 ? -(x) : (x))
#define IM(a, b) ((int32_t)(int16_t)(a) * (int16_t)(b))
/* (OP-Z) no table in the sample loops (zoon's rule 11, the hang trap): the sine a parabola and its correction (within
 * 0.1 %), the soft clip a polynomial of tanh */
static inline int32_t sine(uint32_t ph)
{
    int32_t x = (int32_t)ph >> 16, y = M16(x, 32765 - ABS(x)) * 4;   /* (32765: -1.0 never reached) */
    return y + M16(7373, M16(y, ABS(y)) - y);
}
static inline int32_t warm(int32_t x)
{
    int32_t u, y;
    x >>= 1;
    x = within(x, -32767, 32767);
    u = ABS(x);
    y = (-5709) + (M16(u, (-10120) + M16(u, (6712))));
    y = (17036) + M16(u, y);
    return M16(x, y) * 4;                                /* (odd by its last product: no branch) */
}
/* white noise: a shift register of full period (Marsaglia's 7, 25, 12) */
static inline int32_t hiss(int32_t *seed)
{
    uint32_t n = (uint32_t)*seed;
    n ^= n << 7; n ^= n >> 25; n ^= n << 12;
    return *seed = (int32_t)n;
}

enum { L_KICK, L_SNARE, L_CLAP, L_HAT, L_OPEN, L_TOM, L_RIM, L_BELL };   /* a kit's eight sounds */
enum { DXW_SINE, DXW_FM, DXW_METAL, DXW_BELL };
enum { DXF_LP, DXF_BP, DXF_HP };
#define DX_MODE(w, f, snap) ((uint8_t)((w) | (f) << 2 | (snap) << 4))
enum { DXM_DECAY, DXM_LONG, DXM_NOISE, DXM_SINE };       /* (JIANT 0.4) the pitch modulation: mode bits 5..6 */
#define DX_DRIVE 0x80u                                   /* .. the oscillator driven: bit 7 */
enum { DXP_PITCH, DXP_PMOD, DXP_DECAY, DXP_NOISE, DXP_COLOR, DXP_N };
typedef struct {
    uint8_t mode;
    uint8_t a[DXP_N], b[DXP_N];                          /* 0..127 */
} dx_lane_t;
typedef struct {                                         /* a hit */
    uint32_t ph, ph2, inc;                               /* the phases; the last block's end increment */
    int32_t ea, en, ep;                                  /* amplitude, noise (Q30), pitch (Q15) envelopes */
    int32_t ic1, ic2, rng;                               /* the noise filter's state, the noise */
    int32_t hl;                                          /* (0.6.17) the last half-rate sample (dx_run's upsampling) */
    uint32_t ph4;                                        /* (0.6.49) LAYER's oscillator phase */
    uint8_t live, trig, choke;
    uint16_t hpos, hsum, hseed;                          /* (0.7.9) CLAP's HANDS: half-rate samples since the hit, the
                                                          * hands come in so far (Q12, over the hit's own), this hit's dice */
    int32_t lg, lga, lix;                                /* (OP-Z) where the last block's level, gain and FM index ended: a
                                                          * knob that moves ramps from there, it never steps */
    int16_t lfg, fw, lo;                                 /* .. FOLD's gain (Q8; 0: a new hit), how much of it is in (Q8), the
                                                          * last sample before it */
    uint8_t dry;                                         /* .. the oscillator's path (1 FM, 2 the driven sine) */
    int16_t kcol, c1, c2, c3;                            /* (OP-Z) the noise filter's coefficients and the COLOR they are for */
} dx_voice_t;

/* the oscillator's modulator ratios (Q12), by wave */
/* (V10.6q) the SINE's drive: 1 / tanh(its gain), Q12, every 8 COLOR (0..128): the driven sine's peak back to the sine's */
static const uint16_t DX_NRM[17] = {16724, 11014, 8422, 6987, 6105, 5526, 5131, 4854, 4655, 4511, 4406, 4328, 4270, 4249, 4249,
                                    4249, 4249};
static const uint16_t DX_RATIO[4] = {4096, 4096, 6021, 11305};


static inline void dx_trigger(dx_voice_t *v) { v->trig = 1; v->choke = 0; }
static inline void dx_choke(dx_voice_t *v) { if (v->live) v->choke = 1; }

/* (0.6.49) LAYER's oscillator: a triangle (no table, a few operations; its odd partials add to the clang) */
static inline int32_t dx_tri(uint32_t ph)
{
    int32_t s = (int32_t)(ph ^ 0x80000000u) >> 16;       /* (no branch in the loops: a jump is 5 .. 9 cycles) */
    s = ABS(s);
    s = s > 32767 ? 32767 : s;
    return 32767 - 2 * s;
}
/* (V10.6q) the cowbell's square: a triangle clipped (its edge k, Q8: ~2 samples) */
static inline int32_t dx_sq(uint32_t ph, int32_t k) { return within(IM(dx_tri(ph), k) >> 8, -32767, 32767); }
/* 2^(x / 4096) in Q16, x below 65536 */
__attribute__((noinline)) static inline uint32_t dx_pow2(uint32_t x)
{
    uint32_t t = x & 0xfffu, acc;
    acc = 14851u + ((t * 5092u) >> 12);
    acc = 45594u + ((t * acc) >> 12);
    acc = 65536u + ((t * acc) >> 12);
    return acc << (x >> 12);
}
/* a pitch, 192 to the octave, as a phase step at half the rate (0: 4.1 Hz) */
static inline uint32_t turn(uint32_t p)
{
    uint32_t v = dx_pow2(p * 64u / 3u);
    return v * 12u + (v >> 8) * 38u;
}
/* the noise's filter, two trapezoidal poles: q its cutoff, fourteen to the octave from 30 Hz; damp 1 / Q, Q12. Its three
 * weights, Q13, from g = tan(pi f / fs), the tangent as w (15 - w^2) / (15 - 6 w^2) */
__attribute__((noinline)) static inline void tune_noise(dx_voice_t *v, int32_t q, int32_t damp)
{
    uint32_t w = (dx_pow2((uint32_t)within(q, 0, 127) * 292u) >> 5) * 2245u >> 16, ww = w * w >> 15;
    int32_t g = (int32_t)(w * (((491520u - ww) << 12) / (491520u - 6u * ww)) >> 15), a = (int32_t)(33554432u / (4096u + ((uint32_t)(g * (g + damp)) >> 12)));
    v->c1 = (int16_t)a;
    a = a * g >> 12;
    v->c2 = (int16_t)a;
    v->c3 = (int16_t)(a * g >> 12);
}
/* what an envelope keeps over a block, Q16, by DECAY's value d: tau 3 ms x 2^(9 d / 127), half a block at least */
__attribute__((noinline)) static inline uint32_t decay_k(int32_t d)
{
    uint32_t u = dx_pow2((uint32_t)(44816 - ((d < -7 ? -7 : d) * 37155 >> 7))) >> 12;
    return 65536u - u + (u * u >> 17) - ((u * u >> 16) * (u >> 4) / 6u >> 12);
}
#define MIX(k) (L->a[k] + ((IM(L->b[k] - L->a[k], morph) + 64) >> 7))

/* The REF voices (JIANT FM's drumx_ref.c, Copyright (C) 2026 JIANT): the DRUM-X kit's kick, snare and
 * tom, at the full rate. u, the sum into the stage's curve, is Q15 of 5.0 (the reference's x 1.2) */
enum { R_KICK, R_SNARE, R_TOM };
/* where the sweep starts (Hz), its rate or the settled pitch, the settled pitch or an envelope's rate, the body's */
static const uint16_t R_P[3][4] = {{3000, 12, 45, 112}, {2000, 185, 80, 110}, {700, 6, 130, 40}};
__attribute__((noinline)) static inline int32_t r_ev(uint32_t age, uint32_t bq4)          /* the line 1 - min(age b / 16 / FS, 1), Q15 */
{
    uint32_t p = age * bq4;
    return !bq4 || p >= 705600u ? 0 : 32767 - (int32_t)((p * 3043u) >> 16);
}
static inline int32_t r_sqrt(int32_t u)                         /* sqrt of u (Q15) */
{
    int32_t v = u << 15, r = 0, b = 1 << 28;
    if (u > 23000) {                                     /* (near 1: 1 - x / 2 - x^2 / 8 - x^3 / 16) */
        v = 32767 - u;
        r = M16(v, v);
        return 32767 - (v >> 1) - (r >> 3) - (M16(r, v) >> 4);
    }
    for (int i = 0; i < 15; i++) {
        int32_t t = v - r - b, m = ~(t >> 31);
        v -= (r + b) & m;
        r = (r >> 1) + (b & m);
        b >>= 2;
    }
    return r;
}
static inline uint32_t r_inc(uint32_t hzq8, uint32_t ratio)     /* Hz (Q8) x the tune (Q16) as a phase step, up to 20 kHz */
{
    uint32_t p = (hzq8 * 380u + (hzq8 * 111u >> 8)) >> 10;
    return p * (ratio >> 6);
}
typedef struct { uint32_t p0, p1, p2, p3, dk, sw, ratio; } r_par_t;
static inline int32_t sq(int32_t x) { return M16(x, x); }
/* the lines at age a: k[0] the noise's envelope, k[1] the tone's (Q15), k[2] the tone's phase step */
__attribute__((noinline)) static inline void r_lines(uint32_t m, const r_par_t *P, uint32_t a, int32_t *k)
{
    uint32_t dk = P->dk;
    k[0] = 0;
    if (m != R_SNARE) {                                  /* a sine swept p0 / (1 + p1 x 100 A) + p2 Hz, e(A, p3)^.5 */
        k[1] = r_sqrt(r_ev(a, P->p3 * dk >> 8));
        k[2] = (int32_t)r_inc(P->p0 * 112896u / (441u + P->p1 * a) + P->p2 * 256u, P->ratio);
    } else {                                             /* the noise: e(40)^3 / 3 + e(p2)^2 min(15 A, 1)^1.5; a tone
                                                          * p0 e(50)^6 + 200 e(25)^2 + p1 Hz, e(p3)^2 */
        int32_t e = r_ev(a, P->p2 * dk >> 8), mm = a >= 2940u ? 32767 : (int32_t)(a * 11415u >> 10);
        uint32_t hz = P->p1 * 256u;
        mm = M16(mm, 13107 + M16(mm, 19660));            /* (x^1.5, near) */
        k[0] = M16(M16(M16(e, e), mm), 24452);           /* (/ 1.34) */
        k[1] = sq(r_ev(a, P->p3 * dk >> 8));
        if (a < 4096u) {
            e = r_ev(a, 640u * dk >> 8);
            k[0] += M16(M16(e, sq(e)), 8151);
            e = sq(r_ev(a, 800u));
            hz += (uint32_t)(IM(P->p0 >> 2, M16(e, sq(e))) >> 5) + (uint32_t)(IM(200u * P->sw >> 8, sq(r_ev(a, 400u))) >> 7);
        }
        k[2] = (int32_t)r_inc(hz, P->ratio);
    }
}
/* FOLD: x (fg / 16), folded back at +-1/2 as often as it takes */
__attribute__((noinline)) static inline void dx_fold(dx_voice_t *v, int32_t *y, int32_t n, int32_t fold)
{
    int32_t w = v->fw, f1 = (16 + (fold * 5 >> 3)) << 8, fg = v->lfg, dg, dw;
    if (!fg) {                                           /* (a hit starts on its knobs) */
        fg = f1;
        w = fold ? 256 : 0;
    }
    dw = fold ? w < 256 : -(w > 0);                      /* (in and out over 256 samples: its x 1.5 at once is a click) */
    v->fw = (int16_t)(w + dw * n);
    v->lfg = (int16_t)f1;
    dg = (f1 - fg) << (n > 32 ? 10 : 11);
    fg <<= 16;
    if (w | dw)
        for (int i = 0; i < n; i++) {
            int32_t z = (((IM(y[i], fg >> 16) >> 12) + 16384) & 65535) - 32768;
            z = 16384 - ABS(z);
            y[i] += (((z * 3) >> 1) - y[i]) * w >> 8;
            fg += dg;
            w += dw;
        }
}
/* a half-rate block x g (Q12) into the soft clip, x k after it (Q28, a step dk a sample) */
__attribute__((noinline)) static inline void dx_drive(int32_t *y, int32_t g, int32_t k, int32_t dk)
{
    for (int i = 0; i < HN; i++) {
        y[i] = IM(warm(IM(y[i], g) >> 12), k >> 16) >> 12;
        k += dk;
    }
}
/* the bus: a half-rate block y at the level g0 .. g1 (Q12: PUNCH, DRIVE) into the soft clip, and to the full rate, each
 * sample after the mean of it and the last. y is o + HN */
__attribute__((noinline)) static inline void dx_bus(const int32_t *y, int32_t *o, dx_voice_t *v, int32_t g0, int32_t g1)
{
    int32_t hl = v->hl;
    if (v->lg) g0 = v->lg;
    v->lg = g1;
    g0 = (g0 > 32767 ? 32767 : g0) << 16;
    g1 = (((g1 > 32767 ? 32767 : g1) << 16) - g0) >> 5;
    for (int i = 0; i < HN; i++) {
        int32_t a = warm(IM(*y++, g0 >> 16) >> 12);
        g0 += g1;
        *o++ = (a + hl) >> 1;
        *o++ = a;
        hl = a;
    }
    v->hl = hl;
}
/* the REF kick's and tom's body (and a kick's sub under it: the note it settles on) */
__attribute__((noinline)) static inline void r_tone(dx_voice_t *v, int32_t *o, int32_t n, int32_t sh, const int32_t *k0, const int32_t *k1, uint32_t sub, int32_t sg)
{
    uint32_t ph = v->ph, ps = v->ph4, inc = (uint32_t)k0[2] << 1;
    int32_t t = k0[1] << 16, dt = ((k1[1] - k0[1]) << 16) >> sh, di = (k1[2] - k0[2]) >> sh << 1;
    for (int i = 0; i < n; i++) {
        o[i] = M16((sine(ph) >> 1) + M16(sine(ps), sg), t >> 16);
        ps += sub;
        ph += inc;
        inc += (uint32_t)di;
        t += dt;
    }
    v->ph = ph;
    v->ph4 = ps;
}
/* the REF snare: its wires (noise less its low pass) and its tone into the clip; lv the level after. The noise and the
 * clip at the full rate, the low pass and the tone every second sample */
__attribute__((noinline)) static inline void r_snare(dx_voice_t *v, int32_t *o, int32_t n, int32_t sh, const int32_t *k0, const int32_t *k1, int32_t kn, int32_t kt,
                       int32_t lv, int32_t dl)
{
    int32_t c1 = v->ic1, c2 = v->ic2, rng = v->rng, t = k0[1] << 16, w = k0[0] << 16;
    int32_t dt = ((k1[1] - k0[1]) << 16) >> sh, dw = ((k1[0] - k0[0]) << 16) >> sh, di = (k1[2] - k0[2]) >> sh << 1;
    uint32_t ph = v->ph, inc = (uint32_t)k0[2] << 1;
    for (int i = 0; i < n; i++) {
        int32_t r = hiss(&rng), n0 = r >> 17, n1 = (int32_t)(int16_t)r >> 1, s;
        s = IM(M16(sine(ph), t >> 16), kt) >> 10;
        ph += inc;
        inc += (uint32_t)di;
        *o++ = M16(warm((IM(M16(n0 - c1, w >> 16), kn) >> 7) + s), lv >> 16);
        *o++ = M16(warm((IM(M16(n1 - c1, w >> 16), kn) >> 7) + s), lv >> 16);
        n0 = ((n0 + n1) >> 1) + M16(4560, c1 - c2) - c2;  /* (f .2, q .5) */
        c1 += M16(n0, 14272);
        c2 += M16(c1 - c2, 14272);
        t += dt;
        w += dw;
        lv += dl;
    }
    v->ic1 = c1;
    v->ic2 = c2;
    v->rng = rng;
    v->ph = ph;
}
/* One block of REF voice m into o (64 samples, Q15). g0, g1: the level's ramp (Q12) */
__attribute__((noinline)) static inline void dx_ref(const dx_lane_t *L, dx_voice_t *v, uint32_t m, int32_t morph, int32_t tune16,
                                             int32_t dofs, int32_t cofs, int32_t fold, int32_t fm, int32_t g0, int32_t g1,
                                             int32_t *o)
{
    int32_t k0[3], k1[3], qm, qc, qn, drv, i, e, n, sh, *y = o + HN;
    uint32_t A = v->ph2;
    r_par_t P;
    morph += morph >> 6;
    qm = within(MIX(DXP_PMOD) + (fm >> 2), 0, 127);       /* (P2: the sweep deeper, the click and the wires up) */
    qn = within(MIX(DXP_NOISE) + (fm >> 1), 0, 127);
    qc = within(MIX(DXP_COLOR) + cofs, 0, 127) - 64;
    v->trig = 0;
    v->live = 1;
    P.ratio = dx_pow2((uint32_t)within(16384 + (tune16 * 1365 >> 6), 4096, 24576)) >> 4;   /* (Q16) */
    P.sw = (uint32_t)(qm * qm) >> 4;                     /* (Q8: 64 the reference's sweep) */
    P.p0 = R_P[m][0] * P.sw >> 8;
    P.p1 = R_P[m][1];
    P.p2 = R_P[m][2];
    P.p3 = R_P[m][3];
    P.dk = dx_pow2((uint32_t)within(32768 - (MIX(DXP_DECAY) - L->a[DXP_DECAY] + dofs) * 290, 0, 61440)) >> 16;
    P.dk += !P.dk;
    qn = qn * qn >> 6;                                   /* (Q6) */
    drv = (int32_t)(dx_pow2((uint32_t)within(16384 + (m == R_KICK && qc > 0 ? qc * 2 : qc) * 128, 0, 32767)) >> 8);   /* (Q12) */
    {   /* the level: the front 1.65x over ~25 ms, falling as a square */
        uint32_t fb = m == R_TOM ? 0u : m == R_KICK ? 640u : 800u;
        if (m != R_SNARE) {
            g0 = (g0 >> 3) * (drv >> 3) >> 6;
            g1 = (g1 >> 3) * (drv >> 3) >> 6;
        }
        g0 = (g0 >> 2) * (4096 + M16(sq(r_ev(A, fb)), 2700)) >> 10;
        g1 = (g1 >> 2) * (4096 + M16(sq(r_ev(A + 64u, fb)), 2700)) >> 10;
    }
    sh = A < 256u ? 4 : A < 1024u ? 5 : 6;               /* (its lines in pieces while they bend) */
    n = 1 << sh;
    if (!A) r_lines(m, &P, 0, &v->ea);                   /* (the lines at a block's end are the next one's start) */
    k0[0] = v->ea;
    k0[1] = v->en;
    k0[2] = v->ep;
    for (e = 0; e < 64; e += n) {
        r_lines(m, &P, A + (uint32_t)n, k1);
        if (m == R_SNARE) {
            int32_t ck = sq(r_ev(A, 5400u)), l0 = g0 + (((g1 - g0) * e) >> 6), l1 = g0 + (((g1 - g0) * (e + n)) >> 6);
            l0 = l0 > 4095 ? 4095 : l0;                  /* (at 1.0 the clip's top) */
            l1 = l1 > 4095 ? 4095 : l1;
            k0[0] = within(k0[0] + ck, 0, 32767);         /* (the crack: the wires at their top at once, ~3 ms) */
            r_snare(v, o + e, n >> 1, sh - 1, k0, k1, within((drv >> 6) * qn * 3120 >> 12, 0, 32767), (drv >> 2) * 293 >> 6, l0 << 19, ((l1 - l0) << 19) >> (sh - 1));
        } else
            r_tone(v, y + (e >> 1), n >> 1, sh - 1, k0, k1, m == R_KICK ? r_inc(P.p2 * 512u, P.ratio) : 0u, m == R_KICK ? 9000 : 0);
        A += (uint32_t)n;
        k0[0] = k1[0];
        k0[1] = k1[1];
        k0[2] = k1[2];
    }
    if (m == R_KICK && v->ph2 < 192u) {                  /* the click (NOISE its level), ~3 ms */
        for (i = 0; i < HN; i++) {
            int32_t c = sq(r_ev(v->ph2 + (uint32_t)i * 2u, 5400u));
            y[i] = within(y[i] + (IM(M16(hiss(&v->rng) >> 16, c), qn) >> 8), -32767, 32767);
        }
    }
    v->ph2 = A;
    v->ea = k1[0];
    v->en = k1[1];
    v->ep = k1[2];
    if (m == R_SNARE) {
        dx_fold(v, o, 64, fold);
    } else {
        dx_fold(v, y, HN, fold);
        dx_bus(y, o, v, g0, g1);
    }
    if (!(k1[0] | k1[1]) || A > 88200u) v->live = 0;
}

/* One block of the hit, at half rate, into o (64 samples, Q15), through the bus's clip. morph 0..127; tune16 in 1/16
 * semitones; dofs, cofs move DECAY, COLOR (-64..63); warp FOLD, fm FM ENV (0..127); g0, g1 the level's ramp (Q12: PUNCH,
 * DRIVE). The OP-Z's version of dx_run_fx and dx_layer (JIANT FM V10.9.60): the same voice, one block of 64, 16-bit
 * products, a table for the envelopes' decays, the filter's coefficients kept while COLOR holds still (its division is a
 * library call here); FEEDBK, the MATH formulas and the guiro left out. */
__attribute__((noinline)) static inline void dx_run(const dx_lane_t *L, uint32_t lay, dx_voice_t *v, uint32_t ln, int32_t morph,
                                             int32_t tune16, int32_t dofs, int32_t cofs, int32_t warp, int32_t fm,
                                             int32_t g0, int32_t g1, int32_t *o)
{
    int32_t *y = o + HN;                                 /* (the half rate's block in the second half of the full one's) */
    int32_t qp, qm, qd, qn, qc, p16, depth, ea1, en1, ep1, og, ng, ga, dga, gn, dgn, dinc, cx, i;
    uint32_t wave = L->mode & 3u, flt = (L->mode >> 2) & 3u, pm = (L->mode >> 5) & 3u, inc, inc1, kb, kn, kp;
    uint32_t metal = wave == DXW_METAL && (0x98u >> ln) & 1u, cw = metal && ln == L_BELL;
    morph += morph >> 6;                                 /* 0 .. 128 */
    qp = MIX(DXP_PITCH);
    qm = MIX(DXP_PMOD);
    qd = within(MIX(DXP_DECAY) + dofs, 0, 127);
    qn = MIX(DXP_NOISE);
    qc = within(MIX(DXP_COLOR) + cofs, 0, 127);
    if (!ln) qn = (qn * qn * qn) >> 14;                  /* (the KICK's noise on a cube: the body whole) */
    p16 = 384 + qp * 12 + tune16;
    depth = qm * 6;
    if (v->trig) {                                       /* the hit: from the top (the state is clear) */
        v->trig = 0;
        v->live = 1;
        v->ea = v->en = 1 << 30;
        v->ep = 32767;
        v->kcol = -1;
        v->inc = turn((uint32_t)within(p16 + depth, 0, 2047));
    }
    /* the decays: tau 3 ms x 2^(9 d / 127), half the note's period at least (a blip shorter is all DC); SNAP a quarter of
     * it (28 steps), 8 ms at most; the pitch's an eighth (42; 1 .. 25 ms), the KICK's a sixth (36; .. 40 ms), LONG's a half
     * (14; 4 .. 250 ms) */
    i = 33 - ((p16 - 384) * 301 >> 12);
    kb = decay_k((qd > i ? qd : i));
    kn = decay_k(((L->mode >> 4) & 1u ? within(qd - 28, -28, 20) : qd));
    kp = decay_k((pm == DXM_LONG ? within(qd - 14, 6, 90) : ln ? within(qd - 42, -22, 43) : within(qd - 36, -22, 53)));
    if (v->choke) kb = kn = 24900u;                      /* gone in ~7 ms */
    ea1 = (int32_t)mul_u32_shr16((uint32_t)v->ea, kb);
    en1 = (int32_t)mul_u32_shr16((uint32_t)v->en, kn);
    ep1 = (int32_t)(((uint32_t)v->ep * kp) >> 16);
    {
        int32_t off = (depth * ep1) >> 15;               /* DECAY, LONG: the envelope */
        if (pm == DXM_NOISE) {                           /* a random pitch each block, the envelope's depth */
            int32_t r = v->rng;
            off = (off * (hiss(&r) >> 17)) >> 14;
            v->rng = r;
        }
        inc1 = turn((uint32_t)within(p16 + off, 0, 2047));
    }
    ng = qn * 258;
    og = ((32767 - ng) * 11) >> 4;
    ng = (ng * 31) >> 9;                                 /* (Q12: x 11 / 16 and, the noise at half rate, 1 / sqrt 2) */
    cx = cw ? within(((p16 - 360) * 19 >> 8) + 4, 0, 113) : ln ? qc : qc + 32;   /* the filter's cutoff, as a COLOR */
    if (flt < DXF_HP && cx < 96)                         /* LP, BP: a dark band as loud as a bright one */
        ng = (ng * (int32_t)(dx_pow2((uint32_t)(cx < 12 ? 84 : 96 - cx) * 146u) >> 4)) >> 12;
#define EG(e) ((e) >> 15 > 32767 ? 32767 : (e) >> 15)
    if (cw) {                                            /* (the cowbell's gain in two stages: a click, the tail) */
        ga = M16(og, EG((v->ea >> 1) + (v->en >> 1))) << 16;
        dga = ((M16(og, EG((ea1 >> 1) + (en1 >> 1))) << 16) - ga) >> 5;
    } else {
        ga = v->lga ? v->lga : M16(og, EG(v->ea)) << 16; /* the gains, stepped: the oscillator's Q31, the noise's Q28 */
        v->lga = M16(og, EG(ea1)) << 16;
        dga = (v->lga - ga) >> 5;
    }
    gn = M16(ng, EG(v->en));
    i = M16(ng, EG(en1));
#undef EG
    if (ln == L_CLAP && v->hpos < 768u) {               /* the 808's: three claps 11.6 ms apart, each a cube, over the tail */
        int32_t a = (int32_t)(256u - (v->hpos & 255u)) << 7, b = a - (31 << 7);
        a = a > 32767 ? 32767 : a;
        gn = M16(gn, 9856 + M16(M16(a, M16(a, a)), 22912));
        if (v->hpos + (uint32_t)HN < 768u) i = M16(i, 9856 + M16(M16(b, M16(b, b)), 22912));
        v->hpos = (uint16_t)(v->hpos + HN);
    }
    gn <<= 16;
    dgn = ((i << 16) - gn) >> 5;
    inc = v->inc << 1;                                   /* (half rate) */
    dinc = ((int32_t)inc1 - (int32_t)v->inc) >> 4;
    fm = fm > 114 ? 150 + ((fm - 114) * 71 >> 2) : fm * fm * (fm + 64) * 17 >> 18;   /* FM ENV's index */
    if (ga | dga) {                                      /* the oscillator */
        uint32_t ph = v->ph;
        if (cw) {                                        /* the 808's cowbell: two squares x1.47 apart; COLOR 0 their mix
                                                          * .. 64 their ring .. 127 one's phase driven by the other */
            uint32_t ph2 = v->ph2, i2 = (inc >> 12) * 6021u;
            int32_t ka = (int32_t)((1u << 29) / ((inc >> 8) | 1u)), kq, u = (qc - 64) * 520, t = u < 0 ? u + 33280 : 32767, um;
            ka = ka > 32767 ? 32767 : ka;
            kq = (ka * 2787) >> 12;
            u = u < 0 ? 0 : u;
            um = within(u + M16(fm, v->ep) * 43, 0, 32767);
            for (i = 0; i < HN; i++) {
                int32_t b = dx_sq(ph2, kq), a = dx_sq(ph + ((uint32_t)IM(dx_tri(ph2), um) << 1), ka), o;
                o = (a + b) >> 2;
                o += M16((((M16(a, b) * 3) >> 2) - o) >> 1, t) << 1;
                o += M16((((a * 3) >> 2) - o) >> 1, u) << 1;
                y[i] = M16(o, ga >> 16) << 1;
                ga += dga;
                ph += inc;
                ph2 += i2;
            }
            v->ph2 = ph2;
        } else if (wave == DXW_SINE && !(fm | lay)) {    /* drive x0.25 (clean) .. x2.5 into the soft clip, its peak back */
            int32_t g = 1024 + qc * 72, j = qc >> 3, nrm = DX_NRM[j] + (((DX_NRM[j + 1] - DX_NRM[j]) * (qc & 7)) >> 3);
            ga = (ga >> 15) * nrm;                       /* (Q28) */
            dga = (dga >> 10) * nrm >> 5;
            for (i = 0; i < HN; i++) {
                y[i] = sine(ph);
                ph += inc;
                inc += (uint32_t)dinc;
            }
            dx_drive(y, g, ga, dga);
        } else {                                         /* FM: COLOR's index and FM ENV's, which falls with the pitch
                                                          * envelope; a SINE takes its octave as the modulator */
            uint32_t ph2 = v->ph2, ratio = wave == DXW_SINE ? 8192u : DX_RATIO[wave];
            uint32_t i2 = (inc >> 12) * ratio;
            int32_t d2 = (dinc >> 12) * (int32_t)ratio;
            int32_t fc = (int32_t)(((inc1 >> 16) * 44100u) >> 16), fmh = (int32_t)(((uint32_t)fc * ratio) >> 12);
            int32_t lim = fc >= 10500 ? 0 : (10500 - fc) * 41 / (fmh | 1) - 41;   /* (no sideband past the half rate's Nyquist) */
            int32_t base = wave == DXW_SINE ? 0 : qc * 3, ix, ix1, dix;
            lim = lim < 0 ? 0 : lim;
            base = base < lim ? base : lim;
            fm = fm < lim ? fm : lim;
            ix = (base + M16(fm, v->ep)) << 21;          /* index x 32, in the high half */
            ix1 = (base + M16(fm, ep1)) << 21;
            if (v->lix) ix = v->lix & ~1;
            v->lix = ix1 | 1;
            dix = (ix1 - ix) >> 5;
            if (lay) {                                   /* LAYER: a triangle at sqrt 2, FM'd by the first */
                uint32_t ph4 = v->ph4, i4 = (inc >> 10) * 1448u;
                int32_t d4 = (dinc >> 10) * 1448, lx = (int32_t)(lay * lay) * 75, lm = (int32_t)lay * 1536;
                for (i = 0; i < HN; i++) {
                    int32_t o = sine(ph + ((uint32_t)IM(sine(ph2), ix >> 16) << 4));
                    int32_t o2 = dx_tri(ph4 + ((uint32_t)IM(o, lx) << 3));
                    y[i] = M16(o + (M16((o2 - o) >> 1, lm) << 1), ga >> 16);
                    ph += inc;
                    inc += (uint32_t)dinc;
                    ph2 += i2;
                    i2 += (uint32_t)d2;
                    ph4 += i4;
                    i4 += (uint32_t)d4;
                    ga += dga;
                    ix += dix;
                }
                v->ph4 = ph4;
            } else
                for (i = 0; i < HN; i++) {
                    y[i] = M16(sine(ph + ((uint32_t)IM(sine(ph2), ix >> 16) << 4)), ga >> 16);
                    ph += inc;
                    inc += (uint32_t)dinc;
                    ph2 += i2;
                    i2 += (uint32_t)d2;
                    ga += dga;
                    ix += dix;
                }
            v->ph2 = ph2;
        }
        v->ph = ph;
        i = 1 + !(fm | lay);
        if (wave == DXW_SINE && v->dry == 3 - i) {       /* (P2 leaves 0, or comes back: the drive's shape goes over a block) */
            int32_t d = v->lo - y[0];
            for (int32_t j = 0; j < HN; j++) y[j] += IM(d, HN - j) >> 5;
        }
        v->dry = (uint8_t)i;
        v->lo = (int16_t)y[HN - 1];
        if (L->mode & DX_DRIVE) dx_drive(y, 3 << 12, (ln ? 1750 : 2750) << 16, 0);   /* DRIVE: x3 into the soft clip */
        dx_fold(v, y, HN, warp);                         /* x1 .. x5.9 */
    } else {
        for (i = 0; i < HN; i++) y[i] = 0;
    }
    if (gn | dgn | (int32_t)metal) {                     /* the noise, and a hat's or the bell's METAL, through the filter */
        int32_t ic1 = v->ic1, ic2 = v->ic2, rng = v->rng, kd = flt == DXF_BP ? 2400 : 6000;
        if (cx != v->kcol) {
            tune_noise(v, cx + 14, kd);                              /* (+ 14, an octave: the same Hz at half the rate) */
            v->kcol = (int16_t)cx;
        }
        int32_t a1 = v->c1, a2 = v->c2, a3 = v->c3;
        /* the noise's gain before the filter, as the metal's own; the states at an eighth of the sound's scale: 16-bit
         * products, and room for the filter's Q (1.7 at most). LP v2, BP v1, HP r - k v1 - v2 */
        int32_t mt = metal ? -1 : 0, mr = flt == DXF_HP ? -1 : 0, ck = flt == DXF_LP ? 0 : flt == DXF_BP ? -4096 : kd;
        int32_t cv = flt == DXF_LP ? 1 : flt == DXF_BP ? 0 : -1;
        for (i = 0; i < HN; i++) {
            int32_t o = y[i], r = (IM(hiss(&rng) >> 16, gn >> 16) >> 15) + ((o & mt) >> 3), v3 = r - ic2, v1, v2;
            v1 = (IM(a1, ic1) + IM(a2, v3) + 4096) >> 13;
            v2 = ic2 + ((IM(a2, ic1) + IM(a3, v3) + 4096) >> 13);
            ic1 = 2 * v1 - ic1;
            ic2 = 2 * v2 - ic2;
            o = (o & ~mt) + (((r & mr) - (IM(ck, v1) >> 12) + IM(cv, v2)) << 3);
            y[i] = within(o, -32767, 32767);
            gn += dgn;
        }
        v->ic1 = ic1;
        v->ic2 = ic2;
        v->rng = rng;
    }
    dx_bus(y, o, v, g0, g1);
    v->ea = ea1;
    v->en = en1;
    v->ep = ep1;
    v->inc = inc1;
    if (ea1 < (1 << 19) && en1 < (1 << 19)) v->live = 0; /* -66 dB: over */
}

#define DX_REF(m) (3u << 2 | (m))                        /* (the filter's fourth value: a REF voice) */
typedef struct { dx_lane_t lane[8]; uint8_t lay[8]; } dx_kit_t;
static const dx_kit_t DX_KITS[] = {
    {   /* DRUM-X */
        {
            {DX_REF(R_KICK), {7, 64, 57, 64, 64}, {7, 78, 53, 70, 82}},
            {DX_REF(R_SNARE), {40, 64, 63, 64, 64}, {40, 78, 59, 70, 82}},
            {DX_MODE(DXW_SINE, DXF_BP, 0), {60, 0, 58, 127, 75}, {54, 0, 63, 127, 75}},
            {DX_MODE(DXW_METAL, DXF_HP, 0), {100, 0, 22, 96, 117}, {108, 0, 14, 112, 122}},
            {DX_MODE(DXW_METAL, DXF_HP, 0), {100, 0, 62, 96, 113}, {108, 0, 74, 112, 118}},
            {DX_REF(R_TOM), {32, 64, 60, 64, 64}, {32, 78, 56, 70, 82}},
            {DX_MODE(DXW_BELL, DXF_HP, 1), {63, 10, 14, 16, 52}, {70, 24, 20, 30, 66}},
            {DX_MODE(DXW_METAL, DXF_BP, 1), {64, 0, 44, 34, 12}, {68, 0, 54, 46, 34}},
        },
        {0, 6, 0, 0, 0, 0, 0, 0},
    },
    {   /* 909 CLUB */
        {
            {DX_MODE(DXW_SINE, DXF_LP, 1) | DX_DRIVE, {7, 90, 68, 4, 64}, {12, 120, 84, 10, 98}},
            {DX_MODE(DXW_FM, DXF_BP, 0), {40, 34, 60, 92, 109}, {46, 22, 72, 116, 93}},
            {DX_MODE(DXW_SINE, DXF_BP, 0), {60, 0, 63, 127, 85}, {54, 0, 64, 127, 82}},
            {DX_MODE(DXW_METAL, DXF_HP, 0), {106, 0, 16, 96, 126}, {114, 0, 8, 112, 127}},
            {DX_MODE(DXW_METAL, DXF_HP, 0), {106, 0, 66, 96, 123}, {114, 0, 78, 112, 127}},
            {DX_MODE(DXW_SINE, DXF_HP, 1), {32, 54, 66, 14, 81}, {38, 74, 76, 20, 96}},
            {DX_MODE(DXW_BELL, DXF_HP, 1), {65, 10, 12, 16, 64}, {72, 24, 18, 30, 78}},
            {DX_MODE(DXW_METAL, DXF_BP, 1), {64, 0, 44, 34, 20}, {68, 0, 54, 46, 42}},
        },
        {0, 6, 0, 0, 0, 0, 0, 0},
    },
    {   /* 808 BOOM */
        {
            {DX_MODE(DXW_SINE, DXF_LP, 1) | DXM_LONG << 5, {3, 40, 114, 0, 6}, {8, 70, 127, 6, 39}},
            {DX_MODE(DXW_SINE, DXF_BP, 0), {36, 18, 58, 85, 56}, {42, 6, 70, 109, 39}},
            {DX_MODE(DXW_SINE, DXF_BP, 0), {56, 0, 74, 122, 60}, {50, 0, 75, 122, 53}},
            {DX_MODE(DXW_METAL, DXF_HP, 0), {92, 0, 26, 91, 108}, {100, 0, 18, 107, 114}},
            {DX_MODE(DXW_METAL, DXF_HP, 0), {92, 0, 72, 91, 104}, {100, 0, 84, 107, 110}},
            {DX_MODE(DXW_SINE, DXF_HP, 1) | DXM_LONG << 5, {24, 26, 94, 13, 36}, {30, 46, 104, 19, 53}},
            {DX_MODE(DXW_BELL, DXF_HP, 1), {65, 10, 26, 15, 33}, {72, 24, 32, 28, 44}},
            {DX_MODE(DXW_METAL, DXF_BP, 1), {62, 0, 68, 32, 0}, {66, 0, 78, 43, 14}},
        },
        {0, 4, 0, 0, 0, 0, 0, 0},
    },
    {   /* LOFI DUST */
        {
            {DX_MODE(DXW_SINE, DXF_LP, 1), {11, 78, 48, 28, 0}, {16, 108, 64, 34, 29}},
            {DX_MODE(DXW_FM, DXF_BP, 1), {44, 30, 26, 109, 50}, {50, 18, 38, 127, 35}},
            {DX_MODE(DXW_SINE, DXF_BP, 0), {62, 0, 38, 127, 44}, {56, 0, 50, 127, 38}},
            {DX_MODE(DXW_METAL, DXF_BP, 0), {104, 0, 2, 102, 106}, {112, 0, 0, 115, 109}},
            {DX_MODE(DXW_METAL, DXF_BP, 0), {104, 0, 38, 102, 102}, {112, 0, 50, 115, 108}},
            {DX_MODE(DXW_SINE, DXF_HP, 1), {32, 40, 42, 34, 25}, {38, 60, 52, 44, 39}},
            {DX_MODE(DXW_BELL, DXF_HP, 1), {69, 10, 0, 30, 22}, {76, 24, 4, 44, 32}},
            {DX_MODE(DXW_METAL, DXF_BP, 1), {66, 0, 22, 48, 8}, {70, 0, 32, 60, 26}},
        },
        {0, 9, 0, 0, 0, 0, 5, 0},
    },
    {   /* INDUSTRIAL */
        {
            {DX_MODE(DXW_FM, DXF_LP, 1) | DX_DRIVE, {7, 104, 86, 29, 99}, {12, 127, 102, 35, 116}},
            {DX_MODE(DXW_METAL, DXF_HP, 0), {42, 54, 70, 106, 125}, {48, 42, 82, 126, 116}},
            {DX_MODE(DXW_SINE, DXF_BP, 0), {60, 0, 69, 127, 112}, {54, 0, 72, 127, 108}},
            {DX_MODE(DXW_METAL, DXF_HP, 0), {100, 0, 38, 109, 127}, {108, 0, 30, 122, 127}},
            {DX_MODE(DXW_METAL, DXF_HP, 0), {100, 0, 82, 109, 127}, {108, 0, 94, 122, 127}},
            {DX_MODE(DXW_SINE, DXF_HP, 1) | DX_DRIVE, {30, 64, 82, 31, 109}, {36, 84, 92, 41, 118}},
            {DX_MODE(DXW_BELL, DXF_HP, 1) | DXM_NOISE << 5, {63, 22, 26, 39, 101}, {70, 36, 32, 53, 107}},
            {DX_MODE(DXW_METAL, DXF_BP, 1) | DXM_NOISE << 5, {64, 0, 54, 57, 113}, {68, 0, 64, 69, 123}},
        },
        {0, 12, 0, 0, 0, 0, 6, 0},
    },
    {   /* ACOUSTIC */
        {
            {DX_MODE(DXW_SINE, DXF_LP, 1), {9, 60, 62, 12, 0}, {14, 90, 78, 18, 30}},
            {DX_MODE(DXW_BELL, DXF_BP, 0), {38, 30, 54, 98, 66}, {44, 18, 66, 122, 48}},
            {DX_MODE(DXW_SINE, DXF_BP, 0), {58, 0, 58, 127, 58}, {52, 0, 61, 127, 51}},
            {DX_MODE(DXW_METAL, DXF_HP, 0), {96, 0, 16, 96, 108}, {104, 0, 8, 112, 114}},
            {DX_MODE(DXW_METAL, DXF_HP, 0), {96, 0, 64, 96, 104}, {104, 0, 76, 112, 110}},
            {DX_MODE(DXW_BELL, DXF_HP, 1), {28, 28, 68, 20, 7}, {34, 48, 78, 30, 25}},
            {DX_MODE(DXW_BELL, DXF_HP, 1), {61, 10, 14, 16, 23}, {68, 24, 20, 30, 35}},
            {DX_MODE(DXW_METAL, DXF_BP, 1), {62, 0, 44, 34, 18}, {66, 0, 54, 46, 39}},
        },
        {0, 5, 0, 0, 0, 0, 0, 0},
    },
    {   /* DUB ROOTS */
        {
            {DX_MODE(DXW_SINE, DXF_LP, 1) | DXM_LONG << 5, {3, 58, 98, 4, 0}, {8, 88, 114, 10, 30}},
            {DX_MODE(DXW_FM, DXF_BP, 0), {34, 30, 70, 83, 66}, {40, 18, 82, 107, 47}},
            {DX_MODE(DXW_SINE, DXF_BP, 0), {58, 0, 69, 122, 58}, {52, 0, 70, 122, 50}},
            {DX_MODE(DXW_METAL, DXF_HP, 0), {98, 0, 26, 91, 108}, {106, 0, 18, 107, 113}},
            {DX_MODE(DXW_METAL, DXF_HP, 0), {98, 0, 74, 91, 104}, {106, 0, 86, 107, 110}},
            {DX_MODE(DXW_SINE, DXF_HP, 1), {26, 40, 82, 13, 35}, {32, 60, 92, 19, 50}},
            {DX_MODE(DXW_BELL, DXF_HP, 1), {59, 10, 30, 15, 36}, {66, 24, 36, 28, 47}},
            {DX_MODE(DXW_METAL, DXF_BP, 1), {64, 0, 58, 32, 7}, {68, 0, 68, 43, 32}},
        },
        {0, 6, 0, 0, 0, 0, 0, 0},
    },
    {   /* TECHNO RAW */
        {
            {DX_MODE(DXW_FM, DXF_LP, 1) | DX_DRIVE, {7, 96, 72, 12, 75}, {12, 126, 88, 18, 105}},
            {DX_MODE(DXW_FM, DXF_HP, 0), {40, 40, 44, 102, 115}, {46, 28, 56, 126, 101}},
            {DX_MODE(DXW_SINE, DXF_BP, 0), {60, 0, 58, 127, 94}, {54, 0, 61, 127, 88}},
            {DX_MODE(DXW_METAL, DXF_HP, 0), {104, 0, 12, 100, 127}, {112, 0, 4, 116, 127}},
            {DX_MODE(DXW_METAL, DXF_HP, 0), {104, 0, 60, 100, 127}, {112, 0, 72, 116, 127}},
            {DX_MODE(DXW_METAL, DXF_HP, 1), {30, 52, 66, 18, 65}, {36, 72, 76, 28, 84}},
            {DX_MODE(DXW_BELL, DXF_HP, 1), {65, 10, 8, 24, 77}, {72, 24, 14, 38, 88}},
            {DX_MODE(DXW_METAL, DXF_BP, 1), {64, 0, 42, 42, 87}, {68, 0, 52, 54, 105}},
        },
        {0, 7, 0, 0, 0, 0, 0, 0},
    },
    {   /* BREAKS */
        {
            {DX_MODE(DXW_SINE, DXF_LP, 1), {11, 78, 66, 19, 42}, {16, 108, 82, 25, 80}},
            {DX_MODE(DXW_FM, DXF_BP, 1), {42, 38, 52, 99, 114}, {48, 26, 64, 120, 97}},
            {DX_MODE(DXW_SINE, DXF_BP, 0), {60, 0, 58, 127, 87}, {54, 0, 61, 127, 80}},
            {DX_MODE(DXW_METAL, DXF_BP, 0), {100, 0, 24, 104, 117}, {108, 0, 16, 119, 122}},
            {DX_MODE(DXW_METAL, DXF_BP, 0), {100, 0, 68, 104, 114}, {108, 0, 80, 119, 119}},
            {DX_MODE(DXW_SINE, DXF_HP, 1), {32, 48, 64, 25, 75}, {38, 68, 74, 35, 92}},
            {DX_MODE(DXW_BELL, DXF_HP, 1), {63, 10, 12, 27, 66}, {70, 24, 18, 41, 79}},
            {DX_MODE(DXW_METAL, DXF_BP, 1), {64, 0, 42, 41, 16}, {68, 0, 52, 53, 38}},
        },
        {0, 6, 0, 0, 0, 0, 0, 0},
    },
};

/* PUNCH (JIANT FM's, at 70 %), Q12: up at the hit, more over the body, back to 1 by ~360 ms: the tail tucked */
static inline int32_t punch(uint32_t age)
{
    return age < 4u ? 5408 : age < 20u ? 5408 + (int32_t)(age - 4u) * 44 : age < 160u ? 6108 : age < 250u ? 6108 - (int32_t)(age - 160u) * 22 : 4096;
}
/* each sound's level into the clip (Q12): kick snare clap hat open-hat tom rim bell, the REF kick, snare and tom */
static const uint16_t LEVEL[11] = {8000, 9500, 9500, 13000, 8000, 8500, 7500, 7500, 5000, 1000, 2100};

}
}
