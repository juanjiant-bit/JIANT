/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 phixofor (fm1-lab) */
/* REPLY (fm1-lab #26, REC + D4): first-order Markov call-and-response from what was played live.
 *   Learns pitch-class and quantized IOI transitions from non-drum notes played without REC.
 *   REC + D4 generates a melodic reply into the selected synth track's steps (UNDO as a take).
 *   A song playing: STOP TO EDIT. A drum track: REPLY: SYNTH ONLY.
 * The model is fm1-lab's portable module (markov.c, 224 B). Included by seq.c after seq_capture.c. */
#include "markov.c"

static Markov mkv;                                      /* 224 B; ISR: mkv_live; main loop: mkv_run, guarded */
static volatile uint8_t mkv_flush;                      /* main loop: reset model on project load */
static uint8_t mkv_last_note = 60u;
enum { MKVR_OK = 1, MKVR_NOTHING, MKVR_DRUM };

static void mkv_block(void)
{
    if (mkv_flush) {
        mkv_flush = 0;
        markov_init(&mkv, 0u);
    }
}

static void mkv_live(const track_t *t, uint32_t note, uint32_t vel)
{
    uint32_t beat;
    if (drum_track(t))
        return;
    beat = div_samples(2) * 4u;
    if (beat == 0u)
        return;
    if (!mkv.rng)
        markov_init(&mkv, 0u);
    markov_feed(&mkv, cap_clk, beat, (int)(note & 0x7Fu), (int)(vel & 0x7Fu));
    mkv_last_note = (uint8_t)(note & 0x7Fu);
}

typedef struct {
    track_t *t;
    uint32_t len, period, acc_t, count;
} MkvW;

static void mkv_emit(uint32_t dt, uint8_t note, uint8_t vel, void *p)
{
    MkvW *w = (MkvW *)p;
    uint32_t u;
    if (w->count > 0u)
        w->acc_t += dt;
    u = w->period ? w->acc_t / w->period : w->count;
    if (u >= w->len)
        return;
    rec_put(w->t, &w->t->step[seq_src(w->t, u)], note, vel, 0);
    w->count++;
}

/* generate a Markov reply into the selected synth track: write 1 (after UNDO is marked) or 0 (dry check) */
static int mkv_run(int write)
{
    uint32_t g = motion_guard(), beat;
    int n;
    track_t *t = TSEL;
    MkvW w;
    mkv_block();
    if (drum_track(t)) {
        motion_unguard(g);
        return MKVR_DRUM;
    }
    beat = div_samples(2) * 4u;
    if (!write) {
        /* dry check: verify the model has learned at least one transition without mutating rng */
        Markov snap = mkv;
        n = markov_reply(&snap, (int)mkv_last_note, beat, 1, NULL, NULL);
        motion_unguard(g);
        return n > 0 ? MKVR_OK : MKVR_NOTHING;
    }
    memset(&w, 0, sizeof w);
    w.t = t;
    w.len = cap_len(t);
    w.period = cap_period(t);
    n = markov_reply(&mkv, (int)mkv_last_note, beat, 16, mkv_emit, &w);
    if (n > 0 && w.count)
        t->seq_active = 1;
    motion_unguard(g);
    return (n > 0 && w.count) ? MKVR_OK : MKVR_NOTHING;
}
