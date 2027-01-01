// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
#include "display.h"
#include "sounds.h"
#include <opxy/math/Exp.hpp>

// Eight tube worms, one a drawbar, as tall as it sounds, their crowns as many tentacles as its harmonic; the rotor is the current that bends them.
// In the look of JIANT FM. Display code only: no audio state.
namespace jiantwheel {
// where each kind of thing starts among the artwork's nodes
constexpr opxy::u32 kS = 8;
constexpr opxy::u32 kL = 16;
constexpr opxy::u32 kR = 64;
constexpr opxy::u32 kD = 72;
constexpr opxy::u32 kH = 102;
constexpr opxy::u32 kM = 119;
static constexpr const char* kNames[] = {"FLUTE", "JAZZ", "SOUL", "FULL ORGAN", "WHISTLE", "REED", "CAVE", "PIPES", "COMB", "AIR", "CHOIR", "GLASS", "BELL", "FIFTHS", "BEES", "DEEP"};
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
        static constexpr opxy::u8 kHue[4] = {3, 5, 6, 8};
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
                affine(frame, kM + col, Matrix{glow * 3 / 2 + 8, 0, 0, glow * 3 / 2 + 8, glow ? x0 + (240 * unit - x0) / unit * ease : hidden_x * unit, glow ? y + (160 * unit - y) / unit * ease : hidden_y * unit}, glow ? kHue[col] : 0u, glow ? Paint::fill_and_stroke : Paint::keep);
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
    follow(s.level, struck ? 1024 : on ? 800 : 0, struck ? 1024 : on ? 2 : 6);
    // its time runs with its sound: in silence it rests
    if (!still) s.time = (s.time + elapsed * (60 + s.level) / 700) % 360000;
    const i32 t = s.time;
    // points are in tenths of a pixel of the screen, squeezed a little: the foot is the floor's and the name's
    const auto fit = [](i32 y) { return 420 + (y - 400) * 125 / 128; };
    // the points of one outline at a time; it is drawn as curves between their middles
    i32 pen[15][2];
    const auto put = [&](u32, u32 i, i32 x, i32 y) { pen[i][0] = x * unit / 10; pen[i][1] = fit(y) * unit / 10; };
    const auto show = [&](u32 p, i32 shade, bool full = false) {
        constexpr i32 n = 15;
        const bool open_ = 0u >> p & 1;
        auto& path = frame.paths[p];
        path.count = n + 1;
        const auto half = [&](i32 a, i32 b) { return Point{(pen[a][0] + pen[b][0]) / 2, (pen[a][1] + pen[b][1]) / 2}; };
        const Point first = open_ ? Point{pen[0][0], pen[0][1]} : half(n - 1, 0);
        path.commands[0] = {PathVerb::move_to, first, first};
        for (i32 i = 0; i < n; ++i) path.commands[i + 1] = {PathVerb::quadratic_to, {pen[i][0], pen[i][1]}, open_ && i == n - 1 ? Point{pen[i][0], pen[i][1]} : half(i, i + 1 < n ? i + 1 : 0)};
        affine(frame, p, Matrix{unit, 0, 0, unit, 0, 0}, static_cast<u32>(shade), full ? Paint::fill_and_stroke : Paint::stroke);
    };
    const auto heat = [](i32 h) { return clamp(2 + h * 7 / 256, 2, 8); };                          // 0 cold .. 255 hot
    const auto flesh_of = [](i32 h) { static constexpr opxy::u8 kFlesh[5] = {9, 10, 11, 12, 15}; return static_cast<i32>(kFlesh[clamp(h * 5 / 256, 0, 4)]); };   // the same, with the dark of it inside
    const auto flesh = [&](u32 p, i32 h) { show(p, flesh_of(h), true); };
    const auto put_node = [&](u32 node, i32 x, i32 y, i32 wide, i32 tall, i32 shade, bool fill) {       // tenths of a pixel; 1024 as authored
        affine(frame, node, Matrix{clamp(wide, 8, 9000), 0, 0, clamp(tall, 8, 9000), x * unit / 10, fit(y) * unit / 10}, static_cast<u32>(shade), fill ? Paint::fill_and_stroke : Paint::stroke);
    };
    const auto dot = [&](u32 i, i32 x, i32 y, i32 r, i32 shade) { put_node(kD + i, x, y, r * 51, r * 51, shade, true); };                 // r in tenths
    const auto oval = [&](u32 i, i32 x, i32 y, i32 rx, i32 ry, i32 shade) { put_node(kR + i, x, y, rx * 128 / 10, ry * 128 / 10, shade, false); };
    const auto seg = [&](u32 i, i32 x0, i32 y0, i32 x1, i32 y1, i32 shade, i32 thick = 11) {            // a line, its width in tenths
        const i32 dx = x1 - x0, dy = y1 - y0, ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
        i32 len = ax > ay ? ax + ay * 3 / 8 : ay + ax * 3 / 8;
        if (len < 4) len = 4;
        len = (len + (dx * dx + dy * dy) / len) / 2;
        if (len < 4) len = 4;
        affine(frame, kL + i, Matrix{dx * unit / 320, dy * unit / 320, -dy * thick * unit / 10 / len, dx * thick * unit / 10 / len, x0 * unit / 10, fit(y0) * unit / 10}, static_cast<u32>(shade), Paint::fill_and_stroke);
    };
    const auto away = [&](u32 node) { affine(frame, node, Matrix{unit, 0, 0, unit, hidden_x * unit, hidden_y * unit}, 0, Paint::keep); };


