// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
#include "display.h"
#include "objects.h"

// The object as a being: as many lobes as it has corners, spikes as it is metal, its eight modes as nuclei round it. Struck, it squashes and shouts.
// In the look of JIANT FM. Display code only: no audio state.
namespace jiantmodal {
// where each kind of thing starts among the artwork's nodes
constexpr opxy::u32 kL = 4;
constexpr opxy::u32 kR = 8;
constexpr opxy::u32 kD = 9;
constexpr opxy::u32 kH = 20;
constexpr opxy::u32 kM = 37;
static constexpr const char* kNames[] = {"KALIMBA", "MARIMBA", "WOODBLOCK", "VIBRAPHONE", "GLOCKENSPIEL", "TUBULAR BELLS", "CHURCH BELL", "TEMPLE BOWL", "GLASS", "GAMELAN", "SLOW GONG", "PLATE", "DRUM SKIN", "STEEL PAN", "DROP", "COSMOS"};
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
                affine(frame, kM + col, Matrix{glow * 3 / 2 + 8, 0, 0, glow * 3 / 2 + 8, glow ? x0 + (240 * unit - x0) / unit * ease : hidden_x * unit, glow ? y + (128 * unit - y) / unit * ease : hidden_y * unit}, glow ? kHue[col] : 0u, glow ? Paint::fill_and_stroke : Paint::keep);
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
    {   // as long as the object rings
        const Object& object = kObjects[pick(0, 16)];
        const i32 fall = clamp((420 - object.ring - k[3]) / 24, 1, 16);
        follow(s.level, struck ? 1024 : 0, struck ? 1024 : on ? fall : fall + 5);
    }
    // its time runs with its sound: in silence it rests
    if (!still) s.time = (s.time + elapsed * (60 + s.level) / 700) % 360000;
    const i32 t = s.time;
    // points are in tenths of a pixel of the screen, squeezed a little: the foot is the floor's and the name's
    const auto fit = [](i32 y) { return 420 + (y - 400) * 125 / 128; };
    const auto put = [&](u32 p, u32 i, i32 x, i32 y) { frame.paths[p].points[i].x = x * unit / 10; frame.paths[p].points[i].y = fit(y) * unit / 10; };
    const auto show = [&](u32 p, i32 shade, bool full = false) { affine(frame, p, Matrix{unit, 0, 0, unit, 0, 0}, static_cast<u32>(shade), full ? Paint::fill_and_stroke : Paint::stroke); };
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
    // the bichos' face: two eyes, shut to a line when it shouts, and a mouth
    const auto face = [&](u32 d, u32 r, i32 x, i32 y, i32 size, i32 shout, bool shut, i32 eye = 13) {
        const i32 ex = size * 34 / 100, er = size * 9 / 100 + 6;
        for (i32 j = 0; j < 2; ++j) put_node(kD + d + static_cast<u32>(j), x + (j ? ex : -ex), y - size / 10, shut ? er * 76 : er * 51, shut ? 200 : er * 51, eye, true);
        const i32 mo = clamp(shout, 0, 1024) * size / 3000;
        oval(r, x, y + size * 28 / 100 + mo / 2, size * 15 / 100 + mo / 4, mo > 6 ? mo : 5, mo > 6 ? heat(226) : heat(150));
    };
    // a being, as a thermal camera's isotherms: `many` nested outlines, the outer one cold and spiked, the core hot
    struct Genome { i32 spikes, length, lobes, wobble, stretch, twist, ripple, fray; };
    const auto being = [&](u32 p0, u32 many, i32 cx, i32 cy, i32 r, const Genome& g, i32 warm, i32 phase, i32 squash = 0) {
        static constexpr i32 kSize[4] = {1024, 730, 480, 260}, kHeat[4] = {24, 92, 152, 206};
        constexpr i32 n = 64;
        for (u32 q = 0; q < many; ++q) {
            const u32 iso = many == 2 ? q * 2 : q;
            const i32 rad = r * (many == 2 && q ? 640 : kSize[iso]) / 1024;
            for (i32 i = 0; i < n; ++i) {
                const i32 a = i * 3600 / n;
                i32 rr = rad + rad * g.wobble / 1024 * (sine(g.lobes * a + phase) * 9 + sine((g.lobes + 2) * a - 2 * phase) * 4) / (13 * unit);
                if (!q) {
                    i32 c = sine((g.spikes * a + phase * g.twist / 8) / 2 + 900);
                    c = c * c / unit; c = c * c / unit; c = c * c / unit;
                    rr += rad * g.length / 1024 * c / unit;
                    if (g.ripple) rr += rad * g.ripple / 1024 * sine(a * 18 + 3 * phase) / (12 * unit);
                }
                if (g.fray && q < 3) rr += (static_cast<i32>((static_cast<u32>(i) * 2654435761u + static_cast<u32>(phase / 40) * 40503u) >> 24) - 128) * rad / 128 * g.fray / 5000;
                const i32 lean = !q ? g.twist * 14 * (rr - rad) / (rad + 1) : 0;                   // (the spikes' tips swept round)
                put(p0 + q, static_cast<u32>(i), cx + sine(a + lean) * rr / unit * g.stretch / 1024 * (1024 + squash) / 1024, cy - sine(a + lean + 900) * rr / unit * (1024 - squash) / 1024);
            }
            flesh(p0 + q, kHeat[iso] + warm * 44 / 1024);
        }
    };
    const u32 kind = static_cast<u32>(pick(0, 16));
    const Object& object = kObjects[kind];
    //                                     spikes, lobes, stretch of each
    static constexpr opxy::u8 kShape[16][3] = {{5, 2, 9}, {4, 2, 12}, {4, 4, 10}, {6, 2, 13}, {9, 3, 9}, {7, 2, 7}, {5, 3, 9}, {12, 5, 12}, {16, 6, 9}, {8, 4, 10}, {14, 7, 11}, {4, 4, 11}, {3, 2, 11}, {10, 5, 12}, {3, 1, 8}, {22, 3, 9}};
    const i32 e = s.level, ring = e * sine(s.since * 61 % 3600) / unit;
    const i32 squash = s.since < 1200 ? sine(s.since * 36 + 900) * (1200 - s.since) / 1200 * 260 / unit : 0;
    const Genome g = {kShape[kind][0], 60 + k[1] * 5 / 2 + e / 5, kShape[kind][1], 90 + e / 3 + k[7], kShape[kind][2] * 102, k[6] / 24, e * (100 + k[7] * 2) / 900, k[5] * e / 900};
    const i32 r = 445 + e * 60 / unit;
    being(0, 4, 2400, 1290, r, g, e, t, squash);
    face(0, 0, 2400, 1270, 210, e, e > 560);
    for (u32 m = 0; m < 8; ++m) {                                  // the modes: further out the higher, as bright as the strike wakes them
        i32 wake = sine((static_cast<i32>(m) + 1) * (k[2] * 900 / 255 + 250));
        wake = (wake < 0 ? -wake : wake) * object.level[m] / 255;
        const i32 a = static_cast<i32>(m) * 450 + t * (static_cast<i32>(m) % 3 + 1) / 3, far = 620 + object.ratio[m] / 90 + ring * wake / 9000;
        const i32 life = wake * e / unit;
        dot(2 + m, 2400 + sine(a) * clamp(far, 600, 1500) / unit * 14 / 10, 1290 - sine(a + 900) * clamp(far, 600, 1500) / unit * 7 / 12, 14 + life / 50, heat(60 + life / 5));
    }
    dot(10, 2400 + (128 - k[2]) * 3, clamp(820 - s.since * 2, 480, 820), s.since < 260 ? 34 : 10, s.since < 260 ? 13 : 2);      // the mallet
    for (i32 j = 0; j < 2; ++j) {                                  // it stands
        const i32 x = 2400 + (j ? 210 : -210), y = 1290 + r - 30;
        seg(static_cast<u32>(j) * 2, x, y, x + (j ? 80 : -80), y + 150, heat(60));
        seg(static_cast<u32>(j) * 2 + 1, x + (j ? 80 : -80), y + 150, x + (j ? 50 : -50), 2060, heat(40));
    }
    text(frame, 16, 10 * unit, 217 * unit + 512, unit, kNames[kind]);
    {   // the floor lights under it as it sounds
        const i32 half = clamp(s.level * 240 / unit, 0, 240), from = 240 - half, to = 240 + half;
        affine(frame, kH + 16, Matrix{clamp((to - from) * unit / 110, 8, 8000), 0, 0, 900 + s.level / 3, from * unit, 203 * unit + 512}, s.level > 30 ? static_cast<u32>(heat(40 + s.level / 6)) : 1u, Paint::fill_and_stroke);
    }
}
}
