// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (C) 2026 JIANT.
#include "display.h"
#include "engine_dsp.h"

// The chord on a keyboard, its name large, its bars of the progression, its sixteen steps, and the flower its notes make together.
// In the look of JIANT BYTE. Display code only: no audio state.
namespace jiantchords {
// where each kind of thing starts among the artwork's nodes
constexpr opxy::u32 kB = 2;
constexpr opxy::u32 kD = 46;
constexpr opxy::u32 kH = 48;
constexpr opxy::u32 kM = 65;
static constexpr const char* kNames[] = {"", "7", "9", "add2", "sus4", "add9", "6", "11", " open", " oct", "5", " drop2", "13", " quart", " clust", " stack"};
static constexpr const char* kRoman[] = {"I", "II", "III", "IV", "V", "VI", "VII"};
static constexpr const char* kRoots[] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
static constexpr const char* kModes[] = {"major", "minor", "harmonic minor", "dorian", "phrygian", "mixolydian", "lydian"};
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
                affine(frame, kM + col, Matrix{glow * 3 / 2 + 8, 0, 0, glow * 3 / 2 + 8, glow ? x0 + (435 * unit - x0) / unit * ease : hidden_x * unit, glow ? y + (85 * unit - y) / unit * ease : hidden_y * unit}, glow ? kHue[col] : 0u, glow ? Paint::fill_and_stroke : Paint::keep);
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
    follow(s.level, struck ? 1024 : on ? 560 : 0, struck ? 1024 : on ? 4 : 6);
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
    const auto box = [&](u32 i, i32 x, i32 y, i32 w, i32 h, i32 shade) { put_node(kB + i, x + w / 2, y + h / 2, w * 128 / 10, h * 128 / 10, shade, true); };



