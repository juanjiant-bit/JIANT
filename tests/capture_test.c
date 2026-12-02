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

int main(void)
{
    int bad = 0;
    bad += test_playing();
    bad += test_stopped();
    bad += test_not();
    printf("capture: %s\n", bad ? "FAILED" : "ok");
    return bad ? 1 : 0;
}
