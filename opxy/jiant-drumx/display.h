// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
#pragma once
#include <opxy_generated/jiantdrumx/parameters.hpp>
#include <opxy/ui/MachineScreen.hpp>
#include <opxy/ui/ParameterHeader.hpp>
#include <opxy/ui/PageHeader.hpp>

namespace jiantdrumx {
struct DisplayState {
    opxy::i32 level;              // the note's, by eye, 0 .. 1024
    opxy::i32 since, time;        // since the note, 1024 a second; the drawing's own time
    opxy::i32 a[4], bar[8];       // the drawing's own
    opxy::u32 key;
    opxy::i16 glow[8];            // each control, as it is turned
    opxy::u8 last[8];
    opxy::draw::PageHeader header;
};
}
