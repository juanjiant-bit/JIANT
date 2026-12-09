// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
//
// jiant-fm: JIANT FM on a standalone MPC (live_app.h), and the tools that run without its hardware.
//   jiant-fm --data DIR [--config FILE]   the instrument (the launcher, release/jiant-fm.sh, stops MPC first)
//   jiant-fm --version                    its version, the CPU it was built for
//   jiant-fm --selftest [FILE.wav]        a note, a pad, a knob and a picture through the whole app, no hardware
//   jiant-fm --headless DIR               a fake device: a scripted session, its pictures (PNG) and sound (WAV)
//   jiant-fm --persist-write DIR / --persist-read DIR   the music kept on the drive, found again by a new process
//   jiant-fm --bench [SECONDS]            the bench song as fast as the CPU goes
//   jiant-fm --probe                      the screen, touch, audio and MIDI this machine offers (nothing taken)
#include "hw_linux.h"
#include "live_app.h"
#include "media.h"
#include <sys/utsname.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#ifndef JIANT_LIVE_VERSION
#define JIANT_LIVE_VERSION "live1"
#endif

using namespace jiant_live;
using jiant_port::Command;

namespace {

constexpr uint32_t kBgPixel = 0x0B0B0D;   // (ui.cpp's background)

const char* arch()
{
#if defined(__aarch64__)
    return "aarch64";
#elif defined(__arm__)
    return "armv7";
#elif defined(__x86_64__)
    return "x86_64";
#else
    return "other";
#endif
}

struct Take { double peak = 0, rms = 0; bool finite = true; };
Take run(LiveApp& app, double seconds, WavOut* wav = nullptr)
{
    unsigned blocks = unsigned(seconds * JIANT_RATE / 128);
    float l[128], r[128];
    Take t;
    double e = 0;
    for (unsigned b = 0; b < blocks; ++b) {
        app.process(nullptr, nullptr, l, r, 128);
        for (unsigned i = 0; i < 128; ++i) {
            t.finite &= std::isfinite(l[i]) && std::isfinite(r[i]);
            t.peak = std::max(t.peak, double(std::max(std::fabs(l[i]), std::fabs(r[i]))));
            e += double(l[i]) * l[i] + double(r[i]) * r[i];
        }
        if (wav)
            wav->add(l, r, 128);
    }
    t.rms = std::sqrt(e / (blocks * 256.0));
    return t;
}

void check(bool ok, const std::string& what)
{
    std::cout << (ok ? "  ok    " : "  FAIL  ") << what << '\n';
    if (!ok)
        throw std::runtime_error(what);
}

int selftest(const char* wavFile)
{
    LiveApp app({"-", 1, "ACV8"});
    WavOut wav;
    app.post({Command::Master, 800});
    const uint8_t padDown[] = {0x99, 0x25, 0x7F}, padUp[] = {0x89, 0x25, 0x00};
    app.surface_bytes(padDown, 3);                       // pad 1: F3
    Take a = run(app, 0.6, &wav);
    app.surface_bytes(padUp, 3);
    Take b = run(app, 2.0, &wav);
    std::vector<uint32_t> px(size_t(kW) * kH);
    bool drew = app.compose(px.data(), true);
    size_t lit = std::count_if(px.begin(), px.end(), [](uint32_t v) { return v != kBgPixel; });
    std::cout << "SELFTEST jiant=" << jiant_version() << " arch=" << arch() << " peak=" << a.peak << " tail_rms=" << b.rms
              << " picture_pixels=" << lit << '\n';
    if (wavFile)
        wav.write(wavFile, JIANT_RATE);
    check(a.finite && b.finite && a.peak > 0.001, "a pad played a note through the firmware");
    check(drew && lit > 100000, "the picture drawn");
    return 0;
}

// a session on the fake device, its pictures and sound in DIR: the screen after boot, a song playing with pads held
// and the Q-Links turned, a touch on the FM-1's EDIT, the SAMPLE BROWSER, the exit question
int headless(const std::string& dir)
{
    std::filesystem::create_directories(dir + "/data");
    LiveApp app({dir + "/data", 7, "ACV8"});
    WavOut wav;
    std::vector<uint32_t> px(size_t(kW) * kH);
    auto shot = [&](const char* name) {
        app.compose(px.data(), true);
        png_write(dir + "/" + name + ".png", px.data(), kW, kH);
        std::cout << "HEADLESS " << dir << "/" << name << ".png\n";
    };
    auto bytes = [&](std::initializer_list<uint8_t> b) { std::vector<uint8_t> v(b); app.surface_bytes(v.data(), v.size()); };
    run(app, 1.0, &wav);
    shot("01-boot");
    jiant_generate(0, 2026, 75, 0);
    bytes({0x90, 0x52, 0x7F}); bytes({0x90, 0x52, 0x00});            // PLAY
    run(app, 2.0, &wav);
    bytes({0x99, 0x28, 0x70}); bytes({0x99, 0x2E, 0x70});            // pads 5 and 7
    app.touch(0, 100, 700, true);                                     // a touch key
    bytes({0xB0, 0x10, 0x03});                                        // Q-Link 1: K1 +3
    run(app, 1.0, &wav);
    shot("02-playing");
    bytes({0x89, 0x28, 0x00}); bytes({0x89, 0x2E, 0x00});
    app.touch(0, 100, 700, false);
    Rect e = layout::button(jiant_port::EDIT);
    app.touch(1, e.x + 10, e.y + 10, true);
    run(app, 0.3, &wav);
    app.touch(1, e.x + 10, e.y + 10, false);
    run(app, 1.0, &wav);
    shot("03-edit");
    bytes({0x90, 0x31, 0x7F}); bytes({0x90, 0x7B, 0x7F}); bytes({0x90, 0x7B, 0x00}); bytes({0x90, 0x31, 0x00});  // SHIFT + MENU
    app.service(true);
    run(app, 0.5, &wav);
    shot("04-samples");
    bytes({0x90, 0x31, 0x7F}); bytes({0x90, 0x7B, 0x7F}); bytes({0x90, 0x7B, 0x00}); bytes({0x90, 0x31, 0x00});
    app.touch(2, layout::kExit.x + 5, layout::kExit.y + 5, true);
    app.touch(2, layout::kExit.x + 5, layout::kExit.y + 5, false);
    run(app, 0.2, &wav);
    shot("05-exit");
    app.touch(3, layout::kConfirmNo.x + 5, layout::kConfirmNo.y + 5, true);
    app.touch(3, layout::kConfirmNo.x + 5, layout::kConfirmNo.y + 5, false);
    wav.write(dir + "/session.wav", JIANT_RATE);
    std::cout << "HEADLESS " << dir << "/session.wav " << app.status() << '\n';
    return 0;
}

// the music saved in the device without the live section (as the MPC Sample app's tool)
std::vector<uint8_t> music()
{
    std::vector<uint8_t> state(jiant_state_max()), kept;
    state.resize(jiant_state_save(state.data(), state.size()));
    auto u32 = [&](size_t at) { return uint32_t(state[at]) | uint32_t(state[at + 1]) << 8 | uint32_t(state[at + 2]) << 16 |
                                       uint32_t(state[at + 3]) << 24; };
    for (size_t at = 12, n = u32(8); n--; ) {
        uint32_t id = u32(at), len = u32(at + 4);
        if (id != 0)
            kept.insert(kept.end(), state.begin() + long(at), state.begin() + long(at + 8 + len));
        if (id == 10)
            for (size_t k = 0, row = kept.size() - len + 8; k < 8 && row + 36 * k + 3 < kept.size(); ++k)
                if ((kept[row + 36 * k + 3] & 0xFE) == 0xA0)
                    kept[row + 36 * k + 3] &= 1;
        at += 8 + len;
    }
    return kept;
}

int persist(const std::string& dir, bool write)
{
    std::string expect = dir + "/expect.bin";
    if (write) {
        {
            LiveApp app({dir, 1, "ACV8"});
            jiant_generate(0, 777, 80, 2);
            run(app, 4.0);
            std::vector<uint8_t> st(jiant_state_max());
            st.resize(jiant_state_save(st.data(), st.size()));
            if (jiant_state_load(st.data(), st.size()) != 0)
                throw std::runtime_error("the song could not be stored");
            run(app, 0.5);
            auto m = music();
            std::ofstream(expect, std::ios::binary).write(reinterpret_cast<const char*>(m.data()), std::streamsize(m.size()));
            std::cout << "PERSIST wrote " << m.size() << " bytes of music\n";
        }   // (leaving: the autosave, flash.img on the drive)
        check(std::filesystem::exists(dir + "/flash.img"), "flash.img written on leaving");
        return 0;
    }
    LiveApp app({dir, 1, "ACV8"});
    run(app, 0.5);
    std::ifstream f(expect, std::ios::binary);
    std::vector<uint8_t> want((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>()), got = music();
    std::cout << "PERSIST read " << got.size() << " bytes of music, expected " << want.size() << '\n';
    check(!want.empty() && got == want, "the music came back from the drive in a new process");
    return 0;
}

int bench(double seconds)
{
    LiveApp app({"-", 1, ""});
    jiant_test_heavy();
    jiant_play(1);
    auto t0 = std::chrono::steady_clock::now();
    run(app, seconds);
    double took = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::cout << "BENCH jiant=" << jiant_version() << " arch=" << arch() << " audio=" << seconds << "s took=" << took
              << "s cpu_pct_of_one_core=" << 100.0 * took / seconds << " worst_half_pct=" << jiant_cpu_peak_percent()
              << " shed=" << jiant_voices_shed() << '\n';
    return 0;
}

}  // namespace

int main(int argc, char** argv)
{
    try {
        std::string a1 = argc > 1 ? argv[1] : "";
        if (a1 == "--version" || a1 == "-v") {
            std::cout << "JIANT FM for MPC " << JIANT_LIVE_VERSION << " (JIANT " << jiant_version() << ", " << arch() << ")\n";
            return 0;
        }
        if (a1 == "--selftest")
            return selftest(argc > 2 ? argv[2] : nullptr);
        if (a1 == "--headless" && argc > 2)
            return headless(argv[2]);
        if ((a1 == "--persist-write" || a1 == "--persist-read") && argc > 2)
            return persist(argv[2], a1 == "--persist-write");
        if (a1 == "--bench")
            return bench(argc > 2 ? std::atof(argv[2]) : 20.0);
        if (a1 == "--probe") {
            std::cout << probe();
            return 0;
        }
        std::string data, conf;
        for (int i = 1; i + 1 < argc; ++i) {
            if (!std::strcmp(argv[i], "--data"))
                data = argv[++i];
            else if (!std::strcmp(argv[i], "--config"))
                conf = argv[++i];
        }
        if (data.empty()) {
            std::cerr << "usage: jiant-fm --data DIR [--config FILE] | --version | --selftest | --headless DIR | --probe\n";
            return 2;
        }
        Config cfg = conf.empty() ? Config {} : config_read(conf);
        std::string model = cfg.count("model") ? cfg["model"] : product_code();
        int rc;
        {
            LiveApp app({data, 0, model});
            rc = run_device(app, cfg);
        }   // (leaving: the music and the slots written to the drive)
        return rc;
    } catch (const std::exception& e) {
        std::cerr << "jiant-fm: " << e.what() << '\n';
        return 1;
    }
}
