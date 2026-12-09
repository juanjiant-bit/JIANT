// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
//
// The standalone MPCs' and the Force's own surface as the FM-1's panel. The surface is a USB MIDI device inside the
// machine ("... Private" rawmidi port); with the stock MPC app stopped, its bytes come to JIANT. Plain logic, no
// hardware and no threads (as the MPC Sample app's panel_map.h, whose Command and FM-1 enums it uses): the input
// thread feeds it bytes, it returns what the device should do.
//
// The surface's messages are the ones TheKikGen documented (MPC-LiveXplore, "MPC Live Controller - Midi mapping";
// MPCLiveXplore-libs tkgl_midimapper.h, CC0): buttons are notes on channel 1 (90 nn 7F / 90 nn 00), pads notes on
// channel 10 (99 nn vv, A9 aftertouch, 89 release), the Q-Link knobs and the data wheel relative controllers on
// channel 1 (B0 cc 01..3F up, 7F..40 down), the Q-Links' touch notes 0x54.. The button numbers are the same on every
// MPC (a model lacks some); the Force has its own.
//
// MPC (Live, Live II, One, One+, X, X SE, Key 37, Key 61; Live III, One G2, Key G2 assumed the same)
//   pads 1..16                16 of the FM-1's 27 keys (F3..G5); PAD BANK A..D picks the window: A F3..G#4,
//                             B A3..C5, C C#4..E5, D E4..G5 (as the MPC Sample app)
//   Q-Link 1..4               K1..K4          SHIFT + Q-Link 1 / 2   ALGORITHM / PRESETS
//   Q-Link 5 6 7 (X, XL)      ALGORITHM, PRESETS, SELECT
//   data wheel                SELECT          SHIFT + wheel          PRESETS
//   MAIN  HOME     MENU  GLO     UNDO  EDIT     COPY  SAVE     TAP  SEQ
//   NOTE REPEAT  ARP     FULL LEVEL  FX     16 LEVEL  SCL     ERASE  ENV     Q-LINK  LFO
//   PLAY  PLAY     PLAY START  PLAY     STOP  PLAY while playing     REC / OVERDUB  REC
//   -  OCT -       +  OCT +
//   SHIFT + MENU (BROWSE), BROWSE, SAMPLE EDIT    the SAMPLE BROWSER
//   SHIFT + MAIN held 2 s     back to the MPC app (the screen's EXIT does the same)
//   (X, One, Key: PROG EDIT EDIT, STEP SEQ SEQ, the other buttons nothing)
// Force
//   the 8 x 8 pads            the bottom four rows: all 27 keys at once, F3 at the bottom left, 8 a row
//   Q-Link 1..4 K1..K4, 5 ALGORITHM, 6 PRESETS, 7 SELECT, 8 MASTER; data wheel SELECT (SHIFT: PRESETS)
//   NAVIGATE HOME   MENU GLO   EDIT EDIT   SAVE SAVE   STEP SEQ SEQ   ARP ARP   MIXER FX   CLIP ENV   KNOBS LFO
//   NOTE SCL   PLAY / STOP / REC as above   - / + OCT   LOAD the SAMPLE BROWSER   SHIFT + NAVIGATE held 2 s back
#pragma once
#include "jiant/panel_map.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>

