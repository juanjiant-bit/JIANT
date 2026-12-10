/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* Pads with velocity (ports/core/build.sh test): jiant_key_velocity, as the MPC Sample's pads drive it, through the
 * whole core (the firmware's internals at hand: it includes jiant_core.c). The pad curves of MENU > CONTROL > VELOCITY
 * (OFF SOFT NORMAL HARD) and VEL MIN's floor; a soft and a hard hit on every engine reaching the note as played
 * (seq.c vs.raw) and as a level; OFF every hit 100; the setting set from the port saved in the flash's settings. */
#include "jiant_core.c"
#include <stdio.h>
#include <string.h>

static int fails;
#define CHECK(c, ...) do { if (c) printf("  ok    " __VA_ARGS__); else { printf("  FAIL  " __VA_ARGS__); fails++; } \
                           printf("\n"); } while (0)

static float bl[128], br[128];
static double ren(uint32_t blocks)                      /* blocks of 128 frames: their rms */
{
    double e = 0;
    uint32_t b, i;
    for (b = 0; b < blocks; b++) {
        jiant_render(bl, br, 128);
        for (i = 0; i < 128; i++)
            e += (double)bl[i] * bl[i] + (double)br[i] * br[i];
    }
    return sqrt(e / (blocks * 256.0));
}
/* key k struck at raw (the pad), held 0.3 s: the velocity the note took (vs.raw) and the level */
static double hit(uint32_t k, uint32_t raw, uint32_t *played)
{
    double r;
    jiant_key_velocity(k, raw);
    jiant_keys(1u << k);
    r = ren(104);
    *played = vs.raw;
    jiant_keys(0);
    ren(600);                                           /* (~1.7 s: the release, the reverb's tail) */
    return r;
}

