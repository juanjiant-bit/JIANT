// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
#include "core.h"
#include <opxy_generated/jiantdrumx/parameters.hpp>

// Nine kits of eight sounds. A key's model is its sound; its first control the kit it is taken from.
namespace jiantdrumx {
namespace {
constexpr opxy::u32 kKits = sizeof(dsp::DX_KITS) / sizeof(dsp::DX_KITS[0]);
}
void drum_defaults(opxy::u32 key, opxy::u8* model, opxy::u8* controls) {
    static constexpr opxy::u8 kDefaults[8] = {0, 64, 64, 64, 0, 64, 0, 0};
    const opxy::u32 k = key > 52u ? (key - 53u) % 24u : 0u;
    *model = static_cast<opxy::u8>(k & 7u);
    for (opxy::u32 i = 0; i < 8; ++i) controls[i] = kDefaults[i];
    controls[0] = static_cast<opxy::u8>((k >> 3) * 14u + 7u);       // three kits, eight keys each
}
void drum_select(Voice& voice, Shared&, opxy::u32, opxy::u32 model) { voice.model = model & 7u; }
void scramble_range(opxy::u32, opxy::u32 slot, opxy::u8* low, opxy::u8* high) {
    if (slot == 1 || slot == 2) { *low = 36; *high = 92; }
    if (slot == 6 || slot == 7) *high = 50;
}
const char* model_name(opxy::u32 model) {
    static const char* const kNames[8] = {"KICK", "SNARE", "CLAP", "HAT", "OPEN", "TOM", "RIM", "BELL"};
    return kNames[model & 7u];
}
const char* parameter_name(opxy::u32, opxy::u32 slot) {
    static const char* const kNames[8] = {"KIT", "TUNE", "LENGTH", "COLOR", "STRIKE", "MORPH", "DRIVE", "FOLD"};
    return kNames[slot & 7u];
}
opxy::u32 parameter_count(opxy::u32) { return 8; }
bool finished(const Voice& voice, const Shared&) { return voice.done; }

void start(Voice& voice, Shared&, opxy::u32) { voice.struck = 0; voice.done = 0; voice.age = 0; }
void initialize(Voice& voice, Shared& shared, opxy::u32 owner) {
    voice.seed = 0x2545f491u + owner * 7919u;
    voice.model = 0;
    start(voice, shared, owner);
}
void destroy(Voice&, Shared&, opxy::u32) {}

void render(Voice& voice, Shared& shared, opxy::u32, opxy::Output output, opxy::Parameters parameters, opxy::Pitch) {
    using namespace dsp;
    int32_t k[8];
    for (int i = 0; i < 8; ++i) k[i] = parameters[i] < 0 ? 0 : parameters[i] >> 24;
    const uint32_t lane = voice.model & 7u;
    if (!voice.struck) {
        voice.seed = voice.seed * 1664525u + 1013904223u;
        clear(&voice.hit, sizeof(voice.hit));
        voice.hit.rng = static_cast<int32_t>(voice.seed | 1u);
        if (lane == L_HAT) ++shared.hats;
        voice.hats = shared.hats;
        dx_trigger(&voice.hit);
        voice.struck = 1;
    }
    if (voice.done) {
        for (int i = 0; i < N; ++i) output[i] = 0;
        return;
    }
    if (lane == L_OPEN && voice.hats != shared.hats) dx_choke(&voice.hit);

    const dx_kit_t& kit = DX_KITS[static_cast<uint32_t>(k[0]) * kKits >> 7];
    const dx_lane_t& made = kit.lane[lane];
    const uint32_t full = (made.mode & 12u) == 12u;                 // a voice of the reference kit: at the full rate
    int32_t tune = (k[1] - 64) * 3, length = k[2] - 64 + (lane == L_HAT ? 14 : 0), color = k[3] - 64;
    const int32_t rv = static_cast<int32_t>(voice.seed) >> 28;
    if (lane != L_KICK) {                                           // no two hits alike, but for the kick
        tune += rv >> 1;
        color += rv >> 1;
        length += (static_cast<int32_t>(voice.seed << 4) >> 28) >> 2;
    }
    const int32_t dg = LEVEL[full ? 8u + (made.mode & 3u) : lane] * (32 + k[6] * 3 / 4) >> 5;
    const int32_t g0 = punch(voice.age) * dg >> 12, g1 = punch(voice.age + 1u) * dg >> 12;
    int32_t y[N];
    if (full) dx_ref(&made, &voice.hit, made.mode & 3u, k[5], tune, length, color, k[7], k[4], g0 > 32767 ? 32767 : g0, g1 > 32767 ? 32767 : g1, y);
    else dx_run(&made, kit.lay[lane], &voice.hit, lane, k[5], tune, length, color, k[7], k[4], g0 > 32767 ? 32767 : g0, g1 > 32767 ? 32767 : g1, y);
    // the front past the clip, where a drive can't flatten it
    const int32_t a = 12 - static_cast<int32_t>(voice.age), f0 = a > 0 ? a * a * 78 : 0, f1 = a > 1 ? (a - 1) * (a - 1) * 78 : 0;
    int32_t g = (16384 + (f0 >> 1)) << 8;
    const int32_t dg_ = ((f1 - f0) >> 1) * 4;
    for (int i = 0; i < N; ++i) {
        output[i] = clampi(y[i] * (g >> 8), -0x3fffffff, 0x3fffffff);
        g += dg_;
    }
    if (voice.age < 250u) ++voice.age;
    if (!voice.hit.live) voice.done = 1;
}
}
