/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* GLO > PADS (stage 1: PLAY, MUTE, RESET; the owner: "Me cierra, arrancá con PLAY, MUTE y RESET"), the page. The keys
 * become pads, one a track, MPC-style: the patterns played with the fingers, with or without the transport running.
 * Only on this page (pads_on: shown, no menu, dialog or NAME); a layer's button held takes the keys as ever (kb_layer).
 *   White keys 1-6 (F3 .. D4): tracks 1-6, as KNOB 1 MODE says. White 9-14 (stage 2's ALT), 7-8, 15-16: nothing yet
 *   (silent, dark: nothing will change under the fingers when ALT comes).
 *   Black keys held over a white 1-6, whatever MODE: 1 (F#3) RESET, 2 (G#3) MUTE while the white key is held (never
 *   latched), 3 4 (A#3 C#4: SOUND, SAVE, stage 2) nothing yet.
 *   KNOB 1 MODE PLAY / MUTE / RESET, 2 START RESTART / RESUME, 3 QUANT OFF / 1/16 / 1/4, 4 LATCH OFF / ON (a press turns
 *   PLAY or MUTE on, the next off; RESET as ever). Global, in RAM (seq_pads.c pd_k): never in a project, the defaults at
 *   power-on (PLAY RESTART 1/16 OFF); MODE or LATCH turned drops what is latched.
 *   PLAY stopped: the pad's track plays (seq_pads.c). PLAY playing: every live track is under the pads, silent but those
 *   held (or latched): a held pad unmutes its track, in time with the song (nothing restarts). MUTE: the pad's track
 *   silent while held. RESET: the pad's track to step 1 (quantized; seq_pads.c).
 * The mutes are the FX layer's (perform.c: perf_solo, the signal faded in ~3 ms, no new notes): never a track's MUTE
 * (P_MUTE), never saved, never recorded; a track muted (MIXER, the GLO layer, the song) stays muted under the pads.
 * Leaving the page (another page, the menu, a dialog): the pads let go, the latches dropped, the tracks they played
 * released, the mutes as they were (nothing of theirs was touched). Stopping the transport: the pads held play on
 * their own; starting it: the transport has the tracks, the held pads unmute.
 * LEDs (pads_leds): a white 1-6 lit while its track sounds through the pads, glowing while it is silent and a press would
 * sound it, dark while muted (MUTE, the track's own MUTE) or asleep (TRACKS 4); black 1 2 lit while held, else glowing;
 * the rest dark. Included by ui_layer.c (after the pages' drawing helpers). */
#define PD_RO __attribute__((section(".rodata.n.pads")))   /* (the UI's tables past the sound's, tools/build.py) */
static uint8_t pd_hp PD_BSS, pd_hm PD_BSS, pd_lat PD_BSS, pd_was PD_BSS;          /* the pads held to play, to mute; latched; on the page last frame */
static uint8_t pd_mute PD_BSS;                          /* the tracks the pads mute now (MUTE, black 2) */
static uint32_t pd_sig PD_BSS;                          /* pads_sig drawn */
static const uint8_t PD_NV[4] PD_RO = {3, 2, 3, 2};           /* each knob's values */
static uint32_t pd_val(uint32_t c) { return c == 2u ? PD_Q() : pd_k[c & 3u]; }
static uint32_t pd_live(void) { return (1u << (trk_live < NTRK ? trk_live : NTRK)) - 1u; }
static uint32_t pd_play(void) { return (pd_hp | (pd_k[0] == PM_PLAY ? pd_lat : 0u)) & pd_live(); }
/* each pass (ui_input.c, after the layer's keys): the presses and releases, then what the tracks get */
static __attribute__((noinline)) void pads_frame(uint32_t notes)
{
    uint32_t k, live = pd_live(), m, cur = fm1_in.notes & ~kb_layer, mode = pd_k[0];
    if (!pads_on()) {
        if (pd_was) {                                   /* left: everything as it was */
            pd_hp = pd_hm = pd_lat = pd_mute = pd_was = 0;
            pd_want = 0;
            memset((void *)pd_rq, 0, sizeof pd_rq);
        }
        return;
    }
    pd_was = 1;
    for (k = 0; k < 27u; k++) {
        uint32_t p = key_place(k), b = 1u << p;
        if (key_black(k) || p >= NTRK)
            continue;
        if ((notes >> k) & 1u) {
            if (black_held(0) || (mode == PM_RESET && !black_held(1) && !black_held(2) && !black_held(3))) {
                char n[3] = {'T', (char)('1' + p), 0};
                pd_rq[p] = 1;                           /* RESET (seq_pads.c, quantized) */
                ui_say(n, " TO STEP 1");
            } else if (black_held(1))
                pd_hm |= (uint8_t)b;                    /* MUTE while the pad is held */
            else if (black_held(2) || black_held(3))
                ;                                       /* (SOUND, SAVE: stage 2) */
            else if (pd_k[3])
                pd_lat ^= (uint8_t)b;                   /* LATCH: PLAY / MUTE on, the next press off */
            else if (mode == PM_PLAY)
                pd_hp |= (uint8_t)b;
            else
                pd_hm |= (uint8_t)b;
        } else if (!((cur >> k) & 1u)) {
            pd_hp &= (uint8_t)~b;
            pd_hm &= (uint8_t)~b;
        }
    }
    pd_want = (uint8_t)(song.playing ? 0u : pd_play());
    m = (pd_hm | (mode == PM_MUTE ? pd_lat : 0u)) & live;
    pd_mute = (uint8_t)m;                               /* (muted: dark; silent under PLAY: glowing, a press sounds it) */
    if (song.playing && mode == PM_PLAY)                /* under the pads: silent but the ones held */
        m |= live & ~pd_play();
    if (m) {                                            /* (perform.c: perf_solo's tracks sound, the others muted; the
                                                         * GLO layer's solo, layer_keys, kept) */
        uint32_t s = perf_solo;
        m |= s ? ~s & 63u : 0u;
        perf_solo = (uint8_t)(0x40u | (~m & 63u));
    }
    if ((k = pads_sig()) != pd_sig) {                   /* (the page drawn again when what it shows changed) */
        pd_sig = k;
        ui.force = 1;
    }
    if (pd_want || pd_rq[0] | pd_rq[1] | pd_rq[2] | pd_rq[3] | pd_rq[4] | pd_rq[5])
        pads_fp = pads_block;
}
/* KNOB 1..4 */
static __attribute__((noinline)) void pads_knob(uint32_t slot, int32_t steps)
{
    int32_t v = (int32_t)pd_val(slot) + (steps > 0 ? 1 : -1);
    v = clamp(v, 0, PD_NV[slot & 3u] - 1);
    if (slot == 2u)
        v ^= 1;
    if ((slot == 0u || slot == 3u) && (uint8_t)v != pd_k[slot])
        pd_lat = 0;                                     /* (another MODE, LATCH turned: nothing latched) */
    pd_k[slot & 3u] = (uint8_t)v;
    ui.force = 1;
}
static const char PD_LB[] PD_RO = "MODE\0" "START\0" "QUANT\0" "LATCH";
static const char PD_VN[] PD_RO = "PLAY\0" "MUTE\0" "RESET\0" "RESTART\0" "RESUME\0" "OFF\0" "1/16\0" "1/4\0" "OFF\0" "ON";
static const uint8_t PD_V0[4] PD_RO = {0, 3, 5, 8};
static __attribute__((noinline)) void pads_cards(void)
{
    uint32_t c;
    for (c = 0; c < 4u; c++) {
        uint32_t v = pd_val(c);
        hot_gauge_column(c, str_nth(PD_LB, c), str_nth(PD_VN, PD_V0[c] + v), (int32_t)(v * 1000u / (PD_NV[c] - 1u)));
    }
}
/* track i under the pads: 2 sounding, 1 silent (a press sounds it), 0 muted or asleep */
static uint32_t pd_state(uint32_t i)
{
    uint32_t b = 1u << i;
    if (!(pd_live() & b) || trk[i].p[P_MUTE] || (pd_mute & b))
        return 0;
    if (song.playing)
        return pd_k[0] == PM_PLAY && !(pd_play() & b) ? 1u : 2u;
    return (pd_play() | pd_run) & b ? 2u : 1u;
}
/* the key LEDs: glow 0 the lit ones, 1 the glowing ones (ui_input.c ui_leds) */
static __attribute__((noinline)) uint32_t pads_leds(int glow)
{
    uint32_t k, m = 0;
    for (k = 0; k < 27u; k++) {
        uint32_t p = key_place(k), on;
        if (key_black(k))
            on = p < 2u ? (uint32_t)(black_held(p) ? !glow : glow) : 0u;
        else
            on = p < NTRK ? (uint32_t)(pd_state(p) == (glow ? 1u : 2u)) : 0u;
        m |= on << k;
    }
    return m;
}
static const char PD_HINT[] PD_RO = "PADS PLAY THEIR TRACKS\0" "PADS UNMUTE THEIR TRACKS\0" "PADS MUTE THEIR TRACKS\0"
                              "PADS SEND TRACKS TO STEP 1\0" "TAP A PAD: ITS TRACK TO STEP 1\0" "HOLD A PAD: ITS TRACK MUTED";
/* the picture: the page's name large, what the pads do, the six tracks (lit sounding, dim silent, dark muted) */
static __attribute__((noinline)) void graph_pads(void)
{
    uint32_t i, mode = pd_k[0];
    /* (V10.8.86, the owner: "no entiendo qué hace el resto de las teclas, no se muestra en ningún lado") a black key
     * held: what a pad does now; the two black keys' line, dim, under the tracks */
    page_big("PADS", str_nth(PD_HINT, black_held(0) ? 4u : black_held(1) ? 5u : mode == PM_PLAY ? (uint32_t)song.playing
                                                                                               : mode + 1u));
    if (graph_h() >= 100u)
        cv_text(8, 84, &AF_S, "BLACK 1 + PAD: RESET   BLACK 2 + PAD: MUTE", T_DIM);
    for (i = 0; i < NTRK; i++) {
        char n[3] = {'T', (char)('1' + i), 0};
        uint32_t st = pd_state(i);
        cv_text(8 + 38 * (int32_t)i, 58, &AF_M, n, st == 2u ? TRK_COL[i] : st ? T_MID : T_LINE);
    }
}
static __attribute__((noinline)) uint32_t pads_sig(void)
{
    uint32_t i, h = (uint32_t)pd_k[0] | pd_k[1] << 2 | pd_k[2] << 3 | pd_k[3] << 5 | (uint32_t)song.playing << 6 |
                      (uint32_t)black_held(0) << 7 | (uint32_t)black_held(1) << 8;
    for (i = 0; i < NTRK; i++)
        h = h * 3u + pd_state(i);
    return h * 2654435761u;
}
