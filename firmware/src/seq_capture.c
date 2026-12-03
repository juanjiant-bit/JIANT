/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 phixofor (fm1-lab) */
/* CAPTURE (fm1-lab #1, REC + C4): what was played without REC goes into the steps afterwards, as REC would have put it.
 *   Playing: what was played along over each track's last pass, where it was heard (REC Q as the track has it; a held
 *   note's steps as TIEs, as rec_hold: entered while held, or let go past the middle of the last).
 *   Stopped: the last phrase (what came after two bars of silence) from step 1 of the track it was played on; an empty
 *   track gets LEN to fit it (1, 2, 4 bars, at most NSTEP steps), and PLAY starts.
 *   ARP on: not yet (its notes are not kept). A song playing: not (STOP TO EDIT). UNDO as any take (ui_layer.c marks it).
 * The ring of notes is fm1-lab's portable module (capture.c, kept as it is there). Its side here: input_on / input_off
 * put each note not recorded (ISR); cap_run takes them out (the main loop, the interrupts held while it reads and writes:
 * motion_guard). A DRUM track's notes go in as plain hits (no TOUCH / RATCH: the octave they were played in is not kept).
 * Cost: idle, a test and compact SoA store per note; the ring 2.25 KB. Included by seq.c. */
#include "capture.c"

static Cap cap;                                         /* ISR: input_on / input_off; main loop: cap_run, guarded */
static uint32_t cap_clk;                                /* samples, every block (events_block) */
static volatile uint8_t cap_flush;                      /* the main loop: empty it at the next block (a project loaded) */
enum { CAPR_OK = 1, CAPR_NOTHING, CAPR_ARP };

static uint32_t cap_len(const track_t *t) { return t->p[P_SLEN] > 0 ? (uint32_t)t->p[P_SLEN] : 1u; }
static uint32_t cap_period(const track_t *t) { return div_samples((uint32_t)t->p[P_SDIV]); }

/* where track t's playhead is in its written pattern (the ghost's with LIVE, as rec_note): step * 64 + 64ths into it */
static int cap_here(track_t *t)
{
    int sw = live_swap(t);
    uint32_t len = cap_len(t), idx = t->seq_idx % len, sl = step_samples(t, cap_period(t), t->seq_idx), f = 0;
    int32_t gp = (int32_t)t->seq_pos - (sw ? 0 : (int32_t)t->ext);
    if (t->seq_pos < 0x7FFFFFFFu && gp > 0 && sl)
        f = (uint32_t)gp * 64u / sl;
    if (sw)
        live_swap(t);
    return (int)(idx * 64u + (f > 63u ? 63u : f));
}

/* a note played on track t, not recorded (input_on / input_off) */
static void cap_live(track_t *t, uint32_t note, int on, uint32_t vel)
{
    if (t->p[P_AMODE] || cin_left || chain.running)
        return;                                         /* ARP: not yet; a count-in; a song */
    cap_put(&cap, cap_clk, (int)note, on, (int)vel, (int)trk_index(t), song.playing ? cap_here(t) : -1);
}

/* each block (events_block, before the notes) */
static void cap_block(uint32_t n)
{
    cap_clk += n;
    if (cap_flush) {
        cap_clear(&cap);
        cap_flush = 0;
    }
}

/* ---- taking them out: one track at a time ---- */
typedef struct {
    track_t *t;
    uint32_t part, len, period, base;                   /* the track; its LEN, step; the step U 0 writes into */
    int write, playing;
    int count;                                          /* the notes (a measuring pass) */
    uint32_t t0, tn;                                    /* the first note-on's time, the last event's */
    uint32_t u_last;                                    /* the last event's step (unwrapped) */
    int32_t idx0;                                       /* playing: the first note-on's step */
    uint32_t wu, wstart;                                /* stopped: the step U the walk is at, the time it began */
    uint32_t hstart, hlast, hties;                      /* the hold: the step it began in, the last tied, TIEs */
    uint8_t hn, hnote[4];
} CapW;

static uint32_t cap_mic(const track_t *t, int32_t off64)   /* REC Q's share of the 64ths off the grid (rec_note_at) */
{
    int32_t q, mic;
    if (t->p[P_HRQ] >= 127)
        return 0;
    q = 127 - clamp(t->p[P_HRQ], 0, 127);
    mic = clamp((off64 * q + (off64 < 0 ? -63 : 63)) / 127, MICRO_MIN, MICRO_MAX);
    return (uint32_t)mic;
}

/* the event's step U (from the first note-on's, unwrapped) and 64ths into it */
static void cap_where(CapW *w, const CapEv *e, uint32_t *u, uint32_t *f)
{
    if (w->playing) {
        uint32_t idx = e->pos / 64u % w->len, d = (idx + w->len - (uint32_t)w->idx0 % w->len) % w->len;
        uint32_t est = w->period ? (e->t - w->t0) / w->period : 0u;
        while (d + w->len / 2u < est)                   /* (a whole pass on: the time says which) */
            d += w->len;
        *u = d;
        *f = e->pos % 64u;
    } else {
        uint32_t sl = step_samples(w->t, w->period, w->wu);
        while (sl && e->t - w->wstart >= sl && w->wu < 4u * NSTEP) {   /* (the swung steps, walked) */
            w->wstart += sl;
            w->wu++;
            sl = step_samples(w->t, w->period, w->wu);
        }
        *u = w->wu;
        *f = sl ? (e->t - w->wstart) * 64u / sl : 0u;
        if (*f > 63u)
            *f = 63u;
    }
}

static step_t *cap_step(CapW *w, uint32_t u) { return &w->t->step[seq_src(w->t, (w->base + u) % w->len)]; }

