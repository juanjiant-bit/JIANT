// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
#pragma once
#include <opxy/core/Types.hpp>

namespace jiantwheel {
enum class Move : opxy::u8 { rotor, sweep, air, swarm };
// A sound: the eight partials' ratios (x 16) and levels (0 .. 8), how it moves, the third harmonic struck at the start.
struct Sound { opxy::u8 ratio[8], level[8]; Move move; opxy::u8 perc; };
constexpr Sound kSounds[16] = {
    {{8, 24, 16, 32, 48, 64, 80, 128}, {0, 0, 8, 5, 0, 1, 0, 0}, Move::rotor, 0},        // flute
    {{8, 24, 16, 32, 48, 64, 80, 128}, {8, 8, 8, 0, 0, 0, 0, 0}, Move::rotor, 200},      // jazz
    {{8, 24, 16, 32, 48, 64, 80, 128}, {8, 7, 8, 6, 2, 0, 0, 5}, Move::rotor, 90},       // soul
    {{8, 24, 16, 32, 48, 64, 80, 128}, {8, 8, 8, 8, 7, 8, 6, 8}, Move::rotor, 0},        // full
    {{8, 24, 16, 32, 48, 64, 80, 128}, {8, 0, 3, 0, 0, 0, 0, 8}, Move::rotor, 0},        // whistle
    {{8, 24, 16, 32, 48, 64, 80, 128}, {0, 0, 7, 3, 8, 4, 7, 3}, Move::rotor, 0},        // reed
    {{16, 48, 80, 112, 144, 176, 208, 8}, {8, 6, 5, 4, 3, 3, 2, 3}, Move::rotor, 0},     // cave
    {{8, 16, 32, 48, 64, 96, 128, 160}, {5, 8, 7, 4, 6, 3, 4, 1}, Move::air, 160},       // pipes
    {{16, 32, 48, 64, 80, 96, 112, 128}, {8, 6, 6, 6, 5, 5, 5, 4}, Move::sweep, 0},      // sweep
    {{16, 32, 48, 64, 96, 128, 160, 192}, {7, 6, 5, 5, 5, 4, 4, 3}, Move::air, 0},       // air
    {{16, 32, 48, 64, 80, 96, 160, 176}, {6, 7, 8, 7, 5, 2, 3, 5}, Move::swarm, 0},      // choir
    {{16, 32, 81, 48, 113, 161, 64, 209}, {7, 4, 5, 2, 5, 4, 3, 3}, Move::air, 120},     // glass
    {{8, 16, 19, 24, 32, 40, 48, 66}, {5, 8, 4, 3, 6, 4, 4, 3}, Move::air, 140},         // bell
    {{8, 16, 24, 32, 48, 36, 72, 64}, {6, 8, 7, 5, 5, 4, 3, 3}, Move::sweep, 0},         // fifths
    {{16, 16, 16, 16, 16, 32, 32, 8}, {6, 6, 6, 6, 6, 5, 5, 5}, Move::swarm, 0},         // bees
    {{4, 8, 8, 16, 16, 24, 32, 48}, {5, 8, 7, 6, 6, 4, 5, 4}, Move::swarm, 0},           // abyss
};
constexpr opxy::i8 kDrift[8] = {-4, 1, -3, 2, -2, 3, -1, 4};
}
