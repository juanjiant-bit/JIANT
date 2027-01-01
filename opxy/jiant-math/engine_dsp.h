// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
// What JIANT's engines ask of the machine they run on, in plain 32-bit C++. By JIANT, 2026.
#pragma once
#include "tables.h"
#include <opxy/core/Types.hpp>
#include <opxy/hardware/AudioFormat.hpp>
#include <opxy/time/Transport.hpp>
#include <opxy/math/Exp.hpp>

namespace jiantmath {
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

// Formulas of smooth functions of the time: the note in tune, the song's clock in the slow half of each.
namespace jiantmath {
namespace dsp {



typedef struct State {
    uint32_t ph, pm, slow, n0;  /* the phases; the song's time, 2048 a step, Q8; the formula's step the note began on */
    int32_t y0, y1, ix, am;     /* the outer wave's last, for the feedback, and the inner's; the depth and the level, as they were */
    fract32 track_gain, amp;
    uint8_t seen, note;
    uint8_t pad[2];
} State;

/* the arpeggios, semitones; the last a melody out of the old bytebeats: n & n >> 1 over a scale */
static const int8_t K_ARP[8][8] = {{0, 0, 0, 0, 0, 0, 0, 0},       {0, 12, 0, 12, 24, 12, 0, 12},  {0, 7, 12, 19, 12, 7, 0, -5}, {0, 3, 7, 10, 12, 10, 7, 3},
                                   {0, 4, 7, 11, 14, 11, 7, 4},    {0, 5, 7, 12, 17, 12, 7, 5},    {0, 3, 5, 7, 10, 12, 15, 10}, {0, 2, 3, 7, 10, 12, 14, 19}};
/* the RATIO knob, x 256 */
static constexpr uint16_t K_INNER[9] = {64, 128, 171, 192, 256, 341, 384, 512, 768};
enum { S_TIDE, S_FALL, S_RISE, S_DICE };
/* a formula: its arpeggio, the inner wave's ratio (x 16), its depth and how far the slow half moves it, the slow half's
 * shape, how much of the two multiplied, the fold after, how much each step fades */
typedef struct { uint8_t arp, ratio, base, move, shape, ring, fold, gate; } Formula;
static const Formula K_F[16] = {
    /* TIDE    */ {0, 16, 20, 110, S_TIDE, 0, 0, 0},
    /* BREATH  */ {0, 32, 10, 90, S_TIDE, 0, 90, 60},
    /* DRIFT   */ {0, 24, 30, 70, S_TIDE, 150, 0, 0},
    /* GLASS   */ {0, 56, 8, 50, S_TIDE, 60, 0, 0},
    /* OCTAVES */ {1, 16, 40, 60, S_FALL, 0, 0, 120},
    /* FIFTHS  */ {2, 32, 20, 70, S_FALL, 0, 0, 120},
    /* MINOR   */ {3, 16, 30, 90, S_FALL, 0, 0, 170},
    /* MAJOR   */ {4, 48, 14, 60, S_FALL, 0, 0, 170},
    /* SUS     */ {5, 16, 20, 80, S_RISE, 0, 60, 100},
    /* PENTA   */ {6, 64, 10, 60, S_FALL, 40, 0, 200},
    /* MELODY  */ {7, 32, 20, 80, S_FALL, 0, 0, 150},
    /* BELLS   */ {6, 57, 30, 110, S_FALL, 90, 0, 220},
    /* PULSE   */ {0, 16, 50, 100, S_FALL, 0, 50, 235},
    /* RISE    */ {0, 24, 10, 170, S_RISE, 0, 0, 90},
    /* DICE    */ {0, 32, 10, 200, S_DICE, 0, 40, 60},
    /* STORM   */ {7, 23, 60, 150, S_DICE, 120, 60, 110}};
/* a step of a formula in twelfths of the song's: two bars .. a 1/64 */
static const uint16_t K_RATE[16] = {384, 192, 144, 96, 72, 48, 36, 24, 18, 16, 12, 9, 8, 6, 4, 3};

static inline void strike(State *s, int note, uint8_t velocity)
{
    s->amp = mul_q31(velocity_q31(velocity), s->track_gain);
    s->ph = s->pm = 0;
    s->y0 = s->y1 = 0;
    s->seen = 0;
    s->note = (uint8_t)note;
}

/* the formula's two waves: the inner one every second sample, with its feedback; the outer one bent by it; their product */
static inline void loop(int32_t *b, uint32_t *php, uint32_t *pmp, uint32_t inc, uint32_t im, int32_t ix, int32_t dix, int32_t fb, int32_t ring, State *s)
{
    uint32_t ph = *php, pm = *pmp;
    int32_t y = s->y0, m0 = s->y1;
    im *= 2u; dix *= 2;
    fb = fb > 32767 ? 32767 : fb;
    for (int i = 0; i < N; i += 2) {
        int32_t m = sin15(pm + (uint32_t)mul16(y, fb)), h = (m0 + m) >> 1, x, z;
        x = sin15(ph + ((uint32_t)mul16(h, ix >> 15) << 1));
        ph += inc;
        z = sin15(ph + ((uint32_t)mul16(m, ix >> 15) << 1));
        ph += inc;
        if (ring) {
            x += mul16(((mul16(h, x) >> 16) - x) >> 1, ring) >> 15;
            z += mul16(((mul16(m, z) >> 16) - z) >> 1, ring) >> 15;
        }
        y = (x + z) >> 1;
        m0 = m;
        b[i] = x; b[i + 1] = z;
        pm += im;
        ix += dix;
    }
    *php = ph; *pmp = pm; s->y0 = y; s->y1 = m0;
}
__attribute__((noinline)) inline void voice(int32_t *b, uint32_t *ph, uint32_t *pm, uint32_t inc, uint32_t im, int32_t ix, int32_t dix, int32_t fb,
                                            int32_t ring, State *s)
{
    if (ring) loop(b, ph, pm, inc, im, ix, dix, fb, ring, s);
    else loop(b, ph, pm, inc, im, ix, dix, fb, 0, s);
}

static inline void play(int32_t *out, uint32_t pitch, State *s, const Panel &panel)
{
    int32_t b[N];
    uint32_t inc = pitch > 0x3fffffffu ? 0x3fffffffu : pitch, im, sl = s->slow, now, n, u, ph = s->ph, pm = s->pm;
    Formula made = K_F[panel.pick(0, 16)];
    const Formula *f = &made;
    made.gate = (uint8_t)turned(made.gate, panel.k[3], 250);
    made.fold = (uint8_t)clampi(made.fold + panel.k[5] * 5 / 8, 0, 255);
    made.ring = (uint8_t)clampi(made.ring + panel.k[6], 0, 255);
    made.ratio = (uint8_t)clampi(made.ratio * K_INNER[panel.k[4] * 9 >> 8] >> 8, 2, 200);
    int32_t p1 = panel.k[1], v, ix, am, dix, dam, fb, oct, ring = f->ring * 128,
            bpm = clampi(panel.bpm, 40, 200);

    /* the song's time, 2048 a step: followed smoothly between the sequencer's ticks, free when stopped */
    if (panel.playing > 0) {
        now = ((uint32_t)(panel.step & 255) * 2048u
               + (uint32_t)(panel.tick & 31) * 85u) << 8;
        if (!s->seen || now - sl + (300u << 8) > (600u << 8)) sl = now;
    } else if (!s->seen) sl = 0;
    /* where the formula is: its step n since the note, and the place in it, 0 .. 2047 */
    n = (sl >> 8) * 12u / K_RATE[panel.pick(2, 16)];
    u = n & 2047u;
    n >>= 11;
    if (!s->seen || n < s->n0) s->n0 = n;
    s->slow = sl + ((uint32_t)bpm * 1622u >> 7) * (N / 2);
    n -= s->n0;

    if (f->shape == S_TIDE) v = (32767 - sin15(((n << 11 | u) << 19) + 0x40000000u)) >> 1;   /* (four steps there and back) */
    else if (f->shape == S_FALL) v = (int32_t)((2047u - u) * (2047u - u) >> 7);
    else if (f->shape == S_RISE) v = (int32_t)(u << 4);
    else v = (int32_t)((n * 40503u + 9973u) * 7u >> 2 & 32767u);
    {   /* the note, by the arpeggio */
        uint32_t a = f->arp == 7u ? (n ^ n >> 2) & (n >> 1 | 5u) : n;
        inc = mul_u32_shr16_sat(inc, exp2_q16(K_ARP[f->arp][a & 7u] * 5461));
        if (inc > 0x3fffffffu) inc = 0x3fffffffu;
    }
    oct = 6 - norm32((int32_t)(inc | 1u));                        /* over C5 the depth halves with each octave */
    if (oct < 0) oct = 0;
    im = (inc >> 4) * f->ratio;
    if ((inc >> 4) > 0x07ffffffu / f->ratio * 4u) im = inc;
    ix = (f->base + (f->move * v >> 15)) * (90 + p1) >> 1 >> oct;     /* Q15 of a turn */
    if (ix > 32000) ix = 32000;
    am = 32767 - (f->gate * (32767 - (int32_t)((2047u - u) * (2047u - u) >> 7)) >> 8);
    fb = p1 < 100 ? 0 : ((p1 - 100) * 90) >> oct;
    if (!s->seen) s->ix = ix, s->am = am;
    s->seen = 1;
    dix = (ix - s->ix) * 512; dam = (am - s->am) * 512;               /* (over the block, Q15 more) */
    ix = s->ix << 15; am = s->am << 15;
    voice(b, &ph, &pm, inc, im, ix, dix, fb, ring, s);
    ix += dix * N;
    if (f->fold) {
        uint32_t k = (uint32_t)(f->fold * (60 + p1 / 2)) << 2;
        for (int i = 0; i < N; i++) {
            b[i] = mul16(sin15((uint32_t)b[i] * k), am >> 15) >> 1;
            am += dam;
        }
    } else
        for (int i = 0; i < N; i++) {
            b[i] = mul16(b[i], am >> 15) >> 1;                    /* Q15 x Q15, half of full scale */
            am += dam;
        }
    s->ix = ix >> 15; s->am = am >> 15;
    s->ph = ph; s->pm = pm;
    leave(out, b, s->amp + (s->amp >> 1), panel.k[7]);
}

}
}
