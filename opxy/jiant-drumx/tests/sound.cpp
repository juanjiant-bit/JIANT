// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
// The machine's own sound checks, compiled for the host and run by python sdk.py test --machine <folder>.
#include "../engine.cpp"
#include <cstdio>
#include <cmath>

static jiantdrumx::Voice voice;
static jiantdrumx::Shared shared;
static opxy::i32 parameters[8];
static opxy::i32 output[opxy::block_frames];
static opxy::i32 peak;
static double block() {
    opxy::u32 pitch[opxy::block_frames];
    for (auto& p : pitch) p = 24312701u;
    jiantdrumx::render(voice, shared, 1, output, parameters, pitch);
    double sum = 0;
    for (auto s : output) { sum += double(s) * s; const opxy::i32 a = s < 0 ? -s : s; if (a > peak) peak = a; }
    return std::sqrt(sum / opxy::block_frames) / 2147483648.0;
}
int main() {
    int bad = 0;
    // Every sound of every kit at every corner of the other seven controls: it sounds, stays under the peak, and ends.
    for (unsigned model = 0; model < 8; ++model)
        for (int kit = 0; kit < 9; ++kit)
            for (int corner = 0; corner < 128; ++corner) {
                parameters[0] = (kit * 14 + 7) << 24;
                for (int j = 0; j < 7; ++j) parameters[j + 1] = corner >> j & 1 ? 0x7fffffff : 0;
                jiantdrumx::initialize(voice, shared, 1 + corner);
                jiantdrumx::drum_select(voice, shared, 1, model);
                double most = 0;
                int b = 0;
                for (; b < 12000 && !jiantdrumx::finished(voice, shared); ++b) most = std::fmax(most, block());
                if (most < 1e-3) { ++bad; std::printf("FAIL silent: model %u kit %d corner %d (%g)\n", model, kit, corner, most); }
                if (b >= 12000) { ++bad; std::printf("FAIL never ends: model %u kit %d corner %d\n", model, kit, corner); }
            }
    std::printf("peak %.3f\n", peak / 2147483648.0);
    if (peak > 1073741824) { ++bad; std::puts("FAIL above the declared peak"); }
    return bad ? 1 : 0;
}
