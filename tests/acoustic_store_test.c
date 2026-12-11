/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* DRUM-X's ACOUST (ADD15, KIT 4 KNOB 1) was retired in V10.6o. A project saved with it set carries its 'D' 'A' block
 * (between the EQ's and SCENE's in the FUNC tail; SCENE's own gone in V10.8.99, skipped likewise): it still loads, the value skipped and every block after it read as
 * stored; a project saved now never writes the block. KIT 4 keeps the KEY MAP (KNOB 2) and stays a DRUM page.
 *   cc -O1 -w -Wno-implicit-function-declaration -Ibuild/gen -Ifirmware/src tests/acoustic_store_test.c -lm */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"
/* where q's delay R TIME block ('D' 'R', the one after SCENE's place) sits in its packed store (0: none) */
static uint32_t dr_at(const project_store_t *st)
{
    uint32_t i;
    for (i = 68u; i + 3u <= PROJC_PFX_OFF; i++)
        if (st->raw[i] == 'D' && st->raw[i + 1u] == 'R' && st->raw[i + 2u] == 5u)
            return i;
    return 0;
}
int main(void)
{
    static project_t q, r;
    static project_store_t store, old;
    uint32_t at, sum, bad = 0, page;
    ui_power_on();
    song.g[G_DRTIM] = 5;                                 /* (R TIME set: its block follows where 'D' 'A' and SCENE's were) */
    project_capture(&q);
    bad += check("a project packs", proj_pack(&store, &q));
    at = dr_at(&store);
    bad += check("its R TIME block found", at != 0u);
    bad += check("saving writes no ACOUST block, no SCENE block (V10.8.99)", at < 6u ||
                 ((store.raw[at - 3u] != 'D' || store.raw[at - 2u] != 'A') && (store.raw[at - 6u] != 'S' || store.raw[at - 5u] != 'C')));
    /* the same project as one saved with ACOUST 77 and SCENE on (V10.31's 'S' 'C' ON and six roles): 'D' 'A' 77 'S' 'C'
     * 1 0x12 0x03 0x45 before R TIME, the rest of the tail 9 bytes on */
    old = store;
    memmove(old.raw + at + 9u, old.raw + at, PROJC_PFX_OFF - at - 9u);
    memcpy(old.raw + at, "DA\x4dSC\x01\x12\x03\x45", 9u);
    sum = proj_hash(old.raw, PROJ_STORE_SIZE - 4u); memcpy(old.raw + PROJ_STORE_SIZE - 4u, &sum, 4);
    bad += check("an old project with ACOUST and SCENE loads", proj_import(&r, &old, sizeof old));
    bad += check(".. R TIME after the skipped blocks read as stored", r.g[G_DRTIM] == 5);
    bad += check(".. its kit and its tracks as stored", !memcmp(r.dx, q.dx, sizeof q.dx) && r.t[0].engine == q.t[0].engine);
    bad += check(".. and saved again, no ACOUST block, no SCENE block", proj_pack(&store, &r) && (at = dr_at(&store)) != 0u &&
                 at >= 9u && memcmp(store.raw + at - 9u, "DA\x4dSC", 5u) && (store.raw[at - 6u] != 'S' || store.raw[at - 5u] != 'C'));
    bad += check(".. and played: SCENE stays OFF", !project_restore_runtime(&r) && !scn_on);
    song.g[G_DRTIM] = 0;
    set_engine_of(TSEL, ENGI_DRUM);
    for (page = 0; page < NPAGES; page++) if (str_eq(PAGES[page].title, "SOUND 4")) break;   /* (V10.7.63: KIT 4, PLAY gone:
                                                         * the KEY MAP on SOUND 4's KNOB 4) */
    bad += check("SOUND 4 is reachable only on DRUM", page < NPAGES && page_visible(page));
    ui.home = 0; ui.page = page;
    TSEL->p[P_DKEYMODE] = 0;
    dx_knob(&PAGES[page], 3, 1);
    bad += check("SOUND 4 knob 4 edits the KEY MAP", TSEL->p[P_DKEYMODE] == 1);
    dx_knob(&PAGES[page], 0, 64);
    bad += check("SOUND 4 knob 1 leaves it", TSEL->p[P_DKEYMODE] == 1);
    TSEL->p[P_DKEYMODE] = 0;
    set_engine_of(TSEL, ENGI_ANALOG);
    bad += check("SOUND 4 hidden on other engines", !page_visible(page));
    bad += check("ADD kept at engine 13; no SAMPLE engine", ENGINES[13] == &ENG_ADD && eng_gone(ENGI_SAMPLE));
    printf("ACOUST retired: %s\n", bad ? "FAILED" : "passed");
    return !!bad;
}
