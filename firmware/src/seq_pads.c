/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* GLO > PADS (stage 1: PLAY, MUTE, RESET), the sequencer's side. The page and its keys are ui_pads.c; this file is what
 * runs in the audio interrupt, once a block, and only while the pads have something to do (events_block's one test,
 * pads_fp): with the page unused nothing here runs and the render is bit-identical.
 *   PLAY, stopped: the tracks whose pads are held (or latched) play their sequences at the song's tempo (GLOBAL BPM:
 *          with an external clock stopped, the internal tempo) without starting the transport: each its own playhead
 *          (pd_tick, seq_tick's walk of the steps without the transport's anchor, the automation, the PLAYHEADS or
 *          recording), on a clock of the pads' own (pd_clk: from the first pad, so tracks started on its grid stay in
 *          phase with each other). START RESTART: from step 1 each press; RESUME: from the step after the one it was let
 *          go on (pd_pos, a track). QUANT OFF: at once; 1/16, 1/4: on the pads' clock's next 1/16 or beat (the first pad
 *          always at once: it starts the clock). Let go: its notes released at once (seq_release, as STOP does).
 *   RESET, playing: the track's step 1 on the transport's next grid point (QUANT; OFF: at once), as a JUMP, and the
 *          track's origin moved there (seq.c seq_org / seq_oph) so the transport's anchor keeps it there. Stopped: the
 *          next RESUME from step 1, and a track the pads play now starts again from step 1 (on the pads' grid).
 *   The mutes (MUTE, PLAY while playing) are the FX layer's (perform.c, through perf_solo): nothing here, never P_MUTE.
 * Shared with the main loop: pd_want (the tracks to play, a byte), pd_rq[] (a reset asked, a byte a track: the main
 * loop sets it, this clears it), pd_k (the page's knobs) and pads_fp (the main loop sets it while it asks anything; here
 * cleared once nothing runs or waits). Portable: the steps, the tempo and the voices through seq.c's own calls only.
 * Included by seq.c, before events_block. */
enum { PM_PLAY, PM_MUTE, PM_RESET };                    /* KNOB 1 MODE */
#define PD_BSS __attribute__((section(".bss.pads")))      /* (out of the merged statics: the sound's code as it was) */
static uint8_t pd_k[4] PD_BSS;                               /* main: MODE, START (1 RESUME), QUANT ^ 1 (0 1/16, 1 OFF, 3 1/4),
                                                         * LATCH: all 0 the defaults (RAM only, never saved) */
#define PD_Q() ((uint32_t)(pd_k[2] ^ 1u))               /* QUANT: 0 OFF, 1 1/16, 2 1/4 */
static volatile uint8_t pd_want PD_BSS;                 /* main: the tracks to play (stopped) */
static void pads_block(uint32_t n);
/* events_block's one test and call (RAM code: its reach): pads_block while the main loop asks anything, else 0 (here
 * set back to 0 once nothing runs or waits) */
static void (*volatile pads_fp)(uint32_t) PD_BSS;
static volatile uint8_t pd_rq[NTRK] PD_BSS;                 /* main: track to step 1 (this clears it once done) */
static uint8_t pd_run PD_BSS, pd_pos[NTRK] PD_BSS;                  /* the tracks the pads play now; each one's step let go on + 1 */
static uint32_t pd_clk PD_BSS;                               /* samples since the first pad (stopped) */

static uint32_t pd_beat(void)                           /* the internal tempo's beat (fx.c beat_samples, its own clock) */
{
    uint32_t b = (uint32_t)FS * 60u / (uint32_t)clamp(song.g[G_BPM], 20, 300);
    return b - b % 24u;
}
/* a track let go, or stopped for a restart: its notes released, nothing of the steps left running (seq_stop's, a track) */
static void pd_stop(track_t *t)
{
    seq_release(t);
    t->rat_left = t->lr_on = 0;
    t->rh_n = 0;
    t->arp_from = 0;
    t->csp_n = 0;
    t->jump_to = 0;
    t->cpos = t->cv_on = 0;
}
/* a track the pads play: seq_tick's walk of the steps (the step, its components, its chance, its ratchets) on the
 * track's own playhead; no transport anchor, automation, C.LEN lane, PLAYHEADS or recording */
static __attribute__((noinline)) void pd_tick(track_t *t, uint32_t n, uint32_t period)
{
    uint32_t len = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP), g, cur;
    t->seq_pos += n;
    for (g = 0; g < 64u; g++) {
        const step_t *s;
        uint32_t skip = SEQ_ROLLED;
        cur = step_samples(t, period, t->seq_idx % len);
        if (t->seq_pos < cur)
            break;
        t->seq_pos -= cur;
        ev_at(t->seq_pos >= n ? 0u : n - t->seq_pos);   /* (the step's first sample in this block) */
        t->seq_idx = (uint16_t)((t->seq_idx + 1u) % len);
        if (!t->seq_idx && t->loops < 0xFFFFu)
            t->loops++;
        shift_prepare_pass(t, len, t->loops);
        s = shift_step(t, t->seq_idx);
        t->mic = (int8_t)ST_MICRO(s);
        t->cv_on = 0;                                   /* (C.LEN's lane: not here; comp_lane stays the transport's,
                                                         * inlined in the RAM code) */
        s = comp_run(t, s, len);
        if (!step_rolls(t, s))
            skip = SEQ_MISS;
        seq_step(t, s, period, skip);
        ev_off = 0;
    }
    if (t->rat_left)
        seq_ratchet(t, period);
    if (t->lr_on)
        seq_lane_rat(t, period, n);
}
/* playing: the tracks asked go to step 1 on the transport's next grid point (QUANT), within this block's n */
static void pd_reset_run(uint32_t n)
{
    uint32_t s16 = div_samples(2), q = PD_Q(), u = q == 2u ? 4u * s16 : q ? s16 : 1u, now, at, off, i;
    if (clk_pos == CLK_START)                           /* (the transport's first block: its steps 1 already) */
        return;
    now = clk_n * s16 + clk_pos;                        /* (the transport's samples at this block's start) */
    at = (now + u - 1u) / u * u;
    off = at - now;
    if (off >= n)
        return;                                         /* (not in this block: a later one) */
    for (i = 0; i < NTRK; i++) {
        track_t *t = &trk[i];
        uint32_t per, cur;
        if (!pd_rq[i])
            continue;
        pd_rq[i] = 0;
        if (t->seq_pos >= 0x7FFFFFFFu)
            continue;
        per = div_samples((uint32_t)t->p[P_SDIV]);
        cur = step_samples(t, per, t->seq_idx);
        t->jump_to = 1;                                 /* (seq_tick: step 1 next, no anchor for it) */
        t->ext = 0;
        t->seq_pos = cur > off ? cur - off : 0u;        /* (its step ends at off: seq_tick adds n) */
        seq_org[i] = at / s16;                          /* (the anchor's origin there: the steps after it follow) */
        seq_oph[i] = (uint16_t)(at % s16);
    }
}
static __attribute__((noinline)) void pads_block(uint32_t n)
{
    uint32_t want = pd_want, i, b = pd_beat(), q = PD_Q(), u = q == 2u ? 4u * div_of(b, 2) : q ? div_of(b, 2) : 0u, rq = 0;
    for (i = 0; i < NTRK; i++)
        rq |= (uint32_t)(pd_rq[i] != 0u) << i;
    if (song.playing) {                                 /* (the transport owns the tracks: seq_start set them) */
        pd_run = 0;
        pd_clk = 0;
        if (rq)
            pd_reset_run(n);
        else
            pads_fp = 0;
        return;
    }
    for (i = 0; i < NTRK; i++) {
        track_t *t = &trk[i];
        uint32_t bit = 1u << i;
        if ((rq >> i) & 1u) {                           /* RESET stopped: the next start from step 1 */
            pd_rq[i] = 0;
            pd_pos[i] = 0;
            if (pd_run & bit) {
                pd_stop(t);
                pd_run &= (uint8_t)~bit;
            }
        } else if ((pd_run & bit) && !(want & bit)) {   /* let go */
            pd_pos[i] = (uint8_t)(t->seq_idx % NSTEP + 1u);
            pd_stop(t);
            pd_run &= (uint8_t)~bit;
        }
    }
    if (!pd_run)
        pd_clk = 0;                                     /* (the first pad starts the pads' clock: at once) */
    for (i = 0; i < NTRK; i++) {
        track_t *t = &trk[i];
        uint32_t bit = 1u << i, len = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP), prev, off;
        if (!(want & bit) || (pd_run & bit) || i >= trk_live)
            continue;
        off = u ? (u - pd_clk % u) % u : 0u;
        if (off >= n)
            continue;                                   /* (its grid point in a later block) */
        prev = pd_k[1] && pd_pos[i] ? (pd_pos[i] - 1u) % len : len - 1u;   /* (RESUME: the step after the one let go on) */
        pd_stop(t);
        t->seq_idx = (uint16_t)prev;
        t->ext = 0;
        t->loops = 0;
        t->seq_pos = step_samples(t, div_of(b, (uint32_t)t->p[P_SDIV]), prev);
        t->seq_pos = t->seq_pos > off ? t->seq_pos - off : 0u;   /* (its first step at off: pd_tick adds n) */
        pd_run |= (uint8_t)bit;
    }
    for (i = 0; i < NTRK; i++)
        if ((pd_run >> i) & 1u) {
            pd_tick(&trk[i], n, div_of(b, (uint32_t)trk[i].p[P_SDIV]));
            if (song.g[G_CLOCK])                        /* (an external clock stopped: seq_tick's gates get 0) */
                seq_due(&trk[i], n);
        }
    pd_clk += n;
    if (!pd_run && !want)
        pads_fp = 0;
}
