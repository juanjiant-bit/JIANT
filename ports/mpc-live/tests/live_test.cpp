// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
// The MPC Live app without hardware: the surface maps of an MPC and a Force, then the app itself (the firmware
// booted): pads -> keys -> sound, Q-Links and the wheel -> encoders, touches on the FM-1's buttons, keys and
// encoders, the lights sent back to the surface, the SAMPLE BROWSER loading a WAV from the drive, the exit.
// Usage: live_test DIR (a scratch folder)
#include "live_app.h"
#include "media.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

using namespace jiant_live;
using jiant_port::Command;
static int fails;
#define CHECK(c, what) do { bool ok_ = (c); std::printf("  %s  %s\n", ok_ ? "ok  " : "FAIL", what); fails += !ok_; } while (0)

static unsigned feed(SurfaceMap& m, uint8_t a, uint8_t b, uint8_t c, Action* out, bool playing = false, bool browsing = false)
{
    return m.feed(a, b, c, playing, browsing, out);
}

static void surface_maps()
{
    std::printf("the MPC's surface (MPC Live)\n");
    SurfaceMap m(model_info("ACV8"));
    Action o[2];
    CHECK(std::string(m.info().name) == "MPC Live" && m.info().qlinks == 4, "ACV8 is an MPC Live with 4 Q-Links");
    CHECK(feed(m, 0x99, 0x25, 0x60, o) == 1 && o[0].cmd.kind == Command::Keys && o[0].cmd.value == 1u, "pad 1 is F3 (bank A)");
    feed(m, 0x99, 0x35, 0x60, o);
    CHECK(o[0].cmd.value == (1u | 1u << 15), "pad 16 is G#4, both held");
    feed(m, 0x90, mpc::BANK_C, 0x7F, o);
    CHECK(m.window() == 2 && m.padKey(0) == 8, "PAD BANK C: the window from C#4");
    feed(m, 0x89, 0x25, 0, o);
    CHECK(o[0].cmd.value == 1u << 15, "a pad lets go of the key it pressed, not its new bank's");
    feed(m, 0x99, 0x35, 0, o);                            // (note on, velocity 0: a release)
    CHECK(o[0].cmd.value == 0, "note-on velocity 0 lets go");
    CHECK(feed(m, 0x90, mpc::PLAY, 0x7F, o) == 1 && o[0].cmd.value == 1u << jiant_port::PLAY, "PLAY is PLAY");
    feed(m, 0x90, mpc::PLAY, 0, o);
    CHECK(feed(m, 0x90, mpc::STOP, 0x7F, o) == 0, "STOP does nothing while stopped");
    CHECK(feed(m, 0x90, mpc::STOP, 0x7F, o, true) == 1 && o[0].cmd.value == 1u << jiant_port::PLAY, "STOP presses PLAY while playing");
    feed(m, 0x90, mpc::STOP, 0, o);
    CHECK(o[0].cmd.value == 0, "and lets it go");
    feed(m, 0x90, mpc::MAIN, 0x7F, o);
    feed(m, 0x90, mpc::COPY, 0x7F, o);
    CHECK(o[0].cmd.value == (1u << jiant_port::HOME | 1u << jiant_port::SAVE), "MAIN + COPY: HOME and SAVE held together");
    feed(m, 0x90, mpc::MAIN, 0, o);
    feed(m, 0x90, mpc::COPY, 0, o);
    static const struct { uint8_t note; unsigned fm; const char* what; } kMap[] = {
        {mpc::MENU, jiant_port::GLO, "MENU is GLO"}, {mpc::UNDO, jiant_port::EDIT, "UNDO is EDIT"},
        {mpc::TAP, jiant_port::SEQ, "TAP is SEQ"}, {mpc::NOTE_REPEAT, jiant_port::ARP, "NOTE REPEAT is ARP"},
        {mpc::FULL_LEVEL, jiant_port::FX, "FULL LEVEL is FX"}, {mpc::LEVEL16, jiant_port::SCL, "16 LEVEL is SCL"},
        {mpc::ERASE, jiant_port::ENV, "ERASE is ENV"}, {mpc::QLINK, jiant_port::LFO, "Q-LINK is LFO"},
        {mpc::REC, jiant_port::REC, "REC is REC"}, {mpc::OVERDUB, jiant_port::REC, "OVERDUB is REC"},
        {mpc::MINUS, jiant_port::OCTDN, "- is OCT -"}, {mpc::PLUS, jiant_port::OCTUP, "+ is OCT +"},
        {mpc::PLAY_START, jiant_port::PLAY, "PLAY START is PLAY"},
    };
    for (const auto& k : kMap) {
        bool ok = feed(m, 0x90, k.note, 0x7F, o) == 1 && o[0].cmd.value == 1u << k.fm;
        feed(m, 0x90, k.note, 0, o);
        ok = ok && o[0].cmd.value == 0;
        CHECK(ok, k.what);
    }
    feed(m, 0xB0, 0x10, 0x02, o);
    CHECK(o[0].cmd.kind == Command::Encoder && o[0].cmd.encoder == jiant_port::K1 && o[0].cmd.steps == 2, "Q-Link 1 +2: K1 two steps");
    feed(m, 0xB0, 0x13, 0x7F, o);
    CHECK(o[0].cmd.encoder == jiant_port::K4 && o[0].cmd.steps == -1, "Q-Link 4 -1: K4 back a step");
    CHECK(feed(m, 0xB0, 0x14, 0x01, o) == 0, "a fifth Q-Link: none on a Live");
    feed(m, 0xB0, mpc::CC_WHEEL, 0x01, o);
    CHECK(o[0].cmd.encoder == jiant_port::SELECT && o[0].cmd.steps == 1, "the wheel is SELECT");
    feed(m, 0x90, mpc::SHIFT, 0x7F, o);
    feed(m, 0xB0, mpc::CC_WHEEL, 0x7E, o);
    CHECK(o[0].cmd.encoder == jiant_port::PRESET && o[0].cmd.steps == -2, "SHIFT + wheel is PRESETS");
    feed(m, 0xB0, 0x10, 0x01, o);
    CHECK(o[0].cmd.encoder == jiant_port::ALGO, "SHIFT + Q-Link 1 is ALGORITHM");
    CHECK(feed(m, 0x90, mpc::MENU, 0x7F, o) == 1 && o[0].kind == Action::Browser, "SHIFT + MENU (BROWSE): the SAMPLE BROWSER");
    feed(m, 0x90, mpc::MENU, 0, o);
    CHECK(feed(m, 0x90, mpc::MAIN, 0x7F, o) == 1 && o[0].kind == Action::ExitHold, "SHIFT + MAIN held: the way back to MPC");
    feed(m, 0x90, mpc::SHIFT, 0, o);
    CHECK(o[0].kind == Action::ExitCancel, "let go early: cancelled");
    CHECK(feed(m, 0x99, 0x24, 0x40, o, false, true) == 1 && o[0].kind == Action::BrowserPad && o[0].arg == 1,
          "the browser open: pad 2 picks slot 2");
    CHECK(m.ledFor(jiant_port::HOME) == mpc::MAIN && m.ledFor(jiant_port::GLO) == mpc::MENU, "the lights: HOME on MAIN, GLO on MENU");

    std::printf("the MPC X (16 Q-Links)\n");
    SurfaceMap x(model_info("ACV5"));
    feed(x, 0xB0, 0x14, 0x01, o);
    CHECK(o[0].cmd.encoder == jiant_port::ALGO, "Q-Link 5 is ALGORITHM");
    feed(x, 0xB0, 0x16, 0x01, o);
    CHECK(o[0].cmd.encoder == jiant_port::SELECT, "Q-Link 7 is SELECT");
    CHECK(feed(x, 0x90, mpc::PROG_EDIT, 0x7F, o) == 1 && o[0].cmd.value == 1u << jiant_port::EDIT, "PROG EDIT is EDIT");

    std::printf("the Force\n");
    SurfaceMap f(model_info("ADA2"));
    CHECK(f.info().force && f.info().qlinks == 8, "ADA2 is a Force with 8 Q-Links");
    CHECK(feed(f, 0x99, force::PAD_FIRST + 56, 0x50, o) == 1 && o[0].cmd.value == 1u, "bottom-left pad is F3");
    feed(f, 0x99, force::PAD_FIRST + 32 + 2, 0x50, o);
    CHECK(o[0].cmd.value == (1u | 1u << 26), "row 4 from the bottom, third pad: G5 (key 26)");
    CHECK(feed(f, 0x99, force::PAD_FIRST + 32 + 3, 0x50, o) == 0, "past G5: nothing");
    CHECK(feed(f, 0x99, force::PAD_FIRST, 0x50, o) == 0, "the top rows: nothing");
    feed(f, 0x90, force::NAVIGATE, 0x7F, o);
    CHECK(o[0].cmd.value == 1u << jiant_port::HOME, "NAVIGATE is HOME");
    feed(f, 0x90, force::NAVIGATE, 0, o);
    feed(f, 0xB0, 0x17, 0x02, o);
    CHECK(o[0].cmd.kind == Command::Master && o[0].cmd.value == 832, "Q-Link 8 is MASTER");
    CHECK(feed(f, 0x90, force::LOAD, 0x7F, o) == 1 && o[0].kind == Action::Browser, "LOAD opens the browser");
}

