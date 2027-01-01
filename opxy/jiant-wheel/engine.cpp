// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
#include "core.h"
#include "sounds.h"
#include "tables.h"
#include <opxy_generated/jiantwheel/parameters.hpp>
#include <opxy/math/Exp.hpp>
#include <opxy/math/Q15.hpp>
#include <opxy/math/Q31.hpp>

// Eight sines a voice, their levels and pitches worked out once a block and gone between in a line, in two halves: under
// 800 Hz the drum, over it the horn. Each turns in front of two microphones.
namespace jiantwheel {
namespace {
using opxy::i32;
using opxy::u32;
using opxy::math::exp2Q16;
using opxy::q15::product;
using opxy::q31::multiply;

inline i32 clamp(i32 x, i32 low, i32 high) { return x < low ? low : x > high ? high : x; }
inline i32 sine(u32 phase) { return kSine[phase >> 19]; }
inline i32 at(i32 v) { return v < 0 ? 0 : v >> 23; }  // 0 .. 255
inline u32 scale(u32 x, u32 q16) { return (x >> 16) * q16 + (((x & 0xffffu) * (q16 >> 8)) >> 8) + (((x & 0xffffu) * (q16 & 255u)) >> 16); }

// Where partial k is going: its bar, the knob's hand on it, the movement's. 0 .. 65536.
i32 aim(const Voice& voice, const Sound& sound, u32 k, i32 bars, i32 depth) {
    i32 x = sound.level[k] * 32;
    if (x || bars > 0) x = clamp(x + (sound.ratio[k] > 28 ? bars * 2 : bars >> 2), 0, 256);
    if (sound.move == Move::sweep) {               // a hump that goes up and down the partials
        const i32 centre = static_cast<i32>(k << 12) - ((sine(voice.horn) + 32767) >> 1);
        const i32 dip = clamp((centre < 0 ? -centre : centre) * 3, 0, 29000);
        x = x * (32767 - clamp(dip * depth >> 7, 0, k < 2 ? 24000 : 32000)) >> 15;
    } else if (sound.move != Move::rotor && k) {   // each partial breathes at a rate of its own
        const i32 breath = sine(voice.horn * (k + 2) + k * 0x35000000u) * (sound.move == Move::air ? 3 : 1) >> 2;
        x = x * clamp(24000 + (breath * depth >> 7), 0, 40000) >> 15;
        if (x > 256) x = 256;
    }
    return x * x;
}

// A sine added to the block, its level on a line.
__attribute__((noinline)) u32 partial(i32* output, u32 phase, u32 increment, i32 level, i32 slope) {
    for (unsigned i = 0; i < opxy::block_frames; ++i) {
        output[i] += product(kSine[phase >> 19], level >> 16) * 2;
        phase += increment;
        level += slope;
    }
    return phase;
}
}

inline void start(Voice& voice, Shared&, u32 owner) {
    for (u32 k = 0; k < kPartials; ++k) {
        voice.phase[k] = k * 0x9E3779B9u;          // their peaks never together
        voice.level[k] = 0;
    }
    voice.horn = owner << 28;
    voice.drum = voice.horn;
    voice.struck = 32767;
    voice.low = 0;
    voice.turn = voice.seen = 0;
    voice.fast = 1;
}
inline void initialize(Voice& voice, Shared& shared, u32 owner) {
    voice.seed = owner * 0x9E3779B9u;
    start(voice, shared, owner);
}
inline void destroy(Voice&, Shared&, u32) {}

inline void render(Voice& voice, Shared&, u32, opxy::Output output, opxy::Parameters parameters, opxy::Pitch pitch) {
    const Sound& sound = kSounds[(static_cast<u32>(parameters[0] < 0 ? 0 : parameters[0]) >> 27) & 15u];
    const i32 bars = at(parameters[1]) - 128, turning = at(parameters[2]), depth = at(parameters[3]);
    const i32 perc = at(parameters[4]), click = at(parameters[5]), spread = at(parameters[6]), width = at(parameters[7]);
    const bool rotor = sound.move == Move::rotor;
    u32 increment = pitch[opxy::block_frames - 1];
    if (increment > 0x1fffffffu) increment = 0x1fffffffu;

    // The movement: a tenth of a turn a second to 7, eased as a motor is; at 0 it stands still.
    const i32 speed = turning > 5 ? static_cast<i32>(exp2Q16(turning * 1600) * 7u) : 0;
    const bool first = !voice.seen;
    if (first) voice.speed = speed;
    voice.speed += (speed - voice.speed) >> 8;
    voice.horn += static_cast<u32>(voice.speed);
    voice.drum -= static_cast<u32>(voice.speed - (voice.speed >> 3));

    // Two partials' levels a block: each comes round every fourth, and is a quarter of the way there in between.
    if (first) for (u32 k = 0; k < kPartials; ++k) voice.target[k] = aim(voice, sound, k, bars, depth);
    else for (u32 k = voice.turn; k < kPartials; k += 4) voice.target[k] = aim(voice, sound, k, bars, depth);
    voice.turn = (voice.turn + 1u) & 3u;
    const i32 blow = (sound.perc * (perc > 128 ? 128 : perc) >> 7) + (perc > 128 ? perc - 128 : 0);
    const i32 third = blow ? voice.struck * (blow > 255 ? 255 : blow) >> 7 : 0;
    voice.struck -= voice.struck >> 7;
    u32 sum = 65536u + static_cast<u32>(third);
    for (u32 k = 0; k < kPartials; ++k) sum += static_cast<u32>(voice.target[k]);
    const u32 unit = 0x3a000000u / (sum >> 3);
    if (first) voice.click = click * 40;

    i32 mix[2][opxy::block_frames];
    for (unsigned i = 0; i < opxy::block_frames; ++i) mix[0][i] = mix[1][i] = 0;
    // The Doppler, as each rotor comes and goes.
    const i32 lowBend = rotor ? (sine(voice.drum + 0x40000000u) * (voice.speed >> 19) >> 15) * depth >> 7 : 0;
    const i32 highBend = rotor ? (sine(voice.horn + 0x40000000u) * (voice.speed >> 18) >> 15) * depth >> 7 : 0;
    const i32 drift = spread + (sound.move == Move::swarm ? 128 : 0);
    for (u32 k = 0; k < kPartials; ++k) {
        const i32 from = voice.level[k];
        const u32 weight = static_cast<u32>(voice.target[k] + (k == 4 ? third : 0));
        i32 to = static_cast<i32>((weight >> 3) * unit);
        if (!voice.fast) to = from + ((to - from) >> 2);
        if (to < 4096 && !weight) to = 0;
        voice.level[k] = to;
        if (!(from | to)) continue;
        u32 mode = (increment >> 4) * sound.ratio[k];
        if (scale(increment >> 4, static_cast<u32>(sound.ratio[k]) << 12) > 0x2a00000u) {  // past 7 kHz an octave down, as a tonewheel's top does
            u32 part = (increment >> 8) * sound.ratio[k];
            while (part > 0x2a00000u) part >>= 1;
            mode = part << 4;
        }
        const u32 high = mode > 0x04a80000u;
        mode += static_cast<u32>(static_cast<i32>(mode >> 16) * ((kDrift[k] * drift >> 2) + (high ? highBend : lowBend)));
        voice.phase[k] = partial(mix[rotor ? high : k & 1u], voice.phase[k], mode, from, (to - from) >> 6);
    }
    voice.fast = 0;
    if (voice.click > 30) {                        // the key's contact
        u32 seed = voice.seed;
        i32 low = voice.low;
        for (unsigned i = 0; i < opxy::block_frames; ++i) {
            seed = seed * 1664525u + 1013904223u;
            low += product((static_cast<i32>(seed) >> 17) - low, 14000) >> 15;
            mix[1][i] += product(low, voice.click);
        }
        voice.seed = seed; voice.low = low;
        voice.click -= (voice.click >> 2) + (voice.click >> 3);
    }

    // Two microphones, one at each side of the rotors: what comes to one leaves the other. The rest is spread by partials.
    i32 pan[4];
    if (rotor) {
        const i32 still = voice.speed ? depth : 0;
        const i32 a = sine(voice.drum) * (still >> 1) >> 7, b = sine(voice.horn) >> 1;
        const i32 low = a >> 2, high = b * still >> 8;
        const i32 other = 128 - width;             // from the same side to the opposite one
        pan[0] = 28500 + low; pan[1] = 28500 + (low * other >> 7);
        pan[2] = 24500 + (high >> 1); pan[3] = 24500 + ((high >> 1) * other >> 7);
    } else {
        const i32 sway = sine(voice.horn) * depth >> 10;
        const i32 away = width * 90;
        pan[0] = 32000; pan[1] = 32000 - away - (sway < 0 ? -sway : 0);
        pan[2] = 32000 - away - (sway > 0 ? sway : 0); pan[3] = 32000;
        for (i32& p : pan) p = clamp(p, 0, 32767);
    }
    if (first) for (u32 k = 0; k < 4; ++k) voice.pan[k] = pan[k];
    i32 g0 = voice.pan[0] << 15, g1 = voice.pan[1] << 15, g2 = voice.pan[2] << 15, g3 = voice.pan[3] << 15;
    const i32 s0 = (pan[0] - voice.pan[0]) << 9, s1 = (pan[1] - voice.pan[1]) << 9, s2 = (pan[2] - voice.pan[2]) << 9, s3 = (pan[3] - voice.pan[3]) << 9;
    for (unsigned i = 0; i < opxy::block_frames; ++i) {
        const i32 low = mix[0][i], high = mix[1][i];
        output[2 * i] = (multiply(low, g0) + multiply(high, g2)) << 1;
        output[2 * i + 1] = (multiply(low, g1) + multiply(high, g3)) << 1;
        g0 += s0; g1 += s1; g2 += s2; g3 += s3;
    }
    for (u32 k = 0; k < 4; ++k) voice.pan[k] = pan[k];
    voice.seen = 1;
}
}
