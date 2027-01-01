// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
#pragma once
// WHEEL, by JIANT, 2026.
#include <opxy/hardware/AudioFormat.hpp>

namespace jiantwheel {
constexpr unsigned kPartials = 8;
struct Voice {
    opxy::u32 phase[kPartials];
    opxy::i32 level[kPartials];    // each partial's level at the end of the last block, Q31
    opxy::i32 target[kPartials];   // where each is going, before they are weighed together
    opxy::u32 horn, drum;          // the two rotors
    opxy::i32 speed, struck;       // a block; the percussion, Q15
    opxy::i32 pan[4];              // both rotors in both microphones, Q15
    opxy::i32 low, click;          // the contact's low-pass and level
    opxy::u32 seed, turn, seen, fast;
};
struct Shared {};
}
