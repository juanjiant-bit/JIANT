// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
#include "display.h"
#include "engine_dsp.h"

// The vocal tract, as in JIANT FM: the head a ghost, the tongue and the jaw where the vowel puts them, a tube of two hot walls from the folds to the lips, and the pulses that go up it.
// In the look of JIANT FM. Display code only: no audio state.
namespace jiantvocal {
// where each kind of thing starts among the artwork's nodes
constexpr opxy::u32 kS = 4;
constexpr opxy::u32 kG = 8;
constexpr opxy::u32 kL = 12;
constexpr opxy::u32 kD = 16;
constexpr opxy::u32 kH = 26;
constexpr opxy::u32 kM = 43;
static constexpr const char* kNames[] = {"SOLO", "CHOIR", "CHILD", "GIANT", "BREATHY", "HUSH", "DIVA", "NASAL", "THROAT", "OVERTONE", "ROBOT", "TALKBOX", "BABBLE", "WAH", "DEVIL", "ALIEN"};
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
                affine(frame, kM + col, Matrix{glow * 3 / 2 + 8, 0, 0, glow * 3 / 2 + 8, glow ? x0 + (215 * unit - x0) / unit * ease : hidden_x * unit, glow ? y + (150 * unit - y) / unit * ease : hidden_y * unit}, glow ? kHue[col] : 0u, glow ? Paint::fill_and_stroke : Paint::keep);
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
    // the points of one outline at a time; it is drawn as curves between their middles
    i32 pen[31][2];
    const auto put = [&](u32, u32 i, i32 x, i32 y) { pen[i][0] = x * unit / 10; pen[i][1] = fit(y) * unit / 10; };
    const auto show = [&](u32 p, i32 shade, bool full = false) {
        constexpr i32 n = 31;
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
    const auto seg = [&](u32 i, i32 x0, i32 y0, i32 x1, i32 y1, i32 shade, i32 thick = 11) {            // a line, its width in tenths
        const i32 dx = x1 - x0, dy = y1 - y0, ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
        i32 len = ax > ay ? ax + ay * 3 / 8 : ay + ax * 3 / 8;
        if (len < 4) len = 4;
        len = (len + (dx * dx + dy * dy) / len) / 2;
        if (len < 4) len = 4;
        affine(frame, kL + i, Matrix{dx * unit / 320, dy * unit / 320, -dy * thick * unit / 10 / len, dx * thick * unit / 10 / len, x0 * unit / 10, fit(y0) * unit / 10}, static_cast<u32>(shade), Paint::fill_and_stroke);
    };


    const u32 kind = static_cast<u32>(pick(0, 16));
    const dsp::Singer& m = dsp::K_S[kind];
    i32 to = k[1] * 4;
    const i32 beat = s.since < 1 << 20 ? s.since : 0, e = s.level;
    if (on && !still) {
        if (m.move == dsp::SWAY) to += sine(beat * 2 % 3600) * (k[2] + 20) / 2600;
        else if (m.move == dsp::ENVEL) { const i32 x = beat * (3 + k[2] / 16) * 7 / 10; to -= x > 900 ? 0 : (900 - x) * (k[2] + 128) / 256; }
        else if (m.move == dsp::TALK) { const i32 h = beat / 256 + 1; to += ((h * 40503 + 9973) >> 4 & 511) - 255; }
        else if (m.move == dsp::SPIN) to += sine(beat * 7 % 3600) * 300 / unit;
    }
    if (to < 0) to = -to;
    if (to > 1023) to = 2046 - to;
    follow(s.a[0], clamp(to, 0, 1023), 14);
    const i32 v = clamp(s.a[0] >> 8, 0, 3), w = s.a[0] & 255;
    const i32 f1 = dsp::K_F[v][0] + (dsp::K_F[v + 1][0] - dsp::K_F[v][0]) * w / 256, f2 = dsp::K_F[v][1] + (dsp::K_F[v + 1][1] - dsp::K_F[v][1]) * w / 256;
    // the head in units of 1.6 px, its jaw and tongue in tenths of a unit
    const i32 big = 126 + (128 - k[3]) * 30 / 128 - m.size / 8, nod = e * sine(beat * 5 > 1800 ? 1800 : beat * 5) * 12 / unit / unit;
    const auto X = [&](i32 x) { return 2560 + x * big / 100; };
    const auto Y = [&](i32 y) { return 1240 + (y - 60 + nod) * big / 100; };
    const i32 jaw = clamp((f1 - 260) * 100 / 480, 0, 110) * (300 + e) / 1324, tx = -clamp((f2 - 700) * 180 / 1500, 0, 190) - 60, ty = 232 + clamp((f1 - 260) * 130 / 460, 0, 140) + jaw / 3;
    static constexpr i32 kRoof[9][2] = {{-400, 222}, {-356, 224}, {-330, 200}, {-220, 196}, {-120, 200}, {-40, 222}, {10, 290}, {14, 420}, {14, 580}};
    const i32 round = clamp((1200 - f2) / 12, 0, 60);               // the lips come forward for oo
    const i32 zoom = big * 1024 / 100, hum = sine(t * 3) * (4 + e / 60) / unit;
    put_node(kS, X(0), Y(0), zoom, zoom * 125 / 128, flesh_of(20), true);
    for (i32 q = 0; q < 3; ++q) put_node(kS + 1 + static_cast<u32>(q), X(0), Y(0) + hum, zoom + hum * (q + 1), zoom + hum * (q + 1), flesh_of(70 + q * 30 + e * (q + 1) / 24), true);     // what it thinks of singing
    const i32 floor_[9][2] = {{-400 - round, 292 + jaw}, {-350, 300 + jaw}, {-310 + tx / 12, 292 + jaw * 3 / 4}, {tx - 90, ty + 30}, {tx, ty}, {tx + 110 > -60 ? -60 : tx + 110, ty + 50}, {-70, 400}, {-84, 500}, {-90, 580}};
    i32 roof[9][2];
    for (u32 i = 0; i < 9; ++i) { roof[i][0] = kRoof[i][0] - (i ? 0 : round); roof[i][1] = kRoof[i][1]; }
    const auto along = [&](const i32 (&q)[9][2], i32 i, i32 n, i32 side, i32 off, i32& x, i32& y) {       // place i of n down one wall, moved in by off
        const i32 w_ = i * 8 * 256 / (n - 1), j = w_ >> 8 > 7 ? 7 : w_ >> 8, g = w_ - j * 256, in = j > 5 ? unit : j == 5 ? g * 4 : 0;   // (the throat goes down: there its walls are left and right)
        x = q[j][0] + (q[j + 1][0] - q[j][0]) * g / 256 - side * off * in / unit;
        y = q[j][1] + (q[j + 1][1] - q[j][1]) * g / 256 + side * off * (unit - in) / unit;
    };
    for (u32 p = 0; p < 2; ++p) {                                   // the tube, glowing, and the air in it
        for (i32 i = 0; i < 31; ++i) {
            const bool up = i < 15;
            const i32 at = up ? i : 30 - i, place_ = (at * 75 + (still ? 0 : beat * 4)) % 1100, bulge = place_ < 300 ? sine(place_ * 1800 / 300) * e / unit * 18 / unit : 0;       // the glottis' pulses go up it
            const i32 air = k[4] + m.breath > 90 && (i & 1) ? (k[4] + m.breath) * e / 50000 * ((i * 7 + t / 60) % 5 - 2) : 0;
            i32 x, y;
            if (up) along(roof, at, 15, 1, p ? 20 - bulge : -6, x, y); else along(floor_, at, 16, -1, p ? 20 - bulge : -6, x, y);
            put(p, static_cast<u32>(i), X(x), Y(y + air));
        }
        flesh(p, p ? 190 + e / 16 : 130 + e / 30);
    }
    for (i32 i = 0; i < 31; ++i) {                                  // the jaw with its tongue: one body
        static constexpr i32 kChin[6][2] = {{-130, 690}, {-170, 570}, {-310, 560}, {-400, 470}, {-380, 380}, {-400, 310}};
        i32 x, y;
        if (i < 18) { along(floor_, i, 18, -1, -4, x, y); if (i == 17) y = 690; }
        else { const i32 w_ = (i - 18) * 5 * 256 / 12, j = w_ >> 8 > 4 ? 4 : w_ >> 8, g = w_ - j * 256; x = kChin[j][0] + (kChin[j + 1][0] - kChin[j][0]) * g / 256 - (i > 28 ? round : 0); y = kChin[j][1] + (kChin[j + 1][1] - kChin[j][1]) * g / 256 + (i > 21 ? jaw : 0); }
        put(2, static_cast<u32>(i), X(x), Y(y));
    }
    flesh(2, 60 + e / 40);
    const i32 growl = m.growl + k[6];
    for (i32 i = 0; i < 31; ++i) {                                  // the false folds, that growl
        const i32 q = (i < 16 ? i : 30 - i) * 8 - 60, lift = sine((i < 16 ? i : 30 - i) * 120) * (growl ? sine(beat * 90 % 3600) * growl / 255 * e / unit * 30 / unit : 8) / unit;
        put(3, static_cast<u32>(i), X(-38 + q), Y(600 + lift + (i < 16 ? 0 : 12)));
    }
    flesh(3, growl > 20 ? 220 : 160);
    const i32 fold = still ? 20 : (sine(beat * 120 % 3600) + unit) * e / unit * 26 / 2048;
    seg(0, X(-88), Y(590), X(-38 - fold), Y(640), heat(226), 16); seg(1, X(14), Y(590), X(-38 + fold), Y(640), heat(226), 16);
    seg(2, X(-88), Y(650), X(-88), Y(680), heat(110)); seg(3, X(14), Y(650), X(14), Y(680), heat(110));
    for (i32 j = 0; j < 4; ++j) {                                   // what comes out: rings from the lips
        const i32 far = (j * 256 + (still ? 0 : beat * 5 / 4)) & 1023, r = 60 + far * 420 / 1024;
        put_node(kG + static_cast<u32>(j), X(-430 - round) - far * 300 / 1024, Y(258 + jaw / 2), r * 128 / 50, r * 128 / 50, e * (1024 - far) / 1024 > 200 ? heat(40 + e * (1024 - far) / 8192) : 0, false);
    }
    put_node(kD, X(-345), Y(20), 1500, e > 620 ? 260 : 1500, 13, true);         // an eye
    for (i32 j = 0; j < 4; ++j) dot(1 + static_cast<u32>(j), X(-300), Y(-50), 2, 0);
    for (i32 j = 0; j < 5; ++j) { const i32 d = j * 256 - s.a[0], near_ = clamp(200 - (d < 0 ? -d : d), 0, 200); dot(5 + static_cast<u32>(j), 3400 + j * 260, 1850, 14 + near_ * (300 + e) / 9000, near_ > 110 ? 13 : near_ > 10 ? heat(180) : 1); }
    text(frame, 16, 10 * unit, 217 * unit + 512, unit, kNames[kind]);
    {   // the floor lights under it as it sounds
        const i32 half = clamp(s.level * 240 / unit, 0, 240), from = 240 - half, to = 240 + half;
        affine(frame, kH + 16, Matrix{clamp((to - from) * unit / 110, 8, 8000), 0, 0, 900 + s.level / 3, from * unit, 203 * unit + 512}, s.level > 30 ? static_cast<u32>(heat(40 + s.level / 6)) : 1u, Paint::fill_and_stroke);
    }
}
}
