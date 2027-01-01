// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
// What JIANT's engines ask of the machine they run on, in plain 32-bit C++. By JIANT, 2026.
#pragma once
#include "tables.h"
#include <opxy/core/Types.hpp>
#include <opxy/hardware/AudioFormat.hpp>
#include <opxy/time/Transport.hpp>
#include <opxy/math/Exp.hpp>

namespace jiantmutant {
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

// A dense wave through a mouth that says two vowels in time, over a clean sub.
namespace jiantmutant {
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
    uint32_t ph, ph2, half, beat;       /* the wave, its twin, the half phase; the note's time, Q24 of a beat */
    int32_t x1, x2, l1, l2, dc;
    Res r[3];
    int32_t ev[3];                      /* the bands' levels */
    int32_t gate, mo, held;
    int32_t gq[3];                      /* the bands' gains at the last block's end */
    fract32 track_gain, amp;
    uint8_t note, seen;
} State;

enum { WUB, SAW, GROWL, SQUARE, FM3, UNDER };
enum { STEADY, E3, E5, OFFBEAT, WOW, YOYO, STUTTER, RISE };
enum { EE, EH, AH, OH, OO, IH, UH, AE, ER, LP, NOTCH };
/* the vowels, Hz, and how loud each formant */
static const struct { uint16_t f[3]; uint8_t g[3]; } K_V[9] = {
    {{300, 2250, 3050}, {131, 193, 86}}, {{500, 1850, 2750}, {131, 186, 88}}, {{730, 1330, 2550}, {131, 174, 96}},
    {{540, 980, 2400}, {131, 195, 86}},  {{340, 850, 2250}, {131, 172, 72}},  {{400, 1920, 2560}, {131, 191, 88}},
    {{640, 1190, 2390}, {131, 177, 80}}, {{660, 1720, 2410}, {131, 186, 92}}, {{490, 1350, 1690}, {131, 198, 100}}};
/* a mutant: wave, how bent, drive (0 .. 127), the gesture, the mouth shut and open, the sub, the crush */
typedef struct { uint8_t wave, bend, drive, pat, shut, open, sub, crush; } Mutant;
static const Mutant K_M[16] = {
    /* yoy     */ {SAW, 70, 88, STEADY, EE, OH, 90, 0},
    /* wub     */ {WUB, 100, 90, STEADY, OO, AH, 110, 0},
    /* growl   */ {GROWL, 90, 100, STEADY, OO, OH, 90, 0},
    /* riddim  */ {SQUARE, 40, 90, OFFBEAT, EE, AH, 80, 0},
    /* metal   */ {SAW, 110, 80, STEADY, EH, OH, 70, 40},
    /* crush   */ {GROWL, 60, 120, E3, AH, EE, 90, 120},
    /* oi boi  */ {GROWL, 50, 60, E5, OH, EE, 100, 0},
    /* squelch */ {SAW, 90, 80, OFFBEAT, EH, AH, 80, 0},
    /* wow     */ {WUB, 80, 60, WOW, OO, OH, 110, 0},
    /* yoyo    */ {SAW, 70, 70, YOYO, EE, OH, 90, 0},
    /* stutter */ {GROWL, 80, 95, STUTTER, EE, AH, 80, 30},
    /* drop    */ {UNDER, 80, 85, STEADY, OO, AH, 60, 0},
    /* bell    */ {FM3, 60, 60, STEADY, IH, AH, 100, 0},
    /* rise    */ {SAW, 90, 80, RISE, EE, ER, 90, 0},
    /* lp      */ {SAW, 60, 80, STEADY, LP, LP, 110, 0},
    /* neuro   */ {GROWL, 100, 105, STEADY, NOTCH, NOTCH, 90, 20}};
static const uint16_t K_PAT[4] = {0xffff, 0x4949, 0x1249, 0x4444};
/* the gesture's steps a beat, Q2: a bar, 1/2, 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32 */
static const uint8_t K_SPD[8] = {1, 2, 4, 8, 12, 16, 24, 32};

static inline void strike(State *s, int note, uint8_t velocity)
{
    fract32 g = s->track_gain;
    clear(s, sizeof(State));
    s->track_gain = g;
    s->amp = mul_q31(velocity_q31(velocity), g);
    s->note = (uint8_t)note;
}

/* log2, Q16 */
static inline int32_t log2q(int32_t x)
{
    int n;
    uint32_t f;
    if (x < 256) x = 256;
    n = norm32(x);
    f = ((uint32_t)x << n) >> 14 & 0xffffu;                           /* (the top bit out: 0 .. 1) */
    return ((30 - n) << 16) + (int32_t)f + (int32_t)((f * (65535u - f) >> 16) * 11u >> 5);
}
/* the gesture at the note's beat q: how open the mouth (Q15); *gate how loud the chop leaves it (Q15) */
static inline int32_t gesture(uint32_t q, uint32_t spd, uint32_t pat, int32_t *gate)
{
    uint32_t pos = (q >> 10) * spd, step = pos >> 16, f = pos & 0xffffu, c;      /* (q Q24 of a beat, spd Q2: the step, Q16) */
    uint32_t on = pat < WOW ? K_PAT[pat] >> (step & 15u) & 1u : 1u;
    *gate = 32767;
    if (pat == STUTTER) f = f << 2 & 0xffffu;
    if (pat && pat != RISE && pat != YOYO && pat != WOW) {
        if (!on) { *gate = 14000; return 0; }
        if (f > 57344u) *gate = 0;                                    /* (the gap that makes the chop) */
        else if (f < 1024u) *gate = (int32_t)(f * 31u);
    }
    if (pat == YOYO) f = f << 1 & 0xffffu;
    if (pat == WOW) { f = f < 4096u ? f << 3 : 32768u + ((f - 4096u) * 34952u >> 16); }              /* open at once, shut slowly */
    if (pat == RISE) f = f > 61440u ? 32768u + ((f - 61440u) << 3) : f * 34952u >> 16;
    c = (uint32_t)(32767 - sin15((f << 16) + 0x40000000u)) >> 1;
    return (int32_t)c;
}

#define H (N / 2)                  /* (all but the output at half the rate: it is a bass) */
/* a formant added to b: y = 2 (a y1 + b y2 + g d), every product at once (the C line is its twin) */
__attribute__((noinline)) static void formant(Res *r, const ResC *c, const int32_t *d, int32_t *b)
{
    int32_t y1 = r->y1, y2 = r->y2;
    for (int i = 0; i < H; i++) {
        int32_t y;
        y = shl_q31(add_q31(mx2(y1, c->a, y2, c->b), mx(*d, c->g >> 1)), 1);
        d++;
        y2 = y1;
        y1 = y;
        *b++ += y;
    }
    r->y1 = y1; r->y2 = y2;
}
/* the mouth: the formants side by side, each a loop of its own, over a little of the wave */
__attribute__((noinline)) static void mouth(Res *r, int32_t *x1, int32_t *x2, int32_t *b, const ResC *c, int32_t dry, int n)
{
    int32_t d[H], a = *x1, k = *x2;
    for (int i = 0; i < H; i += 2) {
        int32_t x = b[i], z = b[i + 1];
        d[i] = x - k;
        d[i + 1] = z - a;
        k = x; a = z;
        b[i] = mx(x, dry);
        b[i + 1] = mx(z, dry);
    }
    *x1 = a; *x2 = k;
    for (int i = 0; i < n; i++) formant(&r[i], &c[i], d, b);
}

/* the wave, into b, Q15 */
__attribute__((noinline)) static void wave(State *s, int32_t *b, uint32_t w, uint32_t inc, int32_t mo, int32_t dm, uint32_t twin)
{
    uint32_t ph = s->ph, ph2 = s->ph2, rc = saw_recip(inc);
    if (w == SAW) {
        uint32_t i2 = inc + (inc >> 12) * twin;
        for (int i = 0; i < H; i++) {
            b[i] = (saw(ph, inc, rc) >> 17) + (saw(ph2, inc, rc) >> 17);
            ph += inc; ph2 += i2;
        }
    } else if (w == SQUARE) {
        uint32_t pw = 0x80000000u + ((uint32_t)(mo >> 15) << 15);
        for (int i = 0; i < H; i++) {
            b[i] = (saw(ph, inc, rc) >> 16) - (saw(ph + pw, inc, rc) >> 16);
            ph += inc;
        }
    } else {
        uint32_t im = w == GROWL ? inc * 2u : w == FM3 ? inc * 3u : w == UNDER ? inc >> 1 : inc;
        for (int i = 0; i < H; i++) {
            b[i] = sin15(ph + (uint32_t)mul16(sin15(ph2), mo >> 15));
            ph += inc; ph2 += im;
            mo += dm;
        }
    }
    s->ph = ph; s->ph2 = ph2;
}
/* the chain: three bands, each brought to its own level, the clip, the sub, the chop. The gains step every four samples */
__attribute__((noinline)) static void chain(State *s, int32_t *b, const int32_t *g1, uint32_t inc, int32_t sub, int32_t gt, int32_t dgt)
{
    int32_t l1 = s->l1, l2 = s->l2, e[3] = {0, 0, 0}, sb = mul16(sin15(s->half), sub);
    uint32_t ph = s->half;
    for (int j = 0; j < H / 4; j++) {
        int32_t y = b[0], ga = s->gq[0] += (g1[0] - s->gq[0]) >> 2, gb = s->gq[1] += (g1[1] - s->gq[1]) >> 2, gc = s->gq[2] += (g1[2] - s->gq[2]) >> 2;
        int32_t k[2] = {24576, 0}, gate = gt >> 15;
        y -= l2; e[2] += (y < 0 ? -y : y) >> 3;
        y = l2 - l1; e[1] += (y < 0 ? -y : y) >> 3;
        y = l1; e[0] += (y < 0 ? -y : y) >> 3;
        ga -= gb; gb -= gc;
        ph += inc * 4u;
        k[1] = (mul16(sin15(ph), sub) - sb) >> 2;                 /* the sub: a line between every fourth of its samples */
        /* four samples: the splits (~180 Hz, ~2.9 kHz), the bands' sum, the clip (3 y - y^3) / 4, the sub, the chop */
        for (int i = 0; i < 4; i++) {
            y = *b;
            l1 += mx(y - l1, 1680);
            l2 += mx(y - l2, 18300);
            y = shl_q31(add_q31(mx2(l1, ga, l2, gb), mx(y, gc)), 4) >> 16;
            y = mul16(y, 24576 - (mul16(y, y) >> 18)) + sb;
            sb += k[1];
            *b++ = mul16(y >> 16, gate);
        }
        gt += dgt * 4;
    }
    s->l1 = l1; s->l2 = l2; s->half = ph;
    for (int i = 0; i < 3; i++) {                                     /* (up at once, down in ~25 ms) */
        int32_t d = e[i] - s->ev[i];
        s->ev[i] += d > 0 ? d >> 1 : d >> 4;
    }
}

static inline void play(int32_t *out, uint32_t pitch, State *s, const Panel &panel)
{
    int32_t b[N], g1[3], gate, open, mo, drv, size, t;
    ResC c[3];
    int32_t dirt = panel.k[2] >> 3,
            bpm = clampi(panel.bpm, 40, 200);
    Mutant made = K_M[panel.pick(0, 16)];
    const Mutant *m = &made;
    made.bend = (uint8_t)turned(made.bend, panel.k[4], 170);
    made.sub = (uint8_t)turned(made.sub, panel.k[5], 200);
    made.crush = (uint8_t)clampi(made.crush + panel.k[6] * 5 / 8, 0, 200);
    uint32_t inc = pitch > 0x0fffffffu ? 0x0fffffffu : pitch;

    /* where the mouth is, a block on; the chop */
    s->beat += (uint32_t)bpm * 406u;                                  /* (64 samples of a beat, Q24) */
    open = gesture(s->beat, K_SPD[panel.pick(1, 8)], m->pat, &gate);
    mo = (m->bend + dirt) * 170;                                      /* the bend: the gesture takes it up */
    mo += (30000 - mo) * (open >> 2) >> 14;
    if (mo > 30000) mo = 30000;
    t = 7 - norm32((int32_t)(inc | 1u));                          /* over C4 it halves with each octave: no whistle */
    if (t > 0) mo >>= t;
    drv = m->drive + dirt;
    if (!s->seen) { s->mo = mo; s->gate = gate; s->seen = 1; s->gq[0] = s->gq[1] = s->gq[2] = 2048; s->ev[0] = s->ev[1] = s->ev[2] = 1 << 24; }
    wave(s, b, m->wave, inc * 2u, s->mo << 15, (mo - s->mo) * 1024, 3u + (uint32_t)(mo >> 11));
    s->mo = mo;

    {   /* driven; past half its drive held on the note's own cycle and stepped: the grit, in tune */
        int32_t k = 6000 + drv * 170, n = m->crush + m->drive - 60 + dirt, held = s->held;
        for (int i = 0; i < H; i++) {
            int32_t x = shl_q31(mul16(b[i], k), 3) >> 16;
            b[i] = mul16(x, 24576 - (mul16(x, x) >> 18)) >> 3;           /* (a sixteenth of full scale: room for the mouth) */
        }
        if (n > 0) {
            int32_t mix = n * 300, q = (int32_t)(0xffffffffu << (n < 60 ? 14 : n > 120 ? 24 : 15 + ((n - 60) >> 3)));
            uint32_t at = s->half, st = 0;
            if (mix > 26000) mix = 26000;
            for (int i = 0; i < H; i++) {
                uint32_t w = at >> 27;                                /* 32 steps a cycle */
                if (w != st) held = b[i] & q, st = w;
                at += inc * 2u;
                b[i] += mx(held - b[i], mix);
            }
            s->held = held;
        }
    }

    size = panel.k[3] * 119 - 15200;                                   /* the mouth, a big one to a small one (Q16 octaves) */
    if (m->shut >= LP) {                                              /* no mouth: a resonant low pass, or a hole that sweeps */
        uint32_t f = up_hz(260, open * 10 + size);
        if (m->shut == LP) {
            res_set(&c[0], f, 1800, 30000);
            res_set(&c[1], f >> 1, 5200, 32767);
            res_set(&c[2], f >> 2, 5200, 32767);
            mouth(s->r, &s->x1, &s->x2, b, c, 1200, 3);
        } else {
            f = up_hz(600, open * 7 + size);
            res_set(&c[0], f, 4400, 32767);
            res_set(&c[1], f + (f >> 1), 5200, 30000);
            c[0].g = -c[0].g; c[1].g = -c[1].g;
            res_set(&c[2], 97391u * 180u, 1000, 9000);
            mouth(s->r, &s->x1, &s->x2, b, c, 24000, 3);
        }
    } else {
        for (int i = 0; i < 3; i++) {
            int32_t fa = K_V[m->shut].f[i], fb = K_V[m->open].f[i], f = fa + ((fb - fa) * open >> 15);
            int32_t ga = K_V[m->shut].g[i], gb = K_V[m->open].g[i];
            res_set(&c[i], up_hz(f * 2, size), 60 + (f * 15 >> 5), (ga + ((gb - ga) * open >> 15)) * 128);
            c[i].g *= 5;
        }
        mouth(s->r, &s->x1, &s->x2, b, c, 9000, 3);
    }

    {   /* the bands' gains: each towards its own level, as far as the drive says (three compressors, near a full levelling) */
        static const int32_t K_T[3] = {1690000, 1810000, 1730000};    /* log2 of the levels, Q16 */
        for (int i = 0; i < 3; i++) {
            int32_t o = mx(K_T[i] - log2q(s->ev[i]), clampi(drv * 230, 0, 29000));
            g1[i] = (int32_t)(exp2_q16(clampi(o, -(3 << 16), i == 2 ? 2 << 16 : 3 << 16)) >> 4);     /* (Q12: x 8 is 32768) */
            if (g1[i] > 32767) g1[i] = 32767;
        }
    }
    chain(s, b, g1, inc * 2u, m->sub * 55, s->gate << 15, (gate - s->gate) * 1024);
    s->gate = gate;
    {   /* up to the full rate: each sample after the mean of it and the last */
        int32_t last = b[H - 1];
        for (int i = H - 1; i > 0; i--) { b[2 * i + 1] = b[i]; b[2 * i] = (b[i] >> 1) + (b[i - 1] >> 1); }
        b[1] = b[0]; b[0] = (b[0] >> 1) + (s->dc >> 1);
        s->dc = last;
    }
    leave(out, b, add_q31(s->amp, s->amp >> 1), panel.k[7]);
}

}
}
