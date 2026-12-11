/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
 * The generator measured (firmware/src/gen.c): GEN's pieces as JSON lines, one a piece, for the statistics a musician
 * reads off them (the chords a loop, their colour, the bass on the roots, the lead's density and range, the parts'
 * registers, the sections). Each line: the key, the plan's chords, every track's steps (A's loop), and with FORM 1 / 2
 * the bars each section plays in the song and whether its chords are its own (not A's).
 *   cc -O1 -w -Ibuild/gen -Ifirmware/src -Itests -o build/host/gen_stats tests/gen_stats.c -lm
 *   build/host/gen_stats GENRE SEED_FROM SEED_TO [ENERGY [FORM]]      (GENRE 0: every genre) */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"
static void jtrack(const track_t *t, uint32_t r)
{
    uint32_t i, j, len = dlen(t);
    printf("{\"role\":%u,\"len\":%u,\"steps\":[", r, len);
    for (i = 0; i < len; i++) {
        const step_t *s = &t->step[i];
        if (i) putchar(',');
        if (r == RL_DRUM) { printf("[%d,%u,%u,%u]", s->time, s->time == ST_NOTE ? s->hit : 0, s->acc, s->vel); continue; }
        printf("[%d,%u,%u,[", s->time, s->vel, s->flags);
        for (j = 0; s->time == ST_NOTE && j < s->n; j++) printf("%s%d", j ? "," : "", s->note[j]);
        printf("]]");
    }
    printf("]}");
}
static void jsig(uint16_t *o)                           /* a section's chords: the pad's pitch classes a bar (else the arp's, the bass's) */
{
    static const uint8_t RS[3] = {RL_PAD, RL_ARP, RL_BASS};
    uint32_t r, k, i, j;
    for (i = 0; i < 4u; i++) o[i] = 0;
    for (r = 0; r < 3u; r++) {
        k = gs.trk_of[RS[r]];
        if (k >= NTRK || !gs.act[RS[r]]) continue;
        for (i = 0; i < NSTEP; i++) {
            const step_t *s = &trk[k].step[i % dlen(&trk[k])];
            for (j = 0; s->time == ST_NOTE && j < s->n; j++) o[i / 16u] |= (uint16_t)(1u << (s->note[j] % 12u));
        }
        return;
    }
}
int main(int argc, char **argv)
{
    uint32_t genre = argc > 1 ? atoi(argv[1]) : 0, s0 = argc > 2 ? atoi(argv[2]) : 1, s1 = argc > 3 ? atoi(argv[3]) : s0;
    uint32_t energy = argc > 4 ? atoi(argv[4]) : 50, form = argc > 5 ? atoi(argv[5]) : 0;
    uint32_t from = genre ? genre : 1, to = genre ? genre : NGENRE, g, k, seed, i;
    ui_power_on(); go_home(); frames(4);
    song.master_q12 = 4096;
    for (g = from; g <= to; g++)
        for (seed = s0; seed <= s1; seed++) {
            uint32_t bars[4] = {0}, own[4] = {0};
            uint16_t a[4], b[4];
            gp.genre = (uint8_t)g; gp.seed = (uint16_t)seed; gp.energy = (uint8_t)energy; gp.form = (uint8_t)form;
            for (k = 0; k < GP_N; k++) gp.amt[k] = GA_AUTO;
            gp.complex = 50; gp.swing = GA_AUTO; gp.human = 30;
            gen_go();
            if (form) {
                for (i = 0; i < chain_config.count; i++) bars[chain_config.row[i].slot & 3u] += chain_config.row[i].bars;
                section_load(0); jsig(a);
                for (k = 1; k < 4u; k++) if ((dice_secs >> k) & 1u) { section_load(k); jsig(b); own[k] = memcmp(a, b, sizeof a) != 0; }
                section_load(0);
                gplan(0);
            }
            printf("{\"genre\":\"%s\",\"gi\":%u,\"seed\":%u,\"bpm\":%d,\"root\":%d,\"sc\":[%u,%u,%u,%u,%u,%u,%u],\"lead\":%u,\"hx\":%u,\"len\":%u,"
                   "\"bars\":[%u,%u,%u,%u],\"own\":[0,%u,%u,%u],\"chords\":[",
                   gs.g->name, g, seed, song.g[G_BPM], gs.root, gs.sc[0], gs.sc[1], gs.sc[2], gs.sc[3], gs.sc[4], gs.sc[5], gs.sc[6],
                   gs.g->lead, gs.hx, gs.len, bars[0], bars[1], bars[2], bars[3], own[1], own[2], own[3]);
            for (k = 0; k < gs.nch; k++) {
                const gch_t *c = &gs.ch[k];
                printf("%s{\"at\":%u,\"len\":%u,\"deg\":%u,\"q\":%u,\"alt\":%u,\"root\":%d,\"pcs\":%u}", k ? "," : "", c->at, c->len, c->deg, c->q,
                       c->alt, gtone(c, 0, 12) % 12, gpcm(c));
            }
            printf("],\"tracks\":[");
            for (k = 0; k < NTRK; k++) {
                uint32_t r = gs.role[k];
                if (k) putchar(',');
                if (!gs.act[r] || trk[k].p[P_MUTE] || (r == RL_TEX && k != gs.trk_of[RL_TEX])) { printf("null"); continue; }
                jtrack(&trk[k], r);
            }
            printf("]}\n");
        }
    return 0;
}
