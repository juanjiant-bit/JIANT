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

typedef struct {
    uint32_t dt[4];
    uint8_t note[4], vel[4];
    unsigned n;
} ReplyLog;

static void log_reply(uint32_t dt, uint8_t note, uint8_t vel, void *ctx)
{
    ReplyLog *log = ctx;
    if (log->n < sizeof log->note) {
        log->dt[log->n] = dt;
        log->note[log->n] = note;
        log->vel[log->n] = vel;
    }
    log->n++;
}

static int test_markov_cycle(void)
{
    Markov model;
    ReplyLog log = {0};
    int bad = 0, n, vel_ok = 1;
    unsigned i;

    markov_init(&model, 0);
    /* A single possible transition on each pitch and rhythm row. */
    markov_feed(&model, 0,   96, 60, 96);
    markov_feed(&model, 24,  96, 67, 96);
    markov_feed(&model, 72,  96, 60, 96);
    markov_feed(&model, 96,  96, 67, 96);
    markov_feed(&model, 144, 96, 60, 96);
    n = markov_reply(&model, 60, 192, 4, log_reply, &log);
    bad += check("REPLY follows learned pitch transitions within the played range",
                 n == 4 && log.n == 4 && log.note[0] == 67 && log.note[1] == 60 &&
                 log.note[2] == 67 && log.note[3] == 60);
    bad += check("REPLY scales learned sixteenth/eighth alternation to the new beat",
                 log.dt[0] == 48 && log.dt[1] == 96 && log.dt[2] == 48 && log.dt[3] == 96);
    for (i = 0; i < sizeof log.vel; i++)
        vel_ok &= log.vel[i] >= 88 && log.vel[i] <= 104;
    bad += check("REPLY velocities stay close to the training velocity", vel_ok);
    return bad;
}

static int test_markov_phrase_boundaries(void)
{
    Markov model;
    ReplyLog log = {0};
    int bad = 0, n;

    markov_init(&model, 1);
    markov_feed(&model, 0, 96, 60, 90);
    markov_feed(&model, 384, 96, 62, 90);       /* exactly four beats: new phrase */
    markov_break(&model);
    markov_feed(&model, 385, 96, 64, 90);       /* short gap, but explicit phrase break */
    markov_feed(&model, 386, UINT32_MAX / 4u + 1u, 70, 90);
    n = markov_reply(&model, 64, 96, 1, log_reply, &log);
    bad += check("REPLY learns no transitions across phrase breaks or from invalid beats",
                 n == 0 && log.n == 0);

    markov_feed(&model, 768, 96, 67, 90);       /* one tick short of four beats */
    n = markov_reply(&model, 64, 0, 1, log_reply, &log);
    n += markov_reply(&model, 64, UINT32_MAX / 4u + 1u, 1, log_reply, &log);
    n += markov_reply(&model, 64, 96, 0, log_reply, &log);
    bad += check("REPLY rejects invalid beats and zero requests without emitting", n == 0 && log.n == 0);
    n = markov_reply(&model, 64, UINT32_MAX / 4u, 1, log_reply, &log);
    bad += check("REPLY learns just below the phrase boundary and scales a whole note without overflow",
                 n == 1 && log.n == 1 && log.note[0] == 67 && log.dt[0] == UINT32_MAX - 3u);
    markov_break(&model);
    n = markov_reply(&model, 67, 96, 1, log_reply, &log);
    bad += check("REPLY phrase break preserves learning; an untrained seed can still reply",
                 n == 1 && log.n == 2 && log.note[1] == 67);
    return bad;
}

static int test_project_restore_clears_live_history(void)
{
    int bad = 0;
    msetup();
    mplay(&trk[1], 60, 1);
    mplay(&trk[1], 67, 1);
    bad += check("live input gives both CAPTURE and REPLY material before loading",
                 cap_run(0) == CAPR_OK && mkv_run(0) == MKVR_OK);
    project_capture(&proj_scratch);
    if (project_restore_runtime(&proj_scratch))
        return bad + check("project restore succeeds with pending live notes", 0);
    mblocks(1);
    bad += check("loading a project discards both pending CAPTURE and REPLY history",
                 cap_run(0) == CAPR_NOTHING && mkv_run(0) == MKVR_NOTHING);

    mplay(&trk[1], 62, 1);
    bad += check("after loading, CAPTURE accepts new notes but REPLY needs a new transition",
                 cap_run(0) == CAPR_OK && mkv_run(0) == MKVR_NOTHING);
    mplay(&trk[1], 65, 1);
    bad += check("REPLY learns new transitions after loading", mkv_run(0) == MKVR_OK);
    return bad;
}

int main(void)
{
    int bad = test_markov_reply();
    bad += test_markov_cycle();
    bad += test_markov_phrase_boundaries();
    bad += test_project_restore_clears_live_history();
    printf("markov: %s\n", bad ? "FAIL" : "ok");
    return bad ? 1 : 0;
}
