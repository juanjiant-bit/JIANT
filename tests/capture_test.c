/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 phixofor (fm1-lab) */
/* CAPTURE (fm1-lab #1, REC + C4; firmware/src/seq_capture.c) on the real sequencer and UI sources (with the stubs of
 * tests/ui_test.c):
 *   PLAYING   notes played along, not armed, go into the steps they were heard in; a held one's steps become TIEs;
 *             captured again at once: nothing (taken once); UNDO puts the steps back.
 *   STOPPED   the last phrase from step 1, an empty track's LEN fitted (a bar and a half: 2 bars), PLAY asked for;
 *             a phrase before two bars of silence left out.
 *   NOT       nothing played: NOTHING PLAYED (no UNDO mark); ARP on: CAPTURE: ARP OFF; a song: STOP TO EDIT; what REC
 *             recorded is not captured again.
 * Built and run by tests/run_tests.sh. */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"

static uint32_t cper(void) { return step_samples(&trk[0], div_samples(2), 0); }

/* every track 16 steps of 1/16, empty, no swing; the ring empty */
static void csetup(int play)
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
    song.g[G_SWING] = 0;
    cap_clear(&cap);
    transport_req = 0;
    if (play)
        seq_start();
}
static void blocks(uint32_t n) { while (n--) events_block(CTL); }
static void to_step(uint32_t s)                         /* playing: until track 1 is early in step s */
{
    uint32_t guard = 100000;
    while (guard-- && !(trk[0].seq_idx % cap_len(&trk[0]) == s && trk[0].seq_pos < cper() / 4u))
        events_block(CTL);
}
static void play_note(uint32_t note, uint32_t steps)    /* a note held for 'steps' steps (from where it is) */
{
    input_on(&trk[0], note, 100);
    blocks(steps * cper() / CTL);
    input_off(&trk[0], note);
}
static void capture(void) { ly_white(B_REC, RK_CAP); }
static uint32_t notes_in(const track_t *t)
{
    uint32_t i, n = 0;
    for (i = 0; i < NSTEP; i++)
        if (t->step[i].time == ST_NOTE)
            n += t->step[i].n;
    return n;
}

static int test_playing(void)
{
    int bad = 0;
    track_t *t = &trk[0];
    csetup(1);
    to_step(2);
    play_note(60, 1);                                   /* step 3 (1-based): a note of a step */
    to_step(5);
    play_note(64, 3);                                   /* step 6, held over 7 and 8 */
    to_step(10);
    play_note(67, 1);
    blocks(2);
    bad += check("CAPTURE playing: nothing in the steps before", notes_in(t) == 0);
    capture();
    bad += check("CAPTURE playing: the screen says CAPTURED", msg_is("CAPTURED"));
    bad += check("CAPTURE playing: each note in the step it was heard in",
                 t->step[2].time == ST_NOTE && t->step[2].n == 1 && t->step[2].note[0] == 60 &&
                 t->step[5].n == 1 && t->step[5].note[0] == 64 && t->step[10].n == 1 && t->step[10].note[0] == 67);
    bad += check("CAPTURE playing: a held note's steps are TIEs (as REC holds it)",
                 t->step[6].time == ST_TIE && t->step[7].time == ST_TIE && t->step[8].time != ST_TIE);
    bad += check("CAPTURE playing: three notes, nothing else", notes_in(t) == 3);
    capture();
    bad += check("CAPTURE again at once: taken once, NOTHING PLAYED", msg_is("NOTHING PLAYED") && notes_in(t) == 3);
    bad += check("CAPTURE playing: UNDO puts the steps back", !undo_do() && notes_in(&trk[0]) == 0);
    return bad;
}

