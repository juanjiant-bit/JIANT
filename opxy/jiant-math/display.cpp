// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
#include "display.h"
#include "engine_dsp.h"

// The formula at work: its steps as a matrix of dots with the arpeggio lit, the phase as one wave bent by the other, and what comes out.
// In the look of JIANT BYTE. Display code only: no audio state.
namespace jiantmath {
// where each kind of thing starts among the artwork's nodes
constexpr opxy::u32 kB = 4;
constexpr opxy::u32 kL = 132;
constexpr opxy::u32 kD = 173;
constexpr opxy::u32 kH = 176;
constexpr opxy::u32 kM = 193;
static constexpr const char* kNames[] = {"sin(t + tide sin t)", "fold(sin t + sin 2t)", "sin t * sin 1.5t", "sin(t + sin 3.5t)", "t [0 12 0 12 24]", "t [0 7 12 19]", "t [0 3 7 10 12]", "t [0 4 7 12 16]", "t [0 5 7 12]", "t [0 2 4 7 9]", "t [melody]", "t [..] * sin 3.6t", "fold(t) * (1 - u)", "sin(t + u sin 1.5t)", "sin(t + dice)", "storm(t)"};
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
                affine(frame, kM + col, Matrix{glow * 3 / 2 + 8, 0, 0, glow * 3 / 2 + 8, glow ? x0 + (300 * unit - x0) / unit * ease : hidden_x * unit, glow ? y + (123 * unit - y) / unit * ease : hidden_y * unit}, glow ? kHue[col] : 0u, glow ? Paint::fill_and_stroke : Paint::keep);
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
    follow(s.level, struck ? 1024 : on ? 800 : 0, struck ? 1024 : on ? 3 : 6);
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
    const dsp::Formula& f = dsp::K_F[kind];
    const i32 step = 128 * dsp::K_RATE[pick(2, 16)] / 12 + 1, at_ = s.since < 1 << 20 ? s.since : 0, n = at_ / step, u = (at_ % step) * 1024 / step;      // at 120 to the minute
    i32 v = f.shape == dsp::S_TIDE ? (unit - sine((n * 1024 + u) * 900 / 1024 + 900)) / 2 : f.shape == dsp::S_FALL ? (unit - u) * (unit - u) / unit
          : f.shape == dsp::S_RISE ? u : ((n * 4051 + 997) * 7 & 1023);
    if (still) v = 500;
    const i32 deep = (f.base + f.move * v / unit) * (90 + k[1]) / 256;
    static constexpr i32 kInner[9] = {1, 2, 3, 3, 4, 5, 6, 8, 12};
    const i32 ratio = clamp(f.ratio * kInner[k[4] * 9 >> 8] / 64, 1, 12), fold = f.fold + k[5], ring = f.ring + k[6];
    const i32 gate = unit - clamp(f.gate * k[3] / 128, 0, 250) * (unit - (unit - u) * (unit - u) / unit) / 256;
    i32 turns = ratio, calm = 400, lag = 0;                                  // (the phase is drawn with less of everything, or it is a scribble)
    const auto wave_at = [&](i32 a) {
        const i32 inner = sine(a * turns + t - lag);
        i32 w = sine(a + inner * clamp(deep, 0, calm) / 60);
        if (fold > 40) w = sine(w * clamp(fold, 0, calm) / 24);
        return w + (w * inner / unit - w) * clamp(ring, 0, 255) / 255;
    };
    // sixteen steps by eight heights
    for (i32 c = 0; c < 16; ++c) {
        const i32 slow = f.shape == dsp::S_TIDE ? (unit - sine(c * 450)) / 2 : f.shape == dsp::S_DICE ? (c * 4051 + 997) * 7 & 1023 : f.shape == dsp::S_RISE ? unit - c * 64 : c % 4 * 256;
        const i32 up = clamp(f.arp ? 5 - dsp::K_ARP[f.arp][c & 7] / 5 : slow * 7 / unit, 0, 7);
        const bool here = on && s.level > 40 && c == (n & 15);
        for (i32 r = 0; r < 8; ++r) {
            const bool lit = r == up;
            const i32 glow = lit ? (here ? 13 : 6 + (c & 3)) : r > up ? (here ? 4 : 2) : 1, grow = here ? s.level * gate / unit / 50 : 0;
            box(static_cast<u32>(c * 8 + r), 100 + c * 142 - (lit ? grow / 2 : 0), 650 + r * 158 - (lit ? grow / 2 : 0), 122 + (lit ? grow : 0), 132 + (lit ? grow : 0), glow);
        }
    }
    turns = clamp(ratio, 1, 4); calm = 52;
    const i32 px = wave_at(t), py = wave_at(t + 900);
    for (u32 q = 0; q < 4; ++q) {                                   // the phase: the wave against itself a quarter on, over where it has been
        lag = static_cast<i32>(3 - q) * 420;
        for (i32 i = 0; i < 64; ++i) {
            const i32 a = i * 3600 / 64;
            put(q, static_cast<u32>(i), 3000 + wave_at(a) * 48 / 100 * (400 + s.level) / 1424 + sine(a * 3) * 30 / unit, 1230 - wave_at(a + 900) * 48 / 100 * (400 + s.level) / 1424 - sine(a * 3 + 900) * 30 / unit);
        }
        show(q, q == 3 ? (s.level > 500 ? 7 : 6) : q == 2 ? 4 : q == 1 ? 3 : 2);
    }
    lag = 0;
    turns = ratio; calm = 400;
    // the wave that goes out, as a comb; its playhead
    i32 top = 0;
    for (i32 j = 0; j < 40; ++j) {
        const i32 y = wave_at(j * 7200 / 40) * (260 + s.level) / 1284 * 520 / unit, x = 3680 + j * 26, up = y < 0 ? -y : y;
        if (up > top) top = up;
        seg(0 + static_cast<u32>(j), x, 1290 - (up > 6 ? y : 6), x, 1290 + (up > 6 ? y : 6) * 3 / 4, j * 1024 / 40 <= u && on ? 9 : 8, 9);
    }
    seg(40, 3680 + u * 1014 / 1024, 680, 3680 + u * 1014 / 1024, 1860, on ? 13 : 12, 9);
    for (i32 j = 0; j < 2; ++j) put_node(kD + 1 + static_cast<u32>(j), 3000 + (j ? 110 : -110), 1200, 1100, s.level > 820 ? 150 : 1100, 13, true);   // it looks at you, and shuts them when it is loud
    dot(0, 3000 + px * 48 / 100 * (400 + s.level) / 1424, 1230 - py * 48 / 100 * (400 + s.level) / 1424, 34, 13);
    text(frame, 16, 10 * unit, 217 * unit + 512, unit, kNames[kind]);
    {   // the floor lights under it as it sounds
        const i32 half = clamp(s.level * 240 / unit, 0, 240), from = 240 - half, to = 240 + half;
        affine(frame, kH + 16, Matrix{clamp((to - from) * unit / 110, 8, 8000), 0, 0, 900 + s.level / 3, from * unit, 203 * unit + 512}, s.level > 30 ? (s.level > 700 ? 9u : s.level > 300 ? 7u : 5u) : 1u, Paint::fill_and_stroke);
    }
}
}
