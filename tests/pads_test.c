/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* GLO > PADS (stage 1: PLAY, MUTE, RESET; ui_pads.c, seq_pads.c): the keys as pads, one a track. Stopped, a held pad
 * plays its track at the tempo and its release leaves no note hanging; RESTART / RESUME; QUANT on the pads' clock; two
 * pads at once; playing, the pads unmute; MUTE held and latched; RESET to step 1; leaving the page puts everything
 * back (the FX layer's mutes off, no track's MUTE touched); nothing runs in the audio while the page is unused.
 * Built and run by CI (voice-user-check.yml) */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"

static int32_t po[2 * CTL];
static void blocks(uint32_t n) { while (n--) mix_block(po, CTL); }
static uint32_t trk_gates(uint32_t p)                  /* track p's voices with their key down */
{
    uint32_t i, n = 0;
    for (i = 0; i < NVOICE; i++)
        n += trk[p].v[i].gate != 0;
    return n;
}
static void pad_down(uint32_t p) { key_down(white(p)); frame(); }
static void pad_up(uint32_t p) { key_up(white(p)); frame(); }
static void pad_tap(uint32_t p) { pad_down(p); pad_up(p); }
static void blk_down(uint32_t b) { key_down(black(b)); frame(); }
static void blk_up(uint32_t b) { key_up(black(b)); frame(); }
static void knob_to(uint32_t k, int32_t v)             /* KNOB k+1 to its value v (from the lowest: a step a turn) */
{
    int32_t i;
    for (i = 0; i < 4; i++) turn(EN_K1 + k, -1);
    for (i = 0; i < v; i++) turn(EN_K1 + k, 1);
    frame();                                            /* (what the page's keys do with it: the next pass) */
}
/* QUANT's knob from OFF: 0 OFF, 1 1/16, 2 1/4 */
static void quant(int32_t q) { knob_to(2, q); }
static uint32_t step_len(void) { return div_of(pd_beat(), (uint32_t)trk[0].p[P_SDIV]); }

