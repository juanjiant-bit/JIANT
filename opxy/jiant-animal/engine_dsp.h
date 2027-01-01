// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
// What JIANT's engines ask of the machine they run on, in plain 32-bit C++. By JIANT, 2026.
#pragma once
#include "tables.h"
#include <opxy/core/Types.hpp>
#include <opxy/hardware/AudioFormat.hpp>
#include <opxy/time/Transport.hpp>
#include <opxy/math/Exp.hpp>

namespace jiantanimal {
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

// Twenty-four animals, none of them a sample: a small body, and a call of syllables.
namespace jiantanimal {
namespace dsp {


/* a resonator, two poles and a zero at 0 Hz: a formant, a cricket's wing, a hollow tree. Its peak is the gain it was given */
typedef struct { int32_t y1, y2; } Res;
typedef struct { int16_t a, b; int32_t g; } ResC;
/* f a phase step, w its half width (1 - r, Q15: 233 for 100 Hz), gain Q15. 1 - cos t as 2 sin^2 (t / 2): exact down low */
static inline void res_set(ResC *c, uint32_t f, int32_t w, int32_t gain)
{
    int32_t r = 32768 - w, s;
    if (f > 0x74000000u) f = 0x74000000u;
    s = sin15(f >> 1);
    s = (s * s) >> 14;                                                /* (1 - cos, Q15 x 2 / 2) */
    if (s > 65535) s = 65535;
    r = r > 32767 ? 32767 : r;
    c->a = (int16_t)(r - (int32_t)(((uint32_t)r * (uint32_t)s + 16384u) >> 15));
    c->b = (int16_t)(-((r * r + 32768) >> 16));
    c->g = (int32_t)(((uint32_t)w * (uint32_t)gain) >> 15);
}
static inline fract32 res(Res *s, const ResC *c, fract32 x)
{
    fract32 y = mx2(s->y1, c->a, s->y2, c->b) * 2 + mx(x, c->g);
    s->y2 = s->y1;
    s->y1 = y;
    return y;
}
static inline uint32_t up_hz(int32_t hz, int32_t oct) { return mul_u32_shr16_sat((uint32_t)hz * 97391u, exp2_q16(oct)); }   /* (Q16 octaves) */


typedef struct State {
    uint32_t ph, ph2, syl;      /* the source's phase, the second one's, the place in the syllable */
    uint32_t seed;
    int32_t env, lp, dc;        /* the call's level at the last block's end, the tone pole */
    int32_t lx, wander;         /* the throat's chaos (Q16), the slow drift of the pitch */
    int32_t x1, x2;
    Res r1, r2;
    fract32 track_gain, amp;
    int32_t spd;                /* this syllable's own speed, Q8 */
    uint8_t cnt, sp, par, vel, on;
    uint8_t pad[2];
} State;

enum { WHISTLE, CLICK, BUZZ, THROAT };
enum { ARCH, SNAP, BARK, PASS, HOLD };
/* a body and a call: the source, its note, the hook each syllable starts from (semitones), the syllables a second x 4, how
 * many sound and how many don't, their shape; tone (WHISTLE the second harmonic, CLICK how long it rings, BUZZ how thin,
 * THROAT how open the mouth), low (CLICK semitones the clicks run under the ring, THROAT the mouth's size), rough, air */
typedef struct { uint8_t src, note; int8_t hook; uint8_t rate, on, off, shape, tone, low, rough, air, lev; } Animal;   /* lev x 1/32 */
static const Animal K_A[24] = {
    /* cricket      */ {CLICK, 110, 0, 104, 3, 9, SNAP, 235, 0, 6, 0, 32},
    /* tree cricket */ {CLICK, 106, 0, 180, 1, 0, SNAP, 240, 0, 8, 0, 32},
    /* katydid      */ {CLICK, 113, 0, 44, 3, 3, SNAP, 90, 57, 50, 0, 190},
    /* cicada       */ {CLICK, 107, 0, 5, 1, 0, HOLD, 190, 48, 26, 0, 96},
    /* tree frog    */ {CLICK, 98, 2, 200, 16, 14, SNAP, 150, 12, 12, 0, 110},
    /* toad         */ {CLICK, 91, 0, 116, 1, 0, SNAP, 225, 0, 6, 0, 32},
    /* bullfrog     */ {CLICK, 57, -3, 6, 3, 2, ARCH, 110, 14, 22, 0, 90},
    /* woodpecker   */ {CLICK, 83, 0, 80, 12, 8, BARK, 60, 60, 14, 0, 210},
    /* canary       */ {WHISTLE, 103, 9, 88, 14, 6, ARCH, 40, 0, 20, 0, 32},
    /* cardinal     */ {WHISTLE, 98, 15, 17, 8, 2, ARCH, 20, 0, 6, 0, 32},
    /* dove         */ {WHISTLE, 72, -4, 8, 3, 2, ARCH, 60, 0, 8, 20, 32},
    /* owl          */ {WHISTLE, 66, 2, 11, 3, 4, ARCH, 70, 0, 6, 26, 32},
    /* peeper       */ {WHISTLE, 101, -8, 14, 1, 1, ARCH, 10, 0, 4, 0, 32},
    /* bat          */ {WHISTLE, 110, 26, 120, 1, 2, BARK, 0, 0, 10, 0, 32},
    /* cmos bird    */ {BUZZ, 86, -14, 34, 5, 3, HOLD, 0, 0, 14, 0, 32},
    /* cmos monkey  */ {BUZZ, 79, 17, 26, 6, 2, HOLD, 60, 0, 30, 0, 32},
    /* cmos bug     */ {BUZZ, 91, -5, 96, 7, 5, SNAP, 0, 7, 40, 0, 32},
    /* mosquito     */ {BUZZ, 81, 3, 3, 1, 0, PASS, 40, 0, 50, 0, 32},
    /* bee          */ {BUZZ, 57, 2, 4, 1, 0, PASS, 200, 0, 40, 0, 32},
    /* dog          */ {THROAT, 62, -9, 17, 2, 4, BARK, 190, 128, 120, 50, 110},
    /* wolf         */ {THROAT, 69, -12, 2, 1, 0, HOLD, 90, 30, 16, 24, 130},
    /* lion         */ {THROAT, 43, 6, 3, 1, 1, ARCH, 200, 180, 210, 80, 110},
    /* cat's purr   */ {THROAT, 31, 0, 6, 1, 0, PASS, 30, 90, 110, 90, 127},
    /* whale        */ {WHISTLE, 58, -14, 2, 1, 0, ARCH, 150, 0, 26, 30, 32}};

static inline void strike(State *s, int note, uint8_t velocity)
{
    fract32 g = s->track_gain;
    uint32_t seed = s->seed * 1664525u + 1013904223u;
    clear(s, sizeof(State));
    s->track_gain = g;
    s->seed = seed;
    s->amp = mul_q31(velocity_q31(velocity), g);
    s->vel = velocity;
    s->lx = 0x9000;
    s->spd = 256;
}

static inline uint32_t up(uint32_t inc, int32_t cents16) { return mul_u32_shr16_sat(inc, exp2_q16(cents16)); }   /* (Q16 octaves) */
static inline int32_t rnd(State *s) { return (int32_t)(s->seed = s->seed * 1664525u + 1013904223u) >> 16; }              /* +-32768 */
/* where the call's level is at u, Q15, in its syllable */
static inline int32_t shape_of(int32_t shape, int32_t u, int32_t vel)
{
    int32_t v = 32767 - u, x;
    if (shape == HOLD) return u < 1500 ? u * 21 : 32767;
    if (shape == ARCH) { x = (u * v) >> 13; return x > 32767 ? 32767 : x; }                                       /* the breath in and out */
    if (shape == SNAP) return u < 4000 ? u * 8 : u > 24000 ? 0 : (24000 - u) * 13 >> 3;                        /* a wing's stroke, a gap */
    if (shape == BARK) { x = u < 1200 ? u * 27 : (v * v) >> 15; return u > 22000 + vel * 60 ? 0 : x; }
    x = (u - 16384) * 5 >> 1;                                                                                  /* PASS: a fly-by */
    x = (int32_t)(1073741824u / (32768u + (uint32_t)((x >> 1) * (x >> 1) >> 12))) - 3300;
    return x < 0 ? 0 : x + (x >> 4);
}

static inline void play(int32_t *out, uint32_t pitch, State *s, const Panel &panel)
{
    int32_t b[N];
    Animal made = K_A[panel.pick(0, 24)];
    const Animal *a = &made;
    made.tone = (uint8_t)turned(made.tone, panel.k[5]);
    made.air = (uint8_t)clampi(made.air + panel.k[6] / 2, 0, 200);
    int32_t size = 128 - panel.k[1], mood = panel.k[2], rough = turned(a->rough, panel.k[4]) + (mood * 5 >> 3), u, e0 = s->env, e1, de, oct, k;
    uint32_t inc, own, rate, ph = s->ph, was = s->syl;
    if (rough > 255) rough = 255;

    /* the call: the place in the syllable, whether this one sounds, how fast it goes */
    rate = (uint32_t)a->rate * 97391u * (N / 4);                      /* a block's part of it (Q32) */
    rate = up(rate >> 4, size * -160 + mood * 150 + (panel.k[3] - 128) * 900) << 4;
    rate = (rate >> 8) * (uint32_t)s->spd;
    if (s->on) s->syl += rate;
    if (s->syl < was || !s->on) {                                     /* the next one */
        if (s->on) s->cnt++;
        if (s->cnt >= a->on + a->off) s->cnt = 0;
        s->spd = 256 + (rnd(s) * rough >> 16);
        s->on = 1;
    }
    u = (int32_t)(s->syl >> 17);
    e1 = s->cnt < a->on ? shape_of(a->shape, u, s->vel) : 0;
    if (a->rate < 4 && a->shape == HOLD && s->cnt == 0 && s->syl >= rate && u > 30000) s->syl = 30000u << 17;   /* (a howl holds) */
    de = (e1 - e0) * 512;

    /* the pitch: the body's, the size, the hook running out, a drift; the hand's strength pushes it */
    s->wander += ((rnd(s) * rough >> 6) - s->wander) >> 6;            /* (Q16 octaves x 2) */
    k = 32767 - u;
    k = mul16(k, k) >> 16;
    k = mul16(k, k) >> 16;                                        /* (1 - u)^4 */
    if (a->shape == PASS) k = sin15(((uint32_t)u << 16) + 0x40000000u);       /* a fly-by: over, then under */
    oct = size * 1024 + ((a->hook * k * 5461) >> 15) + (s->wander >> 2) + (s->vel - 100) * 24;
    if (a->src == THROAT) oct = size * 700 + ((a->hook * k * 5461) >> 15) + (s->wander >> 2);
    inc = up(note_inc(a->note), oct);
    own = inc;                                                        /* (the clicks keep their own pace whatever the key) */
    inc = mul_u32_shr16_sat(inc, pitch * 5u / 1944u);          /* (the bend) */
    if (inc > 0x30000000u) inc = 0x30000000u;

    if (a->lev > 32) { e0 = e0 * a->lev >> 7; de = (e1 * a->lev >> 7) - e0; de *= 512; }
    e0 <<= 15;
    switch (a->src) {
    case WHISTLE: {                                                   /* a syrinx: a sine, its octave, the breath's noise */
        int32_t h = a->tone * 60 + rough * 30, air = a->air * 40 + (mood > 128 ? (mood - 128) * 40 : 0), lp = s->lp;
        uint32_t seed = s->seed, fm = (inc >> 8) * (uint32_t)(mood > 170 ? (mood - 170) * 2 : 0), ph2 = s->ph2;   /* wild: two voices in one throat */
        for (int i = 0; i < N; i += 4) {
            uint32_t ic = inc;
            int32_t n;
            seed = seed * 1664525u + 1013904223u;
            n = mul16((int32_t)seed >> 16, air) >> 17;
            if (fm) { ic += (uint32_t)((sin15(ph2) >> 8) * (int32_t)(fm >> 7)); ph2 += inc + (inc >> 2); }
            for (int m = 0; m < 4; m++) {
                int32_t x = sin15(ph), y = (mul16(x, x) >> 16) - 16384;   /* (its square: the octave) */
                lp += (n - lp) >> 2;
                x = (x * 3 >> 2) + (mul16(y, h) >> 16) + lp;
                ph += ic;
                b[i + m] = mul16(clampi(x, -32767, 32767), e0 >> 15) >> 1;
                e0 += de;
            }
        }
        s->seed = seed; s->ph2 = ph2; s->lp = lp;
        break;
    }
    case CLICK: {                                                     /* teeth, ribs, a beak: clicks into something that rings */
        ResC c;
        int32_t w = (270 - a->tone) * (270 - a->tone) >> 5, x1 = s->x1, x2 = s->x2, g, jit = rough * 40;
        uint32_t ci = a->low ? up(own, -(a->low * 5461)) : inc, seed = s->seed;
        w = w * (int32_t)(mul_u32_shr16(inc, 700) >> 16) >> 5;    /* (the same number of rings, high or low) */
        w = clampi(w, 12, 9000);
        res_set(&c, inc, w, 32767);
        /* the click's height: a train at the ring's own pitch adds up, one alone rings once */
        g = a->low ? 0x3fffffff : 0x0fffffff;
        c.g = a->low ? 1500 + w * 2 : w * 8;
        if (c.g > 32767) c.g = 32767;
        if (a->low) ci = (ci >> 8) * (uint32_t)(256 + ((int32_t)(rnd(s) * jit) >> 24)), seed = s->seed;
        for (int i = 0; i < N; i++) {
            int32_t x = 0, y;
            ph += ci;
            if (ph < ci) x = g;
            else if (!a->low) x = (sin15(ph) << 13);
            y = res(&s->r1, &c, x - x2);
            x2 = x1; x1 = x;
            b[i] = mx(shl_q31(y, 1), e0 >> 15) >> 1;
            e0 += de;
        }
        s->x1 = x1; s->x2 = x2; s->seed = seed;
        break;
    }
    case BUZZ: {                                                      /* a wing, or the bird machine's square: a pulse, thinner, brighter */
        uint32_t rc = saw_recip(inc), pw = 0x80000000u - (uint32_t)a->tone * 7500000u, i2 = inc - (inc >> 5) * (uint32_t)a->low, ph2 = s->ph2;
        int32_t lp = s->lp, dc = s->dc, lk = 6000 + a->tone * 40 + (e1 >> 2), ring = (mood > 150 || a->low) ? 1 : 0;
        for (int i = 0; i < N; i++) {
            int32_t x = (saw(ph, inc, rc) >> 17) - (saw(ph + pw, inc, rc) >> 17);
            if (ring) { if ((int32_t)ph2 < 0) x = -x; ph2 += i2; }    /* a second machine, pulling */
            ph += inc;
            lp += mul16(x - lp, lk) >> 16;
            dc += (lp - (dc >> 8));
            b[i] = mul16(clampi((lp - (dc >> 8)) * 2, -32767, 32767), e0 >> 15) >> 2;                  /* (a square is loud) */
            e0 += de;
        }
        s->ph2 = ph2; s->lp = lp; s->dc = dc;
        break;
    }
    default: {                                                        /* a throat: pulses that double and break, two formants, breath */
        ResC c1, c2;
        int32_t open = a->tone * (e1 >> 7) >> 8, big = size * 500 - (a->low - 128) * 400, x1 = s->x1, x2 = s->x2, lp = s->lp;
        int32_t alt = rough > 90 ? 90 : rough, cha = rough > 100 ? rough - 100 : 0, air = a->air * 50, tk = 5000 + a->tone * 60, h = 32767;
        uint32_t ic = inc, rc, seed = s->seed;
        res_set(&c1, up(97391u * 320u, big + open * 280), 420 + a->air, 32767);
        res_set(&c2, up(97391u * 820u, big + open * 200), 620, 26000);
        /* this block's cycle: the long ones and the short ones, then no two alike */
        if (s->par) { ic -= (inc >> 9) * (uint32_t)alt >> 2; h = 32767 - alt * 180; }
        if (cha) ic += (uint32_t)((int32_t)(inc >> 16) * ((s->lx - 32768) * cha >> 8));
        rc = saw_recip(ic);
        for (int i = 0; i < N; i++) {
            int32_t x, y;
            x = mul16(saw(ph, ic, rc) >> 16, h) >> 16;
            seed = seed * 1664525u + 1013904223u;
            x += mul16((int32_t)seed >> 16, air) >> 16;
            lp += mul16(x - lp, tk) >> 16;
            ph += ic;
            if (ph < ic) {
                s->par ^= 1u;
                s->lx = (int32_t)((((uint32_t)s->lx * (65536u - (uint32_t)s->lx)) >> 16) * 255u >> 6) & 0xffff;
                if (s->lx < 64) s->lx = 0x9000;
            }
            x = lp << 14;
            y = res(&s->r1, &c1, x - x2) + res(&s->r2, &c2, x - x2);
            x2 = x1; x1 = x;
            b[i] = mx(shl_q31(y, 1), e0 >> 15) >> 1;
            e0 += de;
        }
        s->x1 = x1; s->x2 = x2; s->lp = lp; s->seed = seed;
        break;
    }
    }
    s->env = e1;
    s->ph = ph;
    k = a->lev > 32 ? 3 : 1;                                          /* (each as loud as the rest, bent round where it is a peak) */
    if (k == 1) for (int i = 0; i < N; i++) b[i] += b[i] >> 2;
    else for (int i = 0; i < N; i++) {
        int32_t x = shl_q31(b[i], k) >> 16;
        b[i] = mul16(x, 30720 - (mul16(mul16(x, x) >> 16, 10240) >> 16));
    }
    leave(out, b, (((shl_q31(s->amp, 1)) >> 8) * 9 >> 4) << 8, panel.k[7]);
}

}
}
