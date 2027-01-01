// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
// The machine's own sound checks, compiled for the host and run by python sdk.py test --machine <folder>.
#include "../engine.cpp"
#include <initializer_list>
#include <cstdio>
#include <cmath>

static jiantwheel::Voice voice;
static jiantwheel::Shared shared;
static opxy::i32 parameters[8];
static opxy::i32 output[opxy::block_frames * 2];
static opxy::i32 peak;
static double block(opxy::u32 increment) {
    opxy::u32 pitch[opxy::block_frames];
    for (auto& p : pitch) p = increment;
    jiantwheel::render(voice, shared, 1, output, parameters, pitch);
    double sum = 0;
    for (auto s : output) { sum += double(s) * s; const opxy::i32 a = s < 0 ? -s : s; if (a > peak) peak = a; }
    return std::sqrt(sum / (2 * opxy::block_frames)) / 2147483648.0;
}
int main() {
    int bad = 0;
    const opxy::i32 all = 0x7fffffff, half = 0x40000000;
    // Every sound, at three notes and every corner of the other seven knobs: under the peak, and sounding unless its bars are all in.
    for (int sound = 0; sound < 16; ++sound)
        for (opxy::u32 increment : {3185000u, 25480000u, 203840000u})
            for (int corner = 0; corner < 128; ++corner) {
                parameters[0] = sound * 0x08000000 + 0x04000000;
                for (int j = 0; j < 7; ++j) parameters[j + 1] = corner >> j & 1 ? all : 0;
                jiantwheel::initialize(voice, shared, 1 + corner);
                double most = 0;
                for (int b = 0; b < 400; ++b) most = std::fmax(most, block(increment));
                if (most < 1e-3) { ++bad; std::printf("FAIL silent: sound %d corner %d\n", sound, corner); }
            }
    std::printf("peak %.3f\n", peak / 2147483648.0);
    if (peak > 1073741824) { ++bad; std::puts("FAIL above the declared peak"); }
    // A flute with its upper bars in is the 8' alone: A at 440 Hz crosses zero 880 times a second.
    parameters[0] = 0x04000000;
    for (int j = 1; j < 8; ++j) parameters[j] = 0;
    parameters[7] = half;
    jiantwheel::initialize(voice, shared, 1);
    int crossings = 0; opxy::i32 before = 0;
    for (int b = 0; b < 345 + 689; ++b) { block(42852281u); if (b >= 345) for (int i = 0; i < 128; i += 2) { crossings += (output[i] < 0) != (before < 0); before = output[i]; } }
    std::printf("crossings %d\n", crossings);
    if (crossings < 876 || crossings > 884) { ++bad; std::puts("FAIL out of tune"); }
    return bad ? 1 : 0;
}
