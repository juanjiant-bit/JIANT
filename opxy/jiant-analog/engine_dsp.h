// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
// What JIANT's engines ask of the machine they run on, in plain 32-bit C++. By JIANT, 2026.
#pragma once
#include "tables.h"
#include <opxy/core/Types.hpp>
#include <opxy/hardware/AudioFormat.hpp>
#include <opxy/time/Transport.hpp>
#include <opxy/math/Exp.hpp>

namespace jiantanalog {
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

// Eight oscillator voices through two filters: a clean pair of poles, or an acid ladder.
namespace jiantanalog {
namespace dsp {


enum { V_SAW, V_PULSE, V_SYNC, V_RING, V_FOLD, V_REESE, V_HOOVER, V_ACID };

typedef struct State {
    uint32_t ph[3], lfo;
    fract32 s1, s2, s3, s4, ho;
    fract32 fenv, acc;          /* the filter's envelope, the accents' charge (ACID's: it stays from note to note) */
    int32_t cut;                /* the cutoff, octaves over 20 Hz in Q16, glided a block (-1: set at once) */
    fract32 G;
    fract32 track_gain, amp;
    uint8_t vel;
    uint8_t note;
    uint8_t pad[2];
} State;

static inline void strike(State *s, int note, uint8_t velocity)
{
    s->amp = mul_q31(velocity_q31(velocity), s->track_gain);
    s->vel = velocity;
    s->ph[0] = 0;
    s->ph[1] = s->ph[2] = 0x40000000u;
    s->fenv = kOne;
    s->cut = -1;
    s->note = (uint8_t)note;
}

static inline int32_t m16(fract32 a, int32_t k) { return mul16(a >> 16, k); }
/* a band-limited saw as the SDK's saw, its corner rounded in 16-bit products. r: from recip(), the shift that leaves inc 15
 * bits, and 2^29 over what is left */
static inline uint32_t recip(uint32_t inc) { return saw_recip(inc); }
static inline int32_t saw30(uint32_t p, uint32_t inc, uint32_t r) { return saw(p, inc, r) >> 2; }

/* the voices, at a quarter of full scale or so */
__attribute__((noinline)) inline void osc(int32_t *b, State *s, uint32_t v, int32_t c, uint32_t inc, uint32_t lite)
{
    uint32_t p0 = s->ph[0], p1 = s->ph[1], p2 = s->ph[2], r0 = recip(inc), i1 = inc, i2 = inc >> 1, r1, r2, w;
    int32_t k;
    s->lfo += 64u * 48696u;                                           /* half a turn a second */
    k = sin15(s->lfo);
    if (inc > (lite ? 0x0c000000u : 0x18000000u)) v = V_ACID;         /* (from C8, C7 into the ladder, one saw is all there is to hear) */
    if (inc > 0x05000000u) lite = 1;                                  /* (from A5 a saw less) */
    switch (v) {
    case V_SAW:                                                       /* two saws, 0 to 60 cents apart */
        i1 = inc + mul_u32_shr16(inc, (uint32_t)(c * 9 + 20));
        r1 = recip(i1);
        for (int i = 0; i < N; i++) {
            b[i] = saw30(p0, inc, r0) + saw30(p1, i1, r1);
            p0 += inc; p1 += i1;
        }
        break;
    case V_PULSE:                                                     /* a pulse, square to thin, always moving a little */
        w = 0x80000000u - ((uint32_t)c << 22) - ((uint32_t)c << 21) - ((uint32_t)c << 20) + ((uint32_t)(k * (24 + c / 4)) << 7);
        i1 = inc + (inc >> 9);
        r1 = recip(i1);
        if (lite) {                                                   /* (the ladder's CPU: a saw less) */
            for (int i = 0; i < N; i++) {
                b[i] = saw30(p0, inc, r0) - saw30(p0 + w, inc, r0);
                p0 += inc;
            }
            break;
        }
        for (int i = 0; i < N; i++) {
            b[i] = saw30(p0, inc, r0) - saw30(p0 + w, inc, r0) + (saw30(p1, i1, r1) >> 1);
            p0 += inc; p1 += i1;
        }
        break;
    case V_SYNC:                                                      /* a saw restarted by the note, its rate swept */
        k = 65536 + c * 900 + (int32_t)(mul_q31(s->fenv, c * 700 + 20000));
        i1 = mul_u32_shr16_sat(inc, (uint32_t)k);
        if (i1 > 0x3fffffffu) i1 = 0x3fffffffu;
        r1 = recip(i1);
        for (int i = 0; i < N; i++) {
            /* the slave under the master's falling ramp: silent at the restart, so the reset has no step */
            b[i] = mul16(saw(p1 + 0x80000000u, i1, r1) >> 16, (int32_t)(~p0 >> 17)) + ((int32_t)(p0 ^ 0x80000000u) >> 4);
            p0 += inc; p1 += i1;
            if (p0 < inc) p1 = 0;
        }
        break;
    case V_RING:                                                      /* a saw times a sine off the harmonics */
        k = 65536 + c * 1311;
        i1 = mul_u32_shr16_sat(inc, (uint32_t)k);
        if (i1 > 0x5fffffffu) i1 = 0x5fffffffu;
        w = (uint32_t)sin15(p0);
        for (int i = 0; i < N; i += 2) {                              /* (the sines every second sample, between them their mean) */
            int32_t m = sin15(p1), q;
            b[i] = mul16(saw(p0, inc, r0) >> 16, m) - ((int32_t)w << 14);
            p0 += inc; p1 += 2u * i1;
            m = (m + sin15(p1)) >> 1;
            q = sin15(p0 + inc);
            b[i + 1] = mul16(saw(p0, inc, r0) >> 16, m) - (((int32_t)w + q) << 13);
            w = (uint32_t)q;
            p0 += inc;
        }
        break;
    case V_FOLD:                                                      /* a sine folded, an octave of sub under it */
        k = 70 + c * 5;
        k += (int32_t)(mul_q31(s->fenv, c * 3));
        for (int i = 0; i < N; i++) {
            int32_t x = sin15(p0);
            int32_t t = (int32_t)p2;                                  /* the sub: a triangle */
            t = t < 0 ? -t : t;
            b[i] = (sine_at(fold_phase(x, k)) << 15) + ((t - 0x40000000) >> 2);
            p0 += inc; p2 += i2;
        }
        break;
    case V_REESE:                                                     /* three saws beating at a fixed rate, whatever the key */
        w = 4000u + (uint32_t)(c * c) * 14u;
        i1 = inc + w; i2 = inc > w ? inc - w : inc;
        r1 = recip(i1); r2 = recip(i2);
        k = sin15(p0);
        for (int i = 0; i < N; i += 2) {
            int32_t q;
            b[i] = saw30(p1, i1, r1) - saw30(p2, i2, r2) + k * 28000;
            p0 += 2u * inc; p1 += i1; p2 += i2;
            q = sin15(p0);
            b[i + 1] = saw30(p1, i1, r1) - saw30(p2, i2, r2) + (k + q) * 14000;
            k = q;
            p1 += i1; p2 += i2;
        }
        break;
    case V_HOOVER:                                                    /* a fast moving pulse, a saw an octave up, a sub */
        s->lfo += 64u * 480000u;
        w = 0x60000000u + ((uint32_t)(k * (30 + c)) << 6);
        i1 = 2u * inc + mul_u32_shr16(inc, (uint32_t)(c * 8));
        if (i1 > 0x7fffffffu) i1 = 0x7fffffffu;
        r1 = recip(i1);
        if (lite) {
            for (int i = 0; i < N; i++) {
                b[i] = saw30(p0, inc, r0) - saw30(p1, i1, r1) + (inc > 0x05000000u ? 0 : saw30(p1 + w, i1, r1) >> 1);
                p0 += inc; p1 += i1;
            }
            break;
        }
        r2 = recip(i2);
        for (int i = 0; i < N; i++) {
            b[i] = saw30(p0, inc, r0) - saw30(p0 + w, inc, r0) + (saw30(p1, i1, r1) >> 1) + (saw30(p2, i2, r2) >> 1);
            p0 += inc; p1 += i1; p2 += i2;
        }
        break;
    default:                                                          /* the 303's saw towards its square */
        k = c << 6;
        if (!c || inc > 0x06000000u) {                                 /* (past C6 the square is spared: its CPU) */
            for (int i = 0; i < N; i++) {
                b[i] = 2 * saw30(p0, inc, r0);
                p0 += inc;
            }
            break;
        }
        for (int i = 0; i < N; i++) {
            b[i] = (saw(p0, inc, r0) >> 1) - m16(saw(p0 + 0x80000000u, inc, r0), k);
            p0 += inc;
        }
        break;
    }
    s->ph[0] = p0; s->ph[1] = p1; s->ph[2] = p2;
}

/* the ladder: four one-poles (trapezoidal), the output found before the feedback is taken (no delay in the loop) */
__attribute__((noinline)) inline void ladder(int32_t *b, State *s, fract32 G1, int32_t k, int32_t sh)
{
    fract32 s1 = s->s1, s2 = s->s2, s3 = s->s3, s4 = s->s4, ho = s->ho;
    int32_t g = G1 >> 16, h = 32767 - g, c0, c1, c2, c4, R;
    c2 = mul16(g, h) >> 16;
    c1 = mul16(g, c2) >> 16;
    c0 = mul16(g, c1) >> 16;
    c4 = mul16(mul16(g, g) >> 16, mul16(g, g) >> 16) >> 16;
    R = 4096 + ((k * c4) >> 15);                                      /* 1 + k G^4, Q12 */
    R = (int32_t)(div_one_by((uint32_t)R) >> 4);                  /* its inverse, Q15 */
    if (R > 32767) R = 32767;
    k += k * 5461 >> 14;                                                     /* the curve's 0.75 */
    c0 = (mul16(c0, R) >> 16) | (mul16(c1, R) >> 16) << 16;
    c2 = (mul16(c2, R) >> 16) | (mul16(h, R) >> 16) << 16;
    c4 = mul16(c4, R) >> 16;
    const int32_t k0 = (int16_t)c0, k1 = c0 >> 16, k2 = (int16_t)c2, k3 = c2 >> 16;
    for (int i = 0; i < N; i++) {
        fract32 x, y, u = (int32_t)((uint32_t)b[i] << sh);                                       /* + the lows the feedback leaves out */
        y = ((u >> 16) * c4 + (s1 >> 16) * k0 + (s2 >> 16) * k1 + (s3 >> 16) * k2 + (s4 >> 16) * k3) * 2;   /* (their weights add up to less than one) */
        u = sat3(u - (m16(y - ho, k) << 3));                          /* the transistors' curve */
        x = mx(u - s1, g); y = x + s1; s1 = y + x;
        x = mx(y - s2, g); y = x + s2; s2 = y + x;
        x = mx(y - s3, g); y = x + s3; s3 = y + x;
        x = mx(y - s4, g); y = x + s4; s4 = y + x;
        ho += (y - ho) >> 7;                                          /* ~55 Hz, off the loop and off the output */
        b[i] = y - ho;
    }
    s->s1 = s1; s->s2 = s2; s->s3 = s3; s->s4 = s4; s->ho = ho;
}

/* the other voices' filter, ANALOG's: two poles, trapezoidal, a soft knee on what the resonance lifts */
__attribute__((noinline)) inline void svf(int32_t *b, State *s, int32_t g, int32_t k)
{
    /* g: G / (1 + G) of a one-pole, Q15; k: 2 .. 0.06, Q14. a1 = 1 / (1 + G (G + k)), a2 = G a1, a3 = G a2 */
    int32_t G = (int32_t)(mul_u32_shr16((uint32_t)g << 12, div_one_by((uint32_t)(32768 - g))) >> 15), a1, a2, a3;   /* Q12 */
    fract32 c1 = s->s1, c2 = s->s2;
    int32_t d = 4096 + ((G * (G + (k >> 2))) >> 12);
    a1 = (int32_t)(div_one_by((uint32_t)d) >> 4);
    if (a1 > 32767) a1 = 32767;
    a2 = (G * a1) >> 12;
    a3 = (G * a2) >> 12;
    for (int i = 0; i < N; i++) {
        fract32 v3 = (b[i] >> 1) - c2, v1, v2;                        /* (halved inside: no sum near full scale) */
        v1 = mx2(c1, a1, v3, a2);
        v2 = c2 + mx2(c1, a2, v3, a3);
        c1 = shl_q31(v1, 1) - c1;
        c2 = shl_q31(v2, 1) - c2;
        b[i] = sat3(v2) << 1;
    }
    s->s1 = c1; s->s2 = c2;
}

/* octaves over 20 Hz (Q16) to the one-pole's G / (1 + G) */
static inline fract32 cut_g(int32_t oct)
{
    uint32_t inc = mul_u32_shr16_sat(1947818u, exp2_q16(clampi(oct, 0, 624000)));   /* 20 Hz .. ~14.7 kHz */
    int32_t w = (int32_t)mul_q31((fract32)(inc > 0x58000000u ? 0x58000000u : inc), 0x6487ed51) >> 14, w3;   /* pi f / fs, Q16 */
    w3 = (w >> 2) * (w >> 2) >> 13;
    w3 = (w3 * (w >> 2)) >> 14;                                       /* w^3, Q15 */
    w += (w3 * 43690 >> 16) + (w3 >> 2);
    return (fract32)((uint32_t)w * (div_one_by(65536u + (uint32_t)w) >> 1)) << 1;
}

static inline void play(int32_t *out, uint32_t pitch, State *s, const Panel &panel)
{
    int32_t b[N];
    uint32_t inc = pitch > 0x3fffffffu ? 0x3fffffffu : pitch < 65536u ? 65536u : pitch;
    int32_t c = panel.k[1], v = panel.pick(0, 8), em = panel.k[4] * 38 >> 8, dirt = panel.pick(6, 2), acid = v == V_ACID || dirt;
    int32_t d = panel.k[5] >> 1, res = panel.k[3], acc = s->vel > 104, cut;
    fract32 G;

    osc(b, s, (uint32_t)v, c, inc, (uint32_t)dirt);
    /* the filter's envelope: ~30 ms to 2.6 s; an accent's is short, and charges the 303's capacitor */
    fract32 e = s->fenv, a = s->acc;
    e -= mul_q31(e, (fract32)div_one_by((acid && acc ? 8800u : 1300u + (uint32_t)(d * d) * 7u) >> 6));
    s->fenv = e;
    a += acc ? (e - a) >> 5 : -(a >> 8);
    s->acc = a;
    cut = 65535 - (panel.k[2] * 257);                 /* the knob: 9.5 octaves, 2.8 kHz at the middle */
    cut = ((65535 - (int32_t)((uint32_t)cut * (uint32_t)cut >> 16)) * 19) >> 1;
    int32_t nz = norm32((int32_t)inc);                             /* a quarter of the key: log2 of the pitch over C4's */
    cut += (((30 - nz) * 65536 + (int32_t)(((inc << nz) - 0x40000000u) >> 14)) - 1610000) >> 2;
    cut += (mul_q31(e, em * 10240)) + (s->vel - 90) * 260;
    if (acid) cut += mul_q31(a, em * 6000 + 60000);               /* (an accent opens it, and the next ones further) */
    if (s->cut < 0) s->cut = cut;
    s->cut += (cut - s->cut) >> 1;
    G = cut_g(s->cut);
    if (acid && inc < 0x10000000u) ladder(b, s, G, res * 76, dirt ? 1 : 0);                    /* (dirty: twice into its curve) */
    else svf(b, s, G >> 16, 32000 - res * 121);

    /* the ladder's loss at high resonance made up, an accent louder */
    leave(out, b, (((acid ? shl_q31(mul_q31(s->amp, (4000 + res * 75 + acc * 1500) << 16), 3) : shl_q31(s->amp, 1)) >> 8) * 3 >> 2) << 8, panel.k[7]);
}

}
}
