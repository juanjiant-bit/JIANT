/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (v14j) HOME > EYES (ui_lzhome.c graph_eyes), in VIS's place: in HOME's chain after TRACKS; while the song plays its three pictures (the globe, WAVE's squares, WAVE's orbit) each in turn, a new one on a
 * bar's first step every 2 bars, all three seen; stopped, the clock's. Its frame's cost: tests/vis_cost_test.py */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"

int main(void)
{
    int bad = 0, ok;
    uint32_t k, n = 0, seen = 0, last = 9, onbar = 1;
    ui_power_on();
    ok = nav_put(SEC_HOME, "EYES") && ui.home && ui.hlv == 4u && str_eq(nav_page_name(), "EYES");
    bad += check("HOME > EYES: in HOME's chain (VIS's place), its own screen", ok);
    nav_put(SEC_HOME, "EYES");
    transport_req = 1; ui_input(); frame();
    for (k = 0; k < 4000u && n < 3u; k++) {
        int32_t o[CTL * 2];
        uint32_t s2, i;
        for (i = 0; i < 16u; i++) mix_block(o, CTL);
        frame();
        s2 = (uint32_t)(ey_bar >> 1) % 3u;
        if (s2 != last) {
            onbar &= clk_step < 2u;                     /* (the bar's first step, or the next: a frame's time) */
            if (!(seen >> s2 & 1u)) n++;
            seen |= 1u << s2;
            printf("  EYES: picture %u from bar %u (step %u)\n", s2, ey_bar, clk_step);
        }
        last = s2;
    }
    bad += check("EYES: its three pictures (globe, squares, orbit) each reached while the song plays", n == 3u);
    bad += check("EYES: a new picture on a bar's first step, every 2 bars", onbar);
    printf("eyes: %s\n", bad ? "FAILED" : "all ok");
    return bad != 0;
}
