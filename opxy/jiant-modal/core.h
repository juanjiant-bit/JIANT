// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
#pragma once
// MODAL, by JIANT, 2026.
#include <opxy/hardware/AudioFormat.hpp>

namespace jiantmodal {
constexpr unsigned kModes = 8;
struct Voice {
    opxy::u32 phase[kModes];
    opxy::i32 level[kModes];  // each mode's amplitude, Q31
    opxy::i32 fall[kModes];   // how much of it goes in a block, Q31
    opxy::u32 blocks, seed, waver;
    opxy::i32 low, knock;     // the mallet's low-pass and level
    opxy::i32 octave;         // the note's octaves over middle C, Q16
    opxy::u32 struck, spare;
};
struct Shared {};
}
