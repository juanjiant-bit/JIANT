// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
#pragma once
#include <opxy/core/Types.hpp>

namespace jiantwest {
enum class Again : opxy::u8 { once, slow, ball, clock, dice };
// A patch: the second sine's ratio (x 16), how much it bends the first, all along and with the gate; the fold, with the
// gate; how lopsided; the gate's light: how long, how much of it stays while the key is down; the pitch's drop with it;
// what strikes it again.
struct Patch { opxy::u8 ratio, fm, fme, fold, folde, bias, ring, hold, drop; Again again; };
constexpr Patch kPatches[16] = {
    {16, 0, 14, 10, 20, 0, 88, 0, 60, Again::once},         // tom
    {32, 6, 40, 20, 60, 20, 104, 0, 0, Again::once},        // pluck
    {57, 0, 90, 10, 16, 0, 80, 0, 0, Again::once},          // wood
    {23, 60, 90, 10, 10, 0, 130, 0, 0, Again::once},        // tin
    {16, 10, 30, 20, 80, 30, 110, 90, 0, Again::once},      // bass
    {8, 50, 60, 50, 70, 50, 120, 170, 0, Again::once},      // snarl
    {16, 0, 0, 70, 60, 0, 130, 150, 0, Again::once},        // owl
    {16, 40, 40, 20, 70, 60, 120, 190, 0, Again::slow},     // brass
    {16, 10, 20, 50, 90, 20, 170, 200, 0, Again::slow},     // tide
    {48, 0, 34, 14, 40, 10, 140, 0, 0, Again::once},        // harp
    {37, 110, 60, 14, 20, 20, 176, 0, 0, Again::once},      // gong
    {40, 10, 60, 16, 40, 10, 82, 0, 10, Again::ball},       // ball
    {16, 10, 40, 24, 70, 30, 76, 0, 0, Again::clock},       // ratchet
    {24, 20, 60, 20, 110, 30, 90, 0, 0, Again::dice},       // dice
    {16, 16, 0, 90, 0, 30, 200, 255, 0, Again::slow},       // drone
    {27, 130, 120, 90, 120, 60, 120, 90, 0, Again::dice},   // ruin
};
// The ratio knob, x 256 over the patch's.
constexpr opxy::u16 kRatios[9] = {64, 128, 171, 192, 256, 341, 384, 512, 768};
}
