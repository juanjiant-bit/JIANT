/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (V10.9.67/V10.9.72, the owner: "desmenuzá GEN y separalo de las funciones vitales") GEN left out of the build
 * (FELUCCA_FEAT_GEN 0, JIANT Studio's "Tu JIANT"): what the rest of JIANT names of gen.c, gen_loop.c and gen_track.c,
 * inert. Its pages, TRACK GEN and SEQ EDIT's GEN are hidden as with MENU > SYSTEM > GENERATIVE OFF (ui.c gen_gone);
 * a project's GEN state is left as it was stored. The song's sections, a new project, the kits and DICE are not GEN's
 * (song_main.c, project.c, drumx_voice.c, song_dice.c) and stay. */
#define GP_N 8u
#define GA_AUTO 255u
static struct { uint8_t genre, page, energy, form, complex, swing, human, amt[GP_N]; uint16_t seed; } gp;   /* (the
                                                         * generator's settings: kept, inert, as DICE ALL's tests set them) */
static void gen_go(void) {}
static const struct { const char *name; } GENRE[1] = {{"-"}};
#define NGENRE 1u
#define GEN_EXPLORE 2u
typedef struct { uint16_t seed; uint8_t genre, role, complex, energy; } tg_config_t;
static tg_config_t tg_config[NTRK];
static struct { uint8_t on, add, mute, u; } gls;
static uint32_t gls_sig;
static uint32_t gls_hash(void) { return 0; }
static void gen_knob(uint32_t k, int32_t s) { (void)k; (void)s; }
static uint32_t gen_page(void) { return 0; }
static void gen_press(void) {}
static void gen_tick(void) {}
static void gen_open(void) {}
static void gen_page_put(uint32_t p) { (void)p; }
static uint32_t gen_draw_sig(void) { return 0; }
static void gen_panel(void) {}
static void gen_cards(void) {}
static uint32_t vis_song(void) { return 0; }                /* (the saver's figure: the first) */
static void gen_resound_key(void) {}
static int trackgen_ok(const track_t *t) { (void)t; return 0; }
static void trackgen_knob(uint32_t k, int32_t s) { (void)k; (void)s; }
static void trackgen_cards(void) {}
static void trackgen_make(uint32_t lo, uint32_t cnt) { (void)lo; (void)cnt; }
static void dice_all(void) {}                           /* (the tests' names: GEN's throw, none here) */
static uint32_t dice_print(void)
{
    uint32_t k, h = 2166136261u ^ (uint32_t)song.g[G_BPM];
    for (k = 0; k < NTRK; k++) h = (h ^ steps_sig(&trk[k]) ^ trk[k].eng_req) * 16777619u;
    return h;
}
