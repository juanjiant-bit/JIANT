// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
#include "display.h"
#include "patches.h"
#include <opxy/math/Exp.hpp>

// The gate as a lamp: its light a figure of the folded wave, its echoes the frames going back into the dark. At the side the fold, and what comes out.
// In the look of JIANT BYTE. Display code only: no audio state.
namespace jiantwest {
// where each kind of thing starts among the artwork's nodes
constexpr opxy::u32 kS = 3;
constexpr opxy::u32 kB = 10;
constexpr opxy::u32 kL = 22;
constexpr opxy::u32 kD = 71;
constexpr opxy::u32 kH = 81;
constexpr opxy::u32 kM = 98;
static constexpr const char* kNames[] = {"TOM", "PLUCK", "WOOD", "TIN", "BASS", "SNARL", "OWL", "BRASS", "TIDE", "HARP", "GONG", "BALL", "RATCHET", "DICE", "HUM", "RUIN"};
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
                affine(frame, kM + col, Matrix{glow * 3 / 2 + 8, 0, 0, glow * 3 / 2 + 8, glow ? x0 + (146 * unit - x0) / unit * ease : hidden_x * unit, glow ? y + (128 * unit - y) / unit * ease : hidden_y * unit}, glow ? kHue[col] : 0u, glow ? Paint::fill_and_stroke : Paint::keep);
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
    const auto seg = [&](u32 i, i32 x0, i32 y0, i32 x1, i32 y1, i32 shade, i32 thick = 11) {            // a line, its width in tenths
        const i32 dx = x1 - x0, dy = y1 - y0, ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
        i32 len = ax > ay ? ax + ay * 3 / 8 : ay + ax * 3 / 8;
        if (len < 4) len = 4;
        len = (len + (dx * dx + dy * dy) / len) / 2;
        if (len < 4) len = 4;
        affine(frame, kL + i, Matrix{dx * unit / 320, dy * unit / 320, -dy * thick * unit / 10 / len, dx * thick * unit / 10 / len, x0 * unit / 10, fit(y0) * unit / 10}, static_cast<u32>(shade), Paint::fill_and_stroke);
    };


