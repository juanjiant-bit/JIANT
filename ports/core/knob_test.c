/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* KNOB 1..4 from an absolute control (ports/core/build.sh test): jiant_knob_absolute, as the MPC Sample's fader and
 * K1..K3 drive it, through the whole core (the firmware's internals at hand: it includes jiant_core.c). On pages whose
 * KNOB 4 has different ranges (0..127, a 7-name list, -128..127, -12..12, 0..100, HOME's): the fader from bottom to
 * top and back reaches the parameter's minimum and maximum and tracks it proportionally at every position, slow or
 * fast (no KNOB ACCEL), several moves between two renders land where the last one says; pickup: a parameter the
 * fader has not driven (another page, a value changed elsewhere) does not jump, it follows once the fader passes it. */
#include "jiant_core.c"
#include <stdio.h>
#include <string.h>

static int fails;
#define CHECK(c, ...) do { if (c) printf("  ok    " __VA_ARGS__); else { printf("  FAIL  " __VA_ARGS__); fails++; } \
                           printf("\n"); } while (0)

static float bl[128], br[128];
static void ren(void) { jiant_render(bl, br, 128); }   /* (~3 ms: the main loop reads the knobs) */

static int page_of(const char *title)
{
    uint32_t i;
    for (i = 0; i < sizeof PAGES / sizeof PAGES[0]; i++)
        if (PAGES[i].title && !strcmp(PAGES[i].title, title))
            return (int)i;
    return -1;
}
static void go(int page)                                /* (the page as SELECT shows it) */
{
    ui.home = page < 0;
    if (page >= 0)
        ui.page = (uint8_t)page;
    ui.force = 1;
    ren();
}
/* KNOB 4's parameter: its descriptor and value */
static const param_desc_t *k4(int16_t **vp)
{
    *vp = 0;
    return ui.home ? home_param(3, vp) : page_desc(cur_page(), 3, vp);
}
static int32_t want(uint32_t pos, const param_desc_t *d)   /* the value at pos of 127 (a linear parameter) */
{
    return d->min + (int32_t)(((uint32_t)(d->max - d->min) * pos * 2u + 127u) / 254u);
}
static void fader(uint32_t pos) { jiant_knob_absolute(3, pos, 127, 0); ren(); }

/* the fader swept up from the bottom and down again on a page: min .. max, proportional, pickup on the way up */
static void sweep(const char *name, int page)
{
    int16_t *vp;
    const param_desc_t *d;
    int32_t v0, off = 0, jumped = 0, low = 0, top, bottom;
    uint32_t p, picked = 0;
    go(page);
    d = k4(&vp);
    if (!d || !vp) {
        CHECK(0, "%s: KNOB 4 a parameter", name);
        return;
    }
    v0 = *vp;
    jiant_knob_absolute(3, 0, 127, 1);                  /* (where the fader is: at the bottom) */
    for (p = 1; p <= 127u; p++) {
        fader(p);
        if (!picked && want(p, d) >= v0)
            picked = p;                                 /* (it passed the value: from here it follows) */
        if (!picked && *vp != v0)
            jumped++;
        if (picked && *vp != want(p, d))
            off++;
    }
    top = *vp;
    for (p = 127u; p-- > 0u;) {
        fader(p);
        if (*vp != want(p, d))
            off++;
        if (*vp < d->min || *vp > d->max)
            low++;
    }
    bottom = *vp;
    CHECK(!jumped && picked, "%s (KNOB 4 %s %d..%d, at %d): no jump until the fader passes it (at %u of 127)", name,
          d->label, d->min, d->max, v0, picked);
    CHECK(top == d->max && bottom == d->min && !off && !low,
          "%s: top %d (max %d), bottom %d (min %d), every position proportional (%d off)", name, top, d->max, bottom,
          d->min, off);
    fader(127);                                         /* fast: a whole sweep in one move, and back halfway */
    top = *vp;
    fader(0);
    bottom = *vp;
    fader(64);
    CHECK(top == d->max && bottom == d->min && *vp == want(64, d),
          "%s: fast, bottom to top in one move: %d, back %d, to the middle %d (%d): no acceleration", name, top,
          bottom, *vp, want(64, d));
    jiant_knob_absolute(3, 70, 127, 0);                 /* several moves before the core runs: the last one counts */
    jiant_knob_absolute(3, 90, 127, 0);
    jiant_knob_absolute(3, 80, 127, 0);
    ren();
    CHECK(*vp == want(80, d), "%s: three moves in one block land at the last (%d, %d)", name, *vp, want(80, d));
}

int main(void)
{
    int16_t *va, *vb;
    const param_desc_t *da, *db;
    int env = page_of("ENV"), dly3 = page_of("DLY 3"), mod = page_of("MOD"), eq = page_of("EQ"),
        master = page_of("MASTER"), i;
    uint32_t p;
    int32_t a0, b0, moved = 0;
    printf("knob_test: KNOB 1..4 from absolute controls (jiant_knob_absolute)\n");
    jiant_boot(7u, 1);
    for (i = 0; i < 100; i++)
        ren();
    CHECK(env >= 0 && dly3 >= 0 && mod >= 0 && eq >= 0 && master >= 0, "the pages are there");
    if (fails)
        return 1;

    sweep("ENV", env);                                  /* REL 0..127 */
    sweep("DLY 3", dly3);                               /* a list of 7 */
    sweep("MOD", mod);                                  /* AMT -128..127 */
    sweep("EQ", eq);                                    /* HIGH -12..12 */
    sweep("MASTER", master);                            /* 0..100 */
    sweep("HOME", -1);                                  /* the engine's fourth */

    /* pickup across a page change: the fader at the top drove ENV's REL; on EQ its HIGH in the middle stays until
     * the fader comes down past it, and ENV's REL is not touched there */
    go(env);
    da = k4(&va);
    jiant_knob_absolute(3, 0, 127, 1);
    fader(127);                                         /* (one move over REL's 80: picked up, to the top) */
    a0 = *va;
    go(eq);
    db = k4(&vb);
    *vb = 0;                                            /* (HIGH flat: the middle of -12..12) */
    b0 = *vb;
    for (p = 126u; p >= 70u; p--) {
        fader(p);
        moved += *vb != b0;
    }
    CHECK(!moved && *va == a0 && a0 == da->max, "another page: EQ's HIGH stays at %d while the fader comes down to 70 "
          "(no jump), ENV's REL kept at %d", b0, *va);
    for (; p >= 40u; p--)
        fader(p);
    CHECK(*vb == want(40, db), "past it, HIGH follows the fader: %d at 40 (%d)", *vb, want(40, db));
    *vb = 10;                                           /* changed elsewhere (the editor, a sound): no jump */
    fader(41);
    fader(42);
    CHECK(*vb == 10, "a value changed elsewhere: the fader picks it up again, no jump (%d)", *vb);
    for (p = 43u; p <= 127u; p++)
        fader(p);
    CHECK(*vb == db->max, "and follows once it passes it: %d at the top", *vb);

    /* a knob that is no parameter here (the menu): the moves as detents, one a position, unaccelerated */
    ui.menu = 1;
    jiant_knob_absolute(3, 117, 127, 0);
    i = web_enc_steps[panel.enc[JIANT_E_K4] % 7u] * panel.dir[JIANT_E_K4];
    CHECK(i == -10 && ui.enc_t[JIANT_E_K4] == 0, "no parameter (the menu): -10 positions, -10 detents (%d), no KNOB ACCEL", i);
    web_enc_steps[panel.enc[JIANT_E_K4] % 7u] = 0;
    ui.menu = 0;

    printf(fails ? "knob_test: %d FAILED\n" : "knob_test: all ok\n", fails);
    return fails != 0;
}
