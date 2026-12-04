/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (v1.1b7, as JIANT FM V10.8.44 / V10.8.74) FX > GATE: the reverb's and the delay's GATE (fx.c fx_gt). 0: the buses as
 * they were, bit for bit (the same samples as v1.1b6's, which had no gate: GOLD); on, a return open while its own input
 * sounds and GATE / 64 of a beat after, then shut: 40 dB down 30 ms later, no click; open, the return bit for bit the
 * ungated one. And the project: an old one (no 'G' 'T') loads with both at 0, a new one keeps them. */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"
#include <math.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#define NB 2400u                                        /* blocks a run: ~1.7 s */
static int32_t (*out)[NB * CTL];                         /* (shared: each run a process of its own, from power-on) */
static uint32_t rnd = 12345u;
static void run(int bus, int gate, int cont, int32_t *o)
{
    uint32_t b, i;
    pid_t pid = fork();
    if (pid) { int st; waitpid(pid, &st, 0); return; }
    host_tracks_init();
    song.g[G_BPM] = 120;
    song.g[G_RTYPE] = 0; song.g[G_RSIZE] = 110; song.g[G_RWIDE] = 40;
    song.g[G_DFDBK] = 90; song.g[G_DMIX] = 127; song.g[G_DTIME] = 2; song.g[G_WIDTH] = 30;
#ifndef GATE_GOLD                                       /* (v1.1b6's build: no fx_gt) */
    fx_gt[0] = fx_gt[1] = 0; fx_gt[bus] = (int16_t)gate;
#endif
    (void)gate;
    rnd = 12345u;
    for (b = 0; b < NB; b++) {
        for (i = 0; i < CTL; i++) {
            int32_t x = 0;
            rnd = rnd * 1664525u + 1013904223u;
            if (cont || b < 60u) x = (int32_t)(rnd >> 18) - 8192;   /* a burst of noise: 43 ms (or for ever) */
            fxq_c[i] = 0; fxq_d[i] = bus ? x : 0; fxq_r[i] = bus ? 0 : x;
        }
        memset(fx_sl, 0, sizeof fx_sl);
        fx_run(CTL);
        for (i = 0; i < CTL; i++) o[b * CTL + i] = fx_wet[i] + fx_sl[i] - 3 * fx_sl[i];   /* (v1.3b4: fx_sr gone, the right side -fx_sl) */
    }
    _exit(0);
}
static double rms(const int32_t *a, uint32_t from, uint32_t to) { double e = 0; for (uint32_t i = from; i < to; i++) e += (double)a[i] * a[i]; return sqrt(e / (to - from) + 1e-9); }
static uint32_t gt_hash(const int32_t *a, uint32_t n) { uint32_t h = 2166136261u; for (uint32_t i = 0; i < n; i++) h = (h ^ (uint32_t)a[i]) * 16777619u; return h; }
/* v1.1b6's output of run(bus, -, cont) (bus REVERB / DELAY, cont 0 / 1): GATE_GOLD=1 prints them */
static const uint32_t GOLD[4] = {0xab6c3feau, 0x7b62ffa5u, 0x87dfd0cbu, 0x117f5886u};   /* (v1.3b4: the REVERB's two FM V10.8.81's ROOM; were 0xdeebe836 0x16b238a8; the DELAY's as before) */
int main(void)
{
    int fails = 0, bus;
    out = mmap(0, 4u * sizeof out[0], PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    for (bus = 0; bus < 2; bus++) {
        const char *nm = bus ? "DELAY" : "REVERB";
        uint32_t end = 60u * CTL, hold = 44100u / 2u * 32u / 64u, i;   /* GATE 32 at 120 BPM: half a beat, 250 ms */
        double h0, a0, h1, a1, st = 0, sh = 0;
        run(bus, 0, 1, out[0]);
        run(bus, 0, 0, out[2]);
        printf("%s: GATE 0 0x%08xu 0x%08xu (rms %.0f %.0f)\n", nm, gt_hash(out[2], NB * CTL), gt_hash(out[0], NB * CTL), rms(out[2], 0, NB * CTL), rms(out[0], 0, NB * CTL));
#ifdef GATE_GOLD
        continue;
#endif
        if (gt_hash(out[2], NB * CTL) != GOLD[bus * 2] || gt_hash(out[0], NB * CTL) != GOLD[bus * 2 + 1]) {
            printf("FAIL %s: GATE 0 is not v1.1b6's sound bit for bit\n", nm); fails++;
        }
        run(bus, 32, 1, out[1]);
        if (memcmp(out[0], out[1], sizeof out[0]) || rms(out[0], 0, NB * CTL) < 20) { printf("FAIL %s: the gate open is not the ungated return\n", nm); fails++; }
        run(bus, 32, 0, out[3]);
        h0 = rms(out[2], end + 2000u, end + hold - 1000u); a0 = rms(out[2], end + hold + 1323u, end + hold + 9000u);
        h1 = rms(out[3], end + 2000u, end + hold - 1000u); a1 = rms(out[3], end + hold + 1323u, end + hold + 9000u);
        printf("%s: ungated hold %.0f after %.0f (%.1f dB); gated hold %.0f after %.2f (%.1f dB)\n", nm, h0, a0,
               20 * log10(a0 / h0), h1, a1, 20 * log10(a1 / h1));
        if (h0 < 20 || a0 < h0 * 0.03) { printf("FAIL %s: no tail to gate\n", nm); fails++; }
        if (fabs(h1 - h0) > h0 * 0.02) { printf("FAIL %s: the held part is not the ungated one\n", nm); fails++; }
        if (a1 > h1 * 0.01) { printf("FAIL %s: 30 ms after the hold not 40 dB down\n", nm); fails++; }
        for (i = end + 2000u; i < end + hold - 1000u; i++) { double d = fabs((double)out[3][i] - out[3][i - 1]); if (d > sh) sh = d; }
        for (i = end + hold - 1000u; i < end + hold + 4000u; i++) { double d = fabs((double)out[3][i] - out[3][i - 1]); if (d > st) st = d; }
        printf("%s: the largest step while held %.0f, at the close %.0f\n", nm, sh, st);
        if (st > sh * 1.25 + 8) { printf("FAIL %s: a click at the close\n", nm); fails++; }
    }
#ifndef GATE_GOLD
    {   /* the project: 'G' 'T' when either is on; an older one (none) loads both at 0 */
        static project_store_t st;
        int ok;
        ui_power_on();
        fx_gt[0] = 48; fx_gt[1] = 96;
        project_capture(&proj_scratch);
        ok = proj_pack(&st, &proj_scratch);
        fx_gt[0] = fx_gt[1] = 0;
        ok &= proj_import(&proj_scratch, &st, sizeof st) && !project_restore_runtime(&proj_scratch);
        if (!ok || fx_gt[0] != 48 || fx_gt[1] != 96) { printf("FAIL the project does not keep the GATEs\n"); fails++; }
        fx_gt[0] = fx_gt[1] = 0;
        project_capture(&proj_scratch);
        ok = proj_pack(&st, &proj_scratch);
        fx_gt[0] = 5; fx_gt[1] = 7;                     /* (a project without the block: both off on its load) */
        ok &= proj_import(&proj_scratch, &st, sizeof st) && !project_restore_runtime(&proj_scratch);
        if (!ok || fx_gt[0] || fx_gt[1]) { printf("FAIL a project without 'G' 'T' does not load the GATEs off\n"); fails++; }
        printf("gate fx: project %s\n", fails ? "-" : "ok");
    }
    {   /* the page: FX > GATE after REVERB 2, before CHORUS (REVERB's third); KNOB 1 REV, KNOB 2 DLY, 3 and 4 nothing;
         * drawn; OCT+ held on REVERB / DELAY: KNOB 4 the same GATE (its card GATE), OCT+ alone still the octave */
        int16_t *vp;
        const param_desc_t *d;
        int ok, oc;
        uint32_t pg;
        ui_power_on(); go_home(); frame(); press(B_FX); frame();
        turn(EN_SELECT, 10); frame();
        pg = ui.page;
        ok = str_eq(cur_page()->title, "GATE") && fx_mod_of(pg) == 1u && fx_mod_k(pg) == 2u && fx_mod_n(1u) == 3u &&
             str_eq(PAGES[pg - 1u].title, "REVERB 2") && str_eq(PAGES[pg + 1u].title, "CHORUS");
        d = page_desc(cur_page(), 0, &vp);
        ok &= d && str_eq(d->label, "REV") && vp == &fx_gt[0];
        d = page_desc(cur_page(), 1, &vp);
        ok &= d && str_eq(d->label, "DLY") && vp == &fx_gt[1];
        ok &= !page_desc(cur_page(), 2, &vp) && !page_desc(cur_page(), 3, &vp);
        turn(EN_K1, 20); frame(); turn(EN_K2, 200); frame(); turn(EN_K3, 5); frame(); turn(EN_K4, 5); frame();
        ok &= fx_gt[0] == 20 && fx_gt[1] == 127;
        turn(EN_K1, -40); frame();
        ok &= fx_gt[0] == 0;
        printf("gate fx: the page GATE, REV DLY: %s\n", ok ? "ok" : "FAIL");
        fails += !ok;
        turn(EN_SELECT, -1); frame(); turn(EN_SELECT, -1); frame();   /* REVERB */
        ok = str_eq(cur_page()->title, "REVERB");
        oc = song.octave;
        btn_down(B_OCTUP); frame();
        d = page_desc(cur_page(), 3, &vp);
        ok &= d && str_eq(d->label, "GATE") && vp == &fx_gt[0];
        turn(EN_K4, 9); frame();
        btn_up(B_OCTUP); frame();
        ok &= fx_gt[0] == 9 && song.octave == oc && str_eq(page_desc(cur_page(), 3, &vp)->label, "PRE");
        press(B_OCTUP); frame();
        ok &= song.octave == oc + 1 && fx_gt[0] == 9;
        song.octave = (int8_t)oc;
        printf("gate fx: OCT+ held + KNOB 4 on REVERB the GATE, OCT+ alone the octave: %s\n", ok ? "ok" : "FAIL");
        fails += !ok;
        fx_gt[0] = fx_gt[1] = 0;
    }
#endif
    printf(fails ? "gate fx test FAILED\n" : "gate fx test passed\n");
    return fails ? 1 : 0;
}
