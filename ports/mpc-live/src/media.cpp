// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
#include "media.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace jiant_live {

namespace {
uint32_t crc32(const uint8_t* p, size_t n, uint32_t c = 0)
{
    static uint32_t table[256];
    if (!table[1])
        for (uint32_t i = 0; i < 256; ++i) {
            uint32_t v = i;
            for (int k = 0; k < 8; ++k)
                v = v & 1 ? 0xEDB88320u ^ (v >> 1) : v >> 1;
            table[i] = v;
        }
    c = ~c;
    for (size_t i = 0; i < n; ++i)
        c = table[(c ^ p[i]) & 255] ^ (c >> 8);
    return ~c;
}
void be32(std::vector<uint8_t>& b, uint32_t v)
{
    for (int s = 24; s >= 0; s -= 8)
        b.push_back(uint8_t(v >> s));
}
void chunk(std::vector<uint8_t>& out, const char* type, const std::vector<uint8_t>& data)
{
    be32(out, uint32_t(data.size()));
    size_t at = out.size();
    out.insert(out.end(), type, type + 4);
    out.insert(out.end(), data.begin(), data.end());
    be32(out, crc32(out.data() + at, out.size() - at));
}
}  // namespace

bool png_write(const std::string& file, const uint32_t* xrgb, int w, int h)
{
    std::vector<uint8_t> raw;
    raw.reserve(size_t(h) * (size_t(w) * 3 + 1));
    for (int y = 0; y < h; ++y) {
        raw.push_back(0);
        for (int x = 0; x < w; ++x) {
            uint32_t v = xrgb[y * w + x];
            raw.push_back(uint8_t(v >> 16));
            raw.push_back(uint8_t(v >> 8));
            raw.push_back(uint8_t(v));
        }
    }
    std::vector<uint8_t> z {0x78, 0x01};
    uint32_t a = 1, b = 0;
    for (uint8_t v : raw) {
        a = (a + v) % 65521;
        b = (b + a) % 65521;
    }
    for (size_t at = 0; at < raw.size() || at == 0;) {
        size_t n = std::min<size_t>(65535, raw.size() - at);
        bool last = at + n >= raw.size();
        z.push_back(last ? 1 : 0);
        z.push_back(uint8_t(n));
        z.push_back(uint8_t(n >> 8));
        z.push_back(uint8_t(~n));
        z.push_back(uint8_t(~n >> 8));
        z.insert(z.end(), raw.begin() + long(at), raw.begin() + long(at + n));
        at += n;
        if (last)
            break;
    }
    be32(z, b << 16 | a);
    std::vector<uint8_t> out {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A}, ihdr;
    be32(ihdr, uint32_t(w));
    be32(ihdr, uint32_t(h));
    ihdr.insert(ihdr.end(), {8, 2, 0, 0, 0});
    chunk(out, "IHDR", ihdr);
    chunk(out, "IDAT", z);
    chunk(out, "IEND", {});
    FILE* f = std::fopen(file.c_str(), "wb");
    if (!f)
        return false;
    bool ok = std::fwrite(out.data(), 1, out.size(), f) == out.size();
    return std::fclose(f) == 0 && ok;
}

void WavOut::add(const float* l, const float* r, unsigned n)
{
    for (unsigned i = 0; i < n; ++i) {
        pcm.push_back(int16_t(std::lrint(std::clamp(l[i], -1.0f, 1.0f) * 32767.0f)));
        pcm.push_back(int16_t(std::lrint(std::clamp(r[i], -1.0f, 1.0f) * 32767.0f)));
    }
}

bool WavOut::write(const std::string& file, uint32_t rate) const
{
    FILE* f = std::fopen(file.c_str(), "wb");
    if (!f)
        return false;
    uint32_t bytes = uint32_t(pcm.size() * 2);
    auto le = [&](uint32_t v, int n) { for (int i = 0; i < n; ++i) std::fputc(int(v >> (8 * i)) & 255, f); };
    std::fwrite("RIFF", 1, 4, f); le(36 + bytes, 4); std::fwrite("WAVEfmt ", 1, 8, f);
    le(16, 4); le(1, 2); le(2, 2); le(rate, 4); le(rate * 4, 4); le(4, 2); le(16, 2);
    std::fwrite("data", 1, 4, f); le(bytes, 4);
    bool ok = std::fwrite(pcm.data(), 2, pcm.size(), f) == pcm.size();
    return std::fclose(f) == 0 && ok;
}

}  // namespace jiant_live
