// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
#pragma once
// STRINGS, by JIANT, 2026.
#include "engine_dsp.h"

namespace jiantelectric {
struct Voice {
    dsp::State sound;
    opxy::u32 struck, owner;
    opxy::i32 still;
};
struct Shared {};
}
