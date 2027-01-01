// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
// What JIANT's engines ask of the machine they run on, in plain 32-bit C++. By JIANT, 2026.
#pragma once
#include "tables.h"
#include <opxy/core/Types.hpp>
#include <opxy/hardware/AudioFormat.hpp>
#include <opxy/time/Transport.hpp>
#include <opxy/math/Exp.hpp>

namespace jiantelectric {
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

// An electric bass, an upright and an electric guitar, string by string, with the amp and its speaker.
namespace jiantelectric {
namespace dsp {


#define LINES 6
#define LEN 304u                    /* the longest period and a block: a block never reads what it has just written over */
#define TAPS 32
#define H (N / 2)

/* the styles: of 255; decay in 1/40 s; the three tones of 127 (9 dB); its class of stiffness; its level */
typedef struct {
    uint8_t bass, pos, hard, scrape, decay, bright, darken, buzz, pickup, mute, drive;
    int8_t lo, mid, hi;
    uint8_t tens, stiff, lvl;
} Style;
static const Style K_S[9] = {
    /* FINGER  */ {1, 51, 38, 13, 104, 140, 128, 8, 64, 0, 51, 38, 13, 0, 82, 0, 52},
    /* PICK    */ {1, 26, 217, 102, 88, 191, 115, 13, 178, 0, 77, 25, 38, 38, 102, 0, 57},
    /* SLAP    */ {1, 10, 242, 77, 64, 224, 128, 153, 217, 0, 64, 64, -64, 76, 143, 0, 134},
    /* MUTED   */ {1, 36, 128, 26, 80, 115, 140, 8, 102, 230, 64, 64, 0, 0, 61, 0, 82},
    /* UPRIGHT */ {2, 64, 13, 26, 44, 115, 166, 38, 26, 0, 13, 38, 25, -25, 123, 1, 72},
    /* CLEAN   */ {0, 38, 204, 64, 120, 209, 115, 0, 77, 0, 15, 13, 0, 38, 49, 1, 67},
    /* CRUNCH  */ {0, 33, 217, 77, 120, 199, 102, 3, 204, 0, 102, 25, 38, 25, 61, 1, 26},
    /* PALM    */ {0, 28, 230, 89, 88, 158, 128, 3, 217, 217, 178, 64, -38, 25, 61, 1, 26},
    /* LEAD    */ {0, 46, 217, 64, 200, 209, 89, 0, 102, 0, 230, 25, 64, 13, 41, 1, 19}};
/* the stiffness: an allpass's coefficient (Q15), by the line's rate, and what it holds the note back (ticks, Q8) */
static const int16_t K_AP[2][3] = {{-15335, -7078, -1966}, {-8520, -2621, 0}};
static const uint16_t K_AD[2][3] = {{707, 396, 289}, {436, 300, 256}};
/* the speakers, at half the rate, Q14, the last tap first: a 1x12 and a 4x10 */
static const int16_t K_CAB[2][TAPS] __attribute__((aligned(4))) = {
    {0, 18, 43, 75, 111, 147, 183, 210, 221, 202, 155, 92, 57, 72, 146, 270,
     385, 397, 353, 267, 111, 51, 60, -306, -807, -1361, -2515, -2179, 2135, 6680, 7000, 3288},
    {0, 20, 37, 49, 54, 52, 46, 42, 45, 60, 88, 121, 152, 171, 167, 131,
     78, 17, -62, -143, -173, -215, -359, -551, -847, -1458, -1457, 807, 4459, 6246, 5048, 2072}};

#define HAND 0x0fffffff             /* the hand through: Q28 */
/* the hand's push over its time: a finger's arch, let go over its last quarter */
static const int16_t K_PUSH[128] = {
    0, 810, 1620, 2429, 3237, 4042, 4845, 5646, 6442, 7235, 8023, 8806, 9584, 10357, 11122, 11881,
    12633, 13377, 14113, 14840, 15558, 16266, 16965, 17653, 18331, 18997, 19651, 20294, 20924, 21541, 22145, 22736,
    23313, 23875, 24423, 24956, 25473, 25975, 26461, 26931, 27385, 27821, 28241, 28643, 29028, 29395, 29744, 30075,
    30388, 30682, 30957, 31213, 31450, 31668, 31866, 32045, 32205, 32344, 32464, 32564, 32644, 32704, 32744, 32764,
    32764, 32744, 32704, 32644, 32564, 32464, 32344, 32205, 32045, 31866, 31668, 31450, 31213, 30957, 30682, 30388,
    30075, 29744, 29395, 29028, 28643, 28241, 27821, 27385, 26931, 26461, 25975, 25473, 24956, 24423, 23875, 23313,
    22199, 20925, 19675, 18453, 17258, 16092, 14958, 13856, 12788, 11755, 10759, 9800, 8881, 8001, 7162, 6366,
    5613, 4904, 4240, 3622, 3051, 2527, 2051, 1623, 1245, 916, 637, 408, 230, 102, 26, 0};

typedef struct { int32_t res, k, mask, g, bands, top, pw, cg, di, cab; } Amp;
typedef struct State {
    int16_t line[LEN];
    uint32_t strung;
    int32_t push, u0, u1;               /* the hand: its force, how far it is through, and the same come back from the bridge */
    uint32_t w, hs, seed, age;             /* the line's write index; the force's ticks, a turn over them; the way back's */
    int32_t lp, ax, ay, env, dk;        /* the loss, the allpass, how wide it swings, the darkening */
    int32_t r1, r2, hp, tone, sag, last, up, gain;
    Amp a;
    int16_t x[TAPS];                    /* the speaker's past */
    fract32 track_gain, amp;
    uint8_t vel, note;
} State;



static inline void strike(State *s, int note, uint8_t velocity)
{
    s->strung = 0;                                                    /* render keeps out until it has one */
    s->amp = mul_q31(0x60000000 + (velocity << 22), s->track_gain);   /* (the force carries the rest) */
    s->vel = velocity;
    s->note = (uint8_t)note;
}

/* a's top half times the Q15 k: for what is loud already */
static inline fract32 mh(fract32 a, int32_t k)
{
    return mul16(a >> 16, k);
}
/* .. two top halves */
static inline fract32 mhh(fract32 a, fract32 b)
{
    return mul16(a >> 16, b >> 16);
}
/* 1.5 x - x^3 / 2, halved: flat past full scale, there at a half */
static inline fract32 curve(fract32 x)
{
    int32_t a = x >> 16;
    return mul16(a, 24576 - (mul16(a, a) >> 18));
}
/* k a sample at the full rate, at 1 / 2^sh of it */
static inline int32_t slower(int32_t k, uint32_t sh)
{
    for (; sh; sh--) k += k - (k * k >> 15);
    return k > 32700 ? 32700 : k;
}

/* the hand's force, n ticks of it, into e: a push that slips at its end and the scrape on it, softened, less the same
 * come back from the bridge, pp ticks on. At the full rate every other tick is worked out, the one between a mean */
__attribute__((noinline)) inline void force(State *s, int32_t *e, uint32_t n, int32_t soft, int32_t scrape, int32_t a)
{
    int32_t lp = s->push, w = lp >> 1, x, y, z;
    int32_t st = (int32_t)(s->hs >> 4), u = s->u0, v = s->u1, half = n == N;
    uint32_t seed = s->seed;
    if (half) st *= 2, n >>= 1, soft += soft - (soft * soft >> 15);
    soft = soft > 32767 ? 32767 : soft;
    for (; n; n--) {
        x = K_PUSH[u >> 21];
        y = K_PUSH[(v > 0 ? v : 0) >> 21];
        seed = seed * 1664525u + 1013904223u;
        z = mul16((int32_t)seed >> 16, scrape) >> 16;
        z = mul16(z, (x + y) >> 1) >> 15;
        u += st;
        v += st;
        u = u < HAND ? u : HAND;
        v = v < HAND ? v : HAND;
        lp += mx(x - y + z - lp, soft);
        x = mul16(lp >> 1, a) >> 3;
        if (half) *e++ += (x + w) >> 1;
        w = x;
        *e++ += x;
    }
    s->push = lp;
    s->u0 = u; s->u1 = v;
    s->seed = seed;
}

/* n ticks of the string into t (the force in it): read a period back between two points, the loss, the stiffness, the
 * frets, back in; out, less itself d ticks before: the pickup's place */
__attribute__((noinline)) inline void string(int32_t *t, State *s, int16_t *l, uint32_t n, uint32_t per, int32_t loss, int32_t gain,
                                             uint32_t d, int32_t ap, int32_t lim)
{
    uint32_t w = s->w, r, c, fr = (256u - (per & 255u)) << 7;
    int32_t lp = s->lp, ax = s->ax, ay = s->ay, prev, g1, g0;
    g1 = (int32_t)(fr * (uint32_t)gain >> 15);                        /* (the two points' weights, the gain in them) */
    g0 = gain - g1;
    r = w + 2u * LEN - (per >> 8) - 1u;
    while (r >= LEN) r -= LEN;
    c = w + LEN - d;
    if (c >= LEN) c -= LEN;
    prev = l[r];
    if (++r == LEN) r = 0;
    while (n) {                                                       /* up to the first of the three to reach the line's end */
        uint32_t k = LEN - (r > w ? r : w), e = LEN - c;
        const int16_t *pr = l + r, *pc = l + c;
        int16_t *pw = l + w;
        if (e < k) k = e;
        if (n < k) k = n;
        n -= k; r += k; c += k; w += k;
        for (; k; k--) {
            int32_t x = *pr++, y;
            y = (mul16(prev, g0) + mul16(x, g1)) >> 8;        /* the older point first */
            prev = x;
            lp += mx(y - lp, loss);
            y = ax + mx(lp - ay, ap);
            ax = lp;
            ay = y;
            x = lim - y;
            x = x > 0 ? x : 0;
            y += x + (x >> 2);                                        /* the string on the frets */
            y += *t;
            *t++ = y - (*pc++ << 8);
            *pw++ = (int16_t)((y + 128) >> 8);
        }
        if (r == LEN) r = 0;
        if (c == LEN) c = 0;
        if (w == LEN) w = 0;
    }
    s->w = w;
    s->lp = lp; s->ax = ax; s->ay = ay;
}

/* the speaker, two ticks at once: x the oldest of the TAPS of the first */
static inline void fir2(const int16_t *x, const int16_t *c, int32_t *y0, int32_t *y1)
{
    int32_t a = 0, b = 0;
    for (int i = 0; i < TAPS; i++) a += x[i] * c[i], b += x[i + 1] * c[i];
    *y0 = a; *y1 = b;
}

/* the pickup: H ticks of t in place, the coil out (a string's 1.0 = 2^21) with the preamp's gain on it, 1.0 = 2^16 in v;
 * t: what goes around the amp */
__attribute__((noinline)) inline void pickup(int32_t *t, int32_t *o, State *s, const Amp *a)
{
    int32_t r1 = s->r1, r2 = s->r2, hp = s->hp, res = a->res, k = a->k, g = a->g, mask = a->mask;
    for (int i = 0; i < H; i++) {
        int32_t v = *t, q = shl_q31(v, 9);
        v += mh(mhh(q, q), 11264) >> 8;                               /* the magnet: nearer it more, + .35 v^2 */
        r2 += mx(r1, res);
        r1 += mx(v - r2 - r1 + (r1 >> 3), res);                       /* the coil */
        hp += mx(r2 - hp, k);
        *t++ = hp;
        *o++ = mx(r2 - ((hp - (hp >> 2)) & mask), g);
    }
    s->r1 = r1; s->r2 = r2; s->hp = hp;
}
/* the triode: v / (1 + v), softer below; 1.0 = 2^30 */
__attribute__((noinline)) inline void triode(int32_t *o)
{
    for (int i = 0; i < H; i++) {
        int32_t v = *o, w = abs_q31(v), q = w - v, m = 65536 + w - (q >> 3) - (q >> 4), n = norm32(m), h;
        m = (m << n) >> 16;
        h = 46261 - (mul16(m, 30840) >> 16);                      /* 1 / 2m, a step of Newton's: within .4 % */
        h += mul16(h, 32768 - (mul16(m, h) >> 15)) >> 16;
        *o++ = shl_q31(mx(v, h), n);
    }
}
/* two one-poles on v's top half (their states and coefficients in halves, low then high), then v x top + theirs x c */
static inline int32_t bands(int32_t v, int32_t *st, int32_t k, int32_t c, int32_t top)
{
    int32_t x = v >> 16, a = (int16_t)*st, b = *st >> 16;
    a = clampi(a + ((mul16(clampi(x - a, -32768, 32767), k) + 0x4000) >> 16), -32768, 32767);
    b = clampi(b + ((mul16(clampi(x - b, -32768, 32767), k >> 16) + 0x4000) >> 16), -32768, 32767);
    *st = (int32_t)((uint32_t)b << 16 | (a & 0xffff));
    return add_q31(add_q31(mul16(a, c), mul16(b, c >> 16)), mul16(x, top));
}
/* the tone (three bands, halved), the power stage, 1.0 = 2^14 into b; the peak, Q16 */
__attribute__((noinline)) inline int32_t power(const int32_t *o, int16_t *b, State *s, const Amp *a)
{
    int32_t st = s->tone, c = a->bands, top = a->top, pw = a->pw, pk = 0;
    for (int i = 0; i < H; i++) {
        int32_t v = curve(shl_q31(mh(bands(*o++, &st, 13000 << 16 | 1400, c, top), pw), 3)) >> 16;
        pk |= v ^ (v >> 31);
        *b++ = (int16_t)v;
    }
    s->tone = st;
    return pk << 2;
}
/* the amp and the speaker over H ticks of t: a string's 1.0 = 2^21 in, 2^28 out */
__attribute__((noinline)) inline void amp(int32_t *t, State *s, const Amp *a)
{
    int32_t o[H], y[H + 1], pk;
    int16_t b[TAPS + H + 2] __attribute__((aligned(4)));
    pickup(t, o, s, a);
    triode(o);
    for (int i = 0; i < TAPS; i++) b[i] = s->x[i];
    pk = power(o, b + TAPS, s, a);
    b[TAPS + H] = b[TAPS + H + 1] = 0;
    for (int i = 0; i < H; i += 2) fir2(b + 1 + i, K_CAB[a->cab], y + i, y + i + 1);
    for (int i = 0; i < TAPS; i++) s->x[i] = b[i + H];
    if (a->mask) for (int i = 0; i < H; i++) t[i] = y[i];
    else { int32_t j = a->cg, k = a->di, *p = t; for (int i = 0; i < H; i++) { *p = mx2(y[i], j, shl_q31(*p, 7), k); p++; } }   /* the bass's clean side */
    s->sag += pk > s->sag ? (pk - s->sag) >> 3 : (pk - s->sag) >> 6;
}
/* 10^(9 dB x k / 127), halved, Q15 */
static inline int32_t tone(int32_t k)
{
    return clampi((int32_t)(exp2_q16(clampi(k, -127, 127) * 772) >> 2), 0, 32767);
}

/* the amp's settings (every fourth block): the speaker's own low bump rides in the tone's low band */
static inline void voicing(State *s, const Style *m, int32_t p1)
{
    Amp *a = &s->a;
    int32_t drive = clampi(m->drive + (m->drive * p1 >> (p1 < 0 ? 8 : 7)), 0, 255), bass = m->bass, k = tone(m->mid);
    a->res = bass ? 21990 : 31000;
    a->k = bass ? 11796 : 2250;
    a->mask = bass ? 0 : -1;
    a->g = bass ? 512 + drive * 10 : 614 + (drive * drive * 25 >> 6);
    a->top = tone(m->hi + (p1 >> 1));
    a->bands = (k - a->top) * 65536 + ((tone(m->lo + (bass == 2 ? 98 : bass ? 40 : 28)) - k) & 0xffff);   /* (what the bands differ by) */
    a->pw = (bass ? 8738 : 13107) + drive * (bass ? 51 : 77);
    a->pw = (int32_t)mul_u32_shr16((uint32_t)a->pw, div_one_by(32768u + ((uint32_t)(s->sag * drive >> 8) >> 2)));
    a->cg = 19661;
    a->di = 9011;
    a->cab = bass ? 1 : 0;
}
/* H ticks doubled, at the level amp, half scale at most */
__attribute__((noinline)) static void emit(int32_t *out, const int32_t *t, State *s, fract32 amp)
{
    const int32_t g = amp >> 16;
    int32_t a = s->up;
    for (int i = 0; i < H; i++) {
        const int32_t c = shl_q31(t[i], 2) >> 1;
        *out++ = clampi(shl_q31(mul16((a + c) >> 16, g), 2), -0x3fffffff, 0x3fffffff);
        *out++ = clampi(shl_q31(mul16(c >> 15, g), 2), -0x3fffffff, 0x3fffffff);
        a = c;
    }
    s->up = a;
}

static inline void play(int32_t *out, uint32_t pitch, State *s, const Panel &panel)
{
    int32_t t[N];
    int32_t p1 = panel.k[1] >> 1, p2 = panel.k[2], vel = s->vel, k, loss, hard, len = panel.k[3];
    Style made = K_S[panel.pick(0, 9)];
    const Style *m = &made;
    made.buzz = (uint8_t)clampi(made.buzz + panel.k[4] * 3 / 4, 0, 230);
    made.scrape = (uint8_t)turned(made.scrape, panel.k[5]);
    made.mute = (uint8_t)clampi(made.mute + panel.k[6], 0, 240);
    uint32_t inc = pitch < 1600000u ? 1600000u : pitch > 0x10000000u ? 0x10000000u : pitch, per, turn, sh, rt, n;
    int16_t *l = s->line;
    const bool stop = false;
                                                           /* the place: the design's, to the neck, back to the bridge */
    p2 = p2 < 128 ? p2 * 106 >> 7 : 106 + ((p2 - 128) * 149 >> 7);
    len = 40 + (len * 176 >> 8);

    per = div_one_by(inc >> 6) << 3;                              /* the period in ticks, Q8: 2^40 / inc */
    for (sh = 0; per > (LEN - 4u - (N >> sh)) << 8; sh++) per >>= 1;
    turn = per;
    rt = sh > 2 ? 2 : sh;
    hard = clampi((m->hard * (102 + (vel * 45 >> 7)) >> 7) + (p1 * 85 >> 8), 0, 255);
    k = clampi((m->bright * (90 + (vel * 58 >> 7)) >> 7) + (hard * 13 >> 7) + (p1 * 85 >> 8), 0, 255);
    if (!s->strung) {                                             /* (a block of its own: the pluck is the dear one) */
        clear(l, sizeof(s->line));
            clear(&s->push, (uint32_t)(reinterpret_cast<uint8_t *>(&s->track_gain) - reinterpret_cast<uint8_t *>(&s->push)));
        s->seed = (uint32_t)s->amp ^ pitch * 31u ^ s->note * 7919u;
        n = (uint32_t)(61 + ((255 - hard) * 265 >> 8)) >> sh;         /* 1.4 to 7.4 ms, half a turn at most: past it a push .. */
        if (n > per >> 9) n = per >> 9;                               /* .. would undo itself */
        s->hs = div_one_by(n | 1u) << 1;
        n = 1u + ((per >> 8) * (uint32_t)(m->pos * (150 + p2) >> 8) >> 8);
        s->u1 = -(int32_t)mul_u32_shr16(s->hs, n << 12);
        s->strung = 1;
        s->gain = 32600;
        voicing(s, m, p1 + (panel.k[7] / 2 >> 1));
        return;
    }

    /* the loss: bright at the pluck, darker as it rings; what the loop holds back by itself comes off its length */
    s->dk += (32767 - s->dk) * 17 >> 10;                              /* (tau ~85 ms) */
    loss = 8192 + k * 94;
    loss -= mx(loss, mx(m->darken << 7, s->dk));
    if (stop) loss = loss * 13 >> 5;
    loss = slower(loss, sh);
    k = (32768 - loss) * (int32_t)(div_one_by((uint32_t)loss) >> 13) >> 10;   /* (a one-pole's (1 - k) / k) */
    k += K_AD[m->stiff][rt];
    per -= (uint32_t)clampi(k, 0, (int32_t)per / 2);
    per -= mul_u32_shr16(per, (uint32_t)(m->tens * s->env >> 8)); /* a little sharp while it swings wide */
    if (stop || (s->age & 7u) == 5u) {   /* (every eighth block, past the pluck's dear ones) the whole: e^(-6.9 turn / t60), longer on the low strings */
        uint32_t t60 = stop ? 1800u + (m->bass ? 2200u : 0u) : mul_u32_shr16(m->decay * 976u * (289u - m->mute) >> 8,
                                exp2_q16((len - 128) * 2048 + (45 - s->note) * 2184));
        t60 >>= sh;
        if (t60 < 500u) t60 = 500u;
        s->gain = 32767 - (int32_t)(mul_u32_shr16(turn * 883u, div_one_by(t60)) >> 15);
        if (s->gain < 12000) s->gain = 12000;
    }

    /* the force into the string where it is plucked, and back from the bridge; the string */
    n = N >> sh;
    clear(t, n * 4u);
    if (s->u1 != HAND)
        force(s, t, n, slower(2621 + hard * 90, sh), (18022 * m->scrape >> 8) * hard >> 8, 205 + vel * 3);
    {
        int32_t lim = m->buzz ? -3686 * (268 - (m->buzz * (77 + (vel * 178 >> 7)) >> 8)) : -0x40000000, e = s->lp;
        string(t, s, l, n, per, loss, s->gain, 1u + ((per >> 8) * (15u + ((255u - m->pickup) * 41u >> 8)) >> 8), K_AP[m->stiff][rt], lim);
        for (uint32_t i = 0; i < n; i += 4) e |= t[i] ^ (t[i] >> 31);
        e = clampi(e, 0, 0x3fffff) >> 13;                             /* (Q8, .05 of the pitch at most: m->tens in Q16 x 8) */
        if (s->age < 12u) s->env += e > s->env ? (e - s->env) >> 1 : 0;  /* (its height in the first 17 ms, then its fall) */
        else s->env -= (s->env + 127) >> 7;
        s->age++;
    }
    if (!sh) for (int i = 0; i < H; i++) t[i] = (t[2 * i] + t[2 * i + 1]) >> 1;
    else for (hard = s->last; n < H; n *= 2u) {                          /* (a quarter, an eighth: doubled by halves) */
        int32_t e = t[n - 1];
        for (int i = (int)n - 1; i >= 0; i--) {
            int32_t c = t[i];
            t[2 * i + 1] = c;
            t[2 * i] = ((i ? t[i - 1] : hard) + c) >> 1;
        }
        s->last = e;
    }

    if ((s->age & 7u) == 7u) voicing(s, m, p1 + (panel.k[7] / 2 >> 1));
    amp(t, s, &s->a);

    /* up to the rate, through the host's envelope and the gains */
    emit(out, t, s, m->lvl << 23);
}

}
}
