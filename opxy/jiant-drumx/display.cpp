// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
#include "display.h"


// The kit as a colony: eight of them stood where a kit has its drums, each squashed and shouting as it is struck, its heat going out.
// In the look of JIANT FM. Display code only: no audio state.
namespace jiantdrumx {
// where each kind of thing starts among the artwork's nodes
constexpr opxy::u32 kS = 0;
constexpr opxy::u32 kG = 24;
constexpr opxy::u32 kL = 27;
constexpr opxy::u32 kR = 47;
constexpr opxy::u32 kD = 55;
constexpr opxy::u32 kH = 81;
constexpr opxy::u32 kM = 98;
static constexpr const char* kNames[] = {"DRUM-X", "909", "808", "LO-FI", "INDUSTRIAL", "ACOUSTIC", "DUB", "TECHNO", "BREAKS"};
// kick, snare, clap, hat, open hat, tom, rim, bell: where, how wide, how tall, tenths of a pixel; how fast each cools
struct Seat { opxy::i16 x, y; opxy::u16 wide, tall; opxy::u8 cool, heat; };
static constexpr Seat kSeats[8] = {{2330, 1560, 520, 480, 4, 40}, {1420, 1560, 330, 250, 7, 60}, {1560, 860, 250, 240, 8, 80}, {760, 1090, 300, 130, 14, 100}, {3960, 980, 380, 150, 3, 100}, {3260, 1590, 340, 300, 4, 50}, {700, 1690, 170, 200, 12, 90}, {3040, 900, 210, 230, 5, 110}};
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

inline void display(DisplayState& s, const opxy::KitScreenInput& input, Frame& frame) {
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
                affine(frame, kM + col, Matrix{glow * 3 / 2 + 8, 0, 0, glow * 3 / 2 + 8, glow ? x0 + (233 * unit - x0) / unit * ease : hidden_x * unit, glow ? y + (156 * unit - y) / unit * ease : hidden_y * unit}, glow ? kHue[col] : 0u, glow ? Paint::fill_and_stroke : Paint::keep);
            }
        }
    }
    i32 k[8];
    for (u32 i = 0; i < 8; ++i) { const i32 v = input.slots()[i]; k[i] = v < 0 ? 0 : v >> 23; }
    const auto pick = [&](u32 i, i32 n) { const i32 c = (k[i] * n + n / 2) >> 8; return c < n ? c : n - 1; };
    const i32 elapsed = clamp(input.elapsed(), 0, 102);
    const bool still = input.reducedMotion() != 0;
    const bool on = true;
    const bool struck = input.noteStarted();
    if (struck) s.since = 0;
    else if (s.since < 1 << 20) s.since += elapsed;
    if (!still || s.key == 1) ++s.key;
    for (u32 p = 0; p < Frame::path_count; ++p) frame.paths[p].key = s.key;
    const auto follow = [&](i32& value, i32 to, i32 rate) { value += (to - value) * clamp(elapsed * rate, 0, 1024) / 1024; };
    for (u32 i = 0; i < 8; ++i) follow(s.bar[i], 0, kSeats[i].cool * 2 / 3 * (300 - k[2]) / 172);
    if (struck) { s.a[0] = static_cast<i32>((input.triggerKey() ? input.triggerModel() : input.model()) & 7u); s.bar[s.a[0]] = 1024; }
    s.level = s.bar[s.a[0]];
    // its time runs with its sound: in silence it rests
    if (!still) s.time = (s.time + elapsed * (60 + s.level) / 700) % 360000;
    const i32 t = s.time;
    // points are in tenths of a pixel of the screen, squeezed a little: the foot is the floor's and the name's
    const auto fit = [](i32 y) { return 420 + (y - 400) * 125 / 128; };
    const auto heat = [](i32 h) { return clamp(2 + h * 7 / 256, 2, 8); };                          // 0 cold .. 255 hot
    const auto flesh_of = [](i32 h) { static constexpr opxy::u8 kFlesh[5] = {9, 10, 11, 12, 15}; return static_cast<i32>(kFlesh[clamp(h * 5 / 256, 0, 4)]); };   // the same, with the dark of it inside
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
    // the bichos' face: two eyes, shut to a line when it shouts, and a mouth
    const auto face = [&](u32 d, u32 r, i32 x, i32 y, i32 size, i32 shout, bool shut, i32 eye = 13) {
        const i32 ex = size * 34 / 100, er = size * 9 / 100 + 6;
        for (i32 j = 0; j < 2; ++j) put_node(kD + d + static_cast<u32>(j), x + (j ? ex : -ex), y - size / 10, shut ? er * 76 : er * 51, shut ? 200 : er * 51, eye, true);
        const i32 mo = clamp(shout, 0, 1024) * size / 3000;
        oval(r, x, y + size * 28 / 100 + mo / 2, size * 15 / 100 + mo / 4, mo > 6 ? mo : 5, mo > 6 ? heat(226) : heat(150));
    };

    const u32 kit = static_cast<u32>(pick(0, 9));
    const i32 grit = (k[6] + k[7]) / 2;
    u32 line = 0;
    for (u32 i = 0; i < 8; ++i) {
        const Seat& seat = kSeats[i];
        const i32 e = s.bar[i], mine = static_cast<u32>(s.a[0]) == i ? 1 : 0, age = mine ? clamp(s.since, 0, 2000) : 2000;
        const i32 wobble = still || !mine ? 0 : sine(age * (i == 0 || i == 5 ? 24 : 60) + 900) * e / unit;         // squashed, then it rings
        const i32 sx = 1024 + wobble * 210 / unit, sy = 1024 - wobble * 240 / unit, tune = 1100 - (k[1] - 128) * 2 / 3;
        const i32 breathe = sine(t * 2 + static_cast<i32>(i) * 800) * 18 / unit, rattle = grit && mine ? sine(age * 130) * e / unit * grit / 3000 : 0;
        const i32 x = seat.x + rattle * 10, y = seat.y + (i == 0 || i == 1 || i == 5 || i == 6 ? wobble * seat.tall / 4000 : sine(age * 20) * e / unit * 40 / unit);
        for (u32 q = 0; q < 3; ++q)
            put_node(kS + q * 8 + i, x, y, (seat.wide * 128 / 50 + breathe) * sx / 1024 * tune / 1100, (seat.tall * 128 / 50 + breathe) * sy / 1024 * tune / 1100, flesh_of((q == 0 ? 10 : q == 1 ? 70 : 130) + seat.heat / 3 + e * 70 / unit), true);
        const i32 small = seat.wide < seat.tall * 2 ? (seat.wide < seat.tall ? seat.wide : seat.tall) * 7 / 10 : seat.tall * 9 / 8;
        face(i * 2, i, x, y - small / 12, small, e, e > 500);
        // what holds it
        const i32 foot = y + seat.tall * 9 / 10;
        if (i == 6) { away(kL + line++); away(kL + line++); continue; }
        if (i == 0 || i == 1 || i == 5) { seg(line++, x - seat.wide / 2, foot - 20, x - seat.wide * 5 / 8, 2055, heat(44)); seg(line++, x + seat.wide / 2, foot - 20, x + seat.wide * 5 / 8, 2055, heat(44)); }
        else { const i32 base = i == 2 ? 1290 : i == 7 ? 1290 : 2055; seg(line++, seat.x, foot, seat.x, base, heat(44)); if (base > 2000) seg(line++, seat.x - 110, 2055, seat.x, 1900, heat(44)); else seg(line++, seat.x - 70, base, seat.x + 70, base, heat(44)); }
    }
    seg(16, 3960, 1900, 4070, 2055, heat(44)); seg(17, 760, 1900, 870, 2055, heat(44)); away(kL + 18); away(kL + 19);
    const Seat& last = kSeats[s.a[0]];
    for (i32 j = 0; j < 3; ++j) {                                   // the air it pushes
        const i32 far = clamp(s.since * 2 - j * 170, 0, 1500), live = s.level - far / 2, r = last.wide * 9 / 10 + far * 3 / 10;
        put_node(kG + static_cast<u32>(j), last.x, last.y, r * 128 / 50, r * 128 / 50 * 3 / 4, live > 60 && far ? heat(live / 6) : 0, false);
    }
    for (i32 j = 0; j < 10; ++j) {                                  // sparks: the strike, the drive
        const i32 a = j * 360 + s.a[0] * 130, far = last.wide + clamp(s.since, 0, 900) * (3 + j % 3) / 5, live = s.since < 900 ? (900 - s.since) * (60 + k[4]) / 255 : 0;
        dot(16 + static_cast<u32>(j), last.x + sine(a) * far / unit, last.y - sine(a + 900) * far * 3 / 4 / unit, live > 40 ? 10 + live / 50 : 3, live > 40 ? heat(226) : 0);
    }
    text(frame, 16, 10 * unit, 217 * unit + 512, unit, kNames[kit]);
    {   // the floor lights under it as it sounds
        const i32 half = clamp(s.level * 240 / unit, 0, 240), from = 240 - half, to = 240 + half;
        affine(frame, kH + 16, Matrix{clamp((to - from) * unit / 110, 8, 8000), 0, 0, 900 + s.level / 3, from * unit, 203 * unit + 512}, s.level > 30 ? static_cast<u32>(heat(40 + s.level / 6)) : 1u, Paint::fill_and_stroke);
    }
}
}
