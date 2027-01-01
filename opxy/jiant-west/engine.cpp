// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
#include "core.h"
#include "patches.h"
#include "tables.h"
#include <opxy_generated/jiantwest/parameters.hpp>
#include <opxy/math/Exp.hpp>
#include <opxy/math/Q15.hpp>
#include <opxy/math/Q31.hpp>
#include <opxy/time/Transport.hpp>

// Two sines, a fold at twice the rate and a low pass gate, whose light opens brightness and level at once and goes out
// fast, then slow, as a struck thing does.
namespace jiantwest {
namespace {
using opxy::i32;
using opxy::u32;
using opxy::math::exp2Q16;
using opxy::q15::product;
using opxy::q31::multiply;

inline i32 clamp(i32 x, i32 low, i32 high) { return x < low ? low : x > high ? high : x; }
inline i32 sine(u32 phase) { return kSine[phase >> 19]; }
inline u32 scale(u32 x, u32 q16) { return (x >> 16) * q16 + (((x & 0xffffu) * (q16 >> 8)) >> 8) + (((x & 0xffffu) * (q16 & 255u)) >> 16); }

// log2 of a pitch over middle C's, Q16: the leading bit and a line between octaves.
inline i32 octaves(u32 pitch) {
    const i32 zeros = __builtin_clz(pitch | 1u);
    const u32 mantissa = (pitch << zeros) & 0x7fffffffu;
    return (31 - zeros) * 65536 + static_cast<i32>(mantissa >> 15) - 24 * 65536 - 33800;
}
inline i32 at(i32 v) { return v < 0 ? 0 : v >> 23; }  // 0 .. 255

// The two sines, the fold, and the gate: its two poles and its level move together.
__attribute__((noinline)) void fold(Voice& voice, i32* output, u32 increment, u32 modulator, i32 fold1, i32 bend, u32 bias,
                                    i32 open0, i32 open1, i32 pole, i32 poleSlope) {
    u32 phase = voice.phase, second = voice.modulator;
    i32 k = voice.fold << 10, last = voice.last, level = open0 << 15;
    i32 b = voice.bend << 10;
    const i32 kSlope = (fold1 - voice.fold) << 4, bSlope = (bend - voice.bend) << 4, levelSlope = (open1 - open0) << 9;
    i32 pole1 = voice.pole1, pole2 = voice.pole2, still = voice.still;
    for (unsigned i = 0; i < opxy::block_frames; ++i) {
        const i32 x = sine(phase + (static_cast<u32>(product(sine(second), b >> 10)) << 1));
        const i32 q = k >> 10;
        i32 y = (sine((static_cast<u32>(product((last + x) >> 1, q)) << 3) + bias) + sine((static_cast<u32>(product(x, q)) << 3) + bias)) << 13;
        last = x;
        phase += increment; second += modulator; k += kSlope; b += bSlope;
        still += (y - still) >> 9;
        y -= still;
        pole1 += multiply(y - pole1, pole);
        pole2 += multiply(pole1 - pole2, pole);
        pole += poleSlope;
        output[i] = multiply(pole2, level) << 1;
        level += levelSlope;
    }
    voice.phase = phase; voice.modulator = second; voice.last = last;
    voice.pole1 = pole1; voice.pole2 = pole2; voice.still = still;
    voice.fold = fold1; voice.bend = bend;
}
// How open a light (Q15) has the two poles, Q15.
inline i32 poles(i32 light, i32 open) { return clamp((light * light >> 15) * (40 + open + (open >> 1)) / 256 + 350, 350, 32000); }
}

inline void start(Voice& voice, Shared&, u32) {
    voice.phase = voice.modulator = voice.wobble = voice.struck = voice.rising = 0;
    voice.light = voice.open = voice.last = voice.pole1 = voice.pole2 = voice.still = 0;
}
inline void initialize(Voice& voice, Shared& shared, u32 owner) {
    voice.seed = owner * 0x9E3779B9u;
    start(voice, shared, owner);
}
inline void destroy(Voice&, Shared&, u32) {}

inline void render(Voice& voice, Shared&, u32, opxy::Output output, opxy::Parameters parameters, opxy::Pitch pitch, opxy::Transport transport) {
    const Patch& p = kPatches[(static_cast<u32>(parameters[0] < 0 ? 0 : parameters[0]) >> 27) & 15u];
    const i32 foldKnob = at(parameters[1]), lightKnob = at(parameters[2]), openKnob = at(parameters[3]);
    const i32 bendKnob = at(parameters[4]), ratioKnob = at(parameters[5]), skew = at(parameters[6]);
    const u32 choice = static_cast<u32>(at(parameters[7])) * 6u >> 8;
    const Again again = choice ? static_cast<Again>(choice - 1) : p.again;
    u32 increment = pitch[opxy::block_frames - 1];
    if (increment > 0x1fffffffu) increment = 0x1fffffffu;

    const bool first = !voice.struck;
    if (first) {
        voice.octave = octaves(increment);
        voice.rising = 1;
        voice.peak = 32000;
        voice.gap = again == Again::ball ? 90 << 8 : 0;
        voice.wait = voice.gap;
        voice.seed = voice.seed * 1664525u + 1013904223u;
    }
    if (again == Again::clock || again == Again::dice) {  // a strike a sixteenth (dice: some of them)
        const u32 tempo = transport.bpm_x10 ? transport.bpm_x10 : 1200u;
        voice.gap = static_cast<i32>(26460000u / (tempo < 300u ? 300u : tempo));
        if (first || voice.wait > voice.gap) voice.wait = voice.gap;
    } else if (again == Again::ball && !voice.gap) {      // turned to while it sounds
        voice.gap = voice.wait = 90 << 8;
    }
    if (again >= Again::ball && voice.gap > 5 << 8 && (voice.wait -= 256) <= 0) {
        voice.seed = voice.seed * 1664525u + 1013904223u;
        if (again == Again::ball) { voice.gap -= voice.gap >> 3; voice.peak -= voice.peak >> 3; }
        else voice.peak = 32000;
        voice.wait += voice.gap;
        if (again != Again::dice || voice.seed >> 30) {
            voice.rising = 1;
            if (again == Again::dice) voice.peak = 14000 + static_cast<i32>(voice.seed >> 8 & 0x3fffu) + static_cast<i32>(voice.seed >> 24);
        }
    }

    // The light: up in a few ms (or slowly), down fast while it is bright, slower as it goes.
    const i32 open0 = voice.open;
    i32 open1;
    if (voice.rising) {
        open1 = open0 + ((voice.peak + 1500 - open0) >> (again == Again::slow ? 6 : 1));
        if (open1 >= voice.peak || open0 >= voice.peak) { open1 = voice.peak > open0 ? voice.peak : open0; voice.rising = 0; }
        voice.light = open1 << 15;
    } else {
        const i32 over = voice.light - (static_cast<i32>(p.hold) * 110 << 15);
        const i32 x = clamp((12 << 16) - (p.ring + lightKnob * 180 / 255 - 70) * 2700 + ((voice.octave >> 8) * 9600 >> 8) + 9600, -(8 << 16), 13 << 16);
        const u32 rate = scale(exp2Q16(x), static_cast<u32>(6000 + open0) << 3);
        if (over > 0) voice.light -= multiply(over, rate > 0x40000000u ? 0x40000000 : static_cast<i32>(rate));
        open1 = voice.light >> 15;
    }

    i32 octave = (voice.octave >> 16) - 1;  // over C5 it folds and bends less with each octave
    if (octave < 0) octave = 0;
    i32 k = 2048 + (((p.fold * 40 + (p.folde * open1 >> 10) + foldKnob * 28) * 5 >> 2) * (foldKnob + 40) >> 8);
    if (again == Again::dice) k += static_cast<i32>(voice.seed >> 20);
    k = clamp(2048 + ((k - 2048) >> octave), 2048, 24000);
    i32 bend = p.fm * 30 + (p.fme * (open1 >> 5) >> 5);
    bend = (bend * bendKnob >> 7) * (bendKnob > 128 ? bendKnob : 128) / 128;
    if (bendKnob > 128) bend += (bendKnob - 128) * 40;
    bend = clamp(bend >> octave, 0, 30000);
    if (again == Again::slow) { voice.wobble += 2100000u; k += k * sine(voice.wobble) >> 18; }
    u32 modulator = scale((increment >> 4) * p.ratio, static_cast<u32>(kRatios[ratioKnob * 9 >> 8]) << 8);
    if (modulator > 0x30000000u) modulator = 0x30000000u;
    if (p.drop) increment += scale(increment, static_cast<u32>(open1 * p.drop >> 6));
    if (first) { voice.fold = k; voice.bend = bend; voice.struck = 1; }
    const i32 pole0 = poles(open0, openKnob) << 16, pole1 = poles(open1, openKnob) << 16;
    fold(voice, output, increment, modulator, k, bend, static_cast<u32>(p.bias + skew) << 23, open0, open1, pole0, (pole1 - pole0) >> 6);
    voice.open = open1;
}
}
