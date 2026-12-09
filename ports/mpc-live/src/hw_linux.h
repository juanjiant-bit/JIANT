// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
//
// The MPC's hardware, with the stock MPC app stopped (the launcher stops it and starts it again; release/jiant-fm.sh):
//   screen  DRM/KMS on /dev/dri/card* (a dumb buffer on the connected panel; the MPCs' panels are 800 x 1280
//           portrait, the picture turned onto them), /dev/fb0 when there is no KMS
//   touch   evdev (/dev/input/event*: the device with ABS_MT_POSITION_X), multi-touch protocol B
//   audio   ALSA (libasound.so.2, opened at run time: no build dependency), hw:CARD=Audio,DEV=0 on Gen1 (MPC's own
//           card: S32_LE, 6 out, 2 in, 44.1 kHz, period 128), else the card of the surface's port, else "default";
//           48 kHz only devices through a linear resampler
//   MIDI    ALSA rawmidi: the surface's "... Private" port in and out (lights), every other rawmidi input (DIN,
//           USB keyboards) as MIDI to JIANT; "Public" only with midi_public=1
// Settings: JIANT-FM/jiant-fm.conf (key=value): rotate (0/90/180/270, default 90: the picture turned clockwise onto
// a portrait panel; a landscape panel is used as it is), touch_rotate (default: as rotate, or 0 when the touch
// reports landscape), audio (an ALSA name), period (frames, 128), midi_public (0/1), model (a product code, ACV8 ...)
#pragma once
#include "live_app.h"
#include <map>
#include <string>

namespace jiant_live {

using Config = std::map<std::string, std::string>;
Config config_read(const std::string& file);
std::string product_code();                  // the device tree's inmusic,product-code, "" when none
int run_device(LiveApp& app, const Config& cfg);   // until EXIT, SHIFT + MAIN held, or SIGTERM / SIGINT
std::string probe();                         // what this machine offers (the screen, touch, audio, MIDI), no takeover

}  // namespace jiant_live
