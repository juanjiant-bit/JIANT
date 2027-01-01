// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
#include "display.h"
#include "engine_dsp.h"

// The instrument as a being lying on its back: its body its isotherms, the sound hole its mouth, each string as wide as it rings. At the right the amp, another one, that shouts as it is driven.
// In the look of JIANT FM. Display code only: no audio state.
namespace jiantelectric {
// where each kind of thing starts among the artwork's nodes
constexpr opxy::u32 kS = 4;
constexpr opxy::u32 kG = 12;
constexpr opxy::u32 kB = 15;
constexpr opxy::u32 kL = 16;
constexpr opxy::u32 kR = 30;
constexpr opxy::u32 kD = 34;
constexpr opxy::u32 kH = 46;
constexpr opxy::u32 kM = 63;
static constexpr const char* kNames[] = {"FINGERED BASS", "PICKED BASS", "SLAP BASS", "MUTED BASS", "UPRIGHT BASS", "CLEAN GUITAR", "CRUNCH", "PALM MUTE", "LEAD"};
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
                affine(frame, kM + col, Matrix{glow * 3 / 2 + 8, 0, 0, glow * 3 / 2 + 8, glow ? x0 + (115 * unit - x0) / unit * ease : hidden_x * unit, glow ? y + (130 * unit - y) / unit * ease : hidden_y * unit}, glow ? kHue[col] : 0u, glow ? Paint::fill_and_stroke : Paint::keep);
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
    const dsp::Style& m = dsp::K_S[pick(0, 9)];
    {   // as long as the string rings
        const i32 dead = clamp(m.mute + k[6], 0, 240);
        follow(s.level, struck ? 1024 : 0, struck ? 1024 : on ? clamp(1 + dead * dead / 5200 + (k[3] < 128 ? (128 - k[3]) / 30 : 0), 1, 12) : 12);
    }
    // its time runs with its sound: in silence it rests
    if (!still) s.time = (s.time + elapsed * (60 + s.level) / 700) % 360000;
    const i32 t = s.time;
    // points are in tenths of a pixel of the screen, squeezed a little: the foot is the floor's and the name's
    const auto fit = [](i32 y) { return 420 + (y - 400) * 125 / 128; };
    // the points of one outline at a time; it is drawn as curves between their middles
    i32 pen[31][2];
    const auto put = [&](u32, u32 i, i32 x, i32 y) { pen[i][0] = x * unit / 10; pen[i][1] = fit(y) * unit / 10; };
    const auto show = [&](u32 p, i32 shade, bool full = false) {
        constexpr i32 n = 31;
        const bool open_ = 15u >> p & 1;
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
    const auto put_node = [&](u32 node, i32 x, i32 y, i32 wide, i32 tall, i32 shade, bool fill) {       // tenths of a pixel; 1024 as authored
        affine(frame, node, Matrix{clamp(wide, 8, 9000), 0, 0, clamp(tall, 8, 9000), x * unit / 10, fit(y) * unit / 10}, static_cast<u32>(shade), fill ? Paint::fill_and_stroke : Paint::stroke);
    };
    const auto dot = [&](u32 i, i32 x, i32 y, i32 r, i32 shade) { put_node(kD + i, x, y, r * 51, r * 51, shade, true); };                 // r in tenths
    const auto oval = [&](u32 i, i32 x, i32 y, i32 rx, i32 ry, i32 shade) { put_node(kR + i, x, y, rx * 128 / 10, ry * 128 / 10, shade, false); };
    const auto box = [&](u32 i, i32 x, i32 y, i32 w, i32 h, i32 shade) { put_node(kB + i, x + w / 2, y + h / 2, w * 128 / 10, h * 128 / 10, shade, true); };
    const auto seg = [&](u32 i, i32 x0, i32 y0, i32 x1, i32 y1, i32 shade, i32 thick = 11) {            // a line, its width in tenths
        const i32 dx = x1 - x0, dy = y1 - y0, ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
        i32 len = ax > ay ? ax + ay * 3 / 8 : ay + ax * 3 / 8;
        if (len < 4) len = 4;
        len = (len + (dx * dx + dy * dy) / len) / 2;
        if (len < 4) len = 4;
        affine(frame, kL + i, Matrix{dx * unit / 320, dy * unit / 320, -dy * thick * unit / 10 / len, dx * thick * unit / 10 / len, x0 * unit / 10, fit(y0) * unit / 10}, static_cast<u32>(shade), Paint::fill_and_stroke);
    };
    const auto away = [&](u32 node) { affine(frame, node, Matrix{unit, 0, 0, unit, hidden_x * unit, hidden_y * unit}, 0, Paint::keep); };
    // the bichos' face: two eyes, shut to a line when it shouts, and a mouth
    const auto face = [&](u32 d, u32 r, i32 x, i32 y, i32 size, i32 shout, bool shut, i32 eye = 13) {
        const i32 ex = size * 34 / 100, er = size * 9 / 100 + 6;
        for (i32 j = 0; j < 2; ++j) put_node(kD + d + static_cast<u32>(j), x + (j ? ex : -ex), y - size / 10, shut ? er * 76 : er * 51, shut ? 200 : er * 51, eye, true);
        const i32 mo = clamp(shout, 0, 1024) * size / 3000;
        oval(r, x, y + size * 28 / 100 + mo / 2, size * 15 / 100 + mo / 4, mo > 6 ? mo : 5, mo > 6 ? heat(226) : heat(150));
    };

    const u32 kind = static_cast<u32>(pick(0, 9)), shape = m.bass == 2 ? 1 : 0;
    const i32 e = s.level, drive = clamp(m.drive + k[7], 0, 400), beat = clamp(s.since, 0, 1 << 20);
    const i32 cx = 1150, cy = 1310, wide = m.bass == 2 ? 158 : m.bass ? 150 : 138, shake = still ? 0 : sine(beat * 47) * e / unit * 16 / unit;
    for (i32 q = 0; q < 4; ++q) {
        static constexpr i32 kHeat[4] = {24, 84, 140, 196};
        const i32 breathe = unit + sine(t * 2 - q * 500) * (8 + e / 50) / unit + e * 30 / unit, size = breathe * wide / 100;
        put_node(kS + shape * 4 + static_cast<u32>(q), cx, cy + shake, size, size, flesh_of(kHeat[q] + e / 20), true);
        away(kS + (1 - shape) * 4 + static_cast<u32>(q));
    }
    // the neck and its frets
    const i32 x0 = cx + (m.bass == 2 ? 455 : 350) * wide / 100, x1 = 3440, half = m.bass ? 115 : 130;
    seg(0, x0, cy - half, x1, cy - half * 3 / 4, heat(60)); seg(1, x0, cy + half, x1, cy + half * 3 / 4, heat(60));
    for (i32 j = 0; j < 7; ++j) { static constexpr i32 kFret[7] = {100, 250, 390, 520, 640, 750, 850}; const i32 x = x1 - (x1 - x0) * kFret[6 - j] / 900, h = half * 3 / 4 + half * (x1 - x) / (x1 - x0) / 4; seg(2 + static_cast<u32>(j), x, cy - h, x, cy + h, heat(k[4] > 60 && j == (beat / 60) % 7 && e > 100 ? 220 : 30), 8); }
    // the strings: what was struck swings most
    const i32 ring = e * sine(beat * 61) / unit, bridge = cx - 380 * wide / 100, round_ = clamp(beat, 0, 800), pluck = clamp(4 + k[2] * 12 / 255, 4, 15);
    for (u32 p = 0; p < 4; ++p) {
        const i32 lane = static_cast<i32>(p) * 2 - 3, mine = p == (m.bass ? 2u : 1u) ? 1024 : 130;
        for (i32 i = 0; i < 31; ++i) {
            const i32 corner = i < pluck ? i * unit / pluck : (30 - i) * unit / (30 - pluck), y = (corner * (800 - round_) + sine(i * 1800 / 30) * round_) / 800;
            const i32 wob = (y * ring / unit + sine(i * 3600 / 30) * sine(beat * 122) / unit * e / unit * k[1] / 700) * mine / unit * 110 / unit;
            const i32 x = bridge + (x1 - bridge) * i / 30, pinch = half * 4 / 5 * (62 - i / 2) / 62;
            put(p, static_cast<u32>(i), x, cy + lane * pinch / 4 + wob);
        }
        show(p, mine > 500 ? (e > 500 ? 13 : heat(236)) : heat(190));
    }
    seg(9, bridge, cy - 130, bridge, cy + 130, heat(210), 22);
    // its face, looking up at the strings, and the hand
    face(0, 0, cx - 290, cy - 330 + shake, 260, e, e > 600);
    dot(2, bridge + (x1 - bridge) * pluck / 31, cy + 210 - clamp(400 - beat, 0, 400) * 2 / 5, 32, heat(236));
    for (i32 j = 0; j < 4; ++j) dot(3 + static_cast<u32>(j), x1 + 90 + j / 2 * 110, cy + (j & 1 ? 130 : -130), 22, heat(140));
    seg(10, x1, cy - 78, x1 + 260, cy - 78, heat(60)); seg(11, x1, cy + 78, x1 + 260, cy + 78, heat(60));
    seg(12, x1 + 260, cy - 78, x1 + 260, cy + 78, heat(60));
    // the amp
    const i32 loud = e * (200 + drive) / 600, ax = 4240, ay = 1270, r = 320 + loud * 70 / unit + (drive > 120 && !still ? sine(beat * 170) * loud / unit * drive / 16000 : 0);
    put_node(kG, ax, ay, r * 128 / 50, r * 128 / 50, heat(60 + loud / 12), false);
    put_node(kG + 1, ax, ay, r * 128 / 72, r * 128 / 72, heat(120 + loud / 12), false);
    put_node(kG + 2, ax, ay, r * 128 / 120, r * 128 / 120, heat(180 + loud / 20), false);
    face(7, 1, ax, ay - 10, 190, loud, loud > 500);
    box(0, ax - 360, 1800, 720, 12, heat(60));
    seg(13, ax - 360, 760, ax + 360, 760, heat(60));
    for (i32 j = 0; j < 3; ++j) dot(9 + static_cast<u32>(j), ax - 120 + j * 120, 1725, 12 + (j * 100 < drive ? 8 : 0), j * 130 < drive ? heat(226) : 1);
    oval(2, cx - 60, 2030, 4, 4, 0); oval(3, cx - 60, 2030, 4, 4, 0);
    text(frame, 16, 10 * unit, 217 * unit + 512, unit, kNames[kind]);
    {   // the floor lights under it as it sounds
        const i32 half = clamp(s.level * 240 / unit, 0, 240), from = 240 - half, to = 240 + half;
        affine(frame, kH + 16, Matrix{clamp((to - from) * unit / 110, 8, 8000), 0, 0, 900 + s.level / 3, from * unit, 203 * unit + 512}, s.level > 30 ? static_cast<u32>(heat(40 + s.level / 6)) : 1u, Paint::fill_and_stroke);
    }
}
}
