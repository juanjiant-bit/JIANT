/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (JIANT EAR) SAMPLE: engine 4, the place of EAR's sample engines (docs/JIANT-EAR.es.md): DRUM-S, GRAIN, SAMPLER and
 * EXT, ported from the big CPUs' smp_slots.c / eng_sample.c / eng_grain.c / drum_smp.c (main, FELUCCA_HOST_POWER).
 * Until the sample bank (flash 0xC8000..0xD7FFF) and the RAM arena exist it is silent: the sequencer, the effects and
 * every page run on it as on any engine.
 *
 * EDIT 1 SAMPLE  SLOT, START, LENGTH, MODE          EDIT 2 WARP  TUNE, FEEDBK, TONE, DESTROY */
static const char *const N_SMP_MODE[] = {"ONE", "GATE", "LOOP", "PING", "REV", "SLICE", "SCRUB", "TAPE", 0};
static const char *const N_SMP_SLOT[] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14",
                                         "15", "16", 0};

static const preset_t SAMPLE_PRESETS[] = {
    {.name = "INIT", .e = {0, 0, 127, 0, 0, 0, 64, 0}, .env = {0, 64, 127, 20}},
};

static void sample_note_on(struct track *t, voice_t *v) { (void)t; (void)v; }
static void sample_render(struct track *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    (void)t; (void)v; (void)out; (void)n; (void)m;   /* (the sampler comes here) */
}

static const engine_t ENG_SAMPLE = {
    .name = "SAMPLE",
    .page_title = {"SAMPLE", "WARP"},
    .edit = {
        {"SLOT", F_ENUM, 0, 15, 0, N_SMP_SLOT},
        {"START", F_PCT, 0, 127, 0, 0},
        {"LENGTH", F_PCT, 0, 127, 127, 0},
        {"MODE", F_ENUM, 0, 7, 0, N_SMP_MODE},
        {"TUNE", F_INT, 0, 127, 64, 0},
        {"FEEDBK", F_PCT, 0, 127, 0, 0},
        {"TONE", F_PCT, 0, 127, 64, 0},
        {"DESTROY", F_PCT, 0, 127, 0, 0},
    },
    .presets = SAMPLE_PRESETS,
    .npresets = sizeof SAMPLE_PRESETS / sizeof SAMPLE_PRESETS[0],
    .knob = {P_E0, P_E1, P_E2, P_E4},
    .sampled = 1,
    .note_on = sample_note_on,
    .render = sample_render,
};
