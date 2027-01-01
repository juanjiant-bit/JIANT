// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
#include "display.h"
#include "engine_dsp.h"

// A cell whose membrane is the voice's own wave, gone round: smooth as the filter shuts, spiked as the drive clips it; the ring is where the filter stands.
// In the look of JIANT FM. Display code only: no audio state.
namespace jiantanalog {
// where each kind of thing starts among the artwork's nodes
constexpr opxy::u32 kG = 4;
constexpr opxy::u32 kR = 6;
constexpr opxy::u32 kD = 10;
constexpr opxy::u32 kH = 15;
constexpr opxy::u32 kM = 32;
static constexpr const char* kNames[] = {"TWO SAWS", "PULSE", "SYNC", "RING", "FOLD", "REESE", "HOOVER", "303"};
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
    follow(s.level, struck ? 1024 : on ? 720 : 0, struck ? 1024 : on ? 3 : 6);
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

    // the bichos' face: two eyes, shut to a line when it shouts, and a mouth
    const auto face = [&](u32 d, u32 r, i32 x, i32 y, i32 size, i32 shout, bool shut, i32 eye = 13) {
        const i32 ex = size * 34 / 100, er = size * 9 / 100 + 6;
        for (i32 j = 0; j < 2; ++j) put_node(kD + d + static_cast<u32>(j), x + (j ? ex : -ex), y - size / 10, shut ? er * 76 : er * 51, shut ? 200 : er * 51, eye, true);
        const i32 mo = clamp(shout, 0, 1024) * size / 3000;
        oval(r, x, y + size * 28 / 100 + mo / 2, size * 15 / 100 + mo / 4, mo > 6 ? mo : 5, mo > 6 ? heat(226) : heat(150));
    };

    const i32 v = pick(0, 8), c = k[1], dirt = pick(6, 2), e = s.level;
    if (struck) s.a[0] = 1024;
    follow(s.a[0], 0, 1 + (255 - k[5]) * (255 - k[5]) / 5200);
    const i32 cut = k[2] * 480 / 255, open = clamp(cut + s.a[0] * k[4] / 255 * 300 / 1024, 0, 520), turns = v == dsp::V_PULSE ? 4 : v == dsp::V_HOOVER ? 6 : v == dsp::V_FOLD ? 3 : 5;
    const i32 soft = clamp(620 - open, 40, 600);
    i32 wave[64], last = 0;
    for (i32 pass = 0; pass < 2; ++pass)
        for (i32 i = 0; i < 64; ++i) {
            const i32 a = (i * 3600 * turns / 64) % 3600, up = a * 2048 / 3600 - 1024;
            i32 y;
            switch (v) {
            case dsp::V_SAW: y = (up + ((a * (256 + c / 5) / 256 + t / 4) % 3600 * 2048 / 3600 - 1024)) / 2; break;
            case dsp::V_PULSE: y = a < 1800 - c * 5 ? 900 : -700; break;
            case dsp::V_SYNC: y = ((a * (256 + c * 3) / 256) % 3600 * 2048 / 3600 - 1024) * (3600 - a) / 3600; break;
            case dsp::V_RING: y = up * sine(a * (2 + c / 60) + t) / unit; break;
            case dsp::V_FOLD: y = sine(sine(a) * (3 + c / 20)); break;
            case dsp::V_REESE: y = (up + ((a + t * 2) % 3600 * 2048 / 3600 - 1024)) / 2; break;
            case dsp::V_HOOVER: y = (a < 1500 + sine(t) / 2 ? 600 : -600) + up / 3; break;
            default: y = c > 128 ? (a < 1800 ? 800 : -600) : -up; break;
            }
            last += (y - last) * (700 - soft) / 700;
            wave[i] = last;
        }
    for (u32 q = 0; q < 4; ++q) {
        static constexpr i32 kSize[4] = {590, 440, 320, 215}, kHeat[4] = {70, 150, 190, 228}, kDeep[4] = {380, 210, 110, 60};
        for (i32 i = 0; i < 64; ++i) {
            const i32 w = wave[i], clip = w > 500 && !q ? k[7] * (i & 1) * e / 2600 : 0;
            const i32 r = kSize[q] + e * (4 - static_cast<i32>(q)) * 14 / unit + kDeep[q] * w / unit * (330 + e) / 1354 + clip, a = i * 3600 / 64 + w * (dirt ? 260 : 150) / unit + t / 6;
            put(q, static_cast<u32>(i), 2400 + sine(a) * r / unit * 11 / 10, 1280 - sine(a + 900) * r / unit * 9 / 10);
        }
        flesh(q, kHeat[q] + e * 30 / unit - 50);
    }
    face(0, 0, 2400, 1230, 250, e * 3 / 4 + 120, e > 420);
    oval(1, 2400 - 34, 1230 + 205, 26, 22, heat(210));             // its two nostrils, under the mouth as in JIANT FM
    oval(2, 2400 + 34, 1230 + 205, 26, 22, heat(210));
    const i32 ring = 420 + open * 8 / 10;
    put_node(kG, 2400, 1280, ring * 26 / 10 * 11 / 10, ring * 26 / 10 * 9 / 10, heat(40 + k[3] * 3 / 4 * s.a[0] / 1024), false);   // the cut, hot with resonance
    put_node(kG + 1, 2400, 1280, (ring + 24 + k[3] / 4) * 26 / 10 * 11 / 10, (ring + 24 + k[3] / 4) * 26 / 10 * 9 / 10, k[3] > 60 ? heat(20 + k[3] / 3) : 0, false);
    for (i32 j = 0; j < 3; ++j) {                                  // the oscillators, beating
        const i32 a = t * (3 + j) / 2 + j * 1200 + c * j * 2;
        dot(2 + static_cast<u32>(j), 2400 + sine(a) * (ring + 60) / unit * 11 / 10, 1280 - sine(a + 900) * (ring + 60) / unit * 9 / 10, 18 + e / 90, heat(150 + j * 40));
    }
    oval(3, 2400, 1230 - 20, 4, 4, 0);
    text(frame, 16, 10 * unit, 217 * unit + 512, unit, kNames[v]);
    {   // the floor lights under it as it sounds
        const i32 half = clamp(s.level * 240 / unit, 0, 240), from = 240 - half, to = 240 + half;
        affine(frame, kH + 16, Matrix{clamp((to - from) * unit / 110, 8, 8000), 0, 0, 900 + s.level / 3, from * unit, 203 * unit + 512}, s.level > 30 ? static_cast<u32>(heat(40 + s.level / 6)) : 1u, Paint::fill_and_stroke);
    }
}
}
