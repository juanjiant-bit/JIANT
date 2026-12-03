/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 phixofor (fm1-lab) */
/* REPLY (fm1-lab #26, REC + D4; firmware/src/seq_markov.c) on the real sequencer and UI sources:
 *   EMPTY    nothing played -> NOTHING PLAYED, no steps written
 *   SYNTH    live notes played on a synth track -> REC + D4 writes Markov reply into steps, says REPLIED, UNDO restores
 *   DRUM     selected track is DRUM -> REPLY: SYNTH ONLY
 *   SONG     chain running -> STOP TO EDIT
 * Built and run by tests/run_tests.sh. */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"

static uint32_t mper(void) { return step_samples(&trk[1], div_samples(2), 0); }

static void msetup(void)
{
    uint32_t i;
    ui_power_on();
    for (i = 0; i < NTRK; i++) {
        track_t *t = &trk[i];
        track_defaults_steps(t);
        t->p[P_SLEN] = 16;
        t->p[P_SDIV] = 2;
        t->p[P_SSWING] = 0;
        t->p[P_AMODE] = 0;
    }
    song.sel = 1;                                       /* T2: synth track */
    song.g[G_SWING] = 0;
    cap_clear(&cap);
    markov_init(&mkv, 0u);
}

static void mblocks(uint32_t n) { while (n--) events_block(CTL); }

static void mplay(track_t *t, uint32_t note, uint32_t steps)
{
    input_on(t, note, 100);
    mblocks(steps * mper() / CTL);
    input_off(t, note);
}

static uint32_t mnotes_in(const track_t *t)
{
    uint32_t i, n = 0;
    for (i = 0; i < NSTEP; i++)
        if (t->step[i].time == ST_NOTE)
            n += t->step[i].n;
    return n;
}

static int test_markov_reply(void)
{
    int bad = 0;
    msetup();
    ly_white(B_REC, RK_REPLY);
    bad += check("REPLY with nothing played: NOTHING PLAYED",
                 strcmp(ui.msg, "NOTHING PLAYED") == 0 && mnotes_in(&trk[1]) == 0);

    mplay(&trk[1], 60, 2);
    mplay(&trk[1], 64, 2);
    mplay(&trk[1], 67, 2);
    mplay(&trk[1], 72, 2);
    ly_white(B_REC, RK_REPLY);
    bad += check("REPLY after live synth phrase: REPLIED and steps written",
                 strcmp(ui.msg, "REPLIED") == 0 && mnotes_in(&trk[1]) > 0);

    bad += check("REPLY UNDO restores empty track", !undo_do() && mnotes_in(&trk[1]) == 0);

    {
        uint32_t i;
        for (i = 0; i < NTRK; i++)
            if (drum_track(&trk[i])) { song.sel = (uint8_t)i; break; }
    }
    ly_white(B_REC, RK_REPLY);
    bad += check("REPLY on DRUM track: SYNTH ONLY",
                 drum_track(TSEL) && strcmp(ui.msg, "SYNTH ONLY") == 0);

    song.sel = 1;
    chain.running = 1;
    ly_white(B_REC, RK_REPLY);
    chain.running = 0;
    bad += check("REPLY while song plays: STOP TO EDIT",
                 strcmp(ui.msg, "STOP TO EDIT") == 0);

    return bad;
}

int main(void)
{
    int bad = test_markov_reply();
    printf("markov: %s\n", bad ? "FAIL" : "ok");
    return bad ? 1 : 0;
}