    const u32 kind = static_cast<u32>(pick(0, 16));
    const Sound& sound = kSounds[kind];
    const i32 bars = k[1] - 128, depth = k[3], turning = k[2];
    const i32 aim = turning > 5 ? static_cast<i32>((opxy::math::exp2Q16(turning * 1600) * 7u >> 10) * 45u >> 6) : 0;     // tenths of a degree a second
    if (s.key <= 2) s.a[0] = aim;
    s.a[0] += (aim - s.a[0]) * elapsed / 380;
    if (!still) s.a[1] = (s.a[1] + s.a[0] * elapsed / unit) % 36000;
    const i32 rotor = s.a[1];
    if (struck) s.a[2] = 1024;
    follow(s.a[2], 0, 5);
    for (u32 b = 0; b < 8; ++b) {
        const i32 n = static_cast<i32>(b);
        i32 x = sound.level[b] * 32;
        if (x || bars > 0) x = clamp(x + (sound.ratio[b] > 28 ? bars * 2 : bars >> 2), 0, 256);
        const i32 drawn = x;
        if (sound.move == Move::sweep) { const i32 c = n * 128 - ((sine(rotor) + unit) >> 1); x = x * (unit - clamp((c < 0 ? -c : c) * 3 * depth / 128, 0, 900)) / unit; }
        else if (sound.move != Move::rotor && b) x = x * clamp(750 + sine((rotor * (n + 2) + n * 745) % 36000) * depth / 256, 120, 1200) / unit;
        if (b == 4) x += s.a[2] * sound.perc / 1024 * k[4] / 128;
        x = clamp(x, 0, 256) * (300 + s.level) / 1324;
        follow(s.bar[b], x, 12);
        const i32 v = s.bar[b], tall = 140 + v * 1100 / 256, foot = 560 + 520 * n, hot = v * s.level / 256;
        i32 hx = 0, hy = 0;
        for (i32 i = 0; i < 8; ++i) {                                // its two walls and its top, bent by the current, more the higher
            const i32 up = (i < 7 ? i : 6) * unit / 6, far = i * 5 / 2, bend = sine(rotor - far * 90 + n * 260) * (up * up / unit) / unit * (40 + depth * 9 / 10) / unit
                                               + sine(t * 4 + far * 700 + n * 900) * up / unit * v * (sound.ratio[b] > 28 ? 26 : 10) / 256 / unit;
            const i32 supple = clamp(tall * 5 / 4, 0, unit), y = 2070 - (tall + 50) * up / unit, half = i < 2 ? 66 : 50;
            hx = foot + bend * supple / unit; hy = y;
            if (i == 7) { put(b, 7, hx, y - 40); break; }
            put(b, static_cast<u32>(i), hx - half, y);
            put(b, static_cast<u32>(14 - i), hx + half, y);
        }
        flesh(b, 30 + hot * 190 / unit);
        seg(40 + b, foot - 75, 1860, foot + 75, 1860, heat(160));
        const i32 cy = hy - 70;
        put_node(kS + b, hx, cy, 92 * 64 / 25, 82 * 64 / 25, flesh_of(170 + hot / 11), true);
        dot(b * 3, hx - 32, cy - 12, hot > 700 ? 9 : 14, 13);
        dot(b * 3 + 1, hx + 32, cy - 12, hot > 700 ? 9 : 14, 13);
        oval(b, hx, cy + 34, 14 + hot / 80, 6 + hot / 40, heat(hot > 300 ? 255 : 190)); dot(b * 3 + 2, hx, cy, 3, 0);
        const i32 crown = clamp(sound.ratio[b] / 20 + 1, 1, 5);
        for (i32 j = 0; j < 5; ++j) {
            if (j >= crown) { away(kL + b * 5 + static_cast<u32>(j)); continue; }
            const i32 a = (j * 2 - crown + 1) * 220 + sine(rotor + j * 500) * depth / 900;
            seg(b * 5 + static_cast<u32>(j), hx + sine(a) * 84 / unit, cy - sine(a + 900) * 76 / unit, hx + sine(a) * (130 + hot / 14) / unit, cy - sine(a + 900) * (125 + hot / 14) / unit, heat(210), 9);
        }
        char digit[2] = {static_cast<char>('0' + clamp((drawn + 16) / 32, 0, 8)), 0};
        text(frame, 16 + b, (54 + 52 * n) * unit, 200 * unit, unit, digit);
    }
    for (u32 j = 0; j < 6; ++j) {                                    // the click: bubbles
        const i32 rise = clamp(s.since, 0, 400) * 2 + static_cast<i32>(j) * 90, live = s.since < 400 ? k[5] : 0;
        dot(24 + j, 700 + static_cast<i32>(j) * 620 + sine(rise * 6) * 20 / unit, 1900 - rise, live > 20 ? 8 + live / 20 : 3, live > 20 ? heat(40) : 0);
    }
    text(frame, 24, 10 * unit, 217 * unit + 512, unit, kNames[kind]);
    {   // the floor lights under it as it sounds
        const i32 half = clamp(s.level * 240 / unit, 0, 240), from = 240 - half, to = 240 + half;
        affine(frame, kH + 16, Matrix{clamp((to - from) * unit / 110, 8, 8000), 0, 0, 900 + s.level / 3, from * unit, 203 * unit + 512}, s.level > 30 ? static_cast<u32>(heat(40 + s.level / 6)) : 1u, Paint::fill_and_stroke);
    }
}
}