int main(void)
{
    int bad = 0, ok;
    uint32_t i, j, n, at;
    ui_power_on();
    song.master_q12 = 4096;
    song.g[G_BPM] = 120;
    for (i = 0; i < NTRK; i++) {                       /* every step a note, every track alike */
        track_defaults_steps(&trk[i]);
        trk[i].p[P_SLEN] = 16;
        for (j = 0; j < 16u; j++) trk[i].step[j] = (step_t){{(uint8_t)(48 + j), 0, 0, 0}, 1, ST_NOTE, 0, 96, 0, 0};
    }

    ok = pads_fp == 0;
    blocks(40);
    ok &= pads_fp == 0 && gates() == 0;
    go_title("PADS"); frame();
    ok &= cur_page()->graph == GR_LIVE && pads_on() && pads_fp == 0 && pd_k[0] == PM_PLAY && pd_k[1] == 0 && PD_Q() == 1u && !pd_k[3];
    blocks(40);
    ok &= pads_fp == 0 && gates() == 0 && !song.playing;
    bad += check("PADS: the page, its defaults (PLAY RESTART 1/16 LATCH OFF), nothing in the audio until a pad", ok);

    /* stopped PLAY: a held pad plays its track at the tempo, from step 1; let go, nothing hangs */
    quant(0);
    pad_down(0);
    ok = pads_fp != 0 && pd_want == 1u;
    blocks(1);
    ok &= pd_run == 1u && trk[0].seq_idx == 0 && !song.playing;
    n = step_len();
    at = trk[0].seq_idx;
    for (i = j = 0; i < 8u * n / CTL + 1u; i++) {      /* 8 steps' samples: 8 steps on */
        blocks(1);
        if (trk[0].seq_idx != at) { at = trk[0].seq_idx; j++; }
        if (!(i & 15u)) frame();
    }
    ok &= j == 8u && trk[0].seq_idx == 8u && trk_gates(0) > 0 && !trk_gates(1) && !trk_gates(2) && !trk_gates(3);
    ok &= (pads_leds(0) >> white(0)) & 1u;
    bad += check("PADS: stopped, a held pad plays its track from step 1 at the tempo (8 steps in 8 steps' time), it only", ok);
    pad_up(0);
    blocks(2);
    ok = pd_run == 0 && pd_pos[0] == 9u && pads_fp == 0;
    blocks(400);
    ok &= gates() == 0 && !song.playing;
    bad += check("PADS: let go, the track released at once (no note held), the audio's part idle again", ok);

    /* RESTART: step 1 again; RESUME: the step after the one let go on */
    pad_down(0); blocks(1);
    ok = trk[0].seq_idx == 0;
    for (i = 0; i < 3u * n / CTL + 1u; i++) blocks(1);
    at = trk[0].seq_idx;
    pad_up(0); blocks(1);
    ok &= at == 3u && pd_pos[0] == 4u;
    knob_to(1, 1);
    ok &= pd_k[1] == 1u;
    pad_down(0); blocks(1);
    ok &= trk[0].seq_idx == 4u;
    pad_up(0); blocks(1);
    pad_down(0); blocks(1);
    ok &= trk[0].seq_idx == 5u;
    pad_up(0); blocks(1);
    blk_down(0); pad_tap(0); blk_up(0); blocks(1);      /* black 1 + pad, stopped: the next RESUME from step 1 */
    ok &= pd_pos[0] == 0 && pd_rq[0] == 0;
    pad_down(0); blocks(1);
    ok &= trk[0].seq_idx == 0;
    pad_up(0); blocks(2);
    knob_to(1, 0);
    ok &= pd_k[1] == 0 && pads_fp == 0;
    bad += check("PADS: START RESTART from step 1 each press, RESUME from the step after the one let go on, RESET to step 1", ok);

    /* QUANT: a second pad starts on the pads' clock's grid (in phase with the first); OFF: at once */
    quant(1);
    pad_down(0); blocks(1);
    for (i = 0; i < n / CTL / 2u; i++) blocks(1);       /* half a step in */
    pad_down(1);
    blocks(1);
    ok = pd_run == 1u;                                  /* (not yet: the next 1/16) */
    for (i = 0; i < n / CTL + 1u && pd_run != 3u; i++) blocks(1);
    ok &= pd_run == 3u && trk[1].seq_idx == 0 && trk[0].seq_pos == trk[1].seq_pos;
    blocks(n / CTL * 2u);
    ok &= trk_gates(0) > 0 && trk_gates(1) > 0;
    bad += check("PADS: QUANT 1/16, a second pad starts on the grid, in phase with the first; two pads, two tracks", ok);
    pad_up(1); blocks(1);
    quant(0);
    for (i = 0; i < n / CTL / 2u; i++) blocks(1);
    pad_down(1); blocks(1);
    ok = pd_run == 3u && trk[0].seq_pos != trk[1].seq_pos;
    quant(2);
    pad_up(1); blocks(1);
    for (i = 0; i < n / CTL / 2u; i++) blocks(1);
    pad_down(1); blocks(1);
    ok &= pd_run == 1u;
    for (i = 0; i < 4u * n / CTL + 1u && pd_run != 3u; i++) blocks(1);
    ok &= pd_run == 3u && pd_clk % (4u * div_of(pd_beat(), 2)) < CTL;
    pad_up(0); pad_up(1); blocks(2);
    blocks(400);
    ok &= pd_run == 0 && gates() == 0 && pads_fp == 0;
    bad += check("PADS: QUANT OFF starts at once, 1/4 on the beat; both let go, nothing hangs", ok);
    quant(1);

    /* playing, PLAY: every live track silent but the pads held */
    transport_req = 1; ui_input(); blocks(1); frame();
    ok = song.playing && perf_solo == (0x40u | (~0xFu & 63u));
    blocks(200);
    ok &= gates() == 0;
    pad_down(1);
    ok &= perf_solo == (0x40u | (~0xFu & 63u) | 2u);
    blocks(200);
    ok &= trk_gates(1) > 0 && !trk_gates(0) && !trk_gates(2) && !trk_gates(3);
    ok &= (pads_leds(0) >> white(1)) & 1u && (pads_leds(1) >> white(0)) & 1u;
    pad_up(1);
    ok &= perf_solo == (0x40u | (~0xFu & 63u));
    ok &= pads_fp == 0;
    bad += check("PADS: playing, the live tracks silent but the one held (in time, nothing restarts)", ok);

    /* MUTE: held, then latched */
    knob_to(0, 1);
    ok = pd_k[0] == PM_MUTE && perf_solo == 0;
    pad_down(2);
    ok &= perf_solo == (0x40u | (~4u & 63u));
    pad_up(2);
    ok &= perf_solo == 0;
    knob_to(0, 2);
    blk_down(1); pad_down(3);                           /* black 2 + pad, whatever MODE (RESET here): MUTE while held */
    ok &= perf_solo == (0x40u | (~8u & 63u)) && !pd_rq[3];
    pad_up(3); blk_up(1);
    ok &= perf_solo == 0;
    knob_to(0, 1);
    knob_to(3, 1);
    ok &= pd_k[3] == 1u;
    pad_tap(2);
    ok &= pd_lat == 4u && perf_solo == (0x40u | (~4u & 63u));
    blocks(200);
    ok &= !trk_gates(2) && trk_gates(0) + trk_gates(1) + trk_gates(3) > 0;
    pad_tap(2);
    ok &= pd_lat == 0 && perf_solo == 0;
    for (i = 0; i < 4u; i++) ok &= !trk[i].p[P_MUTE];
    bad += check("PADS: MUTE held, black 2 + pad, LATCH (a press on, the next off); never a track's MUTE", ok);

    /* RESET (playing): the track to step 1, on the transport's grid */
    knob_to(3, 0);
    knob_to(0, 2);
    quant(0);
    for (i = 0; i < 5u * n / CTL; i++) blocks(1);
    ok = trk[0].seq_idx >= 3u;
    pad_tap(0);
    ok &= pads_fp != 0;
    blocks(1);
    ok &= trk[0].seq_idx == 0 && pd_rq[0] == 0;
    blocks(2);
    ok &= pads_fp == 0;
    quant(1);
    blocks(n / CTL / 2u + 1u);
    at = trk[2].seq_idx;
    pad_tap(2);
    for (i = 0; i < n / CTL + 1u && pd_rq[2]; i++) blocks(1);
    ok &= pd_rq[2] == 0 && trk[2].seq_idx == 0 && at != 0;
    ok &= trk[2].seq_pos == trk[1].seq_pos;              /* (on the transport's 1/16, as track 2 that was never reset) */
    blocks(2);
    ok &= pads_fp == 0;
    knob_to(0, 0);
    bad += check("PADS: RESET, playing, the track to step 1 (OFF at once, 1/16 on the grid)", ok);

    /* leaving the page: everything back */
    knob_to(0, 1); knob_to(3, 1);
    pad_tap(1);
    ok = perf_solo != 0 && pd_lat == 2u;
    go_title("MIXER"); frame();
    ok &= !pads_on() && perf_solo == 0 && pd_lat == 0 && pd_want == 0;
    for (i = 0; i < 4u; i++) ok &= !trk[i].p[P_MUTE];
    transport_req = 2; blocks(2); frame();             /* (stopped) */
    ok &= !song.playing;
    go_title("PADS"); frame();
    ok &= pd_lat == 0 && perf_solo == 0 && pd_k[0] == PM_MUTE && pd_k[3] == 1u;   /* (the knobs as left) */
    knob_to(3, 0);
    knob_to(0, 0);
    pad_down(0); blocks(4);
    ok &= pd_run == 1u;
    go_title("MIXER"); frame();
    blocks(2);
    ok &= pd_run == 0 && pads_fp == 0;
    blocks(400);
    ok &= gates() == 0 && perf_solo == 0;
    key_up(white(0)); frame();
    bad += check("PADS: leaving the page, the latches dropped, the mutes off, the tracks played let go", ok);

    printf("%s\n", bad ? "PADS: FAILED" : "PADS: all passed");
    return bad != 0;
}
