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

typedef struct {
    TLinkEv ev[4];
    size_t n;
} TakeLog;

static void log_take_event(const TLinkEv *ev, void *ctx)
{
    TakeLog *log = ctx;
    if (log->n < sizeof log->ev / sizeof log->ev[0])
        log->ev[log->n] = *ev;
    log->n++;
}

static int test_takelink_wire_format(void)
{
    /* Version 1, maximum header varints and delta, part change/inheritance/reset. */
    const char wire[] = "Af__A___AwD_AP____8PPID_AP9_ADyAAA";
    const TLinkEv notes[] = {
        {0,          127, 1,   0,   0},
        {UINT32_MAX,  60, 0,   0, 255},
        {UINT32_MAX, 127, 1, 127, 255},
        {UINT32_MAX,  60, 0,   0,   0},
    };
    char buf[sizeof wire];
    TakeLog log = {0};
    uint16_t bpm = 0, tpqn = 0;
    size_t i, len;
    int bad = 0, n, matches = 1;

    len = tlink_encode(UINT16_MAX, UINT16_MAX, notes, 4, buf, sizeof buf);
    bad += check("TAKELINK matches the version 1 wire format and fits including its NUL",
                 len == sizeof wire - 1u && memcmp(buf, wire, sizeof wire) == 0);
    buf[sizeof buf - 1u] = '#';
    len = tlink_encode(UINT16_MAX, UINT16_MAX, notes, 4, buf, sizeof buf - 1u);
    bad += check("TAKELINK fails safely when the output has no space for the NUL",
                 len == 0 && buf[sizeof buf - 1u] == '#');

    n = tlink_decode(wire, sizeof wire - 1u, &bpm, &tpqn, log_take_event, &log);
    bad += check("TAKELINK decodes maximum header fields", bpm == UINT16_MAX && tpqn == UINT16_MAX);
    for (i = 0; i < sizeof notes / sizeof notes[0]; i++) {
        const TLinkEv *a = &notes[i], *b = &log.ev[i];
        matches &= a->t == b->t && a->note == b->note && a->on == b->on &&
                   a->vel == b->vel && a->part == b->part;
    }
    bad += check("TAKELINK decodes every event including inherited part and simultaneous notes",
                 n == 4 && log.n == 4 && matches);
    return bad;
}

static int test_takelink_invalid(void)
{
    static const struct { const char *reason, *wire; } cases[] = {
        {"TAKELINK rejects an unsupported version", "Anhg"},
        {"TAKELINK rejects zero ticks per quarter", "AXgA"},
        {"TAKELINK rejects BPM beyond uint16_t", "AYCABGA"},
        {"TAKELINK rejects a delta beyond uint32_t", "AXhggICAgBC8ZA"},
        {"TAKELINK rejects cumulative timestamp overflow", "AXhg_____w-8ZAE8AA"},
        {"TAKELINK rejects a truncated event", "AXhgALxkATw"},
        {"TAKELINK rejects a missing part byte", "AXhgALxkAbyA"},
        {"TAKELINK rejects nonzero trailing bits", "AXhgALyAAR"},
    };
    size_t i;
    int bad = 0;

    for (i = 0; i < sizeof cases / sizeof cases[0]; i++)
        bad += check(cases[i].reason,
                     tlink_decode(cases[i].wire, strlen(cases[i].wire), NULL, NULL, NULL, NULL) == -1);
    return bad;
}

static int test_takelink_import_bounds(void)
{
    const TLinkEv notes[] = {
        {23, 60, 1,  95, 0},                     /* step 0, one tick before boundary */
        {24, 67, 1, 115, 0},                     /* step 1, on boundary */
        {30, 60, 0,   0, 0},
        {48, 72, 1, 100, 0},                     /* outside the two-step pattern */
    };
    const char truncated[] = "AXhgALxkATw";       /* valid note, then incomplete note-off */
    track_t *t = &trk[1];
    unsigned char before[sizeof t->step];
    char buf[64];
    size_t len;
    uint32_t n;
    int bad = 0;

    tsetup();
    t->p[P_SLEN] = 2;
    len = tlink_encode(120, 96, notes, 4, buf, sizeof buf);
    n = cap_import_link(buf, len, t);
    bad += check("TAKELINK imports note-ons only and clips at pattern length",
                 n == 4 && t->seq_active && tnotes_in(t) == 2 &&
                 t->step[0].n == 1 && t->step[0].note[0] == 60 && t->step[0].vel == 95 &&
                 t->step[1].n == 1 && t->step[1].note[0] == 67 && t->step[1].vel == 115 &&
                 (t->step[1].flags & SF_ACCENT) && t->step[2].n == 0);
    /* Make the valid prefix observably different from the already populated first step. */
    t->step[0].note[0] = 62;
    memcpy(before, t->step, sizeof before);
    n = cap_import_link(truncated, sizeof truncated - 1u, t);
    bad += check("TAKELINK leaves a populated pattern intact if a later event is truncated",
                 n == 0 && t->seq_active && t->p[P_SLEN] == 2 &&
                 memcmp(before, t->step, sizeof before) == 0);
    return bad;
}

static int test_takelink_export_capacity(void)
{
    char buf[512];
    unsigned i;
    uint32_t len;
    int bad = 0;

    tsetup();
    for (i = 0; i < 32; i++) {
        input_on(&trk[1], 60, 100);
        tblocks(1);
        input_off(&trk[1], 60);
    }
    len = cap_export_link(buf, sizeof buf);
    bad += check("TAKELINK exports a take of exactly 64 events",
                 len > 0 && tlink_decode(buf, len, NULL, NULL, NULL, NULL) == 64);
    input_on(&trk[1], 67, 100);                  /* includes a synthetic release on export */
    bad += check("TAKELINK rejects an overlong take instead of exporting a partial one",
                 cap_export_link(buf, sizeof buf) == 0);
    input_off(&trk[1], 67);
    return bad;
}

int main(void)
{
    int bad = test_takelink_roundtrip();
    bad += test_takelink_wire_format();
    bad += test_takelink_invalid();
    bad += test_takelink_import_bounds();
    bad += test_takelink_export_capacity();
    printf("takelink: %s\n", bad ? "FAIL" : "ok");
    return bad ? 1 : 0;
}