static void cap_tie_to(CapW *w, uint32_t u_end)         /* the steps the hold entered, up to u_end, become TIEs */
{
    uint32_t u = w->hlast + 1u;
    if (!w->playing && w->len && u_end >= w->len)
        u_end = w->len - 1u;
    if (u <= w->hstart)
        u = w->hstart + 1u;
    for (; u <= u_end && w->hties + 1u < w->len; u++, w->hties++)
        rec_tie(cap_step(w, u));
    if (u_end > w->hlast)
        w->hlast = u_end;
}

static void cap_emit(const CapEv *e, void *p)
{
    CapW *w = (CapW *)p;
    uint32_t u, f, k;
    if (e->part != w->part)
        return;
    if (!w->write) {
        if (e->on && !w->count++) {
            w->t0 = w->wstart = e->t;                   /* (the walk of the steps starts on it) */
            w->wu = 0;
            w->idx0 = (int32_t)(e->pos / 64u);
        }
        w->tn = e->t;
        if (w->count) {
            uint32_t eff;
            cap_where(w, e, &u, &f);
            eff = e->on ? (u + (f >= 32u ? 1u : 0u)) : (f >= 32u ? u : (u ? u - 1u : 0u));
            if (eff > w->u_last)
                w->u_last = eff;
        }
        return;
    }
    cap_where(w, e, &u, &f);
    if (w->hn && !drum_track(w->t))                     /* the hold: the steps entered while held */
        cap_tie_to(w, e->on || f >= 32u ? u : (u ? u - 1u : 0u));
    if (e->on) {
        uint32_t next = f >= 32u, at = u + next;        /* past the middle: the next step, early in it (rec_note_at) */
        int32_t mic = (int32_t)cap_mic(w->t, next ? (int32_t)f - 64 : (int32_t)f);
        if (!w->playing && at >= w->len)
            return;                                     /* (stopped: past the pattern's end) */
        if (drum_track(w->t)) {
            uint8_t tc = dx_in_tch, ra = dx_in_rat;
            dx_in_tch = dx_in_rat = 0;                  /* (a plain hit: rec_lmode) */
            rec_drum(w->t, cap_step(w, at), e->note, e->vel, mic);
            dx_in_tch = tc;
            dx_in_rat = ra;
            return;
        }
        rec_put(w->t, cap_step(w, at), e->note, e->vel, mic);
        if (!w->hn || w->hstart != at) {                /* a new hold (one in another step ends) */
            w->hn = 0;
            w->hstart = w->hlast = at;
            w->hties = 0;
        }
        for (k = 0; k < w->hn && w->hnote[k] != e->note; k++)
            ;
        if (k == w->hn && w->hn < 4u)
            w->hnote[w->hn++] = e->note;
    } else {
        uint32_t j = 0;
        for (k = 0; k < w->hn; k++)
            if (w->hnote[k] != e->note)
                w->hnote[j++] = w->hnote[k];
        w->hn = (uint8_t)j;
    }
}

static int cap_empty(const track_t *t)
{
    uint32_t i;
    for (i = 0; i < NSTEP; i++)
        if (t->step[i].time == ST_NOTE && (t->step[i].n || t->step[i].hit))
            return 0;
    return 1;
}

/* take what was played: write 1 (the main loop, after UNDO is marked) or 0 (only see whether there is anything) */
static int cap_run(int write)
{
    uint32_t g = motion_guard(), now = cap_clk, from = 0, i, any = 0;
    int playing = song.playing;
    if (!playing) {
        uint32_t bar = 4u * div_samples(2) * 4u;        /* (four beats of four 1/16) */
        if (!cap_phrase(&cap, 2u * bar, &from)) {
            motion_unguard(g);
            return TSEL->p[P_AMODE] ? CAPR_ARP : CAPR_NOTHING;
        }
    }
    for (i = 0; i < NTRK; i++) {
        CapW w;
        track_t *t = &trk[i];
        uint32_t f = from;
        memset(&w, 0, sizeof w);
        w.t = t;
        w.part = i;
        w.len = cap_len(t);
        w.period = cap_period(t);
        w.playing = playing;
        if (playing) {
            uint32_t pass = w.len * w.period;
            f = now > pass ? now - pass : 0u;
        }
        cap_take(&cap, f, now, playing ? cap_here(t) : -1, playing, cap_emit, &w);   /* measure */
        if (!w.count)
            continue;
        any = 1;
        if (!write)
            break;
        if (!playing && cap_empty(t)) {                 /* LEN to fit: whole bars, doubled (1, 2, 4 ...) */
            uint32_t bar = w.period ? 4u * div_samples(2) * 4u / w.period : 0u;
            uint32_t span = w.u_last + 1u, n = bar && 4u * div_samples(2) * 4u % w.period == 0u ?
                            cap_loop_len(span, bar, NSTEP / bar ? NSTEP / bar : 1u) : span;
            t->p[P_SLEN] = (int16_t)(n > NSTEP ? NSTEP : n < 1u ? 1u : n);
            w.len = cap_len(t);
        }
        w.base = playing ? (uint32_t)w.idx0 % w.len : 0u;
        w.write = 1;
        w.wu = 0;
        w.wstart = w.t0;
        w.hn = 0;
        cap_take(&cap, f, now, playing ? cap_here(t) : -1, playing, cap_emit, &w);   /* write */
        t->seq_active = 1;
    }
    if (any && write) {
        cap_consume(&cap);
        if (!playing)
            transport_req = 1;                          /* (stopped: it plays at once) */
    }
    motion_unguard(g);
    if (!any)
        return TSEL->p[P_AMODE] ? CAPR_ARP : CAPR_NOTHING;
    return CAPR_OK;
}
