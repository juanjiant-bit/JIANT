/* SPDX-License-Identifier: GPL-3.0-only
 * Render a small set of current manual screens with the public firmware's UI.
 * Reuse the scene setup and drawing code; the renderer's test main is not called. */
#define UI_RENDER_NO_MAIN 1
#include "ui_render.c"

int main(int argc, char **argv)
{
    static const struct { const char *file; uint32_t sec; const char *page; } scenes[] = {
        {"home", SEC_HOME, "ECOSYSTEM"}, {"home_life", SEC_HOME, "LIFE"},
        {"home_macros", SEC_HOME, "MACROS"}, {"home_being", SEC_HOME, "BEING"},
        {"home_visual", SEC_HOME, "VISUAL"}, {"save_arrange", SEC_HOME, "ARRANGE"},
        {"gen_explore", SEC_HOME, "GENERATOR 1"}, {"gen_parts", SEC_HOME, "GENERATOR 2"},
        {"gen_lead", SEC_HOME, "GENERATOR 3"}, {"gen_song", SEC_HOME, "GENERATOR 4"},
        {"save_project", SEC_SAVE, "PART SLOTS"}, {"save_library", SEC_SAVE, "PROJECTS"},
        {"save_tools", SEC_SAVE, "TOOLS"}, {"save_sound", SEC_SAVE, "USER"},
        {"save_presets", SEC_SAVE, "PRESETS"}, {"clay", SEC_SEQ, "DRONE CLAY"},
        {"lente_step_comp", SEC_SEQ, "STEP FX"}, {"lente_step_comp2", SEC_SEQ, "STEP FX 2"},
        {"mseq", SEC_LFO, "MOD SEQ"}, {"mseq2", SEC_LFO, "MOD SEQ 2"},
        /* (V10.9.78) the pages the map had no screen for */
        {"pg_rhythm", SEC_SEQ, "RHYTHM"}, {"pg_track_gen", SEC_SEQ, "TRACK GEN"},
        {"pg_clay_mod", SEC_SEQ, "CLAY MOD"}, {"pg_clay_rhythm", SEC_SEQ, "CLAY RHYTHM"}, {"pg_clay_time", SEC_SEQ, "CLAY TIME"},
        {"pg_ott", SEC_FX, "OTT"}, {"pg_gate", SEC_FX, "GATE"}, {"pg_punch_in", SEC_FX, "PUNCH IN"}, {"pg_fx_macros", SEC_FX, "MACROS"},
        {"pg_pads", SEC_GLO, "PADS"}, {"pg_key_split", SEC_GLO, "KEY SPLIT"}, {"pg_key_split2", SEC_GLO, "KEY SPLIT 2"},
        {"pg_midi_out", SEC_GLO, "MIDI OUT"}, {"pg_global_env", SEC_GLO, "GLOBAL ENVELOPE"},
        {"pg_env2", SEC_ENV, "ENV 2"}, {"pg_key", SEC_SCL, "KEY"}, {"pg_harmony", SEC_SCL, "HARMONY"}, {"pg_arp_mod", SEC_ARP, "MOD"},
        {"pg_level", SEC_EDIT, "LEVEL"}, {"pg_more", SEC_EDIT, "MORE"}, {"pg_play", SEC_EDIT, "PLAY"},
    };
    unsigned i;
    if (argc != 2) return 2;
    ut_vis = 1;
    for (i = 0; i < sizeof scenes / sizeof scenes[0]; ++i) {
        setup(S_SAVE_PROJ);
        if (!nav_put(scenes[i].sec, scenes[i].page)) {
            fprintf(stderr, "Manual screen not found: %s\n", scenes[i].page);
            return 1;
        }
        pal(UI_JIANT_INDEX);
        ui_scope = 0;
        for (unsigned f = 0; f < 12u; f++)              /* (V10.9.78) the columns glide into place over ~8 frames: the
                                                         * screen once they are there */
            draw(S_SAVE_PROJ);
        write_ppm(argv[1], "JIANT", scenes[i].file);
    }
    return 0;
}
