// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
// What JIANT's engines ask of the machine they run on, in plain 32-bit C++. By JIANT, 2026.
#pragma once
#include "tables.h"
#include <opxy/core/Types.hpp>
#include <opxy/hardware/AudioFormat.hpp>
#include <opxy/time/Transport.hpp>
#include <opxy/math/Exp.hpp>

namespace jiantvocal {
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

// A throat into three formants side by side: sung vowels, from a solo to an alien.
namespace jiantvocal {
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
    uint32_t ph, ph2, ph3, vib, seed;
    int32_t lp, x1, x2, last, noise;
    Res r[3];
    int32_t vow, drift, gl;             /* the vowel now, Q8 of a step; the voice's slow drift; the note's glide in */
    int32_t lev, gain;                  /* how loud the mouth has been, and what evens it: every vowel and note as loud */
    uint32_t age;                       /* blocks since the note */
    fract32 track_gain, amp;
    uint8_t note, vel, seen;
} State;

/* five vowels on one road, Hz: a grown voice; and how loud each formant is by nature, Q8 */
static const uint16_t K_F[5][3] = {{330, 810, 2280}, {480, 930, 2430}, {740, 1210, 2540}, {560, 1820, 2620}, {300, 2270, 3010}};
static const uint8_t K_G[5][3] = {{255, 110, 20}, {255, 150, 26}, {240, 200, 60}, {240, 210, 120}, {255, 200, 170}};

enum { STILL, SWAY, TALK, ENVEL, SPIN };        /* how the vowel travels: not, slowly, a new one each beat, with the note, in a ring */
/* a voice: the size of its mouth (Q16 octaves / 512), how wide the second pulse is off (cents), breath, the tilt (how
 * bright), how narrow the formants (32: as in life), the vibrato's depth, the vowel's travel, the growl, the third formant's lift */
typedef struct { int8_t size; uint8_t wide, breath, tilt, sharp, vib, move, growl, sing; } Singer;
static const Singer K_S[16] = {
    /* solo     */ {0, 0, 20, 90, 32, 60, STILL, 0, 40},
    /* choir    */ {4, 30, 40, 80, 40, 30, SWAY, 0, 30},
    /* child    */ {40, 8, 30, 100, 36, 50, STILL, 0, 40},
    /* giant    */ {-52, 10, 30, 110, 36, 20, SWAY, 40, 40},
    /* breath   */ {6, 14, 150, 60, 40, 30, SWAY, 0, 30},
    /* whisper  */ {4, 0, 255, 255, 40, 0, SWAY, 0, 90},
    /* opera    */ {-8, 6, 10, 130, 28, 120, STILL, 0, 160},
    /* nasal    */ {12, 0, 6, 200, 18, 30, STILL, 0, 110},
    /* throat   */ {-10, 0, 10, 160, 9, 0, SWAY, 90, 60},
    /* overtone */ {0, 0, 0, 170, 5, 10, SPIN, 0, 20},
    /* robot    */ {0, 0, 0, 220, 20, 0, TALK, 0, 90},
    /* talkbox  */ {4, 60, 0, 230, 20, 10, ENVEL, 0, 90},
    /* babble   */ {14, 6, 26, 120, 26, 40, TALK, 10, 70},
    /* wah      */ {-6, 24, 6, 170, 20, 16, ENVEL, 0, 60},
    /* demon    */ {-70, 40, 60, 190, 26, 10, TALK, 160, 80},
    /* alien    */ {70, 90, 30, 200, 12, 160, SPIN, 60, 120}};

static inline void strike(State *s, int note, uint8_t velocity)
{
    fract32 g = s->track_gain;
    uint32_t seed = s->seed * 1664525u + 1013904223u;
    clear(s, sizeof(State));
    s->track_gain = g;
    s->seed = seed;
    s->ph2 = seed;                                                    /* (no two singers start together) */
    s->vib = seed << 7;
    s->amp = mul_q31(velocity_q31(velocity), g);
    s->note = (uint8_t)note;
    s->vel = velocity;
}

#define H (N / 2)                  /* (all but the output at half the rate: a mouth has little over 5 kHz) */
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

/* the throat, Q15 into b, at a sixteenth: two saws (a pulse's harmonics), the tilt, the breath louder while the glottis is open */
__attribute__((noinline)) static void throat(State *s, int32_t *b, uint32_t i1, uint32_t i2, int32_t tilt, int32_t breath, int32_t voiced, int32_t growl)
{
    uint32_t ph = s->ph, ph2 = s->ph2, r1 = saw_recip(i1), r2 = saw_recip(i2), seed = s->seed;
    int32_t lp = s->lp;
    if (growl) {                                                      /* the false folds, an octave under: every other pulse weaker */
        uint32_t ph3 = s->ph3;
        for (int i = 0; i < H; i += 2) {
            b[i] = b[i + 1] = mul16(sin15(ph3), growl) >> 16;
            ph3 += i1;
        }
        s->ph3 = ph3;
    }
    for (int i = 0; i < H; i++) {
        int32_t x = (saw(ph, i1, r1) >> 17) + (saw(ph2, i2, r2) >> 17), n;
        if (growl) x += mul16(x, b[i]) >> 16;
        seed = seed * 1664525u + 1013904223u;
        n = mul16((int32_t)seed >> 16, 32767 - (int32_t)(ph >> 18)) >> 16;
        ph += i1; ph2 += i2;
        x = mul16(x >> 1, voiced) + mul16(n >> 1, breath);
        lp += mx(x - lp, tilt);
        b[i] = lp >> 2;
    }
    s->ph = ph; s->ph2 = ph2; s->seed = seed; s->lp = lp;
}

static inline void play(int32_t *out, uint32_t pitch, State *s, const Panel &panel)
{
    int32_t b[N], v, to, t, k, vib, size;
    ResC c[3];
    int32_t p1 = panel.k[1], deep = panel.k[2] >> 4,
            bpm = clampi(panel.bpm, 40, 200);
    Singer made = K_S[panel.pick(0, 16)];
    const Singer *m = &made;
    made.size = (int8_t)clampi(made.size + ((panel.k[3] - 128) * 90 >> 7), -110, 110);
    made.breath = (uint8_t)clampi(made.breath + panel.k[4], 0, 255);
    made.vib = (uint8_t)turned(made.vib, panel.k[5]);
    made.growl = (uint8_t)clampi(made.growl + panel.k[6] * 3 / 4, 0, 170);
    uint32_t inc = pitch > 0x0fffffffu ? 0x0fffffffu : pitch, i2;

    /* the voice: in from a little under, a vibrato that comes when the note stays, a drift of its own */
    s->age++;
    s->gl += (4096 - s->gl) >> 4;
    t = s->age < 180u ? 0 : s->age > 520u ? 340 : (int32_t)s->age - 180;                                     /* (260 ms, then in over half a second) */
    s->vib += 35000000u;                                              /* 5.6 Hz */
    s->vib += (uint32_t)((int32_t)s->seed >> 11);
    s->drift += (((int32_t)s->seed >> 20) - s->drift) >> 7;
    vib = mul16(sin15(s->vib), t * 90) >> 16;                     /* Q15 */
    k = (vib * m->vib >> 9) * (deep + 6) >> 5;                       /* (Q16 octaves: a semitone 5461) */
    if (m->tilt < 200) k += (s->gl - 4096) + s->drift * 2;            /* (machines come in on the note) */
    inc = mul_u32_shr16_sat(inc, exp2_q16(k));
    i2 = mul_u32_shr16_sat(inc, exp2_q16(m->wide * 27 + (m->wide ? s->drift * 4 : 0)));

    /* the vowel: where the knob says, and its travel from there */
    to = p1 * 1027 >> 8;                                              /* 0 .. 1023: four steps of a 256 */
    if (m->move == SWAY) to += (sin15((uint32_t)s->age * (3000000u + (uint32_t)s->note * 65536u) + (uint32_t)s->note * 0x31000000u) * (deep * 14 + 20)) >> 15;
    else if (m->move == ENVEL) { k = (int32_t)s->age * (3 + deep); to -= k > 900 ? 0 : (900 - k) * (deep + 8) >> 4; }
    else if (m->move == TALK || m->move == SPIN) {
        uint32_t beat = s->age * (uint32_t)bpm * 406u, h;             /* (Q24 of a beat) */
        h = (beat >> (deep < 6 ? 23 : deep < 11 ? 22 : 21)) + 1u;      /* an eighth, a sixteenth, a thirty-second */
        if (m->move == TALK) { h = (h + s->note) * 0x9E3779B1u; if (s->age * (uint32_t)bpm * 406u >> 21 || p1 > 127) to += (int32_t)(h >> 23) * 2 - 511; }
        else to += (sin15(beat << (4 + (deep >> 2))) * 300) >> 15;
    }
    if (to < 0) to = -to;
    if (to > 1023) to = 2046 - to;
    to = clampi(to, 0, 1023);
    if (!s->seen) s->vow = to, s->seen = 1;
    s->vow += (to - s->vow) * (m->move == TALK ? 6 : 4) >> 5;         /* (a mouth takes ~10 ms to get there) */
    v = s->vow >> 8; t = s->vow & 255;

    size = m->size * 512 + (deep - 8) * (m->move == STILL ? 1200 : 0);         /* (the still ones: a smaller mouth, a bigger one) */
    for (int i = 0; i < 3; i++) {
        int32_t f = K_F[v][i], g = K_G[v][i], w;
        uint32_t fi;
        f += (K_F[v + (v < 4)][i] - f) * t >> 8;
        g += (K_G[v + (v < 4)][i] - g) * t >> 8;
        if (i == 2) g += m->sing;
        if (g > 255) g = 255;
        w = (40 + (f >> 5)) * m->sharp >> 5;                          /* half the width, Hz */
        fi = up_hz(f * 2, size);
        if (m->sharp < 8 && i == 1) {                                 /* OVERTONE: the second formant on a harmonic of the note, whistling */
            uint32_t q = inc * 2u, n = (fi + (q >> 1)) / (q | 1u);
            fi = q * (n ? n : 1u);
            g = 255;
        }
        if (i == 0 && fi < inc * 2u) fi = inc * 2u;                   /* (over the first formant a singer opens the mouth: it follows the note) */
        res_set(&c[i], fi, w * 9 >> 1, 32767);
        c[i].g = c[i].g * g >> 6;                                     /* (x 4 at the top) */
        if (c[i].g > 65535) c[i].g = 65535;
    }
    k = 5000 + m->tilt * 90 + s->vel * 40;
    if (k > 32767) k = 32767;
    throat(s, b, inc * 2u, i2 * 2u, k, m->breath * 128, m->breath > 250 ? 0 : 32767 - m->breath * 90, m->growl * 190);
    mouth(s->r, &s->x1, &s->x2, b, c, 1600, 3);
    {   /* bent round where it is loud, and up to the full rate: each sample after the mean of it and the last */
        int32_t last = s->last, sum = 0, g, dg;
        for (int i = 0; i < H; i += 4) sum += (b[i] < 0 ? -b[i] : b[i]) >> 10;
        sum -= s->lev;
        s->lev += s->age < 3u ? sum : sum > 0 ? sum >> 3 : sum >> 6;
        g = (int32_t)(div_one_by((uint32_t)(s->lev + 6000)) >> 1);                       /* (2^30 / it) */
        g = clampi(g + (g >> 1), 2000, 32767);
        if (s->age < 3u) s->gain = g;
        dg = (g - s->gain) << 10;                                     /* (run backwards, from the end) */
        g <<= 15;
        s->gain = g >> 15;
        for (int i = H - 1; i >= 0; i--) {
            int32_t x = shl_q31(mx(b[i], g >> 15), 6) >> 16;
            g -= dg;
            x = mul16(x, 24576 - (mul16(x, x) >> 18));
            b[2 * i + 1] = x + (x >> 2);
        }
        for (int i = 0; i < N; i += 2) { int32_t x = b[i + 1]; b[i] = (x >> 1) + (last >> 1); last = x; }
        s->last = last;
    }
    leave(out, b, add_q31(s->amp, s->amp >> 1), panel.k[7]);
}

}
}
