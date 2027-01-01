// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
// The machine's own sound checks, compiled for the host and run by python sdk.py test --machine <folder>.
#include "../engine.cpp"
#include <initializer_list>
#include <cstdio>
#include <cmath>

static jiantmodal::Voice voice;
static jiantmodal::Shared shared;
static opxy::i32 parameters[8];
static opxy::i32 output[opxy::block_frames];
static opxy::i32 peak;
static double block(opxy::u32 increment) {
    opxy::u32 pitch[opxy::block_frames];
    for (auto& p : pitch) p = increment;
    jiantmodal::render(voice, shared, 1, output, parameters, pitch);
    double sum = 0;
    for (auto s : output) { sum += double(s) * s; const opxy::i32 a = s < 0 ? -s : s; if (a > peak) peak = a; }
    return std::sqrt(sum / opxy::block_frames) / 2147483648.0;
}
int main() {
    int bad = 0;
    const opxy::i32 all = 0x7fffffff, half = 0x40000000;
    // Every object, at three notes and every corner of the other seven controls: it sounds, stays under the peak, and never runs away (long rims beat, and the gong wakes slowly).
    for (int object = 0; object < 16; ++object)
        for (opxy::u32 increment : {3185000u, 25480000u, 203840000u})
            for (int corner = 0; corner < 128; ++corner) {
                parameters[0] = object * 0x08000000 + 0x04000000;
                for (int j = 0; j < 7; ++j) parameters[j + 1] = corner >> j & 1 ? all : 0;
                jiantmodal::initialize(voice, shared, 1 + corner);
                double first = 0, last = 0;
                for (int b = 0; b < 40; ++b) first = std::fmax(first, block(increment));
                for (int b = 0; b < 400; ++b) last = block(increment);
                if (first < 1e-4) { ++bad; std::printf("FAIL silent: object %d corner %d\n", object, corner); }
                if (last > first * (object == 10 || object == 15 ? 10 : 2.5)) { ++bad; std::printf("FAIL grows: object %d corner %d\n", object, corner); }
            }
    std::printf("peak %.3f\n", peak / 2147483648.0);
    if (peak > 1073741824) { ++bad; std::puts("FAIL above the declared peak"); }
    // The note is the first mode's: a vibraphone's A at 440 Hz crosses zero 880 times a second once its upper modes are gone.
    parameters[0] = 3 * 0x08000000 + 0x04000000;
    for (int j = 1; j < 8; ++j) parameters[j] = 0;
    parameters[1] = parameters[3] = half;
    jiantmodal::initialize(voice, shared, 1);
    int crossings = 0; opxy::i32 before = 0;
    for (int b = 0; b < 345 + 689; ++b) { block(42852281u); if (b >= 345) for (auto s : output) { crossings += (s < 0) != (before < 0); before = s; } }
    std::printf("crossings %d\n", crossings);
    if (crossings < 876 || crossings > 884) { ++bad; std::puts("FAIL out of tune"); }
    return bad ? 1 : 0;
}