namespace jiant_live {

using jiant_port::Command;

enum class Model : uint8_t { Unknown, Live, Live2, One, OnePlus, X, XSE, Key37, Key61, Force, Live3, OneG2, Key37G2, XL };

struct ModelInfo {
    Model model;
    const char* code;      // the device tree's inmusic,product-code
    const char* name;
    uint8_t sysex;         // the surface's id in Akai's SysEx (pad colours)
    uint8_t qlinks;
    bool force;
    bool gen2;             // aarch64
};

constexpr ModelInfo kModels[] = {
    {Model::Live, "ACV8", "MPC Live", 0x3B, 4, false, false},
    {Model::Live2, "ACVB", "MPC Live II", 0x47, 4, false, false},
    {Model::One, "ACVA", "MPC One", 0x46, 4, false, false},
    {Model::OnePlus, "ACVA2", "MPC One+", 0x56, 4, false, false},
    {Model::X, "ACV5", "MPC X", 0x3A, 16, false, false},
    {Model::XSE, "ACV5S", "MPC X SE", 0x52, 16, false, false},
    {Model::Key61, "ACVM", "MPC Key 61", 0x4B, 4, false, false},
    {Model::Key37, "ACVR", "MPC Key 37", 0x4B, 4, false, false},      // (its id unknown: Key 61's assumed)
    {Model::Force, "ADA2", "Force", 0x40, 8, true, false},
    {Model::Live3, "ACVG", "MPC Live III", 0x47, 4, false, true},     // (Gen2 ids unknown: Live II's assumed)
    {Model::XL, "ACVC", "MPC XL", 0x52, 8, false, true},
    {Model::OneG2, "ACVA3", "MPC One G2", 0x56, 4, false, true},
    {Model::Key37G2, "ACVR2", "MPC Key 37 G2", 0x4B, 4, false, true},
    {Model::Unknown, "", "MPC", 0x3B, 4, false, false},
};

inline const ModelInfo& model_info(const char* code)
{
    for (const auto& m : kModels)
        if (code && *m.code && std::strcmp(code, m.code) == 0)
            return m;
    return kModels[sizeof kModels / sizeof kModels[0] - 1];
}

// the surface's notes (channel 1) and controllers
namespace mpc {
enum : uint8_t {
    QLINK = 0x00, PROG_EDIT = 0x02, SAMPLE_EDIT = 0x06, ERASE = 0x09, NOTE_REPEAT = 0x0B, BANK_A = 0x23, BANK_B = 0x24,
    BANK_C = 0x25, BANK_D = 0x26, FULL_LEVEL = 0x27, LEVEL16 = 0x28, STEP_SEQ = 0x29, SHIFT = 0x31, BROWSE = 0x32,
    MAIN = 0x34, TAP = 0x35, PLUS = 0x36, MINUS = 0x37, UNDO = 0x43, REC = 0x49, OVERDUB = 0x50, STOP = 0x51, PLAY = 0x52,
    PLAY_START = 0x53, COPY = 0x7A, MENU = 0x7B, WHEEL_PUSH = 0x6F,
    CC_QLINK1 = 0x10, CC_WHEEL = 0x64, CH_PADS = 9,
};
constexpr std::array<uint8_t, 16> kPadNotes {0x25, 0x24, 0x2A, 0x52, 0x28, 0x26, 0x2E, 0x2C,
                                             0x30, 0x2F, 0x2D, 0x2B, 0x31, 0x37, 0x33, 0x35};
}  // namespace mpc
namespace force {
enum : uint8_t {
    NAVIGATE = 0, KNOBS = 1, MENU = 2, NOTE = 4, CLIP = 9, MIXER = 11, LOAD = 35, SAVE = 36, EDIT = 37, SHIFT = 0x31,
    PLUS = 54, MINUS = 55, REC = 73, STOP = 81, PLAY = 82, STEP_SEQ = 117, ARP = 118, PAD_FIRST = 0x36,
};
}

// what a message asks: commands for the core, and the app's own actions
struct Action {
    enum Kind : uint8_t { None, Post, Browser, BrowserPad, BrowserWheel, ExitHold, ExitCancel } kind = None;
    Command cmd {};
    unsigned arg = 0;      // Browser: the MPC Sample button (jiant_port::MpcButton) it stands for; BrowserPad: the
                           // pad; BrowserWheel: delta (signed)
    bool down = false;
};

class SurfaceMap {
public:
    explicit SurfaceMap(const ModelInfo& m) : info_(m) {}
    const ModelInfo& info() const { return info_; }

    // one channel message from the surface (status, data 1, data 2); browsing: the SAMPLE BROWSER is open
    // (it owns the pads and the wheel). Up to 2 actions.
    unsigned feed(uint8_t st, uint8_t d1, uint8_t d2, bool playing, bool browsing, Action out[2])
    {
        unsigned kind = st & 0xF0, ch = st & 0x0F;
        if (info_.force)
            return feed_force(kind, ch, d1, d2, playing, browsing, out);
        if ((kind == 0x90 || kind == 0x80) && ch == mpc::CH_PADS) {
            for (unsigned p = 0; p < 16; ++p)
                if (mpc::kPadNotes[p] == d1)
                    return pad(p, kind == 0x90 && d2 > 0, browsing, out);
            return 0;
        }
        if (kind == 0xB0 && ch == 0)
            return control(d1, d2, browsing, out);
        if ((kind == 0x90 || kind == 0x80) && ch == 0)
            return button(d1, kind == 0x90 && d2 > 0, playing, out);
        return 0;
    }

    unsigned window() const { return window_; }
    bool shift() const { return shift_; }
    unsigned padKey(unsigned pad) const { return jiant_port::kWindowStart[window_] + pad; }
    // the keys held by the pads now (bit k = key k)
    uint32_t keys() const { return keys_; }
    // the touch screen's own keys and buttons join the surface's in one mask each
    Command touch_keys(uint32_t touched) { touchKeys_ = touched; return {Command::Keys, keys_ | touchKeys_}; }
    Command touch_buttons(uint32_t touched) { touchButtons_ = touched; return {Command::Buttons, buttons_ | touchButtons_}; }
    // the surface's buttons let go (the browser opened over held pads)
    Command release_keys() { keys_ = 0; padKey_.fill(0xFF); return {Command::Keys, touchKeys_}; }

