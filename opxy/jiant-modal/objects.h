// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
#pragma once
#include <opxy/core/Types.hpp>

namespace jiantmodal {
enum class Habit : opxy::u8 { plain, waver, bloom, skin, drop };
// An object: its modes' ratios to the note (x 2048) and levels, how long it rings, how much sooner
// its upper modes die, how much of the mallet is heard, and what else it does.
struct Object { opxy::u16 ratio[8]; opxy::u8 level[8], ring, damp, knock; Habit habit; };
constexpr opxy::u16 r(double x) { return static_cast<opxy::u16>(x * 2048.0 + 0.5); }
constexpr Object kObjects[16] = {
    {{r(1), r(2.003), r(3.01), r(5.42), r(6.27), r(9.1), r(13.4), r(17.5)}, {255, 50, 20, 60, 90, 40, 30, 30}, 118, 40, 90, Habit::plain},  // kalimba
    {{r(1), r(3.93), r(9.24), r(10.6), r(14.2), r(16.4), r(2.01), r(6.1)}, {255, 110, 70, 30, 30, 20, 30, 20}, 88, 60, 120, Habit::plain},  // marimba
    {{r(1), r(2.71), r(5.15), r(6.02), r(8.43), r(11.2), r(13.8), r(17.1)}, {255, 190, 150, 90, 100, 70, 60, 50}, 44, 30, 200, Habit::plain},  // wood
    {{r(1), r(4.0), r(10.1), r(2.0), r(15.2), r(6.4), r(20.1), r(12.3)}, {255, 90, 40, 20, 25, 15, 15, 15}, 176, 30, 40, Habit::waver},  // vibes
    {{r(1), r(2.756), r(5.404), r(8.933), r(13.34), r(18.6), r(4.01), r(7.1)}, {255, 140, 130, 90, 60, 40, 20, 20}, 170, 22, 60, Habit::plain},  // glock
    {{r(0.997), r(2.0), r(3.0), r(4.19), r(5.41), r(6.76), r(8.2), r(9.8)}, {110, 255, 220, 190, 140, 100, 70, 50}, 192, 26, 70, Habit::plain},  // tubes
    {{r(0.5), r(1), r(1.19), r(1.503), r(2.0), r(2.51), r(3.01), r(4.17)}, {150, 230, 170, 90, 255, 110, 110, 90}, 208, 34, 70, Habit::plain},  // church
    {{r(1), r(1.0035), r(2.773), r(2.781), r(5.18), r(5.193), r(8.16), r(11.7)}, {255, 200, 160, 130, 80, 60, 40, 20}, 226, 26, 10, Habit::plain},  // bowl
    {{r(1), r(2.32), r(4.25), r(6.63), r(9.38), r(12.2), r(15.6), r(1.006)}, {255, 170, 130, 100, 70, 50, 30, 60}, 150, 18, 40, Habit::plain},  // glass
    {{r(1), r(1.011), r(2.01), r(2.76), r(4.11), r(5.43), r(7.21), r(9.1)}, {255, 190, 100, 170, 100, 90, 60, 40}, 172, 30, 110, Habit::plain},  // gamelan
    {{r(1), r(1.222), r(1.52), r(2.033), r(2.61), r(3.17), r(3.83), r(4.71)}, {255, 160, 130, 150, 150, 130, 120, 110}, 212, 24, 60, Habit::bloom},  // gong
    {{r(1), r(1.59), r(2.42), r(3.31), r(4.63), r(5.94), r(7.72), r(10.1)}, {200, 220, 200, 210, 180, 170, 150, 130}, 166, 12, 130, Habit::plain},  // plate
    {{r(1), r(1.594), r(2.136), r(2.296), r(2.653), r(2.918), r(3.156), r(3.6)}, {255, 170, 120, 90, 80, 70, 60, 50}, 66, 60, 160, Habit::skin},  // skin
    {{r(1), r(2.0), r(3.0), r(4.03), r(5.08), r(6.13), r(8.2), r(10.4)}, {255, 180, 110, 90, 60, 50, 30, 20}, 134, 34, 60, Habit::waver},  // pan
    {{r(1), r(1.98), r(3.4), r(5.2), r(7.1), r(9.3), r(11.9), r(14.6)}, {255, 60, 30, 30, 20, 20, 15, 15}, 62, 40, 60, Habit::drop},  // drop
    {{r(1), r(1.618), r(2.618), r(4.236), r(6.854), r(11.09), r(1.004), r(2.63)}, {230, 170, 200, 150, 120, 80, 180, 120}, 216, 16, 20, Habit::bloom},  // cosmos
};
}
