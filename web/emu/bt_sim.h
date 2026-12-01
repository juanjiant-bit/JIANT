/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (SWARM as a formula input) the emulator's simulated swarm: what bt.c fl_bt_step writes on the device (fvm_lib.c fl_bt),
 * made from a seed and the time alone (the same seed, the same swarm: tests/funclib_test.c). Three devices drifting
 * near and far, each at its own period (4 .. 12 s, a triangle), the third coming and going (gone one 7 s in five);
 * hand >= 0: the first device held at that closeness (0..32767, the editor's slider: the hand over the antenna) */
static void bt_sim(uint32_t seed, uint32_t ms, int32_t hand)
{
    uint32_t i, n = 0, nr = 0;
    for (i = 0; i < FL_BTN; i++) {
        uint32_t h = fvm_hash(seed * 0x9E3779B1u + i * 0x85EBCA77u + 1u), per = 4000u + h % 8000u,
                 ph = (uint32_t)(((uint64_t)((ms + (h >> 12)) % per) << 16) / per), px;
        int on = i < 2u || (i == 2u && (ms / 7000u + (h >> 20)) % 5u != 0u);
        px = ph < 32768u ? ph : 65535u - ph;           /* (0 .. 32767: far, near, far) */
        if (i == 0u && hand >= 0)
            px = (uint32_t)(hand > 32767 ? 32767 : hand);
        fl_bt.id[i] = on ? h | 1u : 0u;
        fl_bt.px[i] = (uint16_t)(on ? px : 0u);
        n += (uint32_t)on;
        nr = on && px > nr ? px : nr;
    }
    fl_bt.near = (uint16_t)nr;
    fl_bt.n = (uint8_t)n;
}
