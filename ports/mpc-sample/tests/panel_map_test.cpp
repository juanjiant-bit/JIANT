// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
// The MPC Sample's surface as the FM-1's panel (src/jiant/panel_map.h), without hardware.
#include "jiant/panel_map.h"
#include "jiant/sample_browser.h"
#include <cstdio>

using namespace jiant_port;
static int fails;
#define CHECK(c, what) do { std::printf("  %s  %s\n", (c) ? "ok  " : "FAIL", what); fails += !(c); } while (0)

int main()
{
    PanelMap p;
    Command c = p.pad(0, true);
    CHECK(c.kind == Command::Keys && c.value == 1u, "pad 1 is F3 (key 0) in bank A");
    c = p.pad(15, true);
    CHECK(c.value == (1u | 1u << 15), "pad 16 is G#4 (key 15), both held");
    p.button(PadBank, true, false);
    p.button(PadBank, false, false);
    CHECK(p.window() == 1 && p.padKey(0) == 4, "PAD BANK: bank B starts at key 4");
    c = p.pad(0, false);
    CHECK(c.value == 1u << 15, "a pad lets go of the key it pressed, not the bank's new one");
    c = p.pad(15, false);
    CHECK(c.value == 0, "all keys up");
    p.button(Shift, true, false);
    p.button(PadBank, true, false);
    p.button(Shift, false, false);
    CHECK(p.window() == 0, "SHIFT + PAD BANK goes back");
    for (int i = 0; i < 3; ++i) p.button(PadBank, true, false);
    CHECK(p.window() == 3 && p.padKey(15) == 26, "bank D ends on the last key, G5");

    {   // the pads' velocity: each strike carried to the core with its key (the core curves it, ports/core vel_test)
        PanelMap v;
        c = v.pad(2, true, 9);
        CHECK(c.kind == Command::Keys && c.value == 1u << 2 && c.struck == 3 && c.velocity == 9,
              "a soft hit (9): key 2 struck at 9");
        c = v.pad(5, true, 127);
        CHECK(c.value == (1u << 2 | 1u << 5) && c.struck == 6 && c.velocity == 127, "a hard one (127) beside it");
        c = v.pad(2, false);
        CHECK(c.kind == Command::Keys && c.value == 1u << 5 && c.struck == 0, "a release strikes nothing");
        CHECK(v.pad(7, true, 0).velocity == 1 && v.pad(8, true, 200).velocity == 127, "the strike kept in 1..127");
        v.pad(5, false); v.pad(7, false); v.pad(8, false);
        v.button(Shift, true, false);
        bool ok = true;
        for (unsigned k = 0; k < kVelocityCurves; ++k) {
            c = v.pad(kVelocityPad + k, true, 64);
            ok = ok && c.kind == Command::Velocity && c.value == k;
        }
        CHECK(ok, "SHIFT + pads 13..16: VELOCITY OFF SOFT NORMAL HARD, no note");
        v.button(Shift, false, false);
        c = v.pad(kVelocityPad + 1, false);
        CHECK(c.kind == Command::None, "their release plays nothing (SHIFT let go first)");
        v.button(Shift, true, false);
        c = v.pad(3, true, 50);
        CHECK(c.kind == Command::Keys && c.struck == 4 && c.velocity == 50, "SHIFT + pads 1..12 still play");
        v.button(Shift, false, false);
        c = v.pad(15, true, 80);
        CHECK(c.kind == Command::Keys && c.struck == 16, "pad 16 without SHIFT plays");
    }

    c = p.button(PlayB, true, false);
    CHECK(c.kind == Command::Buttons && c.value == 1u << PLAY, "PLAY is PLAY");
    c = p.button(PlayB, false, false);
    CHECK(c.value == 0, "and lets go");
    c = p.button(Stop, true, false);
    CHECK(c.kind == Command::None, "STOP does nothing while stopped");
    CHECK(p.button(Stop, false, false).kind == Command::None, "nor on its release");
    c = p.button(Stop, true, true);
    CHECK(c.value == 1u << PLAY, "STOP presses PLAY while playing");
    c = p.button(Stop, false, false);
    CHECK(c.value == 0, "and lets it go");
    c = p.button(TopLeft, true, false);
    Command d = p.button(SampleSelect, true, false);
    CHECK(c.value == 1u << HOME && d.value == (1u << HOME | 1u << SAVE), "HOME held, then SAVE: both (a combination)");
    p.button(TopLeft, false, false);
    p.button(SampleSelect, false, false);
    CHECK(p.button(Erase, true, false).kind == Command::None, "an unmapped button does nothing");

    c = p.control(Knob1, 64, 0, true);
    CHECK(c.kind == Command::Knob && c.sync && c.encoder == 0 && c.value == 64, "a knob's start position: a reference");
    c = p.control(Knob1, 67, 0, false);
    CHECK(c.kind == Command::Knob && !c.sync && c.encoder == 0 && c.value == 67 && c.steps == 0,
          "K1 at 67: KNOB 1 at 67 of 127 (absolute, the core maps it onto the parameter)");
    c = p.control(Fader, 0, 0, true);
    CHECK(c.kind == Command::Knob && c.sync && c.encoder == 3 && c.value == 0, "the fader's start position");
    {   // the fader, bottom to top and back: KNOB 4 at its position, every one, whatever the speed
        bool ok = true;
        for (unsigned v = 1; v <= 127; ++v) {
            c = p.control(Fader, uint8_t(v), 0, false);
            ok = ok && c.kind == Command::Knob && c.encoder == 3 && c.value == v && !c.sync && c.steps == 0;
        }
        for (int v = 126; v >= 0; v -= 9) {
            c = p.control(Fader, uint8_t(v), 0, false);
            ok = ok && c.kind == Command::Knob && c.encoder == 3 && c.value == unsigned(v);
        }
        CHECK(ok, "FADER is KNOB 4 at its position (0..127), up slowly and down fast: no steps, no acceleration");
    }
    c = p.control(Knob3, 127, 0, false);
    CHECK(c.kind == Command::Knob && c.encoder == 2 && c.value == 127 && c.steps == 0, "K3 is KNOB 3 at 127");
    p.button(Shift, true, false);
    c = p.control(Knob1, 66, 0, false);
    CHECK(c.kind == Command::Knob && c.steps == -1 && c.sync && c.value == 66,
          "SHIFT + K1 is ALGORITHM (-1), KNOB 1 only told where K1 is");
    c = p.control(Wheel, 0, 2, false);
    CHECK(c.encoder == PRESET && c.steps == 2, "SHIFT + wheel is PRESETS");
    p.button(Shift, false, false);
    c = p.control(Wheel, 0, -1, false);
    CHECK(c.encoder == SELECT && c.steps == -1, "the wheel is SELECT");
    c = p.control(MainVolume, 127, 0, false);
    CHECK(c.kind == Command::Master && c.value == 1023, "MAIN VOLUME is MASTER");

    {   // the SAMPLE BROWSER (sample_browser.h); (CHECK reads its condition twice: each step taken once, before it)
        using A = SampleBrowser::Action;
        SampleBrowser b;
        bool ok = b.button(TopLeft, true) == A::None && b.pad(3, true) == A::None && b.wheel(1) == A::None;
        CHECK(ok, "closed: the buttons, pads and wheel are the panel's");
        ok = b.button(Sample, true) == A::Open && b.open() && b.button(Sample, false) == A::Swallow;
        CHECK(ok, "SAMPLE opens it");
        ok = b.pad(5, true) == A::Pick && b.slot() == 5 && b.pad(5, false) == A::Swallow;
        CHECK(ok, "pad 6 picks slot 6");
        ok = b.button(TopMiddle, true) == A::Swallow && b.button(TopRight, true) == A::Swallow;
        CHECK(ok, "no files: nothing to audition or load");
        b.set_files(3);
        ok = b.wheel(2) == A::Scroll && b.file() == 2 && b.wheel(5) == A::Scroll && b.file() == 2 && b.wheel(-9) == A::Scroll &&
             b.file() == 0;
        CHECK(ok, "the wheel scrolls the 3 files, held at the ends");
        ok = b.button(TopMiddle, true) == A::Audition && b.button(TopRight, true) == A::Load;
        CHECK(ok, "AUDITION, LOAD");
        ok = b.button(Erase, true) == A::Clear;
        CHECK(ok, "ERASE clears the slot");
        ok = b.button(SampleSelect, true) == A::Source && b.source() == RecSource::Mic;
        ok = ok && b.button(SampleSelect, true) == A::Source && b.button(SampleSelect, true) == A::Source &&
             b.source() == RecSource::Resample;
        ok = ok && b.button(SampleSelect, true) == A::Source && b.source() == RecSource::Line;
        CHECK(ok, "SAMPLE SELECT cycles LINE MIC USB RESAMPLE");
        ok = b.button(SampleRecord, true) == A::Record;
        CHECK(ok, "SAMPLE REC records");
        ok = b.button(PlayB, true) == A::Swallow && b.button(Seq, true) == A::Swallow;
        CHECK(ok, "the rest is swallowed while open");
        b.set_files(1);
        CHECK(b.file() == 0, "fewer files: the pick held in them");
        ok = b.button(TopLeft, true) == A::Close && !b.open();
        CHECK(ok, "the left button closes it");
        b.button(Sample, true);
        ok = b.button(Sample, true) == A::Close && !b.open();
        CHECK(ok, "SAMPLE again too");
    }
    std::printf(fails ? "panel map: %d FAILED\n" : "panel map: all passed\n", fails);
    return fails != 0;
}
