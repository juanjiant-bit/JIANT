// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
#include "display.h"
#include "engine_dsp.h"

// The wavetable as a landscape, its frames one behind another, the one that sounds alight; at the side the same wave against itself.
// In the look of JIANT BYTE. Display code only: no audio state.
namespace jiantwave {
// where each kind of thing starts among the artwork's nodes
constexpr opxy::u32 kB = 7;
constexpr opxy::u32 kD = 18;
constexpr opxy::u32 kH = 29;
constexpr opxy::u32 kM = 46;
static constexpr const char* kNames[] = {"SAWS", "PULSE WIDTH", "SYNC", "VOCAL", "TALK", "PIPE", "GLASS", "FM", "BRIGHT", "FOLD", "STEPS", "RESONANT", "ROBOT", "CHOIR", "BELLS", "HIVE"};
static constexpr const char* kWarps[] = {"warp FM", "warp SYNC", "warp BEND", "warp MIRROR", "warp SUB", "warp FORMANT", "warp RING", "warp STEP"};
typedef opxy::draw::Frame<0, 1, 8, 16, 16> HeaderFrame;

inline void display_reset(DisplayState& state) {
    state.level = state.time = 0;
    state.since = 1 << 20;
    for (opxy::u32 k = 0; k < 4; ++k) state.a[k] = 0;
    for (opxy::u32 k = 0; k < 8; ++k) state.bar[k] = 0;
    state.key = 1;
    for (opxy::u32 k = 0; k < 8; ++k) state.glow[k] = 0, state.last[k] = 0;
    state.header.reset();
}

inline void display(DisplayState& s, const opxy::SynthScreenInput& input, Frame& frame) {
    using namespace opxy::draw;
    using opxy::i32;
    using opxy::u32;
    {   // the SDK's two pages, in this screen's own colours: each control its title, its value and a line as long as it
        HeaderFrame top;
        opxy::ui::ParameterHeader<params::kTable>(s.header).draw(input, top, 0);
        for (u32 i = 0; i < 16; ++i) frame.texts[i] = top.texts[i];
        for (u32 i = 12; i < 16; ++i) { frame.texts[i].scale = frame.texts[i].scale * 13 / 16; frame.texts[i].y += unit / 2; }      // the page that waits, smaller
        for (u32 i = 0; i < 4; ++i) opxy::draw::header(frame, i, top.header[i]);
        static constexpr opxy::u8 kHue[4] = {4, 5, 7, 9};
        const i32 page = clamp(s.header.position, 0, unit), dt = clamp(input.elapsed(), 0, 102);
        for (u32 i = 0; i < 8; ++i) {
            const u32 col = i & 3;
            const i32 raw = input.slots()[i], now = raw < 0 ? 0 : raw >> 23, shown_ = i < 4 ? unit - page : page;
            if (s.key == 1) s.last[i] = static_cast<opxy::u8>(now);
            if (s.last[i] != now) { s.last[i] = static_cast<opxy::u8>(now); s.glow[i] = 1024; }
            else s.glow[i] = static_cast<opxy::i16>(s.glow[i] > dt * 2 ? s.glow[i] - dt * 2 : 0);
            const i32 glow = s.glow[i], x = (5 + 120 * static_cast<i32>(col)) * unit, y = i < 4 ? 21 * unit - page * 7 / 2 : 37 * unit + page * 2;
            affine(frame, kH + i, Matrix{unit, 0, 0, 700, x, y}, 1, Paint::fill_and_stroke);
            affine(frame, kH + 8 + i, Matrix{8 + now * 1016 / 255, 0, 0, 800 + shown_ * 5 / 4 + glow * 2, x, y}, glow > 500 ? 13u : shown_ > 400 ? kHue[col] : 14u, Paint::fill_and_stroke);
            // turned, it feeds the drawing: a drop falls from its line to the heart of it
            if (i == col + (page > 512 ? 4u : 0u)) {
                const i32 fall = unit - glow, x0 = x + now * 110 * 4, ease = fall * fall / unit;
                affine(frame, kM + col, Matrix{glow * 3 / 2 + 8, 0, 0, glow * 3 / 2 + 8, glow ? x0 + (150 * unit - x0) / unit * ease : hidden_x * unit, glow ? y + (140 * unit - y) / unit * ease : hidden_y * unit}, glow ? kHue[col] : 0u, glow ? Paint::fill_and_stroke : Paint::keep);
            }
        }
    }
    i32 k[8];
    for (u32 i = 0; i < 8; ++i) { const i32 v = input.slots()[i]; k[i] = v < 0 ? 0 : v >> 23; }
    const auto pick = [&](u32 i, i32 n) { const i32 c = (k[i] * n + n / 2) >> 8; return c < n ? c : n - 1; };
    const i32 elapsed = clamp(input.elapsed(), 0, 102);
    const bool still = input.reducedMotion() != 0;
    const auto notes = input.heldNotes();
    const bool on = !notes || notes.value();
    const bool struck = input.noteStarted();
    if (struck) s.since = 0;
    else if (s.since < 1 << 20) s.since += elapsed;
    if (!still || s.key == 1) ++s.key;
    for (u32 p = 0; p < Frame::path_count; ++p) frame.paths[p].key = s.key;
    const auto follow = [&](i32& value, i32 to, i32 rate) { value += (to - value) * clamp(elapsed * rate, 0, 1024) / 1024; };
    follow(s.level, struck ? 1024 : on ? 760 : 0, struck ? 1024 : on ? 3 : 6);
    // its time runs with its sound: in silence it rests
    if (!still) s.time = (s.time + elapsed * (60 + s.level) / 700) % 360000;
    const i32 t = s.time;
    // points are in tenths of a pixel of the screen, squeezed a little: the foot is the floor's and the name's
    const auto fit = [](i32 y) { return 420 + (y - 400) * 125 / 128; };
    const auto put = [&](u32 p, u32 i, i32 x, i32 y) { frame.paths[p].points[i].x = x * unit / 10; frame.paths[p].points[i].y = fit(y) * unit / 10; };
    const auto show = [&](u32 p, i32 shade, bool full = false) { affine(frame, p, Matrix{unit, 0, 0, unit, 0, 0}, static_cast<u32>(shade), full ? Paint::fill_and_stroke : Paint::stroke); };
    const auto put_node = [&](u32 node, i32 x, i32 y, i32 wide, i32 tall, i32 shade, bool fill) {       // tenths of a pixel; 1024 as authored
        affine(frame, node, Matrix{clamp(wide, 8, 9000), 0, 0, clamp(tall, 8, 9000), x * unit / 10, fit(y) * unit / 10}, static_cast<u32>(shade), fill ? Paint::fill_and_stroke : Paint::stroke);
    };
    const auto dot = [&](u32 i, i32 x, i32 y, i32 r, i32 shade) { put_node(kD + i, x, y, r * 51, r * 51, shade, true); };                 // r in tenths
    const auto box = [&](u32 i, i32 x, i32 y, i32 w, i32 h, i32 shade) { put_node(kB + i, x + w / 2, y + h / 2, w * 128 / 10, h * 128 / 10, shade, true); };



    const u32 kind = static_cast<u32>(pick(0, 16));
    const dsp::Scene& q = dsp::K_SC[kind];
    const i32 table = pick(4, 11), w_ = table ? table - 1 : q.t, other = pick(5, 9), type = other ? other - 1 : q.warp & 7;
    if (struck) s.a[1] = 1024;
    follow(s.a[1], 0, 2);
    i32 mv = q.lfo == dsp::L_FALL ? s.a[1] : q.lfo == dsp::L_WAVE ? (unit + sine(t * (q.rate + 6) / 20)) / 2 : ((clamp(s.since, 0, 1 << 20) / 128 + 3) * 40503 >> 3 & 1023);
    if (still) mv = 0;
    i32 pos = k[1] * 4 + mv * q.pos / 128 * k[3] / 128;
    if (pos > 1023) pos = pos > 2046 ? 0 : 2046 - pos;
    follow(s.a[0], clamp(pos, 0, 1023), 12);
    const i32 warp = clamp(k[2] * 3 / 4 + mv * q.wm / 1024, 0, 255);
    const auto at = [&](i32 here, i32 x) {                          // frame 0 .. 1023, place 0 .. 127, warped by eye
        i32 z = x & 127;
        switch (type) {
        case dsp::W_FM: z += sine(z * 3600 / 128) * warp / 255 * 20 / unit; break;
        case dsp::W_SYNC: case dsp::W_FORMANT: z = z * (256 + warp) / 256; break;
        case dsp::W_BEND: z = z * z * warp / 255 / 128 + z * (255 - warp) / 255; break;
        case dsp::W_MIRROR: z = z > 127 - warp / 4 ? (127 - z) * 2 : z; break;
        case dsp::W_STEP: z = warp > 24 ? z / (warp / 24) * (warp / 24) : z; break;
        default: break;
        }
        z &= 127;
        if (!w_) return (sine(z * 3600 / 128) + sine(z * 7200 / 128) * clamp(here, 0, 512) / 1024 + sine(z * 18000 / 128) * clamp(here - 512, 0, 512) / 1024) / 12;
        const i32 o = dsp::K_OFF[w_ - 1], n = dsp::K_OFF[w_] - o - 1, f = clamp(here, 0, 1023) * n, a = f >> 10;
        return dsp::K_WT[o + a][z] + (dsp::K_WT[o + a + 1][z] - dsp::K_WT[o + a][z]) * (f & 1023) / 1024;
    };
    // the land, from the back: five of its frames and, where it stands among them, the one that sounds. Each hides what is behind it
    u32 slot = 0;
    const auto frame_at = [&](i32 where, bool now) {
        const i32 back = where * 620 / 1023, d = where - s.a[0], far = d < 0 ? -d : d, left = 180 + back, base = 1560 - back * 19 / 16;
        for (i32 i = 0; i < 34; ++i) {
            const i32 z = i * 127 / 33, edge = i < 3 ? i * 340 : i > 30 ? (33 - i) * 340 : 1024;
            put(slot, static_cast<u32>(i), left + i * 2480 / 33, base - at(where, z) * edge / unit * (now ? 17 + s.level / 60 : 16) / 8);
        }
        put(slot, 34, left + 2480, base + 330 - (now ? 0 : 6)); put(slot, 35, left, base + 330 - (now ? 0 : 6));
        show(slot++, now ? (s.level > 120 ? 15 : 11) : far < 170 ? 11 : where > 700 ? 10 : where > 300 ? 3 : 2, true);
    };
    bool placed = false;
    for (i32 p = 4; p >= 0; --p) {
        const i32 where = p * 1023 / 4;
        if (!placed && s.a[0] >= where) { frame_at(s.a[0], true); placed = true; }
        frame_at(where, false);
    }
    if (!placed) frame_at(s.a[0], true);
    const auto round_at = [&](i32 z) { return (at(s.a[0], z - 5) + at(s.a[0], z) * 2 + at(s.a[0], z + 5)) / 4; };                // (its corners rounded: it never goes straight back on itself)
    for (i32 i = 0; i < 36; ++i) { const i32 a = i * 1000, z = i * 128 / 36; put(6, static_cast<u32>(i), 4180 + round_at(z) * (22 + s.level / 60) / 10 + sine(a * 2) * 60 / unit, 1160 - round_at(z + 32) * (22 + s.level / 60) / 10 - sine(a * 2 + 900) * 60 / unit); }
    show(6, s.level > 300 ? 7 : 6);
    for (i32 j = 0; j < 9; ++j) { const i32 z = (t / 20 + j * 3) & 127, live = s.level * (j + 1) / 9; dot(static_cast<u32>(j), 4180 + at(s.a[0], z) * (22 + s.level / 60) / 10, 1160 - at(s.a[0], z + 32) * (22 + s.level / 60) / 10, 8 + live / 48, j == 8 ? 13 : 8); }
    for (i32 j = 0; j < 2; ++j) {                                    // the one that sounds looks at you, from under its line
        const i32 i = 14 + j * 3, back = s.a[0] * 620 / 1023;
        put_node(kD + 9 + static_cast<u32>(j), 180 + back + i * 2480 / 33, 1560 - back * 19 / 16 + 130, 1400, s.level > 820 ? 150 : 1400, 13, true);
    }
    for (i32 j = 0; j < 11; ++j) { const i32 cell = j * 1023 / 10 - s.a[0], near_ = clamp(160 - (cell < 0 ? -cell : cell), 0, 160); box(static_cast<u32>(j), 2540 + j * 118, 2115, 92, 56, near_ > 100 ? 13 : near_ > 8 ? 6 : 1); }
    text(frame, 16, 10 * unit, 217 * unit + 512, unit, kNames[kind]);
    text(frame, 17, 366 * unit, 190 * unit, unit, kWarps[type]);
    {   // the floor lights under it as it sounds
        const i32 half = clamp(s.level * 240 / unit, 0, 240), from = 240 - half, to = 240 + half;
        affine(frame, kH + 16, Matrix{clamp((to - from) * unit / 110, 8, 8000), 0, 0, 900 + s.level / 3, from * unit, 203 * unit + 512}, s.level > 30 ? (s.level > 700 ? 9u : s.level > 300 ? 7u : 5u) : 1u, Paint::fill_and_stroke);
    }
}
}