int main(void)
{
    uint32_t c, r, ok, e, n = 0, played_s, played_h;
    if (jiant_boot(1, 1)) {
        printf("FAIL boot\n");
        return 1;
    }
    printf("pads with velocity (jiant_key_velocity, MENU > CONTROL > VELOCITY as pad curves)\n");
    CHECK(jiant_velocity_curve() == 2u && jiant_velocity_floor() == 20u, "the default: NORMAL, VEL MIN 20 (the FM-1's)");

    /* the curves' shape (floor 1: the curve alone) */
    for (c = 1, ok = 1; c < 4u; c++)
        for (r = 1; r < 127u; r++)
            ok &= jiant_pad_curve(c, 1, r + 1u) >= jiant_pad_curve(c, 1, r) && jiant_pad_curve(c, 1, r) >= 1u;
    CHECK(ok, "SOFT NORMAL HARD: rising with the strike, never 0");
    CHECK(jiant_pad_curve(1, 1, 127) == 127u && jiant_pad_curve(2, 1, 127) == 127u && jiant_pad_curve(3, 1, 127) == 127u,
          "the hardest hit is 127 on each");
    for (r = 1, ok = 1; r <= 127u; r++)
        ok &= jiant_pad_curve(0, 20, r) == 100u;
    CHECK(ok, "OFF: every hit 100 (the FM-1's keys with VELOCITY OFF)");
    for (r = 2, ok = 1; r < 127u; r++)
        ok &= jiant_pad_curve(1, 1, r) >= jiant_pad_curve(2, 1, r) && jiant_pad_curve(2, 1, r) >= jiant_pad_curve(3, 1, r);
    CHECK(ok, "at every strike SOFT >= NORMAL >= HARD");
    printf("        raw:     3   12   24   40   64   96  127\n");
    for (c = 1; c < 4u; c++) {
        static const uint8_t R[7] = {3, 12, 24, 40, 64, 96, 127};
        printf("        %-6s", c == 1u ? "SOFT" : c == 2u ? "NORMAL" : "HARD");
        for (r = 0; r < 7u; r++)
            printf(" %4u", jiant_pad_curve(c, 20, R[r]));
        printf("   (VEL MIN 20)\n");
    }
    CHECK(jiant_pad_curve(2, 20, 40) >= 80u && jiant_pad_curve(2, 20, 64) >= 95u,
          "NORMAL: a light-medium hit (raw 40: %u, 64: %u) reaches high values", jiant_pad_curve(2, 20, 40),
          jiant_pad_curve(2, 20, 64));
    CHECK(jiant_pad_curve(2, 20, 3) <= 45u && jiant_pad_curve(2, 1, 3) <= 25u,
          "NORMAL: the softest hit (raw 3) clearly low (%u; %u with VEL MIN 1)", jiant_pad_curve(2, 20, 3),
          jiant_pad_curve(2, 1, 3));
    CHECK(jiant_pad_curve(1, 20, 24) >= 80u && jiant_pad_curve(3, 20, 24) <= 60u,
          "SOFT: light hits loud (raw 24: %u); HARD: they stay low (%u)", jiant_pad_curve(1, 20, 24),
          jiant_pad_curve(3, 20, 24));
    CHECK(jiant_pad_curve(2, 80, 1) >= 80u && jiant_pad_curve(2, 80, 1) <= 85u && jiant_pad_curve(2, 80, 127) == 127u,
          "VEL MIN's floor: 80 (the softest hit %u) .. 127", jiant_pad_curve(2, 80, 1));

    /* a soft and a hard hit on every engine (track 1, the others muted): the note takes the pad's velocity */
    for (e = 1; e < NTRK; e++)
        trk[e].p[P_MUTE] = 1;
    song.sel = 0;
    ren(40);
    {
        uint32_t want_s = jiant_pad_curve(2, 20, 12), all = 1, louder = 1;
        for (e = 0; e < NENGINES; e++) {
            double ls, lh;
            if (!eng_ok(e) || e == ENGI_INPUT || e == ENGI_SAMPLE || e == ENGI_GRAIN_HP)   /* (the input; empty slots) */
                continue;
            set_engine(e);
            trk[0].p[P_TVEL] = 127;                         /* (EDIT > VEL 100 %: the velocity as played) */
            ren(40);
            ls = hit(12, 12, &played_s);
            lh = hit(12, 127, &played_h);
            printf("        %-8s soft %3u  hard %3u   level %.4f .. %.4f (x%.2f)\n", trk_engp(&trk[0])->name, played_s,
                   played_h, ls, lh, ls > 0 ? lh / ls : 0.0);
            all &= played_s == want_s && played_h == 127u;
            louder &= lh > ls * 1.1;
            n++;
        }
        CHECK(n >= 10u && all, "%u engines: a soft pad hit (raw 12) plays at %u, a hard one at 127", n, want_s);
        CHECK(louder, "on each, the hard hit sounds louder than the soft one");
    }
    set_engine(ENGI_ANALOG);
    trk[0].p[P_TVEL] = 127;
    ren(40);
    jiant_velocity_curve_set(0);
    ren(4);
    hit(12, 12, &played_s);
    hit(12, 127, &played_h);
    CHECK(played_s == 100u && played_h == 100u, "VELOCITY OFF: both hits 100");

    {   /* the setting from the port: into the flash's settings (the card's flash.img: settings_persist.c) */
        persist_t p;
        uint32_t w = jiant_flash_writes();
        jiant_velocity_curve_set(3);
        ren(400);
        memset(&p, 0, sizeof p);
        CHECK(jiant_velocity_curve() == 3u && !strncmp(ui.msg, "VELOCITY HARD", 13), "set to HARD, said on the screen");
        CHECK(jiant_flash_writes() > w && st_load(OBJ_SETTINGS, &p, sizeof p) > 0 &&
              ((p.favorites.factory[15][13] ^ 0x0Au) & 3u) == 3u, "saved in the flash's settings");
        jiant_velocity_curve_set(1);
        ren(400);
        CHECK(st_load(OBJ_SETTINGS, &p, sizeof p) > 0 && ((p.favorites.factory[15][13] ^ 0x0Au) & 3u) == 1u &&
              jiant_velocity_floor() == 20u, "SOFT then, VEL MIN kept");
    }
    printf(fails ? "vel_test: %d FAILED\n" : "vel_test: all passed\n", fails);
    return fails != 0;
}
