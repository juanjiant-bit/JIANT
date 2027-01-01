// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
#include "core.h"
#include "objects.h"
#include "tables.h"
#include <opxy_generated/jiantmodal/parameters.hpp>
#include <opxy/math/Exp.hpp>
#include <opxy/math/Q15.hpp>
#include <opxy/math/Q31.hpp>

// Eight modes a voice, each at its object's own ratio and dying at its own rate, and the mallet's knock.
namespace jiantmodal {
namespace {
using opxy::i32;
using opxy::u32;
using opxy::math::exp2Q16;
using opxy::q31::multiply;

inline i32 clamp(i32 x, i32 low, i32 high) { return x < low ? low : x > high ? high : x; }
inline i32 sine(u32 phase) { return kSine[phase >> 19]; }
// x times a Q16 factor, for a factor and a result under 2^31 / x: two 16-bit halves.
inline u32 scale(u32 x, u32 q16) { return (x >> 16) * q16 + (((x & 0xffffu) * (q16 >> 8)) >> 8) + (((x & 0xffffu) * (q16 & 255u)) >> 16); }

// log2 of a pitch over middle C's, Q16: the leading bit and a line between octaves.
inline i32 octaves(u32 pitch) {
    const i32 zeros = __builtin_clz(pitch | 1u);
    const u32 mantissa = (pitch << zeros) & 0x7fffffffu;
    return (31 - zeros) * 65536 + static_cast<i32>(mantissa >> 15) - 24 * 65536 - 33800;
}

struct Controls {
    const Object& object;
    i32 material, strike, ring, mallet, knock, bend, shimmer;  // 0 .. 255
    explicit Controls(opxy::Parameters p)
        : object(kObjects[(static_cast<u32>(p[0] < 0 ? 0 : p[0]) >> 27) & 15u]), material(at(p[1])), strike(at(p[2])),
          ring(at(p[3])), mallet(at(p[4])), knock(at(p[5])), bend(at(p[6])), shimmer(at(p[7])) {}
    static i32 at(i32 v) { return v < 0 ? 0 : v >> 23; }
};

// How much of a mode goes in a block: less in metal and in low notes, more in the upper modes.
i32 fall(const Controls& c, const Voice& voice, u32 mode) {
    const i32 m = 128 - c.material;
    i32 x = m * (m > 0 ? 1700 : 1000) - c.object.ring * 2900 + (128 - c.ring) * 2000 + ((voice.octave >> 8) * 24000 >> 8) + 186000;
    i32 damp = c.object.damp;
    damp += m > 0 ? m >> 1 : (damp * m) >> 8;
    const i32 over = c.object.ratio[mode] - 2048;
    x = static_cast<i32>(exp2Q16(clamp(x, -900000, 386000)) << 9);
    if (over > 0) x = opxy::q31::shift_left(multiply(x, 0x02000000 + over * damp * 128), 6);
    return x > 0x30000000 ? 0x30000000 : x;
}

// The strike: how much of each mode it wakes, by where it lands and how hard the mallet is.
void strike(Voice& voice, const Controls& c, u32 pitch) {
    u32 weight[kModes], sum = 1;
    const i32 hard = c.mallet * 1700 + 45000;
    voice.seed = voice.seed * 1664525u + 1013904223u;
    for (u32 k = 0; k < kModes; ++k) {
        u32 x = c.object.level[k];
        if (c.strike > 3) {  // a mode doesn't wake where it stands still
            const i32 z = sine(static_cast<u32>(c.strike) * (k + 1) * 0x00780000u + (voice.seed >> 6));
            x = (x * static_cast<u32>(5000 + (z < 0 ? -z : z))) >> 15;
        }
        const u32 mode = scale(pitch >> 4, static_cast<u32>(c.object.ratio[k]) << 5) >> 6;
        const u32 over = scale(mode, exp2Q16(-hard));  // over the mallet's corner, Q16
        weight[k] = over > 0x70000u ? 0 : (x * (exp2Q16(-static_cast<i32>(over)) >> 4)) >> 4;
        sum += weight[k];
        voice.phase[k] = 0;
        voice.fall[k] = fall(c, voice, k);
    }
    // What rings long adds up as it is played: it is struck softer.
    const u32 unit = 0x00140000u * static_cast<u32>(380 - c.object.ring) / sum;
    for (u32 k = 0; k < kModes; ++k) voice.level[k] = static_cast<i32>(weight[k] * unit);
    if (c.object.habit == Habit::bloom)
        for (u32 k = 2; k < kModes; ++k) voice.level[k] >>= 3;
    voice.knock = (c.object.knock * c.knock * (90 + c.mallet)) >> 9;
}

// A sine added to the block, its level on a line.
__attribute__((noinline)) u32 partial(i32* output, u32 phase, u32 increment, i32 level, i32 slope) {
    for (unsigned i = 0; i < opxy::block_frames; ++i) {
        output[i] += opxy::q15::product(kSine[phase >> 19], level >> 16) * 2;
        phase += increment;
        level += slope;
    }
    return phase;
}
__attribute__((noinline)) void knock(i32* output, Voice& voice, i32 coefficient) {
    u32 seed = voice.seed;
    i32 low = voice.low;
    const i32 level = voice.knock;
    for (unsigned i = 0; i < opxy::block_frames; ++i) {
        seed = seed * 1664525u + 1013904223u;
        low += opxy::q15::product((static_cast<i32>(seed) >> 17) - low, coefficient) >> 15;
        output[i] += opxy::q15::product(low, level);
    }
    voice.seed = seed;
    voice.low = low;
    voice.knock = level - (level >> 2) - (level >> 4);
}
}

inline void start(Voice& voice, Shared&, u32) {
    voice.blocks = voice.waver = voice.struck = 0;
    voice.low = 0;
}
inline void initialize(Voice& voice, Shared& shared, u32 owner) {
    voice.seed = owner * 0x9E3779B9u;
    start(voice, shared, owner);
}
inline void destroy(Voice&, Shared&, u32) {}

inline void render(Voice& voice, Shared&, u32, opxy::Output output, opxy::Parameters parameters, opxy::Pitch pitch) {
    const Controls c(parameters);
    const Habit habit = c.object.habit;
    u32 increment = pitch[opxy::block_frames - 1];
    if (increment > 0x1fffffffu) increment = 0x1fffffffu;
    if (!voice.struck) {
        voice.octave = octaves(increment);
        strike(voice, c, increment);
        voice.struck = habit == Habit::bloom ? 2 : 1;  // only what was struck to bloom does
    } else {
        voice.fall[voice.blocks & 7u] = fall(c, voice, voice.blocks & 7u);  // one a block: the knobs still turn
    }
    const u32 t = voice.blocks;
    if (t < 60000u) voice.blocks = t + 1;

    const i32 give = c.bend + (habit == Habit::skin ? 64 : 0);  // it starts sharp and settles
    if (give && t < 200u) increment += scale(increment, (exp2Q16(-static_cast<i32>(t) * 5000) >> 8) * static_cast<u32>(give));
    if (habit == Habit::drop) increment += scale(increment, (t > 90u ? 90u : t) * 700u);
    if (increment > 0x1fffffffu) increment = 0x1fffffffu;

    voice.waver += 34000000u;
    for (unsigned i = 0; i < opxy::block_frames; ++i) output[i] = 0;
    for (u32 k = 0; k < kModes; ++k) {
        const i32 level = voice.level[k];
        if (level < 0x4000) continue;
        const i32 f = voice.struck == 2 && k > 1 && t < 190u ? -0x01700000 : voice.fall[k];
        i32 next = level - multiply(level, f);
        voice.level[k] = next;
        const u32 quarter = scale(increment >> 2, static_cast<u32>(c.object.ratio[k]) << 5);
        if (quarter > 0x15000000u) continue;  // past 14 kHz
        u32 mode = quarter << 2;
        // Shimmer: the modes drift apart, and each swells at a rate of its own.
        i32 from = level, to = next;
        if (c.shimmer) {
            mode += (mode >> 16) * static_cast<u32>(c.shimmer * ((static_cast<i32>(k) * 5 & 7) - 3) >> 2);
            const u32 step = 8500000u * (k + 2);
            from = level - multiply(level, (32767 + sine(t * step)) * c.shimmer * 100);
            to = next - multiply(next, (32767 + sine((t + 1) * step)) * c.shimmer * 100);
        }
        if (habit == Habit::waver) {
            from -= multiply(from >> 2, (32767 + sine(voice.waver - 34000000u)) * 32768);
            to -= multiply(to >> 2, (32767 + sine(voice.waver)) * 32768);
        }
        voice.phase[k] = partial(output, voice.phase[k], mode, from, (to - from) >> 6);
    }
    if (voice.knock > 40) knock(output, voice, 2500 + c.mallet * 90);
}
}
