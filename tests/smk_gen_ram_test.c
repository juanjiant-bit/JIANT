/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (SMK-37, smkgen48) GEN in the RAM-only build. The SMK's default build has no flash store (flash_ok 0, docs/SMK37.md):
 * song_draft_begin refused every piece ("NO FLASH": GEN's OCT+ made nothing, and as flash_ok is the constant 0 there
 * the compiler left the whole generator out of the image). With GEN_RAM_DRAFT (the SMK's default, song_main.c) the
 * piece is made in RAM. The UI's host build (tests/ui_test.c) with FELUCCA_FLASH 1 on a NOR model
 * (tests/smk_gen_ram_store.h) and flash_ok 0, as the RAM-only SMK: GEN ELECTRO, PARTS and SONG, makes a draft whose
 * tracks and sections hold notes; PLAY plays it (notes reach the voices); nothing is erased or written; SAVE
 * (song_save_as) refuses with "RAM ONLY: NOT SAVED", the piece kept; another OCT+ makes another piece; CLEAR PROJECT
 * works RAM-only too.
 *   cc -O1 -w -DGEN_RAM_DRAFT=1 -Ibuild/gen -Ifirmware/src -Itests -o build/host/smk_gen_ram_test \
 *      tests/smk_gen_ram_test.c -lm */
#define FELUCCA_FLASH 1
#define UI_TEST_STORE "smk_gen_ram_store.h"
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"

static uint8_t nor_before[sizeof nor];

static uint32_t notes_of(const track_t *t)
{
    uint32_t i, c = 0;
    for (i = 0; i < sizeof t->step / sizeof t->step[0]; i++) c += t->step[i].time == ST_NOTE && t->step[i].n;
    return c;
}
static uint32_t notes_live(void)
{
    uint32_t k, c = 0;
    for (k = 0; k < NTRK; k++) c += notes_of(&trk[k]);
    return c;
}
static uint32_t sections_with_notes(void)
{
    uint32_t s, k, c = 0, n;
    for (s = 0; s < 4u; s++) {
        if (!proj_import(&proj_scratch, &proj_slot[s], sizeof(project_store_t)))
            continue;
        for (n = 0, k = 0; k < NTRK; k++) n += notes_of(&proj_scratch.t[k]);
        c += n > 0;
    }
    return c;
}
static uint32_t genre_of(const char *name)
{
    uint32_t k;
    for (k = 0; k < sizeof GENRE / sizeof GENRE[0]; k++)
        if (!strcmp(GENRE[k].name, name)) return k + 1u;
    return 0;
}
static void session(void)                     /* a RAM-only power-on, a note of the player's own in T1 */
{
    ui_power_on();
    flash_ok = 0;                             /* (the SMK's RAM-only build: never 1) */
    ui_rec_prefs |= PREF_SIX >> 8; rp_apply();
    memset(trk[0].step, 0, sizeof trk[0].step);
    trk[0].step[0].note[0] = 60; trk[0].step[0].n = 1; trk[0].step[0].time = ST_NOTE;
    memcpy(nor_before, nor, sizeof nor);
    erases = progs = 0;
}
static void throw_gen(uint32_t genre, uint32_t seed, uint32_t form)
{
    uint32_t k;
    gp.genre = (uint8_t)genre; gp.seed = (uint16_t)seed; gp.energy = 60; gp.form = (uint8_t)form;
    gp.seed2 = 0; gp.mix = 0;
    for (k = 0; k < GP_N; k++) gp.amt[k] = GA_AUTO;
    gp.complex = 50; gp.swing = GA_AUTO; gp.human = 30;
    ui.msg[0] = 0;
    gen_go();
}
static uint32_t listen(uint32_t blocks)        /* (gen_test.c gx_listen) the piece played: the most voices at once, 0 if silent */
{
    uint32_t b, i, vm = 0;
    int32_t pk = 0;
    song.master_q12 = 4096;
    transport_req = 1;
    for (b = 0; b < blocks; b++) {
        int32_t o[2 * CTL];
        uint32_t nv;
        if (b % 32u == 0u) { ui_input(); song_poll(); host_ticks += 20000u; fm1_ms += 20u; }
        memset(o, 0, sizeof o);
        mix_block(o, CTL);
        for (i = 0; i < 2u * CTL; i++) if ((o[i] < 0 ? -o[i] : o[i]) > pk) pk = o[i] < 0 ? -o[i] : o[i];
        nv = voices_load();
        if (nv > vm) vm = nv;
    }
    transport_req = 2;
    { int32_t o[2 * CTL]; ui_input(); mix_block(o, CTL); }
    return pk > 0 ? vm : 0u;
}
static uint32_t all_sig(void)
{
    uint32_t k, h = 2166136261u;
    for (k = 0; k < NTRK; k++) h = (h ^ proj_hash(trk[k].step, sizeof trk[k].step)) * 16777619u;
    return h;
}
static int flash_untouched(void) { return !erases && !progs && !memcmp(nor, nor_before, sizeof nor); }

int main(void)
{
    int bad = 0, ok;
    uint32_t electro = genre_of("ELECTRO"), form;
    bad += check("SMK RAM-only GEN: the genre ELECTRO exists", electro != 0);
    for (form = 1; form <= 2u; form++) {      /* PARTS, SONG */
        const char *f = form == 2u ? "SONG" : "PARTS";
        char what[96];
        uint32_t sig, played;
        session();
        throw_gen(electro, 421, form);
        snprintf(what, sizeof what, "SMK RAM-only GEN %s: a draft in RAM, its tracks full of notes ('%s')", f, ui.msg);
        bad += check(what, song_draft && !strncmp(ui.msg, "GENE: ", 6) && notes_live() > 16u);
        snprintf(what, sizeof what, "SMK RAM-only GEN %s: its sections in RAM, with notes", f);
        bad += check(what, sections_with_notes() >= (form == 2u ? 4u : 2u) && (form != 2u || chain_config.count >= 4u));
        played = listen(2048u);
        snprintf(what, sizeof what, "SMK RAM-only GEN %s: it plays (%u voices at most, the output not silent)", f,
                 (unsigned)played);
        bad += check(what, played > 0u);
        bad += check("SMK RAM-only GEN: nothing erased or written to the flash", flash_untouched());
        ok = song_save_as(1, "GEN") == 1 && !strcmp(ui.msg, "RAM ONLY: NOT SAVED") && song_draft && notes_live() > 16u;
        bad += check("SMK RAM-only GEN: SAVE says RAM ONLY: NOT SAVED, the piece kept", ok);
        sig = all_sig();
        throw_gen(electro, 7733, form);
        bad += check("SMK RAM-only GEN: OCT+ again, another piece in RAM",
                     song_draft && notes_live() > 16u && all_sig() != sig && flash_untouched());
    }
    session();
    ok = !project_clear() && song_draft && !notes_live() && !strcmp(ui.msg, "PROJECT CLEARED") && flash_untouched();
    bad += check("SMK RAM-only CLEAR PROJECT: made in RAM (it said NO FLASH)", ok);
    printf("%s\n", bad ? "SMK RAM-only GEN: FAILED" : "SMK RAM-only GEN: all ok");
    return bad != 0;
}
