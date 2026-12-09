// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
//
// JIANT FM as the whole instrument of a standalone MPC (Live, Live II, One, X, Key, Force; Gen2 Live III, One, Key):
// the firmware's core (ports/core) at 44.1 kHz, its 240 x 240 screen twice its size in the middle of the MPC's
// 1280 x 800 touch screen, the FM-1's buttons, encoders and keys that the MPC lacks as touch controls around it, the
// MPC's pads, Q-Links, wheel and buttons as the FM-1's panel (surface_map.h), MIDI in from DIN and USB, and the
// device's flash and sample slots kept on the drive JIANT runs from. No hardware here: hw_linux.cpp (DRM, ALSA,
// evdev) and the tools (main.cpp, the tests) drive it.
//
// Threads, as in the MPC Sample app: the core belongs to the audio thread (process). The input thread turns the
// surface, the MIDI ports and the touches into commands through a lock-free queue; the audio thread hands back the
// screen (a seqlock), the lights and the load (atomics) and a copy of the flash for the service thread to write.
// The UI thread composes the 1280 x 800 picture (compose). The SAMPLE BROWSER (ports/mpc-sample sample_browser.h)
// and the slots' files (sample_files.h) are the MPC Sample app's, used as they are.
#pragma once
#include "jiant/panel_map.h"
#include "jiant/sample_browser.h"
#include "jiant/sample_files.h"
#include "jiant_core.h"
#include "surface_map.h"
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

namespace jiant_live {

constexpr int kW = 1280, kH = 800;           // the MPCs' screen, landscape
constexpr unsigned kMaxBlock = 1024;

struct Rect {
    int x, y, w, h;
    bool has(int px, int py) const { return px >= x && py >= y && px < x + w && py < y + h; }
};

// the picture's parts (ui.cpp): JIANT's screen at 2x, the FM-1's buttons and encoders on both sides, its 27 keys below
namespace layout {
constexpr Rect kScreen {400, 56, 480, 480};
constexpr Rect kTitle {0, 0, kW, 48};
constexpr Rect kExit {1160, 6, 108, 36};
constexpr Rect kKeys {16, 584, 1248, 200};
Rect button(unsigned fm);                     // an FM-1 button's touch area
Rect knob(unsigned enc);                      // an encoder's
Rect master();                                // the MASTER slider
Rect samples();                               // SAMPLES (the browser)
Rect slot(unsigned k);                        // the browser's 16 slots (over the keys)
Rect browser_button(unsigned i);              // its CLOSE, PLAY, LOAD, CLEAR, SOURCE, REC
Rect browser_file(unsigned row);              // a row of its file list (in the screen)
int key_at(int x, int y);                     // the keyboard's key under a point, -1 none
Rect key_rect(unsigned key, bool* black);
constexpr Rect kConfirmYes {440, 440, 180, 64}, kConfirmNo {660, 440, 180, 64};
}  // namespace layout

class LiveApp {
public:
    struct Options {
        std::string data;            // the folder of flash.img and Samples ("-": none, the tools)
        uint32_t seed = 0;           // 0: from the clock
        std::string model;           // the product code (ACV8 ...), "" unknown
    };
    explicit LiveApp(const Options& o);
    ~LiveApp();
    LiveApp(const LiveApp&) = delete;
    LiveApp& operator=(const LiveApp&) = delete;

    // audio thread: n frames at 44.1 kHz (n <= kMaxBlock); input may be null
    void process(const float* inL, const float* inR, float* outL, float* outR, unsigned n);

    // input thread
    void surface_bytes(const uint8_t* b, size_t n);          // the surface's port (Private)
    void midi_bytes(unsigned port, const uint8_t* b, size_t n); // DIN, USB: to JIANT as MIDI (port < 8)
    void touch(unsigned id, int x, int y, bool down);         // one contact (id < 10), in the picture's pixels
    void tick();                                              // every few ms: the exit hold, the drags
    size_t surface_out(uint8_t* buf, size_t cap);             // the lights for the surface, what changed
    void post(const jiant_port::Command& c);

    // UI thread: the picture, XRGB8888, kW x kH; true when it changed since the last call (force: draw anyway)
    bool compose(uint32_t* px, bool force = false);
    bool exit_requested() const { return exit_.load(); }
    void request_exit() { exit_.store(true); }

    // service thread (every ~100 ms; flush: write a changed slot and a waiting flash at once)
    void service(bool flush = false);
    std::string status() const;
    const ModelInfo& model() const { return map_.info(); }
    std::string data_folder() const { return folder_; }

    // the tools
    uint32_t flash_saves() const { return flashSaves_.load(); }
    bool browser_open() const { return browserOpen_.load(); }

private:
    void apply(const jiant_port::Command& c);
    void act(const Action& a);
    void publish();
    void copy_flash_step();
    bool save_flash();
    void samples_audio(const float* inL, const float* inR, unsigned n);
    void browser_action(jiant_port::SampleBrowser::Action a);
    void load_slots_at_start();
    std::string samples_folder() const;
    void touch_update();
    void draw_browser(uint32_t* px);