static double rms(LiveApp& app, double seconds)
{
    float l[128], r[128];
    double e = 0;
    unsigned blocks = unsigned(seconds * JIANT_RATE / 128);
    for (unsigned b = 0; b < blocks; ++b) {
        app.process(nullptr, nullptr, l, r, 128);
        for (unsigned i = 0; i < 128; ++i)
            e += double(l[i]) * l[i] + double(r[i]) * r[i];
    }
    return std::sqrt(e / (blocks * 256.0));
}

static uint64_t hash_picture(LiveApp& app, std::vector<uint32_t>& px)
{
    app.compose(px.data(), true);
    uint64_t h = 1469598103934665603ull;
    for (uint32_t v : px)
        h = (h ^ v) * 1099511628211ull;
    return h;
}

static uint64_t hash_screen(LiveApp& app, std::vector<uint32_t>& px)
{
    app.compose(px.data(), true);
    uint64_t h = 1469598103934665603ull;
    const Rect s = layout::kScreen;
    for (int y = s.y; y < s.y + s.h; ++y)
        for (int x = s.x; x < s.x + s.w; ++x)
            h = (h ^ px[size_t(y) * kW + x]) * 1099511628211ull;
    return h;
}

static void the_app(const std::string& dir)
{
    std::printf("the app (JIANT booted)\n");
    std::string data = dir + "/data";
    std::filesystem::create_directories(data + "/Samples");
    {   // a WAV for the browser: 0.5 s of 220 Hz, mono, 48 kHz
        std::vector<int16_t> pcm(24000);
        for (size_t i = 0; i < pcm.size(); ++i)
            pcm[i] = int16_t(12000 * std::sin(2 * M_PI * 220 * double(i) / 48000));
        jiant_port::wav_write16(data + "/Samples/tone.wav", pcm.data(), nullptr, uint32_t(pcm.size()), 1, 48000);
    }
    LiveApp app({data, 3, "ACV8"});
    std::vector<uint32_t> px(size_t(kW) * kH);
    double quiet = rms(app, 1.0);
    CHECK(quiet < 0.001, "silent after boot");
    uint64_t boot = hash_screen(app, px);
    CHECK(app.compose(px.data(), true) && std::count(px.begin(), px.end(), 0xFF7A00u) > 500, "the picture has JIANT's orange");
    png_write(dir + "/boot.png", px.data(), kW, kH);

    const uint8_t pad[] = {0x99, 0x28, 0x7F};           // pad 5: A3
    app.surface_bytes(pad, 3);
    double held = rms(app, 0.5);
    CHECK(held > 0.005, "a pad held: JIANT sounds");
    uint8_t lights[2048];
    size_t n = app.surface_out(lights, sizeof lights);
    bool padWhite = false;
    for (size_t i = 0; i + 11 < n; ++i)
        if (lights[i] == 0xF0 && lights[i + 4] == 0x65 && lights[i + 7] == 4 && lights[i + 8] == 0x64)
            padWhite = true;
    CHECK(n > 16 * 12 && padWhite, "the lights: every pad's colour, pad 5 white while held");
    CHECK(app.surface_out(lights, sizeof lights) == 0, "nothing again while nothing changed");
    const uint8_t padUp[] = {0x89, 0x28, 0x00};
    app.surface_bytes(padUp, 3);
    rms(app, 2.0);
    CHECK(rms(app, 0.5) < held / 4, "let go: it fades");

    uint64_t before = hash_screen(app, px);
    const uint8_t knob[] = {0xB0, 0x10, 0x05};          // Q-Link 1: K1 +5
    app.surface_bytes(knob, 3);
    rms(app, 0.3);
    CHECK(hash_screen(app, px) != before, "Q-Link 1 turned: JIANT's screen changed");

    before = hash_screen(app, px);
    Rect e = layout::button(jiant_port::EDIT);
    app.touch(0, e.x + 20, e.y + 20, true);
    rms(app, 0.2);
    app.touch(0, e.x + 20, e.y + 20, false);
    rms(app, 0.5);
    uint64_t edit = hash_screen(app, px);
    CHECK(edit != before && edit != boot, "the touch screen's EDIT: JIANT's EDIT page");

    Rect h = layout::button(jiant_port::HOME);
    app.touch(1, h.x + 5, h.y + 5, true);
    rms(app, 0.2);
    app.touch(1, h.x + 5, h.y + 5, false);
    rms(app, 0.5);
    before = hash_screen(app, px);
    Rect k = layout::knob(jiant_port::SELECT);
    app.touch(2, k.x + k.w / 2, k.y + k.h / 2, true);
    app.touch(2, k.x + k.w / 2, k.y + k.h / 2 - 60, true);   // dragged up 60 px: 4 steps
    app.touch(2, k.x + k.w / 2, k.y + k.h / 2 - 60, false);
    rms(app, 0.5);
    CHECK(hash_screen(app, px) != before, "the touch SELECT dragged: the screen moved");

    Rect key = layout::key_rect(12, nullptr);           // F4
    app.touch(3, key.x + key.w / 2, key.y + key.h - 10, true);
    CHECK(rms(app, 0.5) > 0.005, "a touch key plays");
    app.touch(3, key.x + key.w / 2, key.y + key.h - 10, false);
    rms(app, 2.0);

    // the SAMPLE BROWSER: SHIFT + MENU, the file, LOAD into slot 3
    const uint8_t sh[] = {0x90, 0x31, 0x7F, 0x90, 0x7B, 0x7F, 0x90, 0x7B, 0x00, 0x90, 0x31, 0x00};
    app.surface_bytes(sh, sizeof sh);
    app.service(true);
    CHECK(app.browser_open(), "SHIFT + MENU opens the SAMPLE BROWSER");
    Rect s3 = layout::slot(2);
    app.touch(4, s3.x + 5, s3.y + 5, true);
    app.touch(4, s3.x + 5, s3.y + 5, false);
    Rect load = layout::browser_button(2);
    app.touch(5, load.x + 5, load.y + 5, true);
    app.touch(5, load.x + 5, load.y + 5, false);
    app.service(true);
    rms(app, 0.1);
    rms(app, 0.5);
    jiant_slot_info_t in;
    jiant_slot_info(2, &in);
    CHECK(in.frames == 22050 && std::string(in.name) == "tone", "LOAD: tone.wav in slot 3, resampled to 44.1 kHz");
    hash_picture(app, px);
    png_write(dir + "/browser.png", px.data(), kW, kH);
    app.service(true);
    CHECK(jiant_port::slots_read(data + "/Samples/slots.json")[2] == "tone.wav", "slots.json names it");
    Rect close = layout::browser_button(0);
    app.touch(6, close.x + 5, close.y + 5, true);
    app.touch(6, close.x + 5, close.y + 5, false);
    CHECK(!app.browser_open(), "CLOSE");

    app.touch(7, layout::kExit.x + 4, layout::kExit.y + 4, true);
    app.touch(7, layout::kExit.x + 4, layout::kExit.y + 4, false);
    app.touch(7, layout::kConfirmNo.x + 4, layout::kConfirmNo.y + 4, true);
    app.touch(7, layout::kConfirmNo.x + 4, layout::kConfirmNo.y + 4, false);
    CHECK(!app.exit_requested(), "EXIT, then NO: JIANT stays");
    app.touch(7, layout::kExit.x + 4, layout::kExit.y + 4, true);
    app.touch(7, layout::kExit.x + 4, layout::kExit.y + 4, false);
    app.touch(7, layout::kConfirmYes.x + 4, layout::kConfirmYes.y + 4, true);
    CHECK(app.exit_requested(), "EXIT, then YES: back to the MPC app");

    const uint8_t midi[] = {0x90, 60, 100};             // a DIN / USB keyboard
    app.midi_bytes(0, midi, 3);
    CHECK(rms(app, 0.5) > 0.005, "MIDI from a keyboard plays");
}

int main(int argc, char** argv)
{
    std::string dir = argc > 1 ? argv[1] : ".";
    surface_maps();
    the_app(dir);
    std::printf(fails ? "live_test: %d FAILED\n" : "live_test: all passed\n", fails);
    return fails ? 1 : 0;
}
