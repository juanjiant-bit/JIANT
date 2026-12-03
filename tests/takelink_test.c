/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 phixofor (fm1-lab) */
/* TAKELINK (fm1-lab #17; firmware/src/seq_takelink.c) on the real sequencer sources:
 *   EXPORT   captured phrase encodes to a non-empty Base64URL token
 *   IMPORT   valid token decodes into a track's steps
 *   REJECT   corrupted token leaves the target track untouched (two-pass validation)
 * Built and run by tests/run_tests.sh. */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"

static uint32_t tper(void) { return step_samples(&trk[1], div_samples(2), 0); }

static void tsetup(void)
{
    uint32_t i;
    ui_power_on();
    for (i = 0; i < NTRK; i++) {
        track_t *t = &trk[i];
        track_defaults_steps(t);
        t->p[P_SLEN] = 16;
        t->p[P_SDIV] = 2;
        t->p[P_SSWING] = 0;
        t->p[P_AMODE] = 0;
    }
    song.sel = 1;
    song.g[G_SWING] = 0;
    cap_clear(&cap);
}

static void tblocks(uint32_t n) { while (n--) events_block(CTL); }

static void tplay(track_t *t, uint32_t note, uint32_t steps)
{
    input_on(t, note, 100);
    tblocks(steps * tper() / CTL);
    input_off(t, note);
}

static uint32_t tnotes_in(const track_t *t)
{
    uint32_t i, n = 0;
    for (i = 0; i < NSTEP; i++)
        if (t->step[i].time == ST_NOTE)
            n += t->step[i].n;
    return n;
}

static int test_takelink_roundtrip(void)
{
    int bad = 0;
    char tok[512];
    uint32_t len, n;

    tsetup();
    len = cap_export_link(tok, sizeof tok);
    bad += check("TAKELINK export when empty returns 0", len == 0);

    tplay(&trk[1], 60, 2);
    tplay(&trk[1], 64, 2);
    tplay(&trk[1], 67, 2);

    len = cap_export_link(tok, sizeof tok);
    bad += check("TAKELINK export produces Base64URL token", len > 0 && tok[len] == '\0');

    n = cap_import_link(tok, len, &trk[2]);
    bad += check("TAKELINK import writes notes into target track",
                 n == 6u && tnotes_in(&trk[2]) == 3u);

    /* Corrupt token after valid prefix events: two-pass validation must leave trk[3] untouched */
    tok[len - 1u] = '!';
    n = cap_import_link(tok, len, &trk[3]);
    bad += check("TAKELINK rejects tail-corrupted token without mutating track",
                 n == 0u && tnotes_in(&trk[3]) == 0u && !trk[3].seq_active);

    /* Corrupt header too */
    tok[0] = '!';
    n = cap_import_link(tok, len, &trk[3]);
    bad += check("TAKELINK rejects header-corrupted token without mutating track",
                 n == 0u && tnotes_in(&trk[3]) == 0u && !trk[3].seq_active);

    return bad;
}

int main(void)
{
    int bad = test_takelink_roundtrip();
    printf("takelink: %s\n", bad ? "FAIL" : "ok");
    return bad ? 1 : 0;
}