    std::string folder_;
    SurfaceMap map_;                                  // input thread
    struct MidiParse { uint8_t status = 0, d[2] {}, n = 0; bool sysex = false; };
    MidiParse surfaceParse_;
    std::array<MidiParse, 8> portParse_;
    template <class F> void parse(MidiParse& p, const uint8_t* b, size_t n, F&& f);

    // input -> audio
    static constexpr unsigned kQueue = 1024;
    std::array<jiant_port::Command, kQueue> queue_ {};
    std::atomic<uint32_t> qWrite_ {0}, qRead_ {0};
    std::mutex postMutex_;                            // (the tools post from their own thread too)

    // touches: each contact's place and what it holds
    struct Contact { bool down = false; int x = 0, y = 0, startY = 0, enc = -1, key = -1, button = -1, steps = 0; bool master = false; };
    std::array<Contact, 10> contacts_ {};
    bool confirm_ = false;                            // the exit question is up (input thread)
    std::atomic<bool> confirmShown_ {false};
    std::atomic<bool> exit_ {false};
    std::chrono::steady_clock::time_point exitHoldSince_ {};
    bool exitHold_ = false;
    std::atomic<uint32_t> touchKeys_ {0}, touchButtons_ {0};
    std::atomic<uint32_t> master_ {800};
    std::array<std::atomic<int32_t>, 7> encPos_ {};   // the encoders' turns, for the knobs' pictures

    // audio -> UI: the screen under a sequence count (odd while written)
    std::atomic<uint32_t> screenSeq_ {0};
    std::array<uint16_t, 240 * 240> screenShared_ {};
    std::array<uint16_t, 240 * 240> screenLocal_ {};
    uint32_t screenDraws_ = ~0u, sinceScreen_ = 0;
    std::atomic<uint32_t> screenVersion_ {0};
    uint32_t composedVersion_ = ~0u, composedKey_ = ~0u;

    // audio -> others
    std::atomic<bool> playing_ {false};
    std::atomic<uint32_t> ledButtons_ {0}, ledKeys_ {0}, cpu_ {0}, cpuPeak_ {0}, shed_ {0};
    std::atomic<bool> governed_ {false};
    std::atomic<uint32_t> blocks_ {0};
    float level_ = 0.0f;
    std::atomic<uint32_t> meter_ {0};

    // the lights last sent to the surface (input thread)
    std::array<uint8_t, 128> ledSent_ {};
    std::array<uint32_t, 64> padSent_ {};
    bool ledsInit_ = false;

    // the flash: audio -> service
    std::vector<uint8_t> flashCopy_;
    uint32_t flashWritesSeen_ = 0, flashQuiet_ = 0, flashCopyAt_ = 0, flashCopyWrites_ = 0;
    bool flashCopying_ = false;
    std::atomic<bool> flashReady_ {false};
    std::atomic<uint32_t> flashSaves_ {0};
    uint32_t audioFrames_ = 0;                        // frames since the last block boundary of 128

    // the samples (as the MPC Sample app)
    struct SampleReq { enum Kind : uint8_t { Load, Clear, Audition, Scan } kind; uint8_t slot; uint32_t file; };
    std::array<SampleReq, 64> sreq_ {};
    std::atomic<uint32_t> sreqW_ {0}, sreqR_ {0};
    jiant_port::SampleBrowser browser_;               // input thread
    std::atomic<bool> browserOpen_ {false};
    std::atomic<unsigned> browserSlot_ {0}, browserFile_ {0}, browserSource_ {0};
    std::array<std::atomic<jiant_sample*>, jiant_port::kSlots> slotIn_ {};
    std::atomic<uint32_t> clearMask_ {0}, savedMask_ {0};
    std::array<std::atomic<uint32_t>, jiant_port::kSlots> savedGen_ {};
    std::atomic<jiant_sample*> auditionIn_ {nullptr}, auditionOut_ {nullptr};
    std::atomic<bool> auditionStop_ {false};
    jiant_sample* audition_ = nullptr;
    uint32_t auditionAt_ = 0;
    std::array<std::atomic<uint32_t>, jiant_port::kSlots> slotFrames_ {}, slotGen_ {}, slotCh_ {};
    std::atomic<uint32_t> slotChanged_ {0}, recState_ {0}, recFrames_ {0};
    std::atomic<bool> auditioning_ {false};
    uint32_t snapBlocks_ = 0;
    jiant_port::SlotMap map0_;
    std::vector<std::string> files_;
    mutable std::mutex filesMutex_;
    std::array<std::string, jiant_port::kSlots> slotNames_;
    std::atomic<uint32_t> fileCount_ {0}, slotSaves_ {0}, slotLoads_ {0}, filesVersion_ {0};
    std::array<uint32_t, jiant_port::kSlots> changeSeenGen_ {};
    std::array<std::chrono::steady_clock::time_point, jiant_port::kSlots> changeSeenAt_ {};
    std::chrono::steady_clock::time_point scanAt_ {};
};

}  // namespace jiant_live