static int test_stopped(void)
{
    int bad = 0;
    uint32_t i;
    track_t *t = &trk[0];
    csetup(0);
    for (i = 0; i < 3; i++)                             /* an early phrase, then three bars of silence */
        play_note(50 + i, 2);
    blocks(48u * cper() / CTL);
    for (i = 0; i < 6; i++)                             /* a bar and a half: six notes, each a step and a quarter */
        play_note(60 + i, 1), blocks(cper() * 3u / CTL);
    blocks(4);
    capture();
    bad += check("CAPTURE stopped: CAPTURED", msg_is("CAPTURED"));
    bad += check("CAPTURE stopped: the phrase from step 1", t->step[0].n == 1 && t->step[0].note[0] == 60);
    bad += check("CAPTURE stopped: the last phrase only (six notes)", notes_in(t) == 6);
    bad += check("CAPTURE stopped: an empty track's LEN fitted, 2 bars", t->p[P_SLEN] == 32);
    bad += check("CAPTURE stopped: PLAY starts", transport_req == 1u);
    return bad;
}

static int test_not(void)
{
    int bad = 0;
    csetup(1);
    undo_ok = 0;
    capture();
    bad += check("CAPTURE with nothing played: NOTHING PLAYED, no UNDO mark taken", msg_is("NOTHING PLAYED") && !undo_ok);
    csetup(1);
    trk[0].p[P_AMODE] = 1;
    to_step(1);
    play_note(60, 1);
    capture();
    bad += check("CAPTURE with the ARP on: CAPTURE: ARP OFF", msg_is("CAPTURE: ARP OFF") && notes_in(&trk[0]) == 0);
    trk[0].p[P_AMODE] = 0;
    csetup(1);
    song.rec = 1;                                       /* armed: REC records them itself */
    to_step(3);
    play_note(62, 1);
    song.rec = 0;
    blocks(2);
    capture();
    bad += check("CAPTURE after REC: what REC recorded is not taken again", msg_is("NOTHING PLAYED") && notes_in(&trk[0]) == 1);
    csetup(1);
    to_step(1);
    play_note(60, 1);
    chain.running = 1;
    capture();
    bad += check("CAPTURE while a song plays: STOP TO EDIT", msg_is("STOP TO EDIT") && notes_in(&trk[0]) == 0);
    chain.running = 0;
    return bad;
}

typedef struct {
    CapEv ev[8];
    unsigned n;
} CapLog;

static void log_cap_event(const CapEv *ev, void *ctx)
{
    CapLog *log = ctx;
    if (log->n < sizeof log->ev / sizeof log->ev[0])
        log->ev[log->n] = *ev;
    log->n++;
}

static int test_capture_pairing(void)
{
    Cap ring;
    CapLog log = {0};
    int bad = 0, n;

    cap_clear(&ring);
    cap_put(&ring, 1, 60, 1, 90, 0, -1);
    cap_put(&ring, 2, 60, 0, 0, 0, 8);       /* orphan after filtering out the onset */
    cap_put(&ring, 3, 60, 1, 0, 1, 16);
    cap_put(&ring, 4, 60, 1, 90, 2, 24);     /* same pitch, different part */
    cap_put(&ring, 5, 60, 1, 200, 2, 32);    /* retrigger on part 2 */
    cap_put(&ring, 6, 60, 0, 0, 2, 40);
    n = cap_take(&ring, 0, 7, 48, 1, log_cap_event, &log);
    bad += check("CAPTURE filters notes without a loop position and skips orphan releases",
                 n == 3 && log.n == 6 && log.ev[0].t == 3 && log.ev[0].on &&
                 log.ev[0].part == 1 && log.ev[0].vel == 1);
    bad += check("CAPTURE retrigger closes the same part before opening the next note",
                 log.ev[1].on && log.ev[1].part == 2 &&
                 !log.ev[2].on && log.ev[2].part == 2 && log.ev[2].note == 60 &&
                 log.ev[2].t == 5 && log.ev[2].pos == 32 &&
                 log.ev[3].on && log.ev[3].part == 2 && log.ev[3].vel == 127 &&
                 !log.ev[4].on && log.ev[4].part == 2 && log.ev[4].t == 6);
    bad += check("CAPTURE synthesizes a release at the playhead for the other part",
                 !log.ev[5].on && log.ev[5].part == 1 && log.ev[5].note == 60 &&
                 log.ev[5].t == 7 && log.ev[5].pos == 48);

    cap_consume(&ring);
    cap_put(&ring, 6, 67, 1, 80, 2, 41);
    log.n = 0;
    n = cap_take(&ring, 0, 7, 48, 1, log_cap_event, &log);
    bad += check("CAPTURE keeps a new onset at the same tick as a consumed event",
                 n == 1 && log.n == 2 && log.ev[0].on && log.ev[0].note == 67);
    return bad;
}