    // the MPC button that shows an FM-1 button's light (the first one mapped), or -1
    int ledFor(unsigned fm) const
    {
        for (const auto& b : info_.force ? kForceButtons : kMpcButtons)
            if (b.fm == fm && b.note != 0xFF)
                return b.note;
        return -1;
    }

private:
    struct Btn { uint8_t note, fm; };
    static constexpr uint8_t NB = jiant_port::NoButton;
    static constexpr std::array<Btn, 19> kMpcButtons {{
        {mpc::MAIN, jiant_port::HOME}, {mpc::MENU, jiant_port::GLO}, {mpc::UNDO, jiant_port::EDIT},
        {mpc::PROG_EDIT, jiant_port::EDIT}, {mpc::COPY, jiant_port::SAVE}, {mpc::TAP, jiant_port::SEQ},
        {mpc::STEP_SEQ, jiant_port::SEQ}, {mpc::NOTE_REPEAT, jiant_port::ARP}, {mpc::FULL_LEVEL, jiant_port::FX},
        {mpc::LEVEL16, jiant_port::SCL}, {mpc::ERASE, jiant_port::ENV}, {mpc::QLINK, jiant_port::LFO},
        {mpc::PLAY, jiant_port::PLAY}, {mpc::PLAY_START, jiant_port::PLAY}, {mpc::REC, jiant_port::REC},
        {mpc::OVERDUB, jiant_port::REC}, {mpc::MINUS, jiant_port::OCTDN}, {mpc::PLUS, jiant_port::OCTUP},
        {mpc::STOP, NB},
    }};
    static constexpr std::array<Btn, 19> kForceButtons {{
        {force::NAVIGATE, jiant_port::HOME}, {force::MENU, jiant_port::GLO}, {force::EDIT, jiant_port::EDIT},
        {force::SAVE, jiant_port::SAVE}, {force::STEP_SEQ, jiant_port::SEQ}, {force::ARP, jiant_port::ARP},
        {force::MIXER, jiant_port::FX}, {force::CLIP, jiant_port::ENV}, {force::KNOBS, jiant_port::LFO},
        {force::NOTE, jiant_port::SCL}, {force::PLAY, jiant_port::PLAY}, {force::REC, jiant_port::REC},
        {force::MINUS, jiant_port::OCTDN}, {force::PLUS, jiant_port::OCTUP}, {force::STOP, NB},
        {0xFF, NB}, {0xFF, NB}, {0xFF, NB}, {0xFF, NB},
    }};

