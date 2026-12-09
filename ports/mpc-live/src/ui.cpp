// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
//
// The MPC's touch screen, 1280 x 800, drawn on the CPU: JIANT's 240 x 240 screen at 2x in the middle (each pixel
// a crisp 2 x 2), the FM-1's buttons and encoders on both sides in JIANT's colours, its 27 keys below, the SAMPLE
// BROWSER over the screen and the keys, the exit question. The same rectangles answer the touches (live_app.cpp).
#include "live_app.h"
#include "live_font.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

namespace jiant_live {

namespace layout {
namespace {
constexpr int kColL = 16, kColR = 896, kBw = 176, kBh = 64, kGap = 16, kRow = 76;
// the FM-1's buttons: left FX SCL / ENV LFO / EDIT GLO / HOME SAVE, right ARP SEQ / PLAY REC / OCT- OCT+
constexpr int kCell[14][2] = {
    {0, 0}, {1, 0}, {0, 1}, {1, 1}, {0, 2}, {1, 2}, {0, 3}, {1, 3},      // FX SCL ENV LFO EDIT GLO HOME SAVE
    {2, 0}, {3, 0}, {2, 1}, {3, 1}, {2, 2}, {3, 2},                      // ARP SEQ PLAY REC OCTDN OCTUP
};
const bool kBlack[12] = {false, true, false, true, false, false, true, false, true, false, true, false};
}  // namespace

Rect button(unsigned fm)
{
    if (fm >= 14)
        return {0, 0, 0, 0};
    int c = kCell[fm][0], r = kCell[fm][1];
    int x = c < 2 ? kColL + c * (kBw + kGap) : kColR + (c - 2) * (kBw + kGap);
    return {x, 56 + r * kRow, kBw, kBh};
}
Rect samples() { return {kColR, 56 + 3 * kRow, kBw, kBh}; }
Rect master() { return {kColR + kBw + kGap, 56 + 3 * kRow, kBw, 112}; }
Rect knob(unsigned enc)
{
    if (enc < 3)                                   // SELECT ALGO PRESET on the left
        return {kColL + int(enc) * 124, 400, 116, 116};
    if (enc < 7)                                   // K1..K4 on the right
        return {kColR + int(enc - 3) * 94, 418, 86, 86};
    return {0, 0, 0, 0};
}
Rect slot(unsigned k) { return {kKeys.x + int(k % 8) * 156, kKeys.y + int(k / 8) * 56, 148, 48}; }
Rect browser_button(unsigned i) { return {kKeys.x + int(i) * 208, kKeys.y + 128, 196, 64}; }
Rect browser_file(unsigned row) { return {kScreen.x + 8, kScreen.y + 92 + int(row) * 36, kScreen.w - 16, 34}; }

// F3 (key 0, MIDI 53) .. G5 (key 26): 16 white keys across, the black ones over their gaps
Rect key_rect(unsigned key, bool* black)
{
    unsigned note = (53 + key) % 12;
    bool b = kBlack[note];
    if (black)
        *black = b;
    int whites = 0;                                // white keys before this one
    for (unsigned k = 0; k < key; ++k)
        whites += !kBlack[(53 + k) % 12];
    int ww = kKeys.w / 16;
    if (!b)
        return {kKeys.x + whites * ww, kKeys.y, ww - 4, kKeys.h};
    return {kKeys.x + whites * ww - ww / 3 - 2, kKeys.y, ww * 2 / 3, kKeys.h * 6 / 10};
}
int key_at(int x, int y)
{
    if (!kKeys.has(x, y))
        return -1;
    for (unsigned k = 0; k < JIANT_KEYS; ++k) {    // the black keys lie on top
        bool b = false;
        Rect r = key_rect(k, &b);
        if (b && r.has(x, y))
            return int(k);
    }
    for (unsigned k = 0; k < JIANT_KEYS; ++k) {
        bool b = false;
        Rect r = key_rect(k, &b);
        if (!b && x >= r.x && x < r.x + r.w + 4)
            return int(k);
    }
    return -1;
}
}  // namespace layout

namespace {
// JIANT's colours
constexpr uint32_t kBg = 0x0B0B0D, kPanel = 0x18181C, kEdge = 0x34343C, kOrange = 0xFF7A00, kGrey = 0x8A8A8A,
                   kWhite = 0xE8E8E8, kDim = 0x4A2600, kRed = 0xFF4040;
const char* const kButtonName[14] = {"FX", "SCL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC",
                                     "OCT -", "OCT +"};
const char* const kEncName[7] = {"SELECT", "ALGO", "PRESET", "K1", "K2", "K3", "K4"};

struct Canvas {
    uint32_t* px;
    void fill(Rect r, uint32_t c)
    {
        int x0 = std::max(r.x, 0), y0 = std::max(r.y, 0), x1 = std::min(r.x + r.w, kW), y1 = std::min(r.y + r.h, kH);
        for (int y = y0; y < y1; ++y)
            std::fill(px + y * kW + x0, px + y * kW + std::max(x0, x1), c);
    }
    void blend(int x, int y, uint32_t c, unsigned a)
    {
        if (x < 0 || y < 0 || x >= kW || y >= kH || !a)
            return;
        uint32_t& d = px[y * kW + x];
        auto mix = [&](int sh) { return (((c >> sh) & 255) * a + ((d >> sh) & 255) * (255 - a)) / 255 << sh; };
        d = mix(16) | mix(8) | mix(0);
    }
    void frame(Rect r, uint32_t c, int t = 2)
    {
        fill({r.x, r.y, r.w, t}, c);
        fill({r.x, r.y + r.h - t, r.w, t}, c);
        fill({r.x, r.y, t, r.h}, c);
        fill({r.x + r.w - t, r.y, t, r.h}, c);
    }
    int width(const live_font& f, const std::string& s)
    {
        int w = 0;
        for (char ch : s)
            w += (ch >= 32 && ch < 127) ? f.glyphs[ch - 32].adv : 0;
        return w;
    }
    // align: 0 left, 1 centre, 2 right of x; y the top of the line
    void text(const live_font& f, const std::string& s, int x, int y, uint32_t c, int align = 0)
    {
        if (align)
            x -= width(f, s) / (align == 1 ? 2 : 1);
        for (char ch : s) {
            if (ch < 32 || ch >= 127)
                continue;
            const live_glyph& g = f.glyphs[ch - 32];
            const uint8_t* a = f.data + g.at;
            for (int j = 0; j < g.h; ++j)
                for (int i = 0; i < g.w; ++i)
                    blend(x + g.x + i, y + g.y + j, c, a[j * g.w + i]);
            x += g.adv;
        }
    }
    void disc(int cx, int cy, float r, uint32_t c)
    {
        for (int y = int(cy - r - 1); y <= int(cy + r + 1); ++y)
            for (int x = int(cx - r - 1); x <= int(cx + r + 1); ++x) {
                float d = std::sqrt(float((x - cx) * (x - cx) + (y - cy) * (y - cy)));
                float a = std::clamp(r + 0.5f - d, 0.0f, 1.0f);
                blend(x, y, c, unsigned(a * 255));
            }
    }
};

uint32_t from565(uint16_t v)
{
    v = uint16_t(v >> 8 | v << 8);                 // the panel's byte order
    uint32_t r = (v >> 11) << 3, g = ((v >> 5) & 63) << 2, b = (v & 31) << 3;
    return (r | r >> 5) << 16 | (g | g >> 6) << 8 | (b | b >> 5);
}
}  // namespace

bool LiveApp::compose(uint32_t* px, bool force)
{
    // the screen's latest frame (the seqlock)
    for (int tries = 0; tries < 4; ++tries) {
        uint32_t s = screenSeq_.load(std::memory_order_acquire);
        if (s & 1u)
            continue;
        std::memcpy(screenLocal_.data(), screenShared_.data(), sizeof screenLocal_);
        std::atomic_thread_fence(std::memory_order_acquire);
        if (screenSeq_.load(std::memory_order_relaxed) == s)
            break;
    }
    uint32_t lit = ledButtons_.load(std::memory_order_relaxed), keys = ledKeys_.load(std::memory_order_relaxed);
    uint32_t held = touchButtons_.load(), touched = touchKeys_.load();
    bool browsing = browserOpen_.load(), confirm = confirmShown_.load();
    uint32_t cpu = cpu_.load(std::memory_order_relaxed);
    uint32_t key = lit * 2654435761u ^ keys * 40503u ^ held * 977u ^ touched * 131u ^ (browsing ? 0x5a5a : 0) ^
                   (confirm ? 0xa5a50000u : 0) ^ cpu / 5 * 7919u ^ master_.load() * 31u ^ filesVersion_.load() * 613u ^
                   browserSlot_.load() * 17u ^ browserFile_.load() * 1031u ^ browserSource_.load() * 3u ^
                   recFrames_.load() / 4410u * 101u ^ recState_.load() * 7u ^ (auditioning_.load() ? 0x1000u : 0) ^
                   uint32_t(map_.window()) * 0x10000u;
    for (unsigned e = 0; e < encPos_.size(); ++e)
        key ^= uint32_t(encPos_[e].load()) * (2654435761u + e * 97u);
    for (unsigned k = 0; k < jiant_port::kSlots; ++k)
        key ^= slotFrames_[k].load() * (k + 1) * 2246822519u;
    uint32_t version = screenVersion_.load(std::memory_order_acquire);
    if (!force && version == composedVersion_ && key == composedKey_)
        return false;
    composedVersion_ = version;
    composedKey_ = key;

    Canvas c {px};
    c.fill({0, 0, kW, kH}, kBg);
    // the title
    c.fill(layout::kTitle, kPanel);
    c.text(LF_M, "JIANT", 20, 12, kOrange);
    c.text(LF_M, "BIO", 20 + c.width(LF_M, "JIANT "), 12, kWhite);
    c.text(LF_S, std::string(jiant_version()) + "  " + model().name, 160, 16, kGrey);
    c.text(LF_S, "CPU " + std::to_string(cpu) + "%", 1130, 16, governed_.load() ? kRed : kGrey, 2);
    c.fill(layout::kExit, kEdge);
    c.text(LF_S, "EXIT", layout::kExit.x + layout::kExit.w / 2, layout::kExit.y + 9, kWhite, 1);
    // JIANT's screen, 2x, in a thin frame
    Rect s = layout::kScreen;
    c.frame({s.x - 4, s.y - 4, s.w + 8, s.h + 8}, kEdge, 2);
    for (int y = 0; y < 240; ++y) {
        uint32_t* row0 = px + (s.y + 2 * y) * kW + s.x;
        for (int x = 0; x < 240; ++x)
            row0[2 * x] = row0[2 * x + 1] = from565(screenLocal_[size_t(y * 240 + x)]);
        std::memcpy(row0 + kW, row0, 480 * sizeof(uint32_t));
    }
    // the buttons
    for (unsigned b = 0; b < 14; ++b) {
        Rect r = layout::button(b);
        bool on = (lit >> b) & 1u, down = (held >> b) & 1u;
        if (b == jiant_port::PLAY)
            on = on || ((lit >> 14) & 1u);
        c.fill(r, down ? kOrange : on ? kDim : kPanel);
        c.frame(r, on ? kOrange : kEdge);
        c.text(LF_M, kButtonName[b], r.x + r.w / 2, r.y + (r.h - LF_M.line) / 2, down ? kBg : on ? kOrange : kWhite, 1);
    }
    Rect sm = layout::samples();
    c.fill(sm, browsing ? kDim : kPanel);
    c.frame(sm, browsing ? kOrange : kEdge);
    c.text(LF_M, "SAMPLES", sm.x + sm.w / 2, sm.y + (sm.h - LF_M.line) / 2, browsing ? kOrange : kWhite, 1);
    Rect mr = layout::master();
    unsigned mv = master_.load();
    c.fill(mr, kPanel);
    c.fill({mr.x + 2, mr.y + mr.h - int(mv * unsigned(mr.h) / 1023u), mr.w - 4, int(mv * unsigned(mr.h) / 1023u)}, kDim);
    c.frame(mr, kEdge);
    c.text(LF_S, "MASTER", mr.x + mr.w / 2, mr.y + 8, kWhite, 1);
    c.text(LF_M, std::to_string(mv * 100 / 1023) + "%", mr.x + mr.w / 2, mr.y + 40, kOrange, 1);
    // the encoders: a knob whose notch follows the turns
    for (unsigned e = 0; e < 7; ++e) {
        Rect r = layout::knob(e);
        int cx = r.x + r.w / 2, cy = r.y + r.h / 2;
        float rad = r.w / 2.0f - 4;
        c.disc(cx, cy, rad, kEdge);
        c.disc(cx, cy, rad - 3, kPanel);
        float a = float(encPos_[e].load()) * 0.2617994f;   // 15 degrees a step
        for (float t = rad * 0.35f; t < rad - 6; t += 0.5f)
            c.disc(int(cx + std::sin(a) * t), int(cy - std::cos(a) * t), 2.5f, kOrange);
        c.text(LF_S, kEncName[e], cx, r.y + r.h + 2, kGrey, 1);
    }
    c.text(LF_S, "drag up / down", layout::knob(0).x, 368, kGrey);
    // the keys, or the browser's slots and buttons
    if (!browsing) {
        for (int pass = 0; pass < 2; ++pass)
            for (unsigned k = 0; k < JIANT_KEYS; ++k) {
                bool black = false;
                Rect r = layout::key_rect(k, &black);
                if (black != (pass == 1))
                    continue;
                bool down = (touched >> k) & 1u, on = (keys >> k) & 1u;
                uint32_t col = down ? kOrange : on ? (black ? 0x7A3A00 : 0xFFB066) : black ? 0x202026 : 0xD8D8DC;
                c.fill(r, col);
                if (black)
                    c.frame(r, kBg, 2);
                if ((53 + k) % 12 == 0)
                    c.text(LF_S, "C" + std::to_string((53 + k) / 12 - 1), r.x + r.w / 2, r.y + r.h - 26, kGrey, 1);
            }
    } else {
        draw_browser(px);
    }
    if (confirm) {
        for (int i = 0; i < kW * kH; ++i)
            px[i] = (px[i] >> 2) & 0x3F3F3F;
        Rect box {380, 280, 520, 250};
        c.fill(box, kPanel);
        c.frame(box, kOrange);
        c.text(LF_M, "Back to the MPC app?", 640, 320, kWhite, 1);
        c.text(LF_S, "JIANT keeps its music; the MPC starts again.", 640, 360, kGrey, 1);
        c.fill(layout::kConfirmYes, kOrange);
        c.text(LF_M, "YES", 530, 458, kBg, 1);
        c.fill(layout::kConfirmNo, kEdge);
        c.text(LF_M, "NO", 750, 458, kWhite, 1);
    }
    return true;
}

// the SAMPLE BROWSER: over JIANT's screen its slot and the files of JIANT-FM/data/Samples, over the keys the 16
// slots and its buttons
void LiveApp::draw_browser(uint32_t* px)
{
    Canvas c {px};
    Rect s = layout::kScreen;
    unsigned slot = browserSlot_.load() % jiant_port::kSlots, file = browserFile_.load();
    uint32_t frames = slotFrames_[slot].load();
    std::vector<std::string> files;
    std::string name;
    {
        std::lock_guard<std::mutex> lock(filesMutex_);
        files = files_;
        name = slotNames_[slot];
    }
    c.fill(s, 0x101010);
    c.text(LF_M, "SAMPLES", s.x + 12, s.y + 8, kOrange);
    c.text(LF_M, "SLOT " + std::to_string(slot + 1), s.x + s.w - 12, s.y + 8, kWhite, 2);
    char len[32];
    std::snprintf(len, sizeof len, "  %.1f s%s", double(frames) / JIANT_RATE, slotCh_[slot].load() > 1 ? "  ST" : "  MONO");
    c.text(LF_S, frames ? name + len : std::string("EMPTY"), s.x + 12, s.y + 48, frames ? kWhite : kGrey);
    c.fill({s.x + 8, s.y + 84, s.w - 16, 2}, kEdge);
    if (files.empty())
        c.text(LF_S, "no WAV in JIANT-FM/data/Samples", s.x + s.w / 2, s.y + 200, kGrey, 1);
    unsigned first = file > 4 ? file - 4 : 0;
    for (unsigned i = first; i < files.size() && i < first + 9; ++i) {
        Rect r = layout::browser_file(i - first);
        if (i == file)
            c.fill(r, kDim);
        c.text(LF_S, files[i], r.x + 6, r.y + 8, i == file ? kOrange : kWhite);
    }
    unsigned rec = recState_.load();
    char rs[48] = "";
    if (rec == 2)
        std::snprintf(rs, sizeof rs, "RECORDING %.1f s", double(recFrames_.load()) / JIANT_RATE);
    else if (rec)
        std::snprintf(rs, sizeof rs, "ARMED");
    c.text(LF_S, std::string("REC ") + jiant_port::kRecSourceName[browserSource_.load() % 4], s.x + 12, s.y + s.h - 30,
           rec ? kOrange : kGrey);
    c.text(LF_S, rs, s.x + s.w - 12, s.y + s.h - 30, kOrange, 2);
    for (unsigned k = 0; k < jiant_port::kSlots; ++k) {
        Rect r = layout::slot(k);
        bool picked = k == slot, full = slotFrames_[k].load() != 0;
        c.fill(r, picked ? kOrange : full ? kDim : kPanel);
        c.frame(r, picked ? kOrange : kEdge);
        c.text(LF_M, std::to_string(k + 1), r.x + r.w / 2, r.y + (r.h - LF_M.line) / 2, picked ? kBg : full ? kOrange : kGrey, 1);
    }
    const char* names[6] = {"CLOSE", auditioning_.load() ? "STOP" : "PLAY", "LOAD", "CLEAR", "SOURCE", rec ? "STOP REC" : "REC"};
    for (unsigned i = 0; i < 6; ++i) {
        Rect r = layout::browser_button(i);
        bool hot = i == 5 && rec;
        c.fill(r, hot ? kOrange : kPanel);
        c.frame(r, hot ? kOrange : kEdge);
        c.text(LF_M, names[i], r.x + r.w / 2, r.y + (r.h - LF_M.line) / 2, hot ? kBg : kWhite, 1);
    }
}

}  // namespace jiant_live
