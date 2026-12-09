// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
//
// What the tools write without any library: a PNG of the picture (XRGB8888; zlib's stored blocks, no compression),
// and a 16-bit stereo WAV.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace jiant_live {

bool png_write(const std::string& file, const uint32_t* xrgb, int w, int h);

struct WavOut {
    std::vector<int16_t> pcm;                  // interleaved stereo
    void add(const float* l, const float* r, unsigned n);
    bool write(const std::string& file, uint32_t rate) const;
};

}  // namespace jiant_live
