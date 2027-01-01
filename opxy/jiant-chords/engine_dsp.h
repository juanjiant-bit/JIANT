// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
// What JIANT's engines ask of the machine they run on, in plain 32-bit C++. By JIANT, 2026.
#pragma once
#include "tables.h"
#include <opxy/core/Types.hpp>
#include <opxy/hardware/AudioFormat.hpp>
#include <opxy/time/Transport.hpp>
#include <opxy/math/Exp.hpp>

namespace jiantchords {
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

// A key is a chord; a held key is a progression with a rhythm of its own, in the song's time.
namespace jiantchords {
namespace dsp {



#define H (N / 2)                  /* (the oscillators at half the rate: six saws a voice) */
typedef struct State {
    uint32_t ph[4], ph2[4];
    uint32_t inc[4];                    /* where each note's pitch is now: it slides to the next chord's in ~15 ms */
    uint32_t ratio[4], rec[4], was[4];  /* .. its distance from the key, Q16; what the saw needs of a pitch, and of which */
    int32_t a[4], tg[4];                /* each note's level at the last block's end and where it goes, Q15 */
    int32_t env, l1, l2, last;
    uint32_t at;                        /* the pitch its key was read from */
    uint32_t clock;                     /* the note's own time, Q24 of a beat, for a song that stands still */
    fract32 track_gain, amp;
    uint16_t step;                      /* the last step that fired + 1 */
    uint8_t note, seen, arp, deg;
    uint16_t which;                     /* the chord ratio is of */
} State;

/* the modes, semitones */
static const uint8_t K_MODE[7][7] = {{0, 2, 4, 5, 7, 9, 11}, {0, 2, 3, 5, 7, 8, 10}, {0, 2, 3, 5, 7, 8, 11}, {0, 2, 3, 5, 7, 9, 10},
                                     {0, 1, 3, 5, 7, 8, 10}, {0, 2, 4, 5, 7, 9, 10}, {0, 2, 4, 6, 7, 9, 11}};
enum { MAJ, MIN, HARM, DOR, PHR, MIX, LYD };
/* the chords as steps of the mode over their root; 7 is its octave */
static const uint8_t K_CH[16][4] = {{0, 2, 4, 7},  {0, 2, 4, 6},  {0, 2, 6, 8},   {0, 1, 4, 7},  {0, 3, 4, 7},  {0, 2, 4, 8},
                                    {0, 2, 4, 5},  {0, 2, 6, 10}, {0, 4, 7, 11},  {0, 7, 14, 7}, {0, 4, 9, 14}, {0, 6, 9, 11},
                                    {0, 2, 6, 9},  {0, 3, 6, 9},  {0, 1, 2, 4},   {0, 4, 8, 12}};
/* the progressions: a mode and a root a bar */
static const uint8_t K_P[16][5] = {{MAJ, 0, 0, 0, 0}, {MIN, 0, 0, 0, 0},
    {MAJ, 0, 4, 5, 3}, {MAJ, 0, 5, 3, 4}, {MAJ, 1, 4, 0, 0}, {MAJ, 5, 3, 0, 4}, {MAJ, 0, 2, 3, 4}, {MIN, 0, 5, 2, 6}, {MIN, 0, 6, 5, 6},
    {MIN, 0, 3, 4, 3}, {MIN, 0, 3, 6, 2}, {HARM, 1, 4, 0, 0}, {DOR, 0, 3, 0, 3}, {PHR, 0, 1, 0, 6}, {MIX, 0, 6, 3, 0}, {LYD, 0, 1, 4, 1}};
/* the rhythms: sixteen steps from the left bit (euclidean, as Bjorklund deals them); then the arpeggios, on every step */
static const uint16_t K_R[12] = {0x0000, 0x8888, 0x2222, 0xaaaa, 0x9292, 0xb6b6, 0x9248, 0x9494, 0x9252, 0xad6a, 0xb6da, 0xffff};

static inline void strike(State *s, int note, uint8_t velocity)
{
    fract32 g = s->track_gain;
    clear(s, sizeof(State));
    s->track_gain = g;
    s->amp = mul_q31(velocity_q31(velocity), g);
    s->note = (uint8_t)note;
    for (uint32_t i = 0, h = (uint32_t)note * 0x9E3779B1u; i < 4; i++) { s->ph[i] = h; s->ph2[i] = h * 5u; h = h * 1664525u + 1013904223u; }
}

/* the step of the song a block is in, counted on across the pattern's turns */
static inline uint32_t song(State *s, int32_t bpm, const Panel &panel)
{
    s->clock += (uint32_t)bpm * 406u;                                 /* (64 samples of a beat, Q24) */
    return panel.playing > 0 ? (uint32_t)panel.step : s->clock >> 22;
}
/* two saws, one a little sharp, at a level that moves, added to b */
__attribute__((noinline)) inline void pair(int32_t *b, uint32_t *ph, uint32_t *ph2, uint32_t inc, uint32_t r, int32_t a, int32_t da, uint32_t wide)
{
    uint32_t p = *ph, q = *ph2, i2 = inc + (inc >> 14) * wide;
    for (int i = 0; i < H; i++) {
        int32_t x = (saw(p, inc, r) >> 17) + (saw(q, i2, r) >> 17);
        b[i] += mul16(x, a >> 15) >> 2;
        p += inc; q += i2; a += da;
    }
    *ph = p; *ph2 = q;
}

/* .. and one alone, for the upper notes */
__attribute__((noinline)) inline void single(int32_t *b, uint32_t *ph, uint32_t inc, uint32_t r, int32_t a, int32_t da)
{
    uint32_t p = *ph;
    for (int i = 0; i < H; i++) {
        *b += mul16(saw(p, inc, r) >> 16, a >> 15) >> 2;
        b++;
        p += inc; a += da;
    }
    *ph = p;
}

static inline void play(int32_t *out, uint32_t pitch, State *s, const Panel &panel)
{
    int32_t b[N], bpm, rh, e0, e1, k, dk;
    uint32_t t, inc;
    const int32_t kind = panel.pick(0, 16), turn = panel.pick(6, 4), bright = panel.k[3], wide = panel.k[5];
    const uint8_t *ch = K_CH[kind], *pr = K_P[panel.pick(1, 16)], *md = K_MODE[pr[0]];
    rh = panel.pick(2, 16);
    inc = pitch > 0x07ffffffu ? 0x07ffffffu : pitch;
    if (inc - s->at + (inc >> 5) > inc >> 4) {                        /* another pitch: the key it is (legato says it with no note) */
        int n = s->note;
        s->at = inc;
        s->which = 0;
        while (n < 127 && note_inc(n + 1) <= inc + (inc >> 5)) n++;
        while (n > 0 && note_inc(n) > inc + (inc >> 5)) n--;
        s->note = (uint8_t)n;
    }
    bpm = clampi(panel.bpm, 40, 200);
    t = song(s, bpm, panel);
    s->deg = pr[1 + (t >> 4 & 3u)];

    /* a new step: does it strike, and whom */
    e0 = s->env;
    if (!s->seen || (uint16_t)(t + 1u) != s->step) {
        int first = !s->seen;
        uint32_t on = rh < 12 ? K_R[rh] >> (15u - (t & 15u)) & 1u : 1u;
        s->step = (uint16_t)(t + 1u);
        if (rh >= 14) on = K_R[rh == 14 ? 4 : 9] >> (15u - (t & 15u)) & 1u;     /* (two arpeggios with holes) */
        if (rh && (on || first)) {
            static const uint8_t K_UD[6] = {0, 1, 2, 3, 2, 1};
            uint32_t n = s->arp++;
            e0 = 32767;
            if (rh >= 12) {
                n = rh == 12 ? n & 3u : rh == 13 ? 3u - (n & 3u) : rh == 14 ? K_UD[n % 6u] : n & 3u;
                for (uint32_t i = 0; i < 4; i++) s->tg[i] = i == n ? 32767 : 0;
            }
        }
    }
    if (rh < 12) for (int i = 0; i < 4; i++) s->tg[i] = 20000;
    if (rh) {                                                         /* each hit's own fall: DECAY, ~40 ms to ~2 s */
        int32_t d = panel.k[4];
        k = 32767 - (int32_t)(div_one_by((uint32_t)(24 + (d * d >> 5))) >> 16);
        e1 = mul16(e0, k) >> 16;
    } else {
        if (!s->seen) e0 = 32767;
        e1 = e0 - ((e0 - 16000) >> 7);                                /* (held: it only darkens a little) */
    }
    s->env = e1;

    for (int i = 0; i < H; i++) b[i] = 0;
    {   /* the chord's distances, when it changes */
        uint32_t w = 0x2000u | (uint32_t)(turn << 4 | kind) << 7 | (uint32_t)pr[0] << 3 | s->deg;
        if (w != s->which) {
            s->which = (uint16_t)w;
            for (int i = 0; i < 4; i++) {
                int32_t d = s->deg + ch[i], o = s->deg > 3 ? -12 : 0;  /* (the chords stay near the key: IV up, V down) */
                while (d >= 7) { d -= 7; o += 12; }
                if (i < turn) o += 12;                                /* (turned over: its lowest notes on top) */
                s->ratio[i] = exp2_q16((md[d] + o) * 5461);
            }
        }
    }
    for (int i = 0; i < 4; i++) {
        int32_t lv, a1;
        uint32_t want = mul_u32_shr16_sat(inc, s->ratio[i]), d;
        if (!s->seen) s->inc[i] = want;
        d = want - s->inc[i];
        s->inc[i] = (d + 7u) < 15u ? want : s->inc[i] + (uint32_t)((int32_t)d >> 3);
        lv = rh ? mul16(s->tg[i], e1) >> 16 : s->tg[i];
        a1 = s->a[i] + ((lv - s->a[i]) >> 1);
        if (s->a[i] | a1) {
            if (s->was[i] != s->inc[i]) s->rec[i] = saw_recip(s->inc[i] * 2u), s->was[i] = s->inc[i];
            if (i > 1) single(b, &s->ph[i], s->inc[i] * 2u, s->rec[i], s->a[i] * 23170, (a1 - s->a[i]) * 724);
            else pair(b, &s->ph[i], &s->ph2[i], s->inc[i] * 2u, s->rec[i], s->a[i] << 15, (a1 - s->a[i]) * 1024, (uint32_t)(wide * 3 >> 2));
        }
        s->a[i] = a1;
    }
    s->seen = 1;

    /* the filter: how bright, and each hit opens it; two poles, then up to the full rate */
    k = 1500 + (bright * bright * 90 >> 8);
    k += mul16(k + 1500, e0) >> 16;
    dk = 1500 + (bright * bright * 90 >> 8);
    dk += mul16(dk + 1500, e1) >> 16;
    k = clampi(k, 0, 32000) << 15; dk = ((clampi(dk, 0, 32000) << 15) - k) >> 5;
    {
        int32_t l1 = s->l1, l2 = s->l2, last = s->last;
        for (int i = 0; i < H; i++) {
            l1 += mx(b[i] - l1, k >> 15);
            l2 += mx(l1 - l2, k >> 15);
            b[i] = add_q31(shl_q31(l2, 1), l2);
            k += dk;
        }
        s->l1 = l1; s->l2 = l2; s->last = b[H - 1];
        {
            int32_t *w = b + N - 1, *q = b + H - 1, x = *q;
            for (int i = 0; i < H - 1; i++) { int32_t y = *--q; *w-- = x; *w-- = (x >> 1) + (y >> 1); x = y; }
            b[1] = x; b[0] = (x >> 1) + (last >> 1);
        }
    }
    leave(out, b, (((add_q31(s->amp, s->amp >> 1)) >> 8) * 9 >> 4) << 8, panel.k[7]);
}

}
}