    unsigned pad(unsigned p, bool down, bool browsing, Action* out)
    {
        if (browsing) {
            out[0] = {Action::BrowserPad, {}, p, down};
            return 1;
        }
        unsigned key = jiant_port::kWindowStart[window_] + p;
        return key_event(p, key, down, out);
    }
    unsigned key_event(unsigned slot, unsigned key, bool down, Action* out)
    {
        if (slot >= padKey_.size() || key >= jiant_port::kKeys)
            return 0;
        if (down) {
            padKey_[slot] = uint8_t(key);
            keys_ |= 1u << key;
        } else if (padKey_[slot] != 0xFF) {
            keys_ &= ~(1u << padKey_[slot]);
            padKey_[slot] = 0xFF;
        } else {
            return 0;
        }
        out[0] = {Action::Post, {Command::Keys, keys_ | touchKeys_}};
        return 1;
    }
    unsigned control(uint8_t cc, uint8_t v, bool browsing, Action* out)
    {
        int delta = v < 64 ? int(v) : int(v) - 128;
        if (cc == mpc::CC_WHEEL) {
            if (browsing) {
                out[0] = {Action::BrowserWheel, {}, unsigned(delta)};
                return 1;
            }
            out[0] = {Action::Post, {Command::Encoder, 0, uint8_t(shift_ ? jiant_port::PRESET : jiant_port::SELECT), delta}};
            return 1;
        }
        if (cc < mpc::CC_QLINK1 || cc >= mpc::CC_QLINK1 + info_.qlinks)
            return 0;
        unsigned q = cc - mpc::CC_QLINK1;
        static constexpr uint8_t knob[8] = {jiant_port::K1, jiant_port::K2, jiant_port::K3, jiant_port::K4,
                                            jiant_port::ALGO, jiant_port::PRESET, jiant_port::SELECT, jiant_port::NoEncoder};
        uint8_t enc = q < 8 ? knob[q] : uint8_t(jiant_port::NoEncoder);
        if (shift_ && q == 0) enc = jiant_port::ALGO;
        if (shift_ && q == 1) enc = jiant_port::PRESET;
        if (info_.force && q == 7) {             // the Force's eighth: MASTER, 1/64 of its range a step
            master_ = std::max(0, std::min(1023, master_ + delta * 16));
            out[0] = {Action::Post, {Command::Master, uint32_t(master_)}};
            return 1;
        }
        if (enc == jiant_port::NoEncoder)
            return 0;
        out[0] = {Action::Post, {Command::Encoder, 0, enc, delta}};
        return 1;
    }
    unsigned buttons_command(Action* out)
    {
        buttons_ = 0;
        for (unsigned n = 0; n < 128; ++n)
            if (held_[n] != NB)
                buttons_ |= 1u << held_[n];
        out[0] = {Action::Post, {Command::Buttons, buttons_ | touchButtons_}};
        return 1;
    }
    unsigned button(uint8_t n, bool down, bool playing, Action* out)
    {
        if (n == mpc::SHIFT) {
            shift_ = down;
            if (!down && exitHeld_) {
                exitHeld_ = false;
                out[0] = {Action::ExitCancel};
                return 1;
            }
            return 0;
        }
        if (n >= mpc::BANK_A && n <= mpc::BANK_D) {
            if (down)
                window_ = n - mpc::BANK_A;
            return 0;
        }
        if (n == mpc::MAIN && shift_) {        // SHIFT + MAIN: held 2 s, back to the MPC app
            exitHeld_ = down;
            out[0] = {down ? Action::ExitHold : Action::ExitCancel};
            return 1;
        }
        if ((n == mpc::MENU && shift_) || n == mpc::BROWSE || n == mpc::SAMPLE_EDIT) {
            out[0] = {Action::Browser, {}, jiant_port::Sample, down};
            return 1;
        }
        return mapped(kMpcButtons.data(), kMpcButtons.size(), n, down, playing, mpc::STOP, out);
    }
    unsigned mapped(const Btn* table, size_t count, uint8_t n, bool down, bool playing, uint8_t stop, Action* out)
    {
        uint8_t fm = NB;
        bool known = false;
        for (size_t i = 0; i < count; ++i)
            if (table[i].note == n) {
                fm = table[i].fm;
                known = true;
                break;
            }
        if (!known || n >= 128)
            return 0;
        if (n == stop) {                       // STOP presses PLAY only while the sequencer runs
            if (down && !playing)
                return 0;
            if (!down && held_[n] == NB)
                return 0;
            fm = jiant_port::PLAY;
        }
        if (fm == NB)
            return 0;
        held_[n] = down ? fm : uint8_t(NB);
        return buttons_command(out);
    }
    unsigned feed_force(unsigned kind, unsigned ch, uint8_t d1, uint8_t d2, bool playing, bool browsing, Action* out)
    {
        (void)ch;
        if ((kind == 0x90 || kind == 0x80) && ch == mpc::CH_PADS) {
            if (d1 < force::PAD_FIRST || d1 >= force::PAD_FIRST + 64)
                return 0;
            unsigned idx = d1 - force::PAD_FIRST, row = idx / 8, col = idx % 8;   // row 0: the top
            bool down = kind == 0x90 && d2 > 0;
            if (browsing) {
                if (row < 6)
                    return 0;
                out[0] = {Action::BrowserPad, {}, (7 - row) * 8 + col, down};
                return 1;
            }
            if (row < 4)
                return 0;
            unsigned key = (7 - row) * 8 + col;
            return key_event(key, key, down, out);
        }
        if (kind == 0xB0 && ch == 0)
            return control(d1, d2, browsing, out);
        if (!((kind == 0x90 || kind == 0x80) && ch == 0))
            return 0;
        bool down = kind == 0x90 && d2 > 0;
        if (d1 == force::SHIFT) {
            shift_ = down;
            if (!down && exitHeld_) {
                exitHeld_ = false;
                out[0] = {Action::ExitCancel};
                return 1;
            }
            return 0;
        }
        if (d1 == force::NAVIGATE && shift_) {
            exitHeld_ = down;
            out[0] = {down ? Action::ExitHold : Action::ExitCancel};
            return 1;
        }
        if (d1 == force::LOAD) {
            out[0] = {Action::Browser, {}, jiant_port::Sample, down};
            return 1;
        }
        return mapped(kForceButtons.data(), kForceButtons.size(), d1, down, playing, force::STOP, out);
    }

    ModelInfo info_;
    uint32_t keys_ = 0, buttons_ = 0, touchKeys_ = 0, touchButtons_ = 0;
    unsigned window_ = 0;
    bool shift_ = false, exitHeld_ = false;
    int master_ = 800;
    std::array<uint8_t, 32> padKey_ = [] { std::array<uint8_t, 32> a {}; a.fill(0xFF); return a; }();
    std::array<uint8_t, 128> held_ = [] { std::array<uint8_t, 128> a {}; a.fill(0xFF); return a; }();
};

}  // namespace jiant_live