    const u32 kind = static_cast<u32>(pick(0, 16));
    const Patch& p = kPatches[kind];
    const i32 foldKnob = k[1], again_ = pick(7, 6);
    const Again again = again_ ? static_cast<Again>(again_ - 1) : p.again;
    i32& gap = s.a[1]; i32& wait = s.a[2]; i32& peak = s.a[3]; i32& rising = s.a[0];
    if (struck) { rising = 1; peak = 32000; gap = wait = again == Again::ball ? 134 : 128; }
    if (again >= Again::ball && gap > 14 && on && peak) {            // struck again, by eye
        wait -= elapsed;
        if (wait <= 0) {
            wait += gap;
            if (again == Again::ball) { gap -= gap >> 3; peak -= peak >> 3; }
            if (again != Again::dice || (static_cast<u32>(s.key) * 2654435761u) >> 30) rising = 1;
        }
    }
    if (rising) {
        s.level += (peak / 32 + 40 - s.level) * (again == Again::slow ? clamp(elapsed * 11, 0, 1000) : 1000) / 1024;
        if (s.level >= peak / 32) rising = 0;
    } else {
        const i32 hold = on ? p.hold * 4 : 0;
        const i32 x = clamp((12 << 16) - (p.ring + k[2] * 180 / 255 - 70) * 2700 + 9600, -(8 << 16), 13 << 16);
        const i32 rate = static_cast<i32>((opxy::math::exp2Q16(x) >> 8) * static_cast<u32>((6000 + s.level * 32) >> 6) >> 14);
        if (s.level > hold) s.level -= (s.level - hold) * clamp(rate * elapsed / 6 + (elapsed ? 4 : 0), 0, 900) / 1024 + (elapsed ? 1 : 0);
    }
    s.level = clamp(s.level, 0, 1024);
    const i32 light = still ? 500 : s.level;
    for (u32 j = 0; j < 7; ++j) follow(s.bar[j], j ? s.bar[j - 1] : light, 16 - static_cast<i32>(j));
    const i32 ratio = p.ratio * kRatios[k[5] * 9 >> 8] / 256;
    const auto folds = [&](i32 e) { const i32 x = (p.fold * 40 + (p.folde * e >> 5) + foldKnob * 28) * 5 / 4 * (foldKnob + 40) / 256; return clamp(2048 + x, 2048, 24000) * 22 / 100; };
    i32 reach = folds(light);
    const i32 bias = (p.bias + k[6]) * 7, bend = (p.fm * 30 + p.fme * light / 32) * k[4] / 128 / 10;
    const auto wave_at = [&](i32 a) { return sine(sine(a + sine(a * ratio / 16) * bend / unit) * reach / unit + bias); };
    static constexpr i32 kDeep[7] = {2150, 1640, 1250, 950, 725, 550, 420};
    for (i32 j = 0; j < 7; ++j) {                                   // the frames, going back: the light runs down them
        const i32 e = s.bar[j], size = kDeep[j] + e * (150 - j * 18) / unit;
        static constexpr i32 kColor[7] = {7, 8, 9, 6, 5, 4, 3};
        put_node(kS + static_cast<u32>(j), 1460, 1290, size * 3 / 2, size, e > 60 ? kColor[j] : j & 1 ? 1 : 12, false);
    }
    for (i32 j = 0; j < 4; ++j) {                                   // and the walls between them
        const i32 sx = j & 1 ? 1 : -1, sy = j & 2 ? 1 : -1;
        seg(45 + static_cast<u32>(j), 1460 + sx * 1240, 1290 + sy * 540, 1460 + sx * 250, 1290 + sy * 108, light > 200 ? 2 : 1, 8);
    }
    for (u32 q = 0; q < 2; ++q) {                                   // the lamp: the folded wave mirrored on itself
        const i32 e = q ? s.bar[2] : light;
        reach = folds(e);
        for (i32 i = 0; i < 32; ++i) {
            const i32 a = i * 3600 / 31, y = wave_at(a) * sine(a / 2) / unit * (80 + e * 470 / unit) / unit, x = 1460 + (i * 1900 / 31 - 950) * (q ? 2 : 3) / 3;
            put(q, static_cast<u32>(i), x, 1290 - y - 3);
            put(q, static_cast<u32>(63 - i), x, 1290 + y + 3);
        }
        show(q, q ? (light > 250 ? 15 : 8) : light > 60 ? 10 : 12, light > 60);
    }
    reach = folds(light);
    for (i32 i = 0; i < 32; ++i) {                                  // the fold itself: in against out
        const i32 in = i * 2048 / 31 - 1024, y = sine(in * reach / unit + bias), x = 3000 + i * 1680 / 31;
        put(2, static_cast<u32>(i), x, 910 - y * 250 / unit);
        put(2, static_cast<u32>(63 - i), x, 910 - y * 250 / unit + 26);
    }
    show(2, 6);
    // the wave that goes out, as a comb; its playhead
    i32 top = 0;
    for (i32 j = 0; j < 44; ++j) {
        const i32 y = wave_at(j * 7200 / 44) * (260 + s.level) / 1284 * 300 / unit, x = 3020 + j * 38, up = y < 0 ? -y : y;
        if (up > top) top = up;
        seg(0 + static_cast<u32>(j), x, 1730 - (up > 6 ? y : 6), x, 1730 + (up > 6 ? y : 6) * 3 / 4, light > 300 ? 9 : 8, 9);
    }
    seg(44, 3020 + (t * 2 % 1660), 1420, 3020 + (t * 2 % 1660), 2000, light > 30 ? 13 : 1, 9);
    for (i32 j = 0; j < 8; ++j) { const i32 a = j * 450 + t / 2; dot(static_cast<u32>(j), 1460 + sine(a) * (1180 + light / 9) / unit, 1290 - sine(a + 900) * (590 + light / 40) / unit, 10 + light / 60, light > 120 ? 8 : 1); }   // moths
    for (i32 j = 0; j < 2; ++j) put_node(kD + 8 + static_cast<u32>(j), 1460 + (j ? 430 : -430), 1290, 1500, light > 820 ? 150 : 1500, 13, true);   // it looks at you, and shuts them when it is loud
    for (i32 j = 0; j < 12; ++j) box(static_cast<u32>(j), 2200 + j * 140, 2115, 110, 56, light * 12 / unit > j ? (j > 9 ? 13 : j > 6 ? 9 : j > 3 ? 8 : 7) : 1);
    text(frame, 16, 10 * unit, 217 * unit + 512, unit, kNames[kind]);
    {   // the floor lights under it as it sounds
        const i32 half = clamp(s.level * 240 / unit, 0, 240), from = 240 - half, to = 240 + half;
        affine(frame, kH + 16, Matrix{clamp((to - from) * unit / 110, 8, 8000), 0, 0, 900 + s.level / 3, from * unit, 203 * unit + 512}, s.level > 30 ? (s.level > 700 ? 9u : s.level > 300 ? 7u : 5u) : 1u, Paint::fill_and_stroke);
    }
}
}
