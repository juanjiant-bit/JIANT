// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
// What JIANT's engines ask of the machine they run on, in plain 32-bit C++. By JIANT, 2026.
#pragma once
#include "tables.h"
#include <opxy/core/Types.hpp>
#include <opxy/hardware/AudioFormat.hpp>
#include <opxy/time/Transport.hpp>
#include <opxy/math/Exp.hpp>

namespace jiantfm6 {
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

// Six operators in three pairs, each a modulator with its own fall on a carrier with its own.
namespace jiantfm6 {
namespace dsp {



/* a pair: the carrier's and the modulator's ratio (x 16), the depth, the level, how fast each falls (0: stays), where
 * the modulator falls to; det: the carrier's cents x 2 */
typedef struct { uint8_t cr, mr, idx, lvl, md, ms, cd; int8_t det; } Pair;
typedef struct { Pair p[3]; uint8_t fb; } Inst;
static const Inst K_I[16] = {
    /* E PIANO */ {{{16, 16, 60, 150, 40, 60, 0, 3}, {16, 224, 34, 70, 110, 0, 90, -3}, {16, 16, 30, 60, 60, 20, 0, -6}}, 0},
    /* BELL    */ {{{16, 56, 120, 130, 40, 60, 50, 0}, {16, 56, 100, 90, 30, 40, 30, 7}, {32, 45, 90, 60, 90, 0, 90, 0}}, 0},
    /* MARIMBA */ {{{16, 64, 50, 190, 170, 0, 110, 0}, {64, 16, 20, 60, 180, 0, 160, 0}, {16, 160, 40, 40, 220, 0, 200, 0}}, 0},
    /* GLASS   */ {{{16, 48, 40, 110, 30, 40, 0, 4}, {32, 112, 50, 80, 60, 20, 20, -4}, {80, 16, 30, 50, 90, 0, 60, 2}}, 0},
    /* BASS    */ {{{16, 16, 130, 170, 110, 40, 0, 0}, {8, 16, 40, 90, 60, 20, 0, 0}, {16, 48, 60, 30, 190, 0, 150, 0}}, 30},
    /* SLAP    */ {{{16, 16, 190, 150, 140, 30, 0, 0}, {16, 80, 110, 70, 190, 0, 120, 0}, {8, 8, 40, 100, 90, 30, 0, 0}}, 40},
    /* BRASS   */ {{{16, 16, 130, 110, 0, 255, 0, 4}, {16, 16, 100, 110, 0, 255, 0, -4}, {32, 16, 60, 50, 0, 255, 0, 0}}, 60},
    /* STRINGS */ {{{16, 32, 70, 100, 0, 255, 0, 12}, {16, 32, 70, 100, 0, 255, 0, -12}, {32, 16, 50, 60, 0, 255, 0, 5}}, 80},
    /* ORGAN   */ {{{8, 16, 0, 110, 0, 255, 0, 0}, {16, 32, 0, 110, 0, 255, 0, 0}, {48, 64, 20, 80, 200, 0, 0, 0}}, 0},
    /* CLAV    */ {{{16, 48, 130, 130, 90, 60, 60, 0}, {16, 128, 80, 90, 150, 20, 70, 0}, {32, 16, 90, 50, 120, 0, 90, 0}}, 50},
    /* HARP    */ {{{16, 32, 60, 170, 120, 10, 70, 2}, {32, 48, 40, 70, 150, 0, 100, -2}, {16, 96, 40, 40, 200, 0, 160, 0}}, 0},
    /* CHOIR   */ {{{16, 16, 20, 90, 0, 255, 0, 8}, {64, 16, 60, 70, 0, 255, 0, -5}, {96, 16, 50, 40, 0, 255, 0, 6}}, 0},
    /* KOTO    */ {{{16, 48, 110, 150, 150, 20, 80, 0}, {16, 80, 90, 80, 120, 20, 90, 6}, {48, 16, 50, 50, 180, 0, 130, 0}}, 20},
    /* METAL   */ {{{16, 23, 150, 110, 30, 120, 20, 0}, {37, 51, 130, 80, 40, 90, 40, 0}, {59, 29, 110, 70, 60, 60, 60, 0}}, 40},
    /* GROWL   */ {{{16, 8, 160, 150, 20, 160, 0, 0}, {16, 16, 120, 90, 40, 120, 0, 6}, {8, 24, 90, 70, 30, 100, 0, 0}}, 70},
    /* VOID    */ {{{16, 17, 110, 100, 10, 160, 0, 9}, {24, 33, 90, 90, 12, 140, 0, -9}, {32, 65, 70, 60, 14, 120, 0, 4}}, 0}};

/* the RATIO knob: the modulators against their own ratio, Q12 */
static constexpr uint16_t K_OTHER[9] = {1024, 2048, 2731, 3072, 4096, 5461, 6144, 8192, 12288};

typedef struct State {
    uint32_t pc[3], pm[3];
    int32_t fb;
    uint32_t lfo;
    fract32 em[3], ec[3];       /* the pairs' envelopes, from 1 down */
    fract32 track_gain, amp;
    uint8_t vel;
    uint8_t note;
    uint8_t pad[2];
} State;

static inline void strike(State *s, int note, uint8_t velocity)
{
    s->amp = mul_q31(velocity_q31(velocity), s->track_gain);
    s->vel = velocity;
    s->fb = 0;
    s->pc[0] = s->pc[1] = s->pc[2] = s->pm[0] = s->pm[1] = s->pm[2] = 0;
    s->em[0] = s->em[1] = s->em[2] = s->ec[0] = s->ec[1] = s->ec[2] = kOne;
    s->note = (uint8_t)note;
}

/* a block of an envelope that falls at rate r (0: stays; 255: gone in ~20 ms) */
static inline fract32 fall(fract32 e, uint32_t r)
{
    if (!r) return e;
    return e - mul_q31(e, (fract32)(exp2_q16(((int32_t)r - 255) * 2340) << 13));
}

/* a rate under the DECAY knob: as made in the middle and up, quicker below */
static inline uint32_t faster(uint32_t r, int32_t span) { return !r || span >= 128 ? r : (uint32_t)clampi((int32_t)r + ((128 - span) * 3 >> 2), 1, 254); }
/* one pair into b (add: over what is there); fb: the modulator into itself, Q15 of a quarter turn */
__attribute__((noinline)) inline void pair(int32_t *b, uint32_t *pcp, uint32_t *pmp, uint32_t ic, uint32_t im, int32_t idx,
                                           int32_t lvl, int32_t f, int32_t *fbp)
{
    uint32_t pc = *pcp, pm = *pmp;
    int32_t m = *fbp;
    
#define SN(p) sine_at(p)
    if (fbp[0] || f) {
        for (int i = 0; i < N; i++) {
            m = (m + SN(pm + ((uint32_t)(m * f) << 1))) >> 1;
            b[i] = mul16(SN(pc + ((uint32_t)(m * idx) << 2)), lvl);
            pc += ic; pm += im;
        }
        *fbp = m;
    } else {
        for (int i = 0; i < N; i++) {
            b[i] += mul16(SN(pc + ((uint32_t)(SN(pm) * idx) << 2)), lvl);
            pc += ic; pm += im;
        }
    }
#undef SN
    *pcp = pc; *pmp = pm;
}

static inline void play(int32_t *out, uint32_t pitch, State *s, const Panel &panel)
{
    int32_t b[N], none = 0;
    uint32_t inc = pitch > 0x3fffffffu ? 0x3fffffffu : pitch;
    const uint32_t which = (uint32_t)panel.pick(0, 16);
    const Inst *in = &K_I[which];
    const int32_t span = panel.k[2], other = panel.k[3] * 9 >> 8, swing = panel.k[5], wide = panel.k[6];
    int32_t p1 = panel.k[1], br, fb = clampi(in->fb + panel.k[4], 0, 215) * 60, S = span > 128 ? (span - 128) * 2 : 0, mv, oct = 6 - norm32((int32_t)(inc | 1u));
    br = 200 + p1 + (p1 * p1 >> 7);                                   /* 0.8 .. 1.8 at the middle .. 3.8, Q8 */
    s->lfo += 64u * (30000u + 9000u * which);                     /* 0.3 to 1.6 Hz */
    mv = sin15(s->lfo) * swing >> 8;
    br = br * (s->vel + 40) >> 7;
    if (oct > 0) br >>= oct >> 1;                                     /* from C5, a half every two octaves */
    if (oct > 0 && oct & 1) br = br * 181 >> 8;
    for (int i = 0; i < N; i++) b[i] = 0;
    for (int k = 0; k < 3; k++) {
        const Pair *p = &in->p[k];
        uint32_t ic = (inc >> 4) * p->cr, im = (inc >> 4) * p->mr;
        int32_t e, x, l;
        if (other != 4) im = mul_u32_shr16_sat(im, (uint32_t)K_OTHER[other] << 4);
        ic += (uint32_t)((int32_t)(ic >> 12) * (p->det * wide >> 6));
        if (ic >> 31 || (inc >> 4) > 0x07ffffffu / 8u) ic = inc;
        s->em[k] = fall(s->em[k], faster(p->md, span));
        s->ec[k] = fall(s->ec[k], faster((uint32_t)(p->cd * (255 - S)) >> 8, span));   /* (SUSTAIN holds the pair: at the top it stays) */
        e = p->ms + ((255 - p->ms) * S >> 10);
        e += (int32_t)(((s->em[k] >> 16) * (255 - e)) >> 15);          /* the modulator's fall, to its floor */
        e += e * (k & 1 ? -mv : mv) >> 16;                            /* (moving: the pairs trade places) */
        x = (((p->idx * e) >> 4) * br) >> 5;                          /* Q15 of a turn */
        if (x > 32000) x = 32000;
        if (im > 0x60000000u) x = 0;                                  /* a modulator out of the band: none */
        l = p->lvl * (s->ec[k] >> 16) >> 9;                           /* a voice's quarter shared by three */
        pair(b, &s->pc[k], &s->pm[k], ic, im, x, l + (l >> 1), k ? 0 : fb, k ? &none : &s->fb);
    }
    leave(out, b, s->amp, panel.k[7]);
}

}
}
