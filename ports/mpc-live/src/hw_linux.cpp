// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
//
// The MPC's screen, touch, audio and MIDI for LiveApp (hw_linux.h). What these devices offer was read from the open
// projects that run there (ports/mpc-live/RESEARCH.md): open-mpc/mpc-vst-plugins' notes (the 800 x 1280 DRM
// scanout, MPC's ALSA use, the Private port), TheKikGen's MPC-LiveXplore and Plugin Manager (a full-screen program
// with MPC stopped: evdev touch, rawmidi). Nothing of theirs is copied; the kernel's and ALSA's interfaces are used
// directly.
#include "hw_linux.h"
#include <dlfcn.h>
#include <fcntl.h>
#include <linux/fb.h>
#include <linux/input.h>
#include <poll.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <drm/drm.h>
#include <drm/drm_mode.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <thread>
#include <type_traits>
#include <vector>

namespace jiant_live {

namespace {
std::atomic<bool> gStop {false};
void on_signal(int) { gStop.store(true); }

void log(const std::string& s) { std::fprintf(stderr, "jiant-fm: %s\n", s.c_str()); }

std::string read_file(const std::string& f)
{
    std::ifstream in(f, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

int cfg_int(const Config& c, const char* k, int def)
{
    auto it = c.find(k);
    if (it == c.end() || it->second.empty())
        return def;
    return std::atoi(it->second.c_str());
}
std::string cfg_str(const Config& c, const char* k, const std::string& def = {})
{
    auto it = c.find(k);
    return it == c.end() ? def : it->second;
}

// ----------------------------------------------------------------------------------------------- the screen ---
class Display {
public:
    ~Display() { close(); }
    bool open(int rotate)
    {
        rotate_ = ((rotate % 360) + 360) % 360;
        for (int n = 0; n < 4; ++n)
            if (open_drm("/dev/dri/card" + std::to_string(n)))
                return true;
        return open_fb();
    }
    void close()
    {
        if (fd_ < 0)
            return;
        if (drm_) {
            if (oldCrtc_.crtc_id) {            // the picture MPC had (it sets its own when it starts again anyway)
                oldCrtc_.set_connectors_ptr = uint64_t(uintptr_t(&conn_));
                oldCrtc_.count_connectors = 1;
                ioctl(fd_, DRM_IOCTL_MODE_SETCRTC, &oldCrtc_);
            }
            if (map_)
                munmap(map_, size_);
            if (fb_)
                ioctl(fd_, DRM_IOCTL_MODE_RMFB, &fb_);
            drm_mode_destroy_dumb d {handle_};
            ioctl(fd_, DRM_IOCTL_MODE_DESTROY_DUMB, &d);
            ioctl(fd_, DRM_IOCTL_DROP_MASTER, 0);
        } else if (map_) {
            munmap(map_, size_);
        }
        ::close(fd_);
        fd_ = -1;
        map_ = nullptr;
    }
    // the picture (kW x kH, XRGB) onto the panel, turned
    void present(const uint32_t* px)
    {
        if (!map_)
            return;
        bool portrait = pw_ < ph_;
        int rot = portrait ? (rotate_ == 270 ? 270 : 90) : (rotate_ == 180 ? 180 : 0);
        int lw = portrait ? ph_ : pw_, lh = portrait ? pw_ : ph_;   // the panel's size, landscape
        int ox = (lw - kW) / 2, oy = (lh - kH) / 2;                // (a bigger panel: the picture in its middle)
        for (int yp = 0; yp < ph_; ++yp) {
            uint8_t* row = static_cast<uint8_t*>(map_) + size_t(yp) * pitch_;
            for (int xp = 0; xp < pw_; ++xp) {
                int x, y;                       // the picture's pixel shown at (xp, yp)
                switch (rot) {
                case 90: x = yp; y = lh - 1 - xp; break;
                case 270: x = lw - 1 - yp; y = xp; break;
                case 180: x = lw - 1 - xp; y = lh - 1 - yp; break;
                default: x = xp; y = yp; break;
                }
                x -= ox;
                y -= oy;
                uint32_t v = (x >= 0 && y >= 0 && x < kW && y < kH) ? px[y * kW + x] : 0;
                if (bpp_ == 32)
                    reinterpret_cast<uint32_t*>(row)[xp] = v;
                else
                    reinterpret_cast<uint16_t*>(row)[xp] =
                        uint16_t((v >> 8 & 0xF800) | (v >> 5 & 0x07E0) | (v >> 3 & 0x001F));
            }
        }
    }
    int width() const { return pw_; }
    int height() const { return ph_; }
    std::string describe() const
    {
        return std::string(drm_ ? "DRM " : "fbdev ") + dev_ + " " + std::to_string(pw_) + "x" + std::to_string(ph_);
    }

private:
    bool open_drm(const std::string& dev)
    {
        int fd = ::open(dev.c_str(), O_RDWR | O_CLOEXEC);
        if (fd < 0)
            return false;
        ioctl(fd, DRM_IOCTL_SET_MASTER, 0);
        drm_mode_card_res res {};
        if (ioctl(fd, DRM_IOCTL_MODE_GETRESOURCES, &res) || !res.count_connectors || !res.count_crtcs) {
            ::close(fd);
            return false;
        }
        std::vector<uint32_t> crtcs(res.count_crtcs), conns(res.count_connectors), encs(res.count_encoders + 1);
        drm_mode_card_res r2 {};
        r2.crtc_id_ptr = uint64_t(uintptr_t(crtcs.data()));
        r2.count_crtcs = res.count_crtcs;
        r2.connector_id_ptr = uint64_t(uintptr_t(conns.data()));
        r2.count_connectors = res.count_connectors;
        r2.encoder_id_ptr = uint64_t(uintptr_t(encs.data()));
        r2.count_encoders = res.count_encoders;
        if (ioctl(fd, DRM_IOCTL_MODE_GETRESOURCES, &r2)) {
            ::close(fd);
            return false;
        }
        for (uint32_t cid : conns) {
            drm_mode_get_connector c {};
            c.connector_id = cid;
            if (ioctl(fd, DRM_IOCTL_MODE_GETCONNECTOR, &c) || c.connection != 1 || !c.count_modes)
                continue;
            std::vector<drm_mode_modeinfo> modes(c.count_modes);
            std::vector<uint32_t> cencs(c.count_encoders + 1);
            drm_mode_get_connector c2 {};
            c2.connector_id = cid;
            c2.modes_ptr = uint64_t(uintptr_t(modes.data()));
            c2.count_modes = c.count_modes;
            c2.encoders_ptr = uint64_t(uintptr_t(cencs.data()));
            c2.count_encoders = c.count_encoders;
            if (ioctl(fd, DRM_IOCTL_MODE_GETCONNECTOR, &c2) || !c2.count_modes)
                continue;
            drm_mode_modeinfo mode = modes[0];
            for (unsigned i = 0; i < std::min(c2.count_modes, c.count_modes); ++i)
                if (modes[i].type & DRM_MODE_TYPE_PREFERRED) {
                    mode = modes[i];
                    break;
                }
            uint32_t crtc = 0;
            if (c2.encoder_id) {
                drm_mode_get_encoder e {};
                e.encoder_id = c2.encoder_id;
                if (!ioctl(fd, DRM_IOCTL_MODE_GETENCODER, &e))
                    crtc = e.crtc_id;
            }
            for (unsigned i = 0; !crtc && i < c.count_encoders; ++i) {
                drm_mode_get_encoder e {};
                e.encoder_id = cencs[i];
                if (ioctl(fd, DRM_IOCTL_MODE_GETENCODER, &e))
                    continue;
                for (unsigned k = 0; k < crtcs.size(); ++k)
                    if (e.possible_crtcs & (1u << k)) {
                        crtc = crtcs[k];
                        break;
                    }
            }
            if (!crtc)
                continue;
            drm_mode_create_dumb cd {};
            cd.width = mode.hdisplay;
            cd.height = mode.vdisplay;
            cd.bpp = 32;
            if (ioctl(fd, DRM_IOCTL_MODE_CREATE_DUMB, &cd))
                continue;
            drm_mode_fb_cmd fb {};
            fb.width = mode.hdisplay;
            fb.height = mode.vdisplay;
            fb.pitch = cd.pitch;
            fb.bpp = 32;
            fb.depth = 24;
            fb.handle = cd.handle;
            drm_mode_map_dumb md {};
            md.handle = cd.handle;
            void* m = MAP_FAILED;
            if (!ioctl(fd, DRM_IOCTL_MODE_ADDFB, &fb) && !ioctl(fd, DRM_IOCTL_MODE_MAP_DUMB, &md))
                m = mmap(nullptr, cd.size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, off_t(md.offset));
            if (m == MAP_FAILED) {
                drm_mode_destroy_dumb d {cd.handle};
                ioctl(fd, DRM_IOCTL_MODE_DESTROY_DUMB, &d);
                continue;
            }
            std::memset(m, 0, cd.size);
            oldCrtc_ = {};
            oldCrtc_.crtc_id = crtc;
            if (ioctl(fd, DRM_IOCTL_MODE_GETCRTC, &oldCrtc_) || !oldCrtc_.mode_valid)
                oldCrtc_.crtc_id = 0;
            conn_ = cid;
            drm_mode_crtc set {};
            set.crtc_id = crtc;
            set.fb_id = fb.fb_id;
            set.set_connectors_ptr = uint64_t(uintptr_t(&conn_));
            set.count_connectors = 1;
            set.mode = mode;
            set.mode_valid = 1;
            if (ioctl(fd, DRM_IOCTL_MODE_SETCRTC, &set)) {
                munmap(m, cd.size);
                ioctl(fd, DRM_IOCTL_MODE_RMFB, &fb.fb_id);
                drm_mode_destroy_dumb d {cd.handle};
                ioctl(fd, DRM_IOCTL_MODE_DESTROY_DUMB, &d);
                continue;
            }
            fd_ = fd;
            drm_ = true;
            map_ = m;
            size_ = cd.size;
            pitch_ = cd.pitch;
            handle_ = cd.handle;
            fb_ = fb.fb_id;
            pw_ = mode.hdisplay;
            ph_ = mode.vdisplay;
            bpp_ = 32;
            dev_ = dev;
            return true;
        }
        ::close(fd);
        return false;
    }
    bool open_fb()
    {
        int fd = ::open("/dev/fb0", O_RDWR | O_CLOEXEC);
        if (fd < 0)
            return false;
        fb_var_screeninfo v {};
        fb_fix_screeninfo f {};
        if (ioctl(fd, FBIOGET_VSCREENINFO, &v) || ioctl(fd, FBIOGET_FSCREENINFO, &f) ||
            (v.bits_per_pixel != 32 && v.bits_per_pixel != 16)) {
            ::close(fd);
            return false;
        }
        size_ = f.smem_len ? f.smem_len : size_t(f.line_length) * v.yres;
        void* m = mmap(nullptr, size_, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        if (m == MAP_FAILED) {
            ::close(fd);
            return false;
        }
        fd_ = fd;
        map_ = m;
        pitch_ = f.line_length;
        pw_ = int(v.xres);
        ph_ = int(v.yres);
        bpp_ = int(v.bits_per_pixel);
        dev_ = "/dev/fb0";
        return true;
    }

    int fd_ = -1, pw_ = 0, ph_ = 0, bpp_ = 32, rotate_ = 90;
    bool drm_ = false;
    void* map_ = nullptr;
    size_t size_ = 0;
    uint32_t pitch_ = 0, handle_ = 0, fb_ = 0, conn_ = 0;
    drm_mode_crtc oldCrtc_ {};
    std::string dev_;
};

// ------------------------------------------------------------------------------------------------ the touch ---
class Touch {
public:
    ~Touch()
    {
        if (fd_ >= 0)
            ::close(fd_);
    }
    bool open()
    {
        for (int n = 0; n < 16; ++n) {
            std::string dev = "/dev/input/event" + std::to_string(n);
            int fd = ::open(dev.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
            if (fd < 0)
                continue;
            unsigned long abs[(ABS_MAX + 1 + 8 * sizeof(long) - 1) / (8 * sizeof(long))] {};
            ioctl(fd, EVIOCGBIT(EV_ABS, sizeof abs), abs);
            auto has = [&](int b) { return (abs[b / (8 * sizeof(long))] >> (b % (8 * sizeof(long)))) & 1ul; };
            input_absinfo ax {}, ay {};
            if (has(ABS_MT_POSITION_X)) {
                mt_ = true;
                ioctl(fd, EVIOCGABS(ABS_MT_POSITION_X), &ax);
                ioctl(fd, EVIOCGABS(ABS_MT_POSITION_Y), &ay);
            } else if (has(ABS_X) && has(ABS_Y)) {
                ioctl(fd, EVIOCGABS(ABS_X), &ax);
                ioctl(fd, EVIOCGABS(ABS_Y), &ay);
            } else {
                ::close(fd);
                continue;
            }
            if (ax.maximum <= ax.minimum || ay.maximum <= ay.minimum) {
                ::close(fd);
                continue;
            }
            fd_ = fd;
            minX_ = ax.minimum; maxX_ = ax.maximum; minY_ = ay.minimum; maxY_ = ay.maximum;
            dev_ = dev;
            return true;
        }
        return false;
    }
    int fd() const { return fd_; }
    // the panel's size (portrait or landscape) and the rotation from the panel to the picture
    void geometry(int pw, int ph, int rotate)
    {
        pw_ = pw; ph_ = ph; rot_ = rotate;
    }
    template <class F> void read_events(F&& f)
    {
        input_event ev[64];
        for (;;) {
            ssize_t r = ::read(fd_, ev, sizeof ev);
            if (r <= 0)
                return;
            for (ssize_t i = 0; i < r / ssize_t(sizeof(input_event)); ++i)
                handle(ev[i], f);
        }
    }
    std::string describe() const
    {
        return dev_ + (mt_ ? " multi-touch " : " single-touch ") + std::to_string(minX_) + ".." + std::to_string(maxX_) +
               " x " + std::to_string(minY_) + ".." + std::to_string(maxY_);
    }

private:
    struct Slot { int id = -1, x = 0, y = 0; bool dirty = false, was = false; };
    template <class F> void handle(const input_event& e, F&& f)
    {
        Slot& s = slots_[size_t(std::clamp(slot_, 0, 9))];
        if (e.type == EV_ABS) {
            switch (e.code) {
            case ABS_MT_SLOT: slot_ = e.value; break;
            case ABS_MT_TRACKING_ID: s.id = e.value; s.dirty = true; break;
            case ABS_MT_POSITION_X: s.x = e.value; s.dirty = true; break;
            case ABS_MT_POSITION_Y: s.y = e.value; s.dirty = true; break;
            case ABS_X: if (!mt_) { slots_[0].x = e.value; slots_[0].dirty = true; } break;
            case ABS_Y: if (!mt_) { slots_[0].y = e.value; slots_[0].dirty = true; } break;
            default: break;
            }
        } else if (e.type == EV_KEY && e.code == BTN_TOUCH && !mt_) {
            slots_[0].id = e.value ? 1 : -1;
            slots_[0].dirty = true;
        } else if (e.type == EV_SYN && e.code == SYN_REPORT) {
            for (unsigned k = 0; k < slots_.size(); ++k) {
                Slot& t = slots_[k];
                if (!t.dirty)
                    continue;
                t.dirty = false;
                bool down = t.id >= 0;
                if (!down && !t.was)
                    continue;
                t.was = down;
                int x, y;
                map(t.x, t.y, x, y);
                f(k, x, y, down);
            }
        }
    }
    // raw -> the picture's pixels. The touch's own axes are taken as the panel's (portrait when its range is taller
    // than wide), then turned as the picture is (touch_rotate)
    void map(int rx, int ry, int& x, int& y) const
    {
        double u = double(rx - minX_) / (maxX_ - minX_), v = double(ry - minY_) / (maxY_ - minY_);
        bool portrait = pw_ < ph_;
        int lw = portrait ? ph_ : pw_, lh = portrait ? pw_ : ph_;
        int px = int(u * (pw_ - 1)), py = int(v * (ph_ - 1));
        switch (rot_) {
        case 90: x = py; y = lh - 1 - px; break;
        case 270: x = lw - 1 - py; y = px; break;
        case 180: x = lw - 1 - px; y = lh - 1 - py; break;
        default: x = px; y = py; break;
        }
        x -= (lw - kW) / 2;
        y -= (lh - kH) / 2;
    }
    int fd_ = -1, minX_ = 0, maxX_ = 1, minY_ = 0, maxY_ = 1, pw_ = kW, ph_ = kH, rot_ = 0, slot_ = 0;
    bool mt_ = false;
    std::array<Slot, 10> slots_ {};
    std::string dev_;
};

// --------------------------------------------------------------------------------------- ALSA (at run time) ---
struct snd_pcm_t;
struct snd_pcm_hw_params_t;
struct snd_rawmidi_t;
struct snd_ctl_t;
struct snd_rawmidi_info_t;
struct Alsa {
    void* lib = nullptr;
    int (*pcm_open)(snd_pcm_t**, const char*, int, int);
    int (*pcm_close)(snd_pcm_t*);
    int (*hw_malloc)(snd_pcm_hw_params_t**);
    void (*hw_free)(snd_pcm_hw_params_t*);
    int (*hw_any)(snd_pcm_t*, snd_pcm_hw_params_t*);
    int (*hw_access)(snd_pcm_t*, snd_pcm_hw_params_t*, int);
    int (*hw_format)(snd_pcm_t*, snd_pcm_hw_params_t*, int);
    int (*hw_channels)(snd_pcm_t*, snd_pcm_hw_params_t*, unsigned*);
    int (*hw_rate)(snd_pcm_t*, snd_pcm_hw_params_t*, unsigned*, int*);
    int (*hw_period)(snd_pcm_t*, snd_pcm_hw_params_t*, unsigned long*, int*);
    int (*hw_buffer)(snd_pcm_t*, snd_pcm_hw_params_t*, unsigned long*);
    int (*hw_params)(snd_pcm_t*, snd_pcm_hw_params_t*);
    int (*prepare)(snd_pcm_t*);
    long (*writei)(snd_pcm_t*, const void*, unsigned long);
    long (*readi)(snd_pcm_t*, void*, unsigned long);
    int (*recover)(snd_pcm_t*, int, int);
    int (*card_next)(int*);
    int (*ctl_open)(snd_ctl_t**, const char*, int);
    int (*ctl_close)(snd_ctl_t*);
    int (*ctl_rawmidi_next)(snd_ctl_t*, int*);
    int (*ctl_rawmidi_info)(snd_ctl_t*, snd_rawmidi_info_t*);
    int (*ri_malloc)(snd_rawmidi_info_t**);
    void (*ri_free)(snd_rawmidi_info_t*);
    void (*ri_device)(snd_rawmidi_info_t*, unsigned);
    void (*ri_subdevice)(snd_rawmidi_info_t*, unsigned);
    void (*ri_stream)(snd_rawmidi_info_t*, int);
    unsigned (*ri_subdevices)(const snd_rawmidi_info_t*);
    const char* (*ri_name)(const snd_rawmidi_info_t*);
    const char* (*ri_subname)(const snd_rawmidi_info_t*);
    int (*rm_open)(snd_rawmidi_t**, snd_rawmidi_t**, const char*, int);
    int (*rm_close)(snd_rawmidi_t*);
    long (*rm_read)(snd_rawmidi_t*, void*, size_t);
    long (*rm_write)(snd_rawmidi_t*, const void*, size_t);

    bool load()
    {
        lib = dlopen("libasound.so.2", RTLD_NOW);
        if (!lib)
            return false;
        bool ok = true;
        auto get = [&](auto& fn, const char* name) {
            fn = reinterpret_cast<std::remove_reference_t<decltype(fn)>>(dlsym(lib, name));
            ok = ok && fn;
        };
        get(pcm_open, "snd_pcm_open"); get(pcm_close, "snd_pcm_close");
        get(hw_malloc, "snd_pcm_hw_params_malloc"); get(hw_free, "snd_pcm_hw_params_free");
        get(hw_any, "snd_pcm_hw_params_any"); get(hw_access, "snd_pcm_hw_params_set_access");
        get(hw_format, "snd_pcm_hw_params_set_format"); get(hw_channels, "snd_pcm_hw_params_set_channels_near");
        get(hw_rate, "snd_pcm_hw_params_set_rate_near"); get(hw_period, "snd_pcm_hw_params_set_period_size_near");
        get(hw_buffer, "snd_pcm_hw_params_set_buffer_size_near"); get(hw_params, "snd_pcm_hw_params");
        get(prepare, "snd_pcm_prepare"); get(writei, "snd_pcm_writei"); get(readi, "snd_pcm_readi");
        get(recover, "snd_pcm_recover"); get(card_next, "snd_card_next"); get(ctl_open, "snd_ctl_open");
        get(ctl_close, "snd_ctl_close"); get(ctl_rawmidi_next, "snd_ctl_rawmidi_next_device");
        get(ctl_rawmidi_info, "snd_ctl_rawmidi_info"); get(ri_malloc, "snd_rawmidi_info_malloc");
        get(ri_free, "snd_rawmidi_info_free"); get(ri_device, "snd_rawmidi_info_set_device");
        get(ri_subdevice, "snd_rawmidi_info_set_subdevice"); get(ri_stream, "snd_rawmidi_info_set_stream");
        get(ri_subdevices, "snd_rawmidi_info_get_subdevices_count"); get(ri_name, "snd_rawmidi_info_get_name");
        get(ri_subname, "snd_rawmidi_info_get_subdevice_name"); get(rm_open, "snd_rawmidi_open");
        get(rm_close, "snd_rawmidi_close"); get(rm_read, "snd_rawmidi_read"); get(rm_write, "snd_rawmidi_write");
        return ok;
    }
};
enum { PCM_PLAYBACK = 0, PCM_CAPTURE = 1, PCM_NONBLOCK = 1, ACCESS_RW_INTERLEAVED = 3, FMT_S16_LE = 2, FMT_S32_LE = 10,
       RAWMIDI_OUTPUT = 0, RAWMIDI_INPUT = 1, RAWMIDI_NONBLOCK = 2 };

struct MidiPort { std::string hw, name; bool surface; snd_rawmidi_t* in = nullptr; snd_rawmidi_t* out = nullptr; };

std::vector<MidiPort> midi_ports(Alsa& a, bool publicToo)
{
    std::vector<MidiPort> ports;
    snd_rawmidi_info_t* info = nullptr;
    if (a.ri_malloc(&info) < 0)
        return ports;
    for (int card = -1; a.card_next(&card) == 0 && card >= 0;) {
        snd_ctl_t* ctl = nullptr;
        if (a.ctl_open(&ctl, ("hw:" + std::to_string(card)).c_str(), 0) < 0)
            continue;
        for (int dev = -1; a.ctl_rawmidi_next(ctl, &dev) == 0 && dev >= 0;) {
            a.ri_device(info, unsigned(dev));
            a.ri_stream(info, RAWMIDI_INPUT);
            a.ri_subdevice(info, 0);
            if (a.ctl_rawmidi_info(ctl, info) < 0)
                continue;
            unsigned subs = a.ri_subdevices(info);
            for (unsigned s = 0; s < subs; ++s) {
                a.ri_subdevice(info, s);
                if (a.ctl_rawmidi_info(ctl, info) < 0)
                    continue;
                std::string name = a.ri_subname(info) && *a.ri_subname(info) ? a.ri_subname(info) : a.ri_name(info);
                bool priv = name.find("Private") != std::string::npos, pub = name.find("Public") != std::string::npos;
                if (pub && !publicToo)
                    continue;
                ports.push_back({"hw:" + std::to_string(card) + "," + std::to_string(dev) + "," + std::to_string(s),
                                 name, priv});
            }
        }
        a.ctl_close(ctl);
    }
    a.ri_free(info);
    return ports;
}

std::string card_id(int card) { auto s = read_file("/proc/asound/card" + std::to_string(card) + "/id"); return s.substr(0, s.find('\n')); }

// the PCM: the card asked, MPC's "Audio" (Gen1), the surface's own card (Gen2: one USB card for both), "default"
class Audio {
public:
    explicit Audio(Alsa& a) : a_(a) {}
    ~Audio()
    {
        if (pb_) a_.pcm_close(pb_);
        if (cap_) a_.pcm_close(cap_);
    }
    bool open(const std::vector<std::string>& names, unsigned period)
    {
        for (const auto& n : names) {
            if (setup(n, PCM_PLAYBACK, period, pb_, ch_, fmt_, rate_)) {
                name_ = n;
                unsigned cch = 2, crate = rate_;
                int cfmt = fmt_;
                if (!setup(n, PCM_CAPTURE, period, cap_, cch, cfmt, crate) || crate != rate_ || cfmt != fmt_)
                    cap_ = nullptr;
                capCh_ = cch;
                return true;
            }
        }
        return false;
    }
    // the audio thread: until stop
    void run(LiveApp& app, const std::atomic<bool>& stop)
    {
        sched_param sp {};
        sp.sched_priority = 70;
        pthread_setschedparam(pthread_self(), SCHED_FIFO, &sp);
        unsigned n = period_;
        std::vector<int32_t> o32(size_t(n) * ch_), i32(size_t(n) * std::max(capCh_, 1u));
        std::vector<int16_t> o16(size_t(n) * ch_), i16(size_t(n) * std::max(capCh_, 1u));
        std::vector<float> l(n), r(n), il(n), ir(n);
        // 48 kHz: JIANT at 44.1 kHz into a short fifo, read back linearly at the device's rate
        std::vector<float> fl, fr;
        double pos = 0, step = 44100.0 / rate_;
        float bl[128], br[128];
        a_.prepare(pb_);
        while (!stop.load()) {
            bool haveIn = false;
            if (cap_) {
                long got = fmt_ == FMT_S32_LE ? a_.readi(cap_, i32.data(), n) : a_.readi(cap_, i16.data(), n);
                if (got == -EPIPE || got == -ESTRPIPE)
                    a_.recover(cap_, int(got), 1);
                if (got == long(n)) {
                    haveIn = true;
                    for (unsigned i = 0; i < n; ++i) {
                        unsigned k = i * capCh_;
                        il[i] = fmt_ == FMT_S32_LE ? i32[k] / 2147483648.0f : i16[k] / 32768.0f;
                        ir[i] = capCh_ > 1 ? (fmt_ == FMT_S32_LE ? i32[k + 1] / 2147483648.0f : i16[k + 1] / 32768.0f) : il[i];
                    }
                }
            }
            if (rate_ == 44100) {
                app.process(haveIn ? il.data() : nullptr, haveIn ? ir.data() : nullptr, l.data(), r.data(), n);
            } else {
                for (unsigned i = 0; i < n; ++i) {
                    while (pos + 1 >= double(fl.size())) {
                        app.process(nullptr, nullptr, bl, br, 128);
                        fl.insert(fl.end(), bl, bl + 128);
                        fr.insert(fr.end(), br, br + 128);
                    }
                    size_t k = size_t(pos);
                    float t = float(pos - double(k));
                    l[i] = fl[k] + (fl[k + 1] - fl[k]) * t;
                    r[i] = fr[k] + (fr[k + 1] - fr[k]) * t;
                    pos += step;
                }
                size_t drop = size_t(pos);
                if (drop > 0) {
                    fl.erase(fl.begin(), fl.begin() + long(drop));
                    fr.erase(fr.begin(), fr.begin() + long(drop));
                    pos -= double(drop);
                }
            }
            for (unsigned i = 0; i < n; ++i)
                for (unsigned c = 0; c < ch_; ++c) {
                    float v = c == 0 ? l[i] : c == 1 ? r[i] : 0.0f;
                    if (fmt_ == FMT_S32_LE)
                        o32[i * ch_ + c] = int32_t(std::lrint(double(v) * 2147483647.0));
                    else
                        o16[i * ch_ + c] = int16_t(std::lrint(v * 32767.0f));
                }
            const void* buf = fmt_ == FMT_S32_LE ? static_cast<const void*>(o32.data()) : o16.data();
            long w = a_.writei(pb_, buf, n);
            if (w < 0) {
                a_.recover(pb_, int(w), 1);
                ++xruns_;
            }
        }
    }
    std::string describe() const
    {
        return name_ + " " + std::to_string(rate_) + " Hz, " + std::to_string(ch_) + " ch out, " +
               (cap_ ? std::to_string(capCh_) + " ch in, " : std::string("no input, ")) +
               (fmt_ == FMT_S32_LE ? "S32_LE" : "S16_LE") + ", period " + std::to_string(period_);
    }
    unsigned xruns() const { return xruns_; }

private:
    bool setup(const std::string& name, int stream, unsigned period, snd_pcm_t*& pcm, unsigned& ch, int& fmt, unsigned& rate)
    {
        snd_pcm_t* p = nullptr;
        if (a_.pcm_open(&p, name.c_str(), stream, stream == PCM_CAPTURE ? PCM_NONBLOCK : 0) < 0)
            return false;
        snd_pcm_hw_params_t* hw = nullptr;
        a_.hw_malloc(&hw);
        bool ok = a_.hw_any(p, hw) >= 0 && a_.hw_access(p, hw, ACCESS_RW_INTERLEAVED) >= 0;
        if (ok) {
            fmt = FMT_S32_LE;
            if (a_.hw_format(p, hw, FMT_S32_LE) < 0) {
                fmt = FMT_S16_LE;
                ok = a_.hw_format(p, hw, FMT_S16_LE) >= 0;
            }
        }
        unsigned c = 2, rt = rate ? rate : 44100;
        unsigned long ps = period, bs = period * 3;
        int dir = 0;
        ok = ok && a_.hw_channels(p, hw, &c) >= 0 && a_.hw_rate(p, hw, &rt, &dir) >= 0 && (rt == 44100 || rt == 48000);
        ok = ok && a_.hw_period(p, hw, &ps, &dir) >= 0 && a_.hw_buffer(p, hw, &bs) >= 0 && a_.hw_params(p, hw) >= 0;
        a_.hw_free(hw);
        if (!ok) {
            a_.pcm_close(p);
            return false;
        }
        pcm = p;
        ch = c;
        rate = rt;
        if (stream == PCM_PLAYBACK)
            period_ = unsigned(std::min<unsigned long>(ps, kMaxBlock));
        return true;
    }
    Alsa& a_;
    snd_pcm_t *pb_ = nullptr, *cap_ = nullptr;
    unsigned ch_ = 2, capCh_ = 0, rate_ = 0, period_ = 128, xruns_ = 0;
    int fmt_ = FMT_S32_LE;
    std::string name_;
};

std::vector<std::string> audio_names(const Config& cfg, const std::vector<MidiPort>& ports)
{
    std::vector<std::string> names;
    if (!cfg_str(cfg, "audio").empty())
        names.push_back(cfg_str(cfg, "audio"));
    names.push_back("hw:CARD=Audio,DEV=0");
    for (const auto& p : ports)
        if (p.surface) {
            int card = std::atoi(p.hw.c_str() + 3);
            names.push_back("hw:CARD=" + card_id(card) + ",DEV=0");
        }
    names.push_back("default");
    return names;
}

int panel_rotation(const Config& cfg) { return cfg_int(cfg, "rotate", 90); }
}  // namespace

Config config_read(const std::string& file)
{
    Config c;
    std::ifstream in(file);
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#')
            continue;
        size_t eq = line.find('=');
        if (eq == std::string::npos)
            continue;
        auto trim = [](std::string s) {
            while (!s.empty() && (s.back() == ' ' || s.back() == '\r' || s.back() == '\t')) s.pop_back();
            while (!s.empty() && (s[0] == ' ' || s[0] == '\t')) s.erase(0, 1);
            return s;
        };
        c[trim(line.substr(0, eq))] = trim(line.substr(eq + 1));
    }
    return c;
}

std::string product_code()
{
    std::string s = read_file("/sys/firmware/devicetree/base/inmusic,product-code");
    return s.substr(0, s.find('\0'));
}

std::string probe()
{
    std::string out = "model: " + product_code() + " (" + model_info(product_code().c_str()).name + ")\n";
    Display d;
    out += "screen: " + (d.open(90) ? d.describe() : std::string("none (or held: is MPC still running?)")) + "\n";
    d.close();
    Touch t;
    out += "touch: " + (t.open() ? t.describe() : std::string("none")) + "\n";
    Alsa a;
    if (!a.load())
        return out + "alsa: libasound.so.2 not found\n";
    out += "alsa: libasound.so.2\n";
    for (const auto& p : midi_ports(a, true))
        out += "midi: " + p.hw + " " + p.name + (p.surface ? "  (the surface)" : "") + "\n";
    for (int card = -1; a.card_next(&card) == 0 && card >= 0;)
        out += "card " + std::to_string(card) + ": " + card_id(card) + "\n";
    return out;
}

int run_device(LiveApp& app, const Config& cfg)
{
    signal(SIGTERM, on_signal);
    signal(SIGINT, on_signal);
    signal(SIGPIPE, SIG_IGN);
    mlockall(MCL_CURRENT | MCL_FUTURE);
    Alsa alsa;
    if (!alsa.load()) {
        log("libasound.so.2 not found");
        return 3;
    }
    auto ports = midi_ports(alsa, cfg_int(cfg, "midi_public", 0) != 0);
    Audio audio(alsa);
    if (!audio.open(audio_names(cfg, ports), unsigned(std::clamp(cfg_int(cfg, "period", 128), 32, 1024)))) {
        log("no audio device could be opened (is MPC still running?)");
        return 4;
    }
    log("audio: " + audio.describe());
    Display display;
    int rotate = panel_rotation(cfg);
    bool noDisplay = cfg_str(cfg, "display") == "none";      // (the host's test: audio and MIDI only)
    if (!noDisplay && !display.open(rotate)) {
        log("no screen could be opened (is MPC still running?)");
        return 5;
    }
    if (!noDisplay)
        log("screen: " + display.describe());
    Touch touch;
    bool haveTouch = touch.open();
    if (haveTouch) {
        int tr = cfg_int(cfg, "touch_rotate", -1);
        if (tr < 0)
            tr = display.width() < display.height() ? rotate : 0;
        touch.geometry(display.width(), display.height(), tr);
        log("touch: " + touch.describe() + ", turned " + std::to_string(tr));
    }
    snd_rawmidi_t* surfaceOut = nullptr;
    std::vector<std::pair<snd_rawmidi_t*, bool>> ins;      // (port, the surface)
    for (auto& p : ports) {
        snd_rawmidi_t *in = nullptr, *out = nullptr;
        if (alsa.rm_open(&in, p.surface ? &out : nullptr, p.hw.c_str(), RAWMIDI_NONBLOCK) < 0) {
            log("midi: cannot open " + p.hw + " " + p.name);
            continue;
        }
        log("midi: " + p.hw + " " + p.name + (p.surface ? " (the surface)" : ""));
        if (p.surface && !surfaceOut)
            surfaceOut = out;
        ins.push_back({in, p.surface});
    }

    std::atomic<bool> stop {false};
    std::thread audioThread([&] { audio.run(app, stop); });
    std::thread inputThread([&] {
        uint8_t buf[512];
        auto lastLights = std::chrono::steady_clock::now();
        while (!stop.load()) {
            pollfd pf {touch.fd(), POLLIN, 0};
            poll(&pf, haveTouch ? 1 : 0, 2);
            if (haveTouch)
                touch.read_events([&](unsigned id, int x, int y, bool down) { app.touch(id, x, y, down); });
            unsigned port = 0;
            for (auto& [in, surface] : ins) {
                long n;
                while ((n = alsa.rm_read(in, buf, sizeof buf)) > 0) {
                    if (surface)
                        app.surface_bytes(buf, size_t(n));
                    else
                        app.midi_bytes(port, buf, size_t(n));
                }
                port += !surface;
            }
            app.tick();
            auto now = std::chrono::steady_clock::now();
            if (surfaceOut && now - lastLights > std::chrono::milliseconds(20)) {
                lastLights = now;
                uint8_t lights[1024];
                if (size_t n = app.surface_out(lights, sizeof lights))
                    alsa.rm_write(surfaceOut, lights, n);
            }
        }
    });
    std::thread uiThread([&] {
        std::vector<uint32_t> px(size_t(kW) * kH);
        bool first = true;
        while (!stop.load()) {
            if (app.compose(px.data(), first) && !noDisplay)
                display.present(px.data());
            first = false;
            std::this_thread::sleep_for(std::chrono::milliseconds(33));
        }
    });
    std::thread serviceThread([&] {
        unsigned n = 0;
        while (!stop.load()) {
            app.service();
            if (++n % 100 == 0)
                log(app.status() + " xruns=" + std::to_string(audio.xruns()));
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    });
    auto until = std::chrono::steady_clock::now() + std::chrono::seconds(cfg_int(cfg, "seconds", 0));
    while (!gStop.load() && !app.exit_requested() &&
           (!cfg_int(cfg, "seconds", 0) || std::chrono::steady_clock::now() < until))   // (seconds: the test's)
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    stop.store(true);
    audioThread.join();
    inputThread.join();
    uiThread.join();
    serviceThread.join();
    for (auto& [in, surface] : ins)
        alsa.rm_close(in);
    if (surfaceOut)
        alsa.rm_close(surfaceOut);
    display.close();
    log("leaving: " + app.status());
    return 0;
}

}  // namespace jiant_live