static int test_capture_window(void)
{
    Cap ring;
    uint32_t i, from = 0;
    int bad = 0, found;

    cap_clear(&ring);
    for (i = 0; i < CAP_N / 2u + 1u; i++) {
        cap_put(&ring, 2u * i, 60, 1, 96, 0, -1);
        cap_put(&ring, 2u * i + 1u, 60, 0, 0, 0, -1);
    }
    found = cap_phrase(&ring, 10, &from);
    bad += check("CAPTURE ring retains exactly its newest events after wrapping",
                 found && from == 2 && cap_take(&ring, 0, CAP_N + 2u, -1, 0, NULL, NULL) == CAP_N / 2);
    bad += check("CAPTURE timestamp cutoff excludes a note whose onset preceded the window",
                 cap_take(&ring, 3, CAP_N + 2u, -1, 0, NULL, NULL) == CAP_N / 2 - 1);

    cap_clear(&ring);
    cap_put(&ring, 0, 60, 1, 96, 0, -1);
    cap_put(&ring, 2, 60, 1, 96, 1, -1);
    cap_put(&ring, 4, 60, 0, 0, 0, -1);
    cap_put(&ring, 20, 64, 1, 96, 0, -1);
    cap_put(&ring, 22, 64, 0, 0, 0, -1);
    cap_put(&ring, 24, 60, 0, 0, 1, -1);
    cap_put(&ring, 34, 67, 1, 96, 0, -1);
    found = cap_phrase(&ring, 11, &from);
    bad += check("CAPTURE silence begins only after all parts release", found && from == 0);
    found = cap_phrase(&ring, 10, &from);
    bad += check("CAPTURE starts a new phrase at exactly the silence threshold", found && from == 34);

    bad += check("CAPTURE loop length doubles one step past a bar and clamps at the maximum",
                 cap_loop_len(16, 16, 4) == 16 && cap_loop_len(17, 16, 4) == 32 &&
                 cap_loop_len(UINT32_MAX, 16, 4) == 64 && cap_loop_len(1, 0, 4) == 0);
    return bad;
}

static int test_rec_layer_indicators(void)
{
    uint32_t keys = (1u << key_at(0, 4)) | (1u << key_at(0, 5));  /* C4 and D4 */
    uint32_t breath, lights, cap_state, reply_state;
    char cap_name[12], reply_name[12];
    int bad = 0;

    csetup(0);
    ui.layer = LAYER_REC;
    cap_state = ly_keyname(LAYER_REC, 0, 4, cap_name);
    reply_state = ly_keyname(LAYER_REC, 0, 5, reply_name);
    lights = layer_leds(&breath);
    bad += check("REC layer names CAPTURE and REPLY and both keys breathe when available",
                 str_eq(cap_name, "CAPTURE") && str_eq(reply_name, "REPLY") &&
                 cap_state == LS_OFF && reply_state == LS_OFF &&
                 (breath & keys) == keys && !(lights & keys));

    chain.running = 1;
    cap_state = ly_keyname(LAYER_REC, 0, 4, cap_name);
    reply_state = ly_keyname(LAYER_REC, 0, 5, reply_name);
    lights = layer_leds(&breath);
    bad += check("REC layer dims CAPTURE and REPLY and leaves their keys dark during a song",
                 cap_state == LS_DIM && reply_state == LS_DIM && !((breath | lights) & keys));
    chain.running = 0;
    return bad;
}

int main(void)
{
    int bad = 0;
    bad += test_playing();
    bad += test_stopped();
    bad += test_not();
    bad += test_capture_pairing();
    bad += test_capture_window();
    bad += test_rec_layer_indicators();
    printf("capture: %s\n", bad ? "FAILED" : "ok");
    return bad ? 1 : 0;
}
