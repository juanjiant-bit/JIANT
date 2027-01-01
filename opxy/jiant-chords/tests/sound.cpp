// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
// The machine's own sound checks, compiled for the host and run by python sdk.py test --machine <folder>.
#include "../engine.cpp"
#include <initializer_list>
#include <cstdio>
#include <cmath>

static jiantchords::Voice voice;
static jiantchords::Shared shared;
static opxy::i32 parameters[8];
static opxy::i32 output[opxy::block_frames];
static opxy::i32 peak;
static double block(opxy::u32 increment) {
    opxy::u32 pitch[opxy::block_frames];
    for (auto& p : pitch) p = increment;
    jiantchords::render(voice, shared, 1, output, parameters, pitch, opxy::Transport{1200u, 0u, true});
    double sum = 0;
    for (auto s : output) { sum += double(s) * s; const opxy::i32 a = s < 0 ? -s : s; if (a > peak) peak = a; }
    return std::sqrt(sum / opxy::block_frames) / 2147483648.0;
}
int main() {
    int bad = 0;
    // Every sound of the first knob, at four notes and every corner of the other seven: it sounds, and stays under the peak.
    for (int kind = 0; kind < 16; ++kind)
        for (opxy::u32 increment : {3185000u, 12740000u, 42852281u, 203840000u})
            for (int corner = 0; corner < 128; ++corner) {
                parameters[0] = static_cast<opxy::i32>((kind + 0.5) / 16 * 2147483647.0);
                for (int j = 0; j < 7; ++j) parameters[j + 1] = corner >> j & 1 ? 0x7fffffff : 0;
                jiantchords::initialize(voice, shared, 1 + corner);
                double most = 0;
                for (int b = 0; b < 700; ++b) most = std::fmax(most, block(increment));
                if (most < 2e-4) { ++bad; std::printf("FAIL silent: kind %d note %u corner %d (%g)\n", kind, increment, corner, most); }
            }
    std::printf("peak %.3f\n", peak / 2147483648.0);
    if (peak > 1073741824) { ++bad; std::puts("FAIL above the declared peak"); }
    return bad ? 1 : 0;
}
