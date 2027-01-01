// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
#include "display.h"
#include "engine_dsp.h"

// The six operators as a colony: three modulators above, as spiked as their ratio, each on the carrier it bends, which sings on the floor.
// In the look of JIANT FM. Display code only: no audio state.
namespace jiantfm6 {
// where each kind of thing starts among the artwork's nodes
constexpr opxy::u32 kS = 6;
constexpr opxy::u32 kL = 18;
constexpr opxy::u32 kR = 26;
constexpr opxy::u32 kD = 32;
constexpr opxy::u32 kH = 56;
constexpr opxy::u32 kM = 73;
static constexpr const char* kNames[] = {"E PIANO", "BELL", "MARIMBA", "GLASS", "BASS", "SLAP", "BRASS", "STRINGS", "ORGAN", "CLAV", "HARP", "CHOIR", "KOTO", "METAL", "GROWL", "VOID"};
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
                affine(frame, kM + col, Matrix{glow * 3 / 2 + 8, 0, 0, glow * 3 / 2 + 8, glow ? x0 + (236 * unit - x0) / unit * ease : hidden_x * unit, glow ? y + (170 * unit - y) / unit * ease : hidden_y * unit}, glow ? kHue[col] : 0u, glow ? Paint::fill_and_stroke : Paint::keep);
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
    follow(s.level, struck ? 1024 : on ? 640 : 0, struck ? 1024 : on ? 2 : 6);
    // its time runs with its sound: in silence it rests
    if (!still) s.time = (s.time + elapsed * (60 + s.level) / 700) % 360000;
    const i32 t = s.time;
    // points are in tenths of a pixel of the screen, squeezed a little: the foot is the floor's and the name's
    const auto fit = [](i32 y) { return 420 + (y - 400) * 125 / 128; };
    // the points of one outline at a time; it is drawn as curves between their middles
    i32 pen[20][2];
    const auto put = [&](u32, u32 i, i32 x, i32 y) { pen[i][0] = x * unit / 10; pen[i][1] = fit(y) * unit / 10; };
    const auto show = [&](u32 p, i32 shade, bool full = false) {
        constexpr i32 n = 20;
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
        constexpr i32 n = 20;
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
    const dsp::Inst& in = dsp::K_I[kind];
    static constexpr i32 kTurns[9] = {1, 2, 3, 3, 4, 5, 6, 8, 12};
    for (u32 p = 0; p < 3; ++p) {
        const dsp::Pair& q = in.p[p];
        const i32 x = 1160 + 1200 * static_cast<i32>(p), petals = clamp((q.mr * kTurns[k[3] * 9 >> 8] / 4 + q.cr / 2) / q.cr, 1, 9);
        const i32 age = clamp(s.since, 0, 6000), life = q.md ? clamp(1024 - age * q.md / 60 * (k[2] < 128 ? 2 : 1), q.ms * 4, 1024) : 1024;
        follow(s.a[p], clamp(q.idx * (120 + k[1] + k[1] * k[1] / 128) / 230 * life / 1024, 0, 400) * s.level / 400, 10);
        const i32 m = clamp(s.a[p], 0, 1024), c = s.level * (q.lvl + 90) / 345, mid = 900 + sine(t * 2 + static_cast<i32>(p) * 1200) * (20 + k[5] / 4) / unit;
        const Genome head = {petals, 60 + m / 2, 3, 60 + m / 5, 1000, 4, 0, k[4] * m / 1024};
        const Genome body = {2, 0, 2, 170 + c / 5, 1480, 0, 0, 0};
        const i32 give = c * sine(s.since * 40 + 900) / 9000, lean = sine(t + static_cast<i32>(p) * 900) * 30 / unit;
        being(p * 2, 1, x, mid, 200 + m / 12, head, m, t * 2 + static_cast<i32>(p) * 700);
        being(p * 2 + 1, 1, x, 1715, 265 + c / 14, body, c, t + static_cast<i32>(p) * 900, give);
        for (i32 q = 0; q < 2; ++q) {                                // the heat inside them
            const i32 r = (q ? 78 : 130) + m / 24, w = (q ? 190 : 300) + c / 16, h = ((q ? 118 : 190) + c / 24) * (1024 - give) / 1024;
            put_node(kS + p * 4 + static_cast<u32>(q), x, mid, r * 64 / 25, (r + lean / 3) * 64 / 25, flesh_of((q ? 150 : 90) + m / 11), true);
            put_node(kS + p * 4 + 2 + static_cast<u32>(q), x + lean / 2, 1715, w * 64 / 25, h * 64 / 25, flesh_of((q ? 170 : 100) + c / 11), true);
        }
        face(p * 4, p * 2, x, mid, 150, m, m > 500);
        face(p * 4 + 2, p * 2 + 1, x, 1715, 190, c, c > 640);
        for (u32 j = 0; j < 4; ++j) {                                // what goes down the wire
            const i32 way = (static_cast<i32>(j) * 256 + (still ? 0 : t * 3 + m)) & 1023;
            dot(12 + p * 4 + j, x + sine(way * 6) * m / 14000, mid + 210 + way * 360 / 1024, 9 + m / 60, heat(120 + m / 9));
        }
    }
    // the first modulator's own tail: what it feeds itself
    const i32 tail = clamp((in.fb + k[4]) * 3, 40, 640), mid = 900;
    for (i32 j = 0; j < 8; ++j) {
        const i32 a0 = 300 + j * 300, a1 = a0 + 300, r = 60 + tail / 6, x = 1160 + 210 + r * 3 / 4;
        seg(static_cast<u32>(j), x - sine(a0 + 900) * r / unit, mid - sine(a0) * r / unit, x - sine(a1 + 900) * r / unit, mid - sine(a1) * r / unit, heat(70 + tail / 4), 9);
    }
    text(frame, 16, 10 * unit, 217 * unit + 512, unit, kNames[kind]);
    {   // the floor lights under it as it sounds
        const i32 half = clamp(s.level * 240 / unit, 0, 240), from = 240 - half, to = 240 + half;
        affine(frame, kH + 16, Matrix{clamp((to - from) * unit / 110, 8, 8000), 0, 0, 900 + s.level / 3, from * unit, 203 * unit + 512}, s.level > 30 ? static_cast<u32>(heat(40 + s.level / 6)) : 1u, Paint::fill_and_stroke);
    }
}
}
