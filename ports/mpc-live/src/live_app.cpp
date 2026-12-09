// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
#include "live_app.h"
#include <unistd.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>

namespace fs = std::filesystem;
using jiant_port::Command;

namespace jiant_live {

namespace {
constexpr const char* kFlashFile = "flash.img";
constexpr uint32_t kQuietFrames = 44100;          // ~1 s without a flash write before it is copied out
constexpr size_t kCopyChunk = 64 * 1024;
constexpr int kDragStep = 14;                     // touch encoders: pixels a step
constexpr auto kExitHold = std::chrono::seconds(2);

bool load_flash(const std::string& file, std::vector<uint8_t>& image)
{
    size_t size = 0;
    jiant_flash(&size);
    FILE* f = std::fopen(file.c_str(), "rb");
    if (!f)
        return false;
    image.resize(size);
    bool ok = std::fread(image.data(), 1, size, f) == size && std::fgetc(f) == EOF;
    std::fclose(f);
    return ok;
}
}  // namespace

LiveApp::LiveApp(const Options& o) : folder_(o.data), map_(model_info(o.model.c_str()))
{
    if (!folder_.empty() && folder_ != "-") {
        std::vector<uint8_t> image;
        if (load_flash(folder_ + "/" + kFlashFile, image))
            jiant_flash_restore(image.data(), image.size());
    }
    uint32_t seed = o.seed ? o.seed : uint32_t(std::chrono::steady_clock::now().time_since_epoch().count()) | 1u;
    jiant_editor_host(3);
    jiant_boot(seed, 1);
    jiant_master(master_.load());
    load_slots_at_start();
    size_t size = 0;
    jiant_flash(&size);
    flashCopy_.resize(size);
    flashWritesSeen_ = flashCopyWrites_ = jiant_flash_writes();
}

LiveApp::~LiveApp()
{
    // the audio thread has stopped: the music into the autosave, then the flash straight from the core
    if (folder_.empty() || folder_ == "-")
        return;
    jiant_play(0);
    jiant_autosave_now();
    service(true);
    if (jiant_flash_writes() != flashCopyWrites_) {
        size_t size = 0;
        const uint8_t* image = jiant_flash(&size);
        std::memcpy(flashCopy_.data(), image, size);
        save_flash();
    }
}

// ------------------------------------------------------------------------------------------- input thread ---

void LiveApp::post(const Command& c)
{
    if (c.kind == Command::None)
        return;
    if (c.kind == Command::Encoder && c.encoder < encPos_.size())
        encPos_[c.encoder].fetch_add(c.steps, std::memory_order_relaxed);
    if (c.kind == Command::Master)
        master_.store(c.value, std::memory_order_relaxed);
    std::lock_guard<std::mutex> lock(postMutex_);
    uint32_t w = qWrite_.load(std::memory_order_relaxed);
    if (w - qRead_.load(std::memory_order_acquire) >= kQueue)
        return;
    queue_[w % kQueue] = c;
    qWrite_.store(w + 1, std::memory_order_release);
}

template <class F> void LiveApp::parse(MidiParse& p, const uint8_t* b, size_t n, F&& f)
{
    for (size_t i = 0; i < n; ++i) {
        uint8_t c = b[i];
        if (c >= 0xF8) {                        // realtime, anywhere
            f(c, 0, 0);
            continue;
        }
        if (c == 0xF0) { p.sysex = true; p.status = 0; continue; }
        if (c == 0xF7) { p.sysex = false; continue; }
        if (c >= 0xF1) { p.status = 0; p.sysex = false; continue; }
        if (c & 0x80) { p.sysex = false; p.status = c; p.n = 0; continue; }
        if (p.sysex || !p.status)
            continue;
        p.d[p.n++] = c;
        unsigned need = ((p.status & 0xF0) == 0xC0 || (p.status & 0xF0) == 0xD0) ? 1 : 2;
        if (p.n >= need) {
            f(p.status, p.d[0], need == 2 ? p.d[1] : 0);
            p.n = 0;
        }
    }
}

void LiveApp::act(const Action& a)
{
    using A = jiant_port::SampleBrowser::Action;
    switch (a.kind) {
    case Action::Post: post(a.cmd); break;
    case Action::Browser: {
        A r = browser_.button(a.arg, a.down);
        if (r != A::None)
            browser_action(r);
        break;
    }
    case Action::BrowserPad: browser_action(browser_.pad(a.arg, a.down)); break;
    case Action::BrowserWheel: browser_action(browser_.wheel(int(a.arg))); break;
    case Action::ExitHold:
        exitHold_ = true;
        exitHoldSince_ = std::chrono::steady_clock::now();
        break;
    case Action::ExitCancel: exitHold_ = false; break;
    default: break;
    }
}

void LiveApp::surface_bytes(const uint8_t* b, size_t n)
{
    parse(surfaceParse_, b, n, [&](uint8_t st, uint8_t d1, uint8_t d2) {
        if (st >= 0xF8)
            return;
        Action out[2];
        unsigned k = map_.feed(st, d1, d2, playing_.load(std::memory_order_relaxed), browser_.open(), out);
        for (unsigned i = 0; i < k; ++i)
            act(out[i]);
    });
}

void LiveApp::midi_bytes(unsigned port, const uint8_t* b, size_t n)
{
    if (port >= portParse_.size())
        return;
    parse(portParse_[port], b, n, [&](uint8_t st, uint8_t d1, uint8_t d2) {
        post({Command::Midi, uint32_t(st) | uint32_t(d1) << 8 | uint32_t(d2) << 16});
    });
}

void LiveApp::tick()
{
    if (exitHold_ && std::chrono::steady_clock::now() - exitHoldSince_ >= kExitHold) {
        exitHold_ = false;
        exit_.store(true);
    }
}

// a touch: down, moved or up. The FM-1's buttons are held while touched, its keys sound while touched (a finger
// sliding over the keys plays each), an encoder turns a step for every 14 pixels dragged up (or down)
void LiveApp::touch(unsigned id, int x, int y, bool down)
{
    if (id >= contacts_.size())
        return;
    Contact& c = contacts_[id];
    if (!down) {
        if (!c.down)
            return;
        c = Contact {};
        touch_update();
        return;
    }
    bool fresh = !c.down;
    c.x = x;
    c.y = y;
    if (fresh) {
        c.down = true;
        c.startY = y;
        c.steps = 0;
        if (confirm_) {                        // the exit question
            if (layout::kConfirmYes.has(x, y))
                exit_.store(true);
            if (layout::kConfirmYes.has(x, y) || layout::kConfirmNo.has(x, y)) {
                confirm_ = false;
                confirmShown_.store(false);
            }
            c.down = false;
            return;
        }
        if (layout::kExit.has(x, y)) {
            confirm_ = true;
            confirmShown_.store(true);
            c.down = false;
            return;
        }
        if (browser_.open()) {                 // the browser's own touch controls
            using B = jiant_port::MpcButton;
            static constexpr B kB[] = {B::TopLeft, B::TopMiddle, B::TopRight, B::Erase, B::SampleSelect, B::SampleRecord};
            for (unsigned i = 0; i < 6; ++i)
                if (layout::browser_button(i).has(x, y)) {
                    browser_action(browser_.button(kB[i], true));
                    browser_.button(kB[i], false);
                    c.down = false;
                    return;
                }
            for (unsigned k = 0; k < 16; ++k)
                if (layout::slot(k).has(x, y)) {
                    browser_action(browser_.pad(k, true));
                    c.down = false;
                    return;
                }
            for (unsigned r = 0; r < 9; ++r)
                if (layout::browser_file(r).has(x, y)) {
                    unsigned f = browser_.file(), first = f > 4 ? f - 4 : 0;
                    browser_action(browser_.wheel(int(first + r) - int(f)));
                    c.down = false;
                    return;
                }
        }
        if (layout::samples().has(x, y)) {
            act({Action::Browser, {}, jiant_port::Sample, true});
            browser_.button(jiant_port::Sample, false);
            c.down = false;
            return;
        }
        if (layout::master().has(x, y))
            c.master = true;
        for (unsigned e = 0; e < jiant_port::NoEncoder; ++e)
            if (layout::knob(e).has(x, y))
                c.enc = int(e);
        for (unsigned b = 0; b < 14; ++b)
            if (layout::button(b).has(x, y))
                c.button = int(b);
    }
    if (c.master) {
        Rect m = layout::master();
        int v = std::clamp((m.y + m.h - y) * 1023 / std::max(1, m.h), 0, 1023);
        master_.store(uint32_t(v));
        post({Command::Master, uint32_t(v)});
        return;
    }
    if (c.enc >= 0) {
        int steps = (c.startY - y) / kDragStep;
        if (steps != c.steps) {
            post({Command::Encoder, 0, uint8_t(c.enc), steps - c.steps});
            c.steps = steps;
        }
        return;
    }
    if (c.button >= 0) {
        if (fresh)
            touch_update();
        return;
    }
    if (!browser_.open()) {
        int k = layout::key_at(x, y);
        if (k != c.key) {
            c.key = k;
            touch_update();
        }
    }
}

void LiveApp::touch_update()
{
    uint32_t keys = 0, buttons = 0;
    for (const auto& c : contacts_) {
        if (!c.down)
            continue;
        if (c.key >= 0)
            keys |= 1u << c.key;
        if (c.button >= 0)
            buttons |= 1u << c.button;
    }
    if (keys != touchKeys_.load()) {
        touchKeys_.store(keys);
        post(map_.touch_keys(keys));
    }
    if (buttons != touchButtons_.load()) {
        touchButtons_.store(buttons);
        post(map_.touch_buttons(buttons));
    }
}

// the lights: the FM-1's lit buttons on the MPC buttons standing for them (bright 3, dim 1), PAD BANK's window,
// the pads in JIANT's orange where their key is lit (white while held), the browser's slots
size_t LiveApp::surface_out(uint8_t* buf, size_t cap)
{
    size_t n = 0;
    auto led = [&](uint8_t note, uint8_t v) {
        if (note >= 128 || (ledsInit_ && ledSent_[note] == v) || n + 3 > cap)
            return;
        buf[n++] = 0xB0;
        buf[n++] = note;
        buf[n++] = v;
        ledSent_[note] = v;
    };
    uint32_t lit = ledButtons_.load(std::memory_order_relaxed), keys = ledKeys_.load(std::memory_order_relaxed);
    for (unsigned fm = 0; fm < 14; ++fm) {
        int note = map_.ledFor(fm);
        bool on = (lit >> fm) & 1u;
        if (fm == jiant_port::PLAY)
            on = on || ((lit >> 14) & 1u);
        if (note >= 0)
            led(uint8_t(note), on ? 3 : 1);
    }
    if (!map_.info().force)
        for (unsigned b = 0; b < 4; ++b)
            led(uint8_t(mpc::BANK_A + b), b == map_.window() ? 3 : 1);
    bool browsing = browserOpen_.load(std::memory_order_relaxed);
    unsigned pads = map_.info().force ? 64 : 16;
    for (unsigned p = 0; p < pads; ++p) {
        int key = -1, slot = -1;
        if (map_.info().force) {
            unsigned row = p / 8, col = p % 8;
            if (row >= 4)
                key = int((7 - row) * 8 + col);
            if (row >= 6)
                slot = int((7 - row) * 8 + col);
            if (key >= int(jiant_port::kKeys))
                key = -1;
        } else {
            key = int(map_.padKey(p));
            slot = int(p);
        }
        uint32_t rgb = 0;
        if (browsing)
            rgb = slot < 0 ? 0 : unsigned(slot) == browserSlot_.load() ? 0x7F3C00
                : slotFrames_[unsigned(slot) % 16].load(std::memory_order_relaxed) ? 0x1E0A00 : 0x020100;
        else if (key >= 0 && ((map_.keys() | touchKeys_.load()) >> key) & 1u)
            rgb = 0x646464;
        else if (key >= 0 && (keys >> key) & 1u)
            rgb = 0x7F3000;
        else if (key >= 0)
            rgb = 0x040200;
        if ((ledsInit_ && padSent_[p] == rgb) || n + 12 > cap)
            continue;
        const uint8_t msg[12] = {0xF0, 0x47, 0x7F, map_.info().sysex, 0x65, 0x00, 0x04, uint8_t(p),
                                 uint8_t(rgb >> 16), uint8_t((rgb >> 8) & 0x7F), uint8_t(rgb & 0x7F), 0xF7};
        std::memcpy(buf + n, msg, 12);
        n += 12;
        padSent_[p] = rgb;
    }
    ledsInit_ = true;
    return n;
}

// -------------------------------------------------------------------------------------------- audio thread ---

void LiveApp::apply(const Command& c)
{
    switch (c.kind) {
    case Command::Keys: jiant_keys(c.value); break;
    case Command::Buttons: jiant_buttons(c.value); break;
    case Command::Encoder: jiant_encoder(static_cast<enum jiant_encoder>(c.encoder), c.steps); break;
    case Command::Master: jiant_master(c.value); break;
    case Command::Midi: jiant_midi(uint8_t(c.value), uint8_t(c.value >> 8), uint8_t(c.value >> 16)); break;
    case Command::Record:
        if (jiant_rec_state(nullptr, nullptr))
            jiant_rec_stop();
        else
            jiant_rec_start(c.encoder, c.value == unsigned(jiant_port::RecSource::Resample) ? JIANT_REC_MASTER : JIANT_REC_INPUT, 0);
        break;
    default: break;
    }
}

void LiveApp::process(const float* inL, const float* inR, float* outL, float* outR, unsigned n)
{
    n = std::min(n, kMaxBlock);
    uint32_t r = qRead_.load(std::memory_order_relaxed), w = qWrite_.load(std::memory_order_acquire);
    for (; r != w; ++r)
        apply(queue_[r % kQueue]);
    qRead_.store(r, std::memory_order_release);
    samples_audio(inL, inR, n);
    jiant_render(outL, outR, n);
    float peak = 0.0f;
    for (unsigned i = 0; i < n; ++i) {
        outL[i] = std::clamp(outL[i], -1.0f, 1.0f);
        outR[i] = std::clamp(outR[i], -1.0f, 1.0f);
        peak = std::max(peak, std::max(std::fabs(outL[i]), std::fabs(outR[i])));
    }
    if (audition_) {                            // a file auditioned, over JIANT's output
        uint32_t frames = 0, ch = 0;
        const int16_t* l = jiant_sample_data(audition_, 0, &frames, &ch);
        const int16_t* rr = jiant_sample_data(audition_, 1, nullptr, nullptr);
        for (unsigned i = 0; i < n && auditionAt_ < frames; ++i, ++auditionAt_) {
            outL[i] = std::clamp(outL[i] + l[auditionAt_] * (0.75f / 32768.0f), -1.0f, 1.0f);
            outR[i] = std::clamp(outR[i] + rr[auditionAt_] * (0.75f / 32768.0f), -1.0f, 1.0f);
        }
        if (auditionAt_ >= frames) {
            auditionOut_.store(audition_, std::memory_order_release);
            audition_ = nullptr;
        }
    }
    level_ = std::max(peak, level_ * 0.97f);
    meter_.store(uint32_t(level_ * 1000.0f), std::memory_order_relaxed);
    playing_.store(jiant_playing() != 0, std::memory_order_relaxed);
    cpu_.store(jiant_cpu_percent(), std::memory_order_relaxed);
    cpuPeak_.store(jiant_cpu_peak_percent(), std::memory_order_relaxed);
    shed_.store(jiant_voices_shed(), std::memory_order_relaxed);
    governed_.store(jiant_load_governed() != 0, std::memory_order_relaxed);
    ledButtons_.store(jiant_led_buttons(), std::memory_order_relaxed);
    ledKeys_.store(jiant_led_keys(), std::memory_order_relaxed);
    blocks_.fetch_add(1, std::memory_order_relaxed);
    sinceScreen_ += n;
    publish();
    flashQuiet_ += n;
    copy_flash_step();
}

// the screen, at most every ~17 ms and only when the firmware drew
void LiveApp::publish()
{
    if (sinceScreen_ < 735)
        return;
    uint32_t draws = jiant_screen_draws();
    if (draws == screenDraws_)
        return;
    sinceScreen_ = 0;
    screenDraws_ = draws;
    uint32_t s = screenSeq_.load(std::memory_order_relaxed);
    screenSeq_.store(s + 1, std::memory_order_relaxed);
    std::atomic_thread_fence(std::memory_order_release);
    std::memcpy(screenShared_.data(), jiant_screen(), sizeof screenShared_);
    screenSeq_.store(s + 2, std::memory_order_release);
    screenVersion_.fetch_add(1, std::memory_order_release);
}

// the flash out for the drive: once a second has passed without a write, 64 KiB a block; a write in between
// starts it over. The service thread writes the whole copy.
void LiveApp::copy_flash_step()
{
    uint32_t writes = jiant_flash_writes();
    if (writes != flashWritesSeen_) {
        flashWritesSeen_ = writes;
        flashQuiet_ = 0;
        flashCopying_ = false;
        return;
    }
    if (!flashCopying_) {
        if (writes == flashCopyWrites_ || flashReady_.load(std::memory_order_acquire) || flashQuiet_ < kQuietFrames)
            return;
        flashCopying_ = true;
        flashCopyAt_ = 0;
    }
    size_t size = 0;
    const uint8_t* image = jiant_flash(&size);
    size_t n = std::min(kCopyChunk, size - flashCopyAt_);
    std::memcpy(flashCopy_.data() + flashCopyAt_, image + flashCopyAt_, n);
    flashCopyAt_ += uint32_t(n);
    if (flashCopyAt_ >= size) {
        flashCopying_ = false;
        flashCopyWrites_ = writes;
        flashReady_.store(true, std::memory_order_release);
    }
}

// ------------------------------------------------------------------------------------------ service thread ---

bool LiveApp::save_flash()
{
    std::error_code error;
    fs::create_directories(folder_, error);
    std::string file = folder_ + "/" + kFlashFile, temp = file + ".new";
    FILE* f = std::fopen(temp.c_str(), "wb");
    if (!f)
        return false;
    bool ok = std::fwrite(flashCopy_.data(), 1, flashCopy_.size(), f) == flashCopy_.size() && std::fflush(f) == 0 &&
              fsync(fileno(f)) == 0;
    ok = std::fclose(f) == 0 && ok;
    if (ok)
        fs::rename(temp, file, error);
    ok = ok && !error;
    if (ok)
        flashSaves_.fetch_add(1, std::memory_order_relaxed);
    return ok;
}

void LiveApp::service(bool flush)
{
    if (folder_.empty() || folder_ == "-")
        return;
    std::string dir = samples_folder();
    auto now = std::chrono::steady_clock::now();
    std::error_code error;
    if (now - scanAt_ > std::chrono::seconds(2) || flush ||
        (browserOpen_.load(std::memory_order_relaxed) && now - scanAt_ > std::chrono::milliseconds(500))) {
        fs::create_directories(dir, error);
        auto list = jiant_port::wav_files(dir);
        std::lock_guard<std::mutex> lock(filesMutex_);
        if (list != files_)
            filesVersion_.fetch_add(1);
        files_ = std::move(list);
        fileCount_.store(uint32_t(files_.size()), std::memory_order_relaxed);
        scanAt_ = now;
    }
    bool mapDirty = false;
    for (uint32_t r = sreqR_.load(std::memory_order_relaxed); r != sreqW_.load(std::memory_order_acquire);
         sreqR_.store(++r, std::memory_order_release)) {
        SampleReq q = sreq_[r % sreq_.size()];
        unsigned k = q.slot % jiant_port::kSlots;
        std::string file;
        {
            std::lock_guard<std::mutex> lock(filesMutex_);
            if (q.file < files_.size())
                file = files_[q.file];
        }
        if (q.kind == SampleReq::Scan) {
            scanAt_ = {};
            continue;
        }
        if (q.kind == SampleReq::Clear) {
            clearMask_.fetch_or(1u << k, std::memory_order_acq_rel);
            map0_[k].clear();
            std::lock_guard<std::mutex> lock(filesMutex_);
            slotNames_[k].clear();
            mapDirty = true;
            continue;
        }
        if (q.kind == SampleReq::Audition && auditioning_.load(std::memory_order_relaxed)) {
            auditionStop_.store(true, std::memory_order_release);
            continue;
        }
        if (q.kind == SampleReq::Audition && !browserOpen_.load(std::memory_order_relaxed))
            continue;
        jiant_port::Wav wav;
        if (file.empty() || !jiant_port::wav_read(dir + "/" + file, wav))
            continue;
        std::string name = file.substr(0, file.size() > 4 ? file.size() - 4 : file.size());
        jiant_sample* o = jiant_sample_make(wav.l.data(), wav.r.empty() ? nullptr : wav.r.data(), uint32_t(wav.l.size()),
                                            wav.rate, name.c_str());
        if (!o)
            continue;
        if (q.kind == SampleReq::Audition) {
            if (jiant_sample* old = auditionIn_.exchange(o, std::memory_order_acq_rel))
                jiant_sample_free(old);
            continue;
        }
        if (jiant_sample* old = slotIn_[k].exchange(o, std::memory_order_acq_rel))
            jiant_sample_free(old);
        map0_[k] = file;
        mapDirty = true;
        slotLoads_.fetch_add(1, std::memory_order_relaxed);
        changeSeenGen_[k] = 0;
        std::lock_guard<std::mutex> lock(filesMutex_);
        slotNames_[k] = name;
    }
    // the slots JIANT changed (a recording, DESTROY): written as slotNN.wav once they rest a second
    uint32_t changed = slotChanged_.load(std::memory_order_acquire);
    for (unsigned k = 0; k < jiant_port::kSlots; ++k) {
        if (!((changed >> k) & 1u))
            continue;
        uint32_t gen = slotGen_[k].load(std::memory_order_relaxed);
        if (gen != changeSeenGen_[k]) {
            changeSeenGen_[k] = gen;
            changeSeenAt_[k] = now;
            if (!flush)
                continue;
        }
        if (!flush && now - changeSeenAt_[k] < std::chrono::seconds(1))
            continue;
        const jiant_sample* o = jiant_slot_object(k);
        uint32_t frames = 0, ch = 0;
        const int16_t* l = jiant_sample_data(o, 0, &frames, &ch);
        const int16_t* rr = jiant_sample_data(o, 1, nullptr, nullptr);
        std::string file = jiant_port::slot_file_name(k);
        if (!l || !jiant_port::wav_write16(dir + "/" + file, l, rr, frames, ch, JIANT_RATE))
            continue;
        savedGen_[k].store(gen, std::memory_order_relaxed);
        savedMask_.fetch_or(1u << k, std::memory_order_release);
        slotChanged_.fetch_and(~(1u << k), std::memory_order_acq_rel);
        slotSaves_.fetch_add(1, std::memory_order_relaxed);
        map0_[k] = file;
        mapDirty = true;
        std::lock_guard<std::mutex> lock(filesMutex_);
        slotNames_[k] = file.substr(0, file.size() - 4);
    }
    if (mapDirty)
        jiant_port::slots_write(dir + "/slots.json", map0_);
    if (jiant_sample* a = auditionOut_.exchange(nullptr, std::memory_order_acq_rel))
        jiant_sample_free(a);
    jiant_service();
    if (flashReady_.load(std::memory_order_acquire)) {
        save_flash();
        flashReady_.store(false, std::memory_order_release);
    }
}

std::string LiveApp::status() const
{
    unsigned loaded = 0;
    for (auto& f : slotFrames_)
        loaded += f.load() != 0;
    return "jiant=" + std::string(jiant_version()) + " model=" + model().name + " blocks=" + std::to_string(blocks_.load()) +
           " cpu=" + std::to_string(cpu_.load()) + " cpu_peak=" + std::to_string(cpuPeak_.load()) + " shed=" +
           std::to_string(shed_.load()) + " flash_saves=" + std::to_string(flashSaves_.load()) + " slots_loaded=" +
           std::to_string(loaded) + " slot_saves=" + std::to_string(slotSaves_.load());
}

// ------------------------------------------------------------------------------------------- the samples ---

std::string LiveApp::samples_folder() const
{
    return folder_.empty() || folder_ == "-" ? std::string() : folder_ + "/Samples";
}

void LiveApp::load_slots_at_start()
{
    std::string dir = samples_folder();
    if (dir.empty())
        return;
    map0_ = jiant_port::slots_read(dir + "/slots.json");
    for (unsigned k = 0; k < jiant_port::kSlots; ++k) {
        jiant_port::Wav wav;
        if (map0_[k].empty() || !jiant_port::wav_read(dir + "/" + map0_[k], wav))
            continue;
        std::string name = map0_[k].substr(0, map0_[k].size() > 4 ? map0_[k].size() - 4 : map0_[k].size());
        if (jiant_slot_load(k, wav.l.data(), wav.r.empty() ? nullptr : wav.r.data(), uint32_t(wav.l.size()), wav.rate,
                            name.c_str()) == 0) {
            slotLoads_.fetch_add(1, std::memory_order_relaxed);
            jiant_slot_info_t in;
            jiant_slot_info(k, &in);
            slotFrames_[k].store(in.frames);
            slotCh_[k].store(in.channels);
            std::lock_guard<std::mutex> lock(filesMutex_);
            slotNames_[k] = name;
        }
    }
    jiant_service();
}

void LiveApp::browser_action(jiant_port::SampleBrowser::Action a)
{
    using A = jiant_port::SampleBrowser::Action;
    auto ask = [&](SampleReq::Kind k) {
        uint32_t w = sreqW_.load(std::memory_order_relaxed);
        if (w - sreqR_.load(std::memory_order_acquire) >= sreq_.size())
            return;
        sreq_[w % sreq_.size()] = {k, uint8_t(browser_.slot()), browser_.file()};
        sreqW_.store(w + 1, std::memory_order_release);
    };
    switch (a) {
    case A::Open:
        post(map_.release_keys());
        ask(SampleReq::Scan);
        break;
    case A::Close: ask(SampleReq::Audition); break;
    case A::Audition: ask(SampleReq::Audition); break;
    case A::Load: ask(SampleReq::Load); break;
    case A::Clear: ask(SampleReq::Clear); break;
    case A::Record: post({Command::Record, unsigned(browser_.source()), uint8_t(browser_.slot())}); break;
    default: break;
    }
    browserOpen_.store(browser_.open(), std::memory_order_relaxed);
    browserSlot_.store(browser_.slot(), std::memory_order_relaxed);
    browserFile_.store(browser_.file(), std::memory_order_relaxed);
    browserSource_.store(unsigned(browser_.source()), std::memory_order_relaxed);
    browser_.set_files(fileCount_.load(std::memory_order_relaxed));
}

void LiveApp::samples_audio(const float* inL, const float* inR, unsigned n)
{
    for (unsigned k = 0; k < jiant_port::kSlots; ++k)
        if (slotIn_[k].load(std::memory_order_relaxed))
            if (jiant_sample* o = slotIn_[k].exchange(nullptr, std::memory_order_acq_rel))
                jiant_slot_put(k, o);
    if (uint32_t m = clearMask_.exchange(0, std::memory_order_acq_rel))
        for (unsigned k = 0; k < jiant_port::kSlots; ++k)
            if ((m >> k) & 1u)
                jiant_slot_clear(k);
    if (uint32_t m = savedMask_.exchange(0, std::memory_order_acq_rel))
        for (unsigned k = 0; k < jiant_port::kSlots; ++k)
            if ((m >> k) & 1u)
                jiant_slot_saved(k, savedGen_[k].load(std::memory_order_relaxed));
    if (inL && inR)
        jiant_input(inL, inR, n);
    if (auditionIn_.load(std::memory_order_relaxed))
        if (jiant_sample* a = auditionIn_.exchange(nullptr)) {
            if (audition_)
                auditionOut_.store(audition_, std::memory_order_release);
            audition_ = a;
            auditionAt_ = 0;
        }
    if (auditionStop_.exchange(false) && audition_) {
        auditionOut_.store(audition_, std::memory_order_release);
        audition_ = nullptr;
    }
    auditioning_.store(audition_ != nullptr, std::memory_order_relaxed);
    if (++snapBlocks_ >= 16) {
        uint32_t changed = 0, frames = 0;
        snapBlocks_ = 0;
        for (unsigned k = 0; k < jiant_port::kSlots; ++k) {
            jiant_slot_info_t in;
            jiant_slot_info(k, &in);
            slotFrames_[k].store(in.frames, std::memory_order_relaxed);
            slotCh_[k].store(in.channels, std::memory_order_relaxed);
            slotGen_[k].store(in.gen, std::memory_order_relaxed);
            changed |= uint32_t(in.changed != 0) << k;
        }
        slotChanged_.store(changed, std::memory_order_release);
        recState_.store(uint32_t(jiant_rec_state(nullptr, &frames)), std::memory_order_relaxed);
        recFrames_.store(frames, std::memory_order_relaxed);
    }
}

}  // namespace jiant_live
