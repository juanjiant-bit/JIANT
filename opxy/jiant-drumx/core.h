// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
#pragma once
// DRUM-X, by JIANT, 2026.
#include "engine_dsp.h"

namespace jiantdrumx {
struct Voice {
    dsp::dx_voice_t hit;
    opxy::u32 model, seed, age, hats;
    opxy::u8 struck, done, spare[2];
};
struct Shared { opxy::u32 hats; };   // the closed hats struck so far: an open one stops at the next

void drum_defaults(opxy::u32 key, opxy::u8* model, opxy::u8* controls);
void drum_select(Voice&, Shared&, opxy::u32 owner, opxy::u32 model);
void scramble_range(opxy::u32 model, opxy::u32 slot, opxy::u8* low, opxy::u8* high);
const char* model_name(opxy::u32 model);
const char* parameter_name(opxy::u32 model, opxy::u32 slot);
opxy::u32 parameter_count(opxy::u32 model);
bool finished(const Voice& voice, const Shared& shared);
}
