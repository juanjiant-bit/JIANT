/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
 * (JIANT EAR) SEQ > GEN, the dice: a beat, a bass, chords and a line thrown on the six tracks at once. KNOB 1 STYLE
 * (BOOM HOUSE TECHNO BREAK DUB AFRO), 2 DENS (how much plays), 3 SWING, 4 SEED; a knob turned throws again with the
 * new setting (the same seed: the same throw); OCT+ a new seed (another throw), OCT- back to before the first throw
 * of the gesture (project.c undo_do). Two bars (32 steps) a track: a kit its lanes from the style's template (x always,
 * o by DENS, the second bar with a fill), the melodic tracks in their order BASS (on the kick), CHORDS (POLY), LEAD
 * (a walk over the chord's notes), more LEADs an octave up; the track's own key (ROOT, SCALE; chromatic: minor).
 * Included by ui_graph.c. Cost: nothing while it plays, ~0.2 ms a throw */
enum { GN_BOOM, GN_HOUSE, GN_TECHNO, GN_BREAK, GN_DUB, GN_AFRO, GN_NSTYLE };
static const char *const N_GNSTYLE[GN_NSTYLE + 1] = {"BOOM", "HOUSE", "TECHNO", "BREAK", "DUB", "AFRO", 0};
static int16_t gn_v[4] = {GN_BOOM, 60, 12, 417};       /* STYLE DENS SWING SEED */
static param_desc_t gn_d;
static uint32_t gn_ms, gn_t0;                           /* the last throw (an UNDO point after 2 s); the dice's shake */
static const param_desc_t *gn_desc(uint32_t k, int16_t **valp)
{
    static const char *const L[4] = {"STYLE", "DENS", "SWING", "SEED"};
    static const int16_t MX[4] = {GN_NSTYLE - 1, 100, 60, 999};
    k &= 3u;
    gn_d.label = L[k];
    gn_d.fmt = k ? F_INT : F_ENUM;
    gn_d.min = 0;
    gn_d.max = MX[k];
    gn_d.def = gn_v[k];
    gn_d.names = k ? 0 : N_GNSTYLE;
    *valp = &gn_v[k];
    return &gn_d;
}
/* the kits' templates: BD SD CP CH OH TM RS CB, a bar of 16; x always, o by DENS, - DENS high only */
static const char GN_KIT[GN_NSTYLE][NLANE][17] = {
    {"x--x--o---x-o---", "----x-------x--o", "----------------", "x-x-x-x-x-x-x-x-", "--------------o-", "----------------", "-------o--------", "----------------"},
    {"x---x---x---x---", "----------------", "----x-------x---", "x-o-x-o-x-o-x-oo", "--x---x---x---x-", "----------------", "-------o------o-", "----------------"},
    {"x---x---x---x---", "------------o---", "----o-------o---", "--x---x---x---x-", "------o-------o-", "-----------o----", "---o-------o----", "----------------"},
    {"x-o-------x--o--", "----x--o-o--x---", "----------------", "x-x-x-x-x-x-x-x-", "-------o--------", "-----------o----", "----------------", "----------------"},
    {"x-------o-x-----", "----------------", "----------------", "--o---o---o---o-", "------------o---", "----------------", "----x-------x---", "----------------"},
    {"x--o--x---x--o--", "----------x-----", "----------------", "x-x-xx-x-x-xx-x-", "----------------", "------o-------o-", "---o------o-----", "x--x--x---x-x---"}};
/* the progressions: two chords a bar (scale degrees), four to choose */
static const int8_t GN_PROG[4][4] = {{0, 0, 5, 5}, {0, 3, 4, 0}, {0, 5, 3, 4}, {0, 6, 5, 6}};
static uint32_t gn_r;
static uint32_t gn_rnd(void) { gn_r ^= gn_r << 13; gn_r ^= gn_r >> 17; gn_r ^= gn_r << 5; return gn_r; }
static int gn_pct(uint32_t p) { return gn_rnd() % 100u < p; }
/* the key's degree d (any) from octave base: its note (mask from the root; no seven notes: natural minor) */
static int32_t gn_note(uint32_t mask, uint32_t root, int32_t base, int32_t d)
{
    uint8_t pc[12];
    uint32_t n = 0, i;
    int32_t o;
    for (i = 0; i < 12u; i++) if ((mask >> i) & 1u) pc[n++] = (uint8_t)i;
    if (n < 5u || n == 12u) { static const uint8_t MIN[7] = {0, 2, 3, 5, 7, 8, 10}; memcpy(pc, MIN, 7); n = 7; }
    o = d >= 0 ? d / (int32_t)n : -((-d + (int32_t)n - 1) / (int32_t)n);
    return clamp(base + (int32_t)root + 12 * o + pc[d - o * (int32_t)n], 12, 120);
}
static void gn_put(step_t *s, const uint8_t *nt, uint32_t n, int acc)
{
    uint32_t k;
    step_clear(s);
    s->time = ST_NOTE;
    for (k = 0; k < n && k < 4u; k++) s->note[k] = nt[k];
    s->n = (uint8_t)(n < 4u ? n : 4u);
    if (acc) s->flags |= SF_ACCENT;
}
/* one throw on the track selected (beta60, the owner: "el generador deberia generar de a una pista si se activa desde
 * seq"): the others worked out as before (the bass on the kit's kicks, each melodic track its role by its order), only
 * the selected one written; the kick from the kit as it is when the kit is not the one thrown */
static __attribute__((noinline)) void gn_make(void)
{
    static step_t st[32];
    uint32_t sty = (uint32_t)gn_v[0] % GN_NSTYLE, dens = (uint32_t)gn_v[1], ti, mel = 0, kick = 0, prog;
    if (chain_busy()) { ui_message("SONG PLAYS: STOP IT TO EDIT"); return; }
    if (fm1_ms - gn_ms > 2000u) undo_mark();           /* (a new gesture: OCT- brings back what was before) */
    gn_ms = fm1_ms;
    gn_t0 = fm1_ms | 1u;
    gn_r = (uint32_t)gn_v[3] * 2654435761u + sty * 40503u + 1u;
    prog = gn_rnd() % 4u;
    for (ti = 0; ti < trk_live && ti < NTRK; ti++) {
        track_t *t = &trk[ti];
        uint32_t i, l, mask = scale_mask(t) & 0xFFFu, root = (uint32_t)clamp(t->p[P_ROOT], 0, 11);
        int32_t walk = 2;
        gn_r = (uint32_t)gn_v[3] * 2654435761u + (ti + 1u) * 977u + sty * 40503u + 7u;
        for (i = 0; i < 32u; i++) step_clear(&st[i]);
        if (drum_track(t) && ti != song.sel % NTRK) {  /* (a kit not thrown: its kicks as they are) */
            if (!kick) for (i = 0; i < 32u; i++) kick |= (uint32_t)(t->step[i].time == ST_NOTE && (step_lanes_of(t, &t->step[i]) & 1u)) << i;
            continue;
        }
        if (drum_track(t)) {                           /* the kit: its lanes from the template, a fill at the end */
            for (i = 0; i < 32u; i++) {
                uint32_t hit = 0, acc = 0;
                for (l = 0; l < NLANE; l++) {
                    char c = GN_KIT[sty][l][i & 15u];
                    if (c == 'x' || (c == 'o' && gn_pct(25u + dens * 6u / 10u)) || (c == '-' && (l == 3u || l == 5u || l == 6u) && gn_pct(dens > 70u ? (dens - 70u) / 2u : 0u)))
                        hit |= 1u << l;
                }
                if (i >= 28u && dens > 35u && gn_pct(dens)) hit |= gn_rnd() & 1u ? 1u << 1 : 1u << 5;   /* (the fill: snare, toms) */
                if (!(i & 3u)) acc = hit & 1u;
                if (hit) { st[i].time = ST_NOTE; st[i].hit = (uint8_t)hit; st[i].acc = (uint8_t)acc; }
            }
            if (!kick) for (i = 0; i < 32u; i++) kick |= (uint32_t)((st[i].hit & 1u) != 0u) << i;
        } else {                                       /* a melodic track: its role by its order */
            uint32_t role = mel++;                     /* 0 BASS, 1 CHORDS, 2.. LEAD */
            if (!kick) kick = 0x11111111u;
            for (i = 0; i < 32u; i++) {
                int32_t deg = GN_PROG[prog][i / 8u];
                uint8_t nt[4];
                if (role == 0u) {                      /* BASS: on the kick, the chord's root (now and then its fifth, the octave) */
                    if (!((kick >> i) & 1u) && !(i % 4u == 2u && gn_pct(dens / 3u))) continue;
                    nt[0] = (uint8_t)gn_note(mask, root, 36, deg + (gn_pct(20) ? 4 : 0) + (gn_pct(10) ? 7 : 0));
                    gn_put(&st[i], nt, 1, !(i & 7u));
                } else if (role == 1u) {               /* CHORDS: the triad, by the style's comping */
                    int on = sty == GN_HOUSE || sty == GN_TECHNO ? (i & 3u) == 2u && gn_pct(55u + dens / 3u) :
                             sty == GN_DUB ? (i & 7u) == 4u : sty == GN_AFRO ? (i % 3u) == 0u && gn_pct(30u + dens / 2u) :
                             (i & 7u) == 0u || ((i & 7u) == 6u && gn_pct(dens / 2u));
                    if (!on) continue;
                    nt[0] = (uint8_t)gn_note(mask, root, 60, deg);
                    nt[1] = (uint8_t)gn_note(mask, root, 60, deg + 2);
                    nt[2] = (uint8_t)gn_note(mask, root, 60, deg + 4);
                    gn_put(&st[i], nt, 3, 0);
                } else {                               /* LEAD: a walk round the chord's notes, the second bar the first
                                                        * a little changed */
                    if (i >= 16u && st[i - 16u].n && gn_pct(70)) { st[i] = st[i - 16u]; continue; }
                    if (i >= 16u && !st[i - 16u].n && gn_pct(80)) continue;
                    if (!gn_pct(15u + dens * 45u / 100u)) continue;
                    walk += (int32_t)(gn_rnd() % 5u) - 2;
                    walk = clamp(walk, -2, 9);
                    nt[0] = (uint8_t)gn_note(mask, root, role == 2u ? 72 : 84, deg + walk);
                    gn_put(&st[i], nt, 1, gn_pct(20));
                }
            }
            if (role == 1u && ti == song.sel % NTRK && t->p[P_VOICE] != V_POLY) t->p[P_VOICE] = V_POLY;
        }
        if (ti != song.sel % NTRK) continue;
        fm1_irq_off();
        for (i = 0; i < 32u; i++) t->step[i] = st[i];
        t->p[P_SLEN] = 32;
        t->p[P_SSWING] = gn_v[2];
        fm1_irq_on();
    }
    ui.force = 1;
}
static void gn_put_knob(uint32_t k, int32_t v)
{
    gn_v[k & 3u] = (int16_t)v;
    gn_make();
}
static void undo_ui(void);                              /* (ui_layer.c) */
static void gn_roll(void)                               /* OCT+: another throw */
{
    gn_v[3] = (int16_t)((fm1_ms * 2654435761u >> 16) % 1000u);
    gn_make();
    ui_message("NEW ROLL");
}
