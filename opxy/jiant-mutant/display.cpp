// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
#include "display.h"
#include "engine_dsp.h"

// The mutant: a spiked body with a mouth that says the gesture in time, all teeth; the sixteen steps of its pattern at the side.
// In the look of JIANT FM. Display code only: no audio state.
namespace jiantmutant {
// where each kind of thing starts among the artwork's nodes
constexpr opxy::u32 kB = 4;
constexpr opxy::u32 kL = 20;
constexpr opxy::u32 kR = 36;
constexpr opxy::u32 kD = 39;
constexpr opxy::u32 kH = 44;
constexpr opxy::u32 kM = 61;
static constexpr const char* kNames[] = {"YOY", "WUB", "GROWL", "RIDDIM", "METAL", "CRUSH", "OI BOI", "SQUELCH", "WOW", "YOYO", "STUTTER", "DROP", "BELL", "RISE", "LOW PASS", "NERVE"};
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
                affine(frame, kM + col, Matrix{glow * 3 / 2 + 8, 0, 0, glow * 3 / 2 + 8, glow ? x0 + (220 * unit - x0) / unit * ease : hidden_x * unit, glow ? y + (130 * unit - y) / unit * ease : hidden_y * unit}, glow ? kHue[col] : 0u, glow ? Paint::fill_and_stroke : Paint::keep);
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
    follow(s.level, struck ? 1024 : on ? 880 : 0, struck ? 1024 : on ? 3 : 6);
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
    const auto box = [&](u32 i, i32 x, i32 y, i32 w, i32 h, i32 shade) { put_node(kB + i, x + w / 2, y + h / 2, w * 128 / 10, h * 128 / 10, shade, true); };
    const auto seg = [&](u32 i, i32 x0, i32 y0, i32 x1, i32 y1, i32 shade, i32 thick = 11) {            // a line, its width in tenths
        const i32 dx = x1 - x0, dy = y1 - y0, ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
        i32 len = ax > ay ? ax + ay * 3 / 8 : ay + ax * 3 / 8;
        if (len < 4) len = 4;
        len = (len + (dx * dx + dy * dy) / len) / 2;
        if (len < 4) len = 4;
        affine(frame, kL + i, Matrix{dx * unit / 320, dy * unit / 320, -dy * thick * unit / 10 / len, dx * thick * unit / 10 / len, x0 * unit / 10, fit(y0) * unit / 10}, static_cast<u32>(shade), Paint::fill_and_stroke);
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
    const dsp::Mutant& m = dsp::K_M[kind];
    const i32 beat = s.since < 1 << 20 ? s.since : 0, pos = beat * 2 * dsp::K_SPD[pick(1, 8)] / 4, step = pos >> 10, f = pos & 1023;     // at 120 to the minute
    i32 open = (unit - sine(f * 3600 / 1024 + 900)) / 2, shut = 0;
    if (m.pat == dsp::WOW) open = f < 64 ? f * 16 : unit - (f - 64);
    if (m.pat == dsp::RISE) open = f;
    if (m.pat == dsp::STUTTER) open = (unit - sine(f * 4 * 3600 / 1024 % 3600 + 900)) / 2;
    const u32 pattern = m.pat < dsp::WOW && m.pat ? dsp::K_PAT[m.pat] : 0xffffu;
    if (!(pattern >> (step & 15) & 1)) open = 0, shut = 1;
    if (still) open = 600;
    follow(s.a[0], open * s.level / unit, 40);
    const i32 gape = s.a[0], e = s.level, x = 2200, y = 1300, grit = (m.crush + k[6]) / 3;
    const Genome g = {7 + m.bend * k[4] / 128 / 40, 180 + k[2] + gape / 4, 3, 130 + gape / 5, 1330, 3, 0, grit * 3 + k[2] * gape / 1500};
    being(0, 2, x, y, 560 + gape * 60 / unit, g, gape, t * 2, (gape - 300) * 80 / unit);
    const i32 wide = 330 + gape * 60 / unit - (k[3] - 128) / 2, tall = 26 + gape * 230 / unit, my = y + 110;
    for (i32 i = 0; i < 64; ++i) {                                  // the lips, and inside them the teeth
        const i32 a = i * 3600 / 64, sx = sine(a), sy = -sine(a + 900), up = (sy < 0 ? -sy : sy);
        put(2, static_cast<u32>(i), x + sx * (wide + 50) / unit, my + sy * (tall + 50) / unit);
        put(3, static_cast<u32>(i), x + sx * wide / unit, my + sy * tall / unit - ((i & 3) == 2 ? sy / 16 * (20 + k[2] / 6 + grit / 4) / 64 * up / unit : 0));
    }
    flesh(2, 130 + gape / 16); flesh(3, 222);
    for (i32 j = 0; j < 2; ++j) {                                  // angry
        const i32 ex = x + (j ? 210 : -210), ey = y - 240 - gape * 30 / unit, in = j ? -1 : 1;
        oval(static_cast<u32>(j), ex, ey, 78, shut || !on ? 14 : 62, heat(200));
        dot(static_cast<u32>(j), ex + in * 16, ey + 6, shut || !on ? 4 : 24 + gape / 60, 13);
        seg(static_cast<u32>(j), ex + in * 110, ey - 62 + gape / 40, ex - in * 110, ey - 142 - gape / 30, heat(226), 18);
    }
    oval(2, x, my + tall / 3, 90 + gape / 12, clamp(tall / 3, 4, 120), heat(120));         // a tongue
    dot(2, x - 40, my - tall - 90, 10, heat(150)); dot(3, x + 40, my - tall - 90, 10, heat(150)); dot(4, x, 2050, 3, 0);
    for (u32 i = 0; i < 16; ++i) {
        const bool lit = pattern >> i & 1, here = on && static_cast<i32>(i) == (step & 15);
        box(i, 3720 + static_cast<i32>(i & 3) * 200, 640 + static_cast<i32>(i >> 2) * 200, 150, 150, here ? 13 : lit ? heat(100 + static_cast<i32>(i) * 9) : 1);
    }
    for (i32 j = 0; j < 14; ++j) {                                 // the sub, clean under it all
        const i32 x0 = 3700 + j * 58, a = j * 520 + t * 6, h = 20 + m.sub * k[5] / 128 * e / 1700;
        seg(2 + static_cast<u32>(j), x0, 1700 + sine(a) * h / unit, x0 + 58, 1700 + sine(a + 520) * h / unit, heat(90), 11);
    }
    text(frame, 16, 10 * unit, 217 * unit + 512, unit, kNames[kind]);
    {   // the floor lights under it as it sounds
        const i32 half = clamp(s.level * 240 / unit, 0, 240), from = 240 - half, to = 240 + half;
        affine(frame, kH + 16, Matrix{clamp((to - from) * unit / 110, 8, 8000), 0, 0, 900 + s.level / 3, from * unit, 203 * unit + 512}, s.level > 30 ? static_cast<u32>(heat(40 + s.level / 6)) : 1u, Paint::fill_and_stroke);
    }
}
}