    const u32 kind = static_cast<u32>(pick(0, 16));
    const dsp::uint8_t* ch = dsp::K_CH[kind];
    const dsp::uint8_t* pr = dsp::K_P[pick(1, 16)];
    const dsp::uint8_t* md = dsp::K_MODE[pr[0]];
    const i32 rh = pick(2, 16), turn_ = pick(6, 4), beat = s.since < 1 << 20 ? s.since : 0, step = beat / 128;       // at 120 to the minute
    const i32 bar = step >> 4 & 3, deg = pr[1 + bar];
    const u32 pattern = rh == 0 ? 0x8000u : rh == 12 || rh == 13 ? 0xffffu : rh < 12 ? dsp::K_R[rh] : rh == 14 ? dsp::K_R[4] : dsp::K_R[9];
    if (s.a[0] != step) { s.a[0] = step; if (pattern >> (15 - (step & 15)) & 1 && on && rh) s.level = 1024; }
    i32 note[4];
    u32 down = 0;
    for (u32 i = 0; i < 4; ++i) {
        i32 d = deg + ch[i], o = static_cast<i32>(i) < turn_ ? 12 : 0;
        while (d >= 7) d -= 7, o += 12;
        note[i] = md[d] + o;
        down |= 1u << (note[i] % 24);
    }
    // the keys: two octaves
    static constexpr i32 kWhite[7] = {0, 2, 4, 5, 7, 9, 11}, kBlack[5] = {1, 3, 6, 8, 10}, kPlace[5] = {1, 2, 4, 5, 6};
    const i32 lit = on ? (s.level > 500 ? 9 : 8) : 5;
    for (i32 j = 0; j < 14; ++j) {
        const bool play = down >> (kWhite[j % 7] + j / 7 * 12) & 1;
        box(static_cast<u32>(j), 100 + j * 330, 1610, 312, 430, play ? (kWhite[j % 7] + j / 7 * 12 == note[0] % 24 ? 7 : lit) : 12);
    }
    for (i32 j = 0; j < 10; ++j) {
        const bool play = down >> (kBlack[j % 5] + j / 5 * 12) & 1;
        box(static_cast<u32>(14 + j), 100 + (kPlace[j % 5] + j / 5 * 7) * 330 - 110, 1600, 210, 270, play ? (kBlack[j % 5] + j / 5 * 12 == note[0] % 24 ? 7 : lit) : 0);
    }
    for (i32 j = 0; j < 16; ++j) {
        const bool hit = pattern >> (15 - j) & 1, here = on && j == (step & 15);
        box(static_cast<u32>(24 + j), 100 + j * 289, 1390, 250, 150, here ? 13 : hit ? (j & 3 ? 5 : 8) : 1);
    }
    for (i32 i = 0; i < 4; ++i) {                                   // the four bars
        const bool here = i == bar && on;
        box(static_cast<u32>(40 + i), 2360 + i * 390, 640, 350, 260, here ? 9 : i & 1 ? 4 : 5);
        text(frame, 17 + static_cast<u32>(i), (236 + i * 39 + 5) * unit, 81 * unit, unit, kRoman[pr[1 + i] % 7]);
        // each note over the key it is on
        const i32 m = note[i] % 24, oct = m / 12, in = m % 12;
        static constexpr i32 kAt[12] = {165, 330, 495, 660, 825, 1155, 1320, 1485, 1650, 1815, 1980, 2145};
        const bool black = in == 1 || in == 3 || in == 6 || in == 8 || in == 10;
        // what each is of the chord, written on its key
        const i32 of = ch[i] + 1;
        char say[3] = {static_cast<char>(of == 1 ? 'R' : of > 9 ? '1' : '0' + of), static_cast<char>(of > 9 ? '0' + of - 10 : 0), 0};
        text(frame, 22 + static_cast<u32>(i), (95 + kAt[in] + oct * 2310 - (of > 9 ? 60 : 32)) * unit / 10, (black ? 183 : 199) * unit, unit, say);
    }
    // the flower: what the notes make together
    static constexpr i32 kRatio[12] = {4, 4, 5, 5, 5, 5, 6, 6, 6, 7, 7, 8};
    for (i32 i = 0; i < 64; ++i) {
        const i32 a = i * 3600 / 64;
        i32 r = 0;
        for (i32 j = 0; j < 4; ++j) r += sine(a * (kRatio[note[j] % 12] - 2 + note[j] / 12 * 2) + t * (j + 1) / 2);
        const i32 far = 190 + r * (20 + s.level * 38 / unit) / unit;
        put(0, static_cast<u32>(i), 4350 + sine(a) * far / unit, 850 - sine(a + 900) * far / unit);
        put(1, static_cast<u32>(i), 4350 + sine(a) * (far * 5 / 8) / unit, 850 - sine(a + 900) * (far * 5 / 8) / unit);
    }
    show(0, 11, true); show(1, 10, true);
    for (i32 j = 0; j < 2; ++j) put_node(kD + static_cast<u32>(j), 4350 + (j ? 48 : -48), 840, 560, s.level > 820 ? 150 : 560, 13, true);   // it looks at you, and shuts them when it is loud
    // its name: its root in C, its quality
    char name[24];
    copy(name, 24, kRoots[md[deg % 7]]);
    const i32 third = (md[(deg + 2) % 7] - md[deg % 7] + 12) % 12;
    u32 z = 0;
    while (name[z]) ++z;
    if (third == 3 && kind != 4 && kind != 10 && kind != 9) name[z++] = 'm', name[z] = 0;
    copy(name + z, 24 - z, kNames[kind]);
    text(frame, 16, 12 * unit, 96 * unit, unit, name);
    text(frame, 21, 10 * unit, 217 * unit + 512, unit, kModes[pr[0]]);
    {   // the floor lights under it as it sounds
        const i32 half = clamp(s.level * 240 / unit, 0, 240), from = 240 - half, to = 240 + half;
        affine(frame, kH + 16, Matrix{clamp((to - from) * unit / 110, 8, 8000), 0, 0, 900 + s.level / 3, from * unit, 203 * unit + 512}, s.level > 30 ? (s.level > 700 ? 9u : s.level > 300 ? 7u : 5u) : 1u, Paint::fill_and_stroke);
    }
}
}
