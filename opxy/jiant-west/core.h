// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
#pragma once
// WEST, by JIANT, 2026.
#include <opxy/hardware/AudioFormat.hpp>

namespace jiantwest {
struct Voice {
    opxy::u32 phase, modulator, seed, wobble;
    opxy::i32 light, open, peak;     // the gate's light, Q30, the same in Q15, and how far this strike takes it, Q15
    opxy::i32 fold, bend, last;      // the fold and the bend as they were; the last sample folded
    opxy::i32 wait, gap;             // blocks to the next strike, Q8, and between them
    opxy::i32 pole1, pole2, still;   // the gate's poles and what the fold leaves standing
    opxy::i32 octave;                // the note's octaves over middle C, Q16
    opxy::u32 struck, rising;
    opxy::u32 spare[6];
};
struct Shared {};
}
