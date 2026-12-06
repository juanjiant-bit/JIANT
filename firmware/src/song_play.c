/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Copyright (C) 2026 Andre Rezemini (SLOOP)
 * Portions Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
 * JIANT (FELUCCA TONIC): after SLOOP 2.4.1's arranger and live sections (isod89/sloop-fm1, GPL-3.0); the start, stop
 * and row changes (chain_start, chain_stop, chain_tick) Felucca's song_chain.c. (JIANT EAR) the light song: the rows
 * play the project's parts as windows of its steps, nothing staged. */
/* The song, the audio ISR's part (song_chain.c: what it is). Included at the end of seq.c. */
static uint32_t chain_bar(void) { return 16u * div_samples(2); }        /* a 4/4 bar: 16 steps of 1/16 (DIV 2) */

/* ARRANGE 2's VAR: st's first len steps as the row plays them. The same row, the same variation: VAR 1..4 draw from
 * a seed of the song, the row and the track, never rng(). (The ISR's: song_vtmp its copy) */
static void row_vary(step_t *st, uint32_t len, int kit, uint32_t v, uint32_t seed)
{
    step_t *tmp = song_vtmp;
    uint32_t i, h, n = len > NSTEP ? NSTEP : (len ? len : 1u), half = n / 2u ? n / 2u : 1u;
    int32_t last = -1;
    if (v == RV_NONE || v == RV_MUTE)
        return;
    memcpy(tmp, st, n * sizeof *st);
    for (i = 0; i < n; i++) {
        step_t s = tmp[i];
        h = (seed ^ (i + 1u) * 2654435761u) * 2246822519u;
        h ^= h >> 15;
        switch (v) {
        case RV_THIN:                                   /* the off-beats out (the 16ths between the 8ths) */
            if (i & 1u) { s.time = ST_REST; s.n = 0; s.hit = s.acc = 0; }
            break;
        case RV_FILL:                                   /* the last beat: every step plays (a roll into the next row) */
            if (i + 4u >= n) {
                if (kit) { s.hit |= (uint8_t)((tmp[n - 1u].hit | 2u) & ~1u); s.time = ST_NOTE; }   /* (lane 1 and the last
                                                         * step's, never the kick) */
                else if (last >= 0 && s.time != ST_NOTE) { memset(&s, 0, sizeof s); s.n = 1; s.time = ST_NOTE; s.vel = 100; s.note[0] = (uint8_t)last; }
            }
            break;
        case RV_HALF: s = tmp[i % half]; break;         /* the first half twice */
        case RV_REV: s = tmp[n - 1u - i]; if (s.time == ST_TIE) s.time = ST_NOTE; break;
        case RV_SHIFT: s = tmp[(i + n - (2u % n)) % n]; break;   /* an 8th late, round in LEN */
        case RV_OCTU: case RV_OCTD:
            if (!kit) for (uint32_t j = 0; j < s.n && j < 4u; j++) s.note[j] = (uint8_t)clamp(s.note[j] + (v == RV_OCTU ? 12 : -12), 0, 127);
            break;
        default: {                                      /* VAR 1..4: hits / notes moved, dropped, added */
            uint32_t amt = 40u + 30u * (v - RV_MUT1);   /* (of 256) */
            if (kit) {
                for (uint32_t l = 1; l < NLANE; l++)
                    if (((h >> (l * 3u)) & 255u) < amt / 2u) s.hit ^= (uint8_t)(1u << l);
                s.acc &= s.hit;
                s.time = s.hit || s.n ? ST_NOTE : ST_REST;
            } else if (s.time == ST_NOTE && s.n) {
                if ((i & 3u) && (h & 255u) < amt / 2u) { s.time = ST_REST; s.n = 0; }
                else if (((h >> 8) & 255u) < amt / 2u)
                    for (uint32_t j = 0; j < s.n && j < 4u; j++) s.note[j] = (uint8_t)clamp(s.note[j] + ((h >> 16) & 1u ? 12 : 7), 0, 127);
            } else if (s.time == ST_REST && (i & 1u) && last >= 0 && (h & 255u) < amt / 3u) {
                memset(&s, 0, sizeof s); s.n = 1; s.time = ST_NOTE; s.vel = 90; s.note[0] = (uint8_t)last;
            }
        } }
        if (s.time == ST_NOTE && s.n) last = s.note[0];
        st[i] = s;
    }
}

/* ---- the base: the tracks as edited, while parts play (song_chain.c song_base) */
static void song_base_begin(void)                     /* the tracks as they are become the base (none yet) */
{
    uint32_t k;
    if (song_base.on)
        return;
    for (k = 0; k < NTRK; k++) {
        memcpy(song_base.step[k], trk[k].step, sizeof song_base.step[k]);
        song_base.slen[k] = trk[k].p[P_SLEN];
        song_base.e0[k] = trk[k].p[P_E0];
        song_base.mute[k] = (uint8_t)trk[k].p[P_MUTE];
        song_base.part[k] = PART_ALL;
        song_base.var[k] = RV_NONE;
        song_base.ovr[k] = 0;
    }
    song_base.dxm = dx_mute;
    song_base.on = 1;
}
/* the edits of what track k plays back into the base: a plain part's (no VAR) into its page, the whole pattern's whole;
 * a varied one's are the variation's (let go). Its SLOT the track's own unless a row's is over it */
static void part_put_back(uint32_t k)
{
    const track_t *t = &trk[k];
    uint32_t p = song_base.part[k];
    if (!song_base.ovr[k])
        song_base.e0[k] = t->p[P_E0];
    if (song_base.var[k] != RV_NONE && song_base.var[k] != RV_MUTE)
        return;
    if (p >= PART_ALL || (uint32_t)song_base.slen[k] <= p * PART_STEPS) {   /* (the whole pattern played) */
        memcpy(song_base.step[k], t->step, sizeof song_base.step[k]);
        song_base.slen[k] = t->p[P_SLEN];
        return;
    }
    memcpy(&song_base.step[k][p * PART_STEPS], t->step, PART_STEPS * sizeof(step_t));
}
/* track k plays part `part` (0..3, PART_ALL) of the base, varied v, its SLOT `slot` (0 its own, else 1 + the value):
 * from its step 0 (seq_tick: chain.carry samples into it) */
static void part_win(uint32_t k, uint32_t part, uint32_t v, uint32_t slot, uint32_t seed)
{
    track_t *t = &trk[k];
    uint32_t len, o = part * PART_STEPS, n;
    part_put_back(k);
    len = (uint32_t)clamp(song_base.slen[k], 1, NSTEP);
    seq_release(t);
    if (part < PART_ALL && len > o) {                 /* the page (its steps up to LEN) */
        n = len - o < PART_STEPS ? len - o : PART_STEPS;
        memcpy(t->step, &song_base.step[k][o], n * sizeof(step_t));
    } else {                                          /* ALL, or LEN short of the page: the whole pattern */
        n = len;
        memcpy(t->step, song_base.step[k], sizeof t->step);
        part = PART_ALL;
    }
    t->p[P_SLEN] = (int16_t)n;
    if (v != RV_NONE && v != RV_MUTE)
        row_vary(t->step, n, t->eng_req == ENGI_DRUM, v, seed);
    if (slot && t->eng_req != ENGI_INPUT) {           /* (EXT: no slot of its own) */
        t->p[P_E0] = (int16_t)param_fit(param_desc_of(t->eng_req, P_E0), (int32_t)slot - 1);
        song_base.ovr[k] = 1;
    } else if (song_base.ovr[k]) {
        t->p[P_E0] = song_base.e0[k];
        song_base.ovr[k] = 0;
    }
    song_base.part[k] = (uint8_t)part;
    song_base.var[k] = (uint8_t)v;
    t->seq_idx = (uint16_t)(n - 1u);
    t->seq_pos = 0x7FFFFFFFu;
    t->ext = 0;
    t->rh_n = t->rskip_n = 0;
    t->rat_left = 0;
}
/* the base back as the music (song_poll, IRQ off; the ISR, ALL live): every track its whole pattern as edited; mutes:
 * the base's (the song's scenes undone) when `mutes` */
static void song_base_end(uint32_t mutes)
{
    uint32_t k;
    if (!song_base.on)
        return;
    for (k = 0; k < NTRK; k++) {
        track_t *t = &trk[k];
        part_put_back(k);
        memcpy(t->step, song_base.step[k], sizeof t->step);
        t->p[P_SLEN] = song_base.slen[k];
        t->p[P_E0] = song_base.e0[k];
        if (mutes)
            t->p[P_MUTE] = song_base.mute[k];
        if (t->seq_idx >= (uint32_t)t->p[P_SLEN])
            t->seq_idx = (uint16_t)(t->p[P_SLEN] - 1);
    }
    if (mutes)
        dx_mute_set(song_base.dxm);
    song_base.on = 0;
    live.cur = -1;
}
/* every track to part s (a live jump, 0..3; PART_ALL the base back), from its step 0 */
static void part_all(uint32_t s)
{
    uint32_t k;
    if (s >= PART_ALL) {
        song_base_end(0);
        for (k = 0; k < NTRK; k++) {
            seq_release(&trk[k]);
            trk[k].seq_idx = (uint16_t)(trk[k].p[P_SLEN] - 1);
            trk[k].seq_pos = 0x7FFFFFFFu;
            trk[k].ext = 0;
        }
    } else {
        song_base_begin();
        for (k = 0; k < NTRK; k++)
            part_win(k, s, RV_NONE, 0, 0);
        live.cur = (int8_t)s;
    }
    chain.applied = 1;
}

/* (JIANT) the scene in effect onto the row: its mutes; a row's own scene also the macros and the punch-in effects
 * (which nothing else sets) */
static void scene_apply(uint32_t row)
{
    const scene_t *s;
    uint32_t i;
    if (row >= CHAIN_ROWS)
        return;
    if (song_idx.scene[song_cur][row].on) {
        s = &song_idx.scene[song_cur][row];
        chain.scn = (uint8_t)(row + 1u);
        memcpy(macro_v, s->mac, sizeof macro_v);
        for (i = 0; i < 4u; i++)
            macro_v[i] &= 127u;
        scene_pfx = ((uint32_t)s->pfx << PF_OCTD) & PF_MIDI;
    } else if (chain.scn) {
        s = &song_idx.scene[song_cur][chain.scn - 1u];
    } else {
        for (i = 0; i < NTRK; i++)                    /* (no scene yet: the mutes as the song found them) */
            trk[i].p[P_MUTE] = song_base.mute[i];
        return;
    }
    for (i = 0; i < NTRK; i++)
        trk[i].p[P_MUTE] = (int16_t)(i < 4u ? (s->mute >> i) & 1u : (s->on >> (i - 3u)) & 1u);
    dx_mute_set((uint16_t)((dx_mute & ~DXG_ALL) | ((s->mute >> 4) & DXG_ALL)));
}
static void chain_apply(uint32_t r)                   /* the song's row r in */
{
    uint32_t k, part = chain.config.row[r].slot;
    chain.row = (uint8_t)r;
    chain.remaining = chain.config.row[r].bars;
    song_base_begin();
    for (k = 0; k < NTRK; k++) {
        uint32_t v = row_var(r, k);
        part_win(k, row_src(r, k, part), v, row_slot(r, k),
                 (song_cur + 1u) * 40503u ^ (r + 1u) * 104729u ^ (k + 1u) * 1299709u ^ v * 15485863u);
    }
    scene_apply(r);
    for (k = 0; k < NTRK; k++)                        /* ARRANGE 2's MUTE: over the scene, for the row */
        if (row_var(r, k) == RV_MUTE)
            trk[k].p[P_MUTE] = 1;
    live.cur = (int8_t)(part < PART_ALL ? (int32_t)part : -1);
    chain.applied = 1;
}

static void chain_run(void)                           /* the song from chain.row0 */
{
    chain.rec = song.rec;
    song.rec = 0;                                     /* a song plays, it does not record */
    chain.running = 1;
    chain.scn = 0;
    chain_apply(chain.row0 < chain.config.count ? chain.row0 : 0u);
}
static void chain_start(void)                         /* (seq_start) */
{
    chain.carry = 0;
    chain.bar_pos = 0;
    chain.armed_bar = 0;
    chain.fin = 0;
    if (!chain.armed)
        return;
    chain.armed = 0;
    chain_run();
}
static void chain_stop(void)                          /* (seq_stop) */
{
    chain.armed = 0;
    chain.armed_bar = 0;
    chain.hold = 0;
    live.req = -1;
    if (!chain.running)
        return;
    song.rec = chain.rec;
    chain.running = 0;
    scene_pfx = 0;                                    /* (a scene's punch-in effects end with the song) */
    chain.ended = 1;                                  /* (song_poll: the base back) */
}
static void chain_tick(uint32_t n)
{
    uint32_t bar;
    if (!song.playing)
        return;
    bar = chain_bar();
    chain.bar_pos += n;
    if (!bar || chain.bar_pos < bar)
        return;
    chain.bar_pos -= bar;                             /* (a bar is longer than a block) */
    chain.carry = chain.bar_pos;
    if (chain.armed_bar) {                            /* the song (from a row) on this bar */
        chain.armed_bar = 0;
        if (!chain.running)
            chain_run();
        else
            chain_apply(chain.row0 < chain.config.count ? chain.row0 : 0u);
        return;
    }
    if (chain.running) {
        uint32_t next = chain.row + !chain.hold;      /* (held: the same row again) */
        if (chain.remaining > 1u) {
            chain.remaining--;
            return;
        }
        if (next >= chain.config.count) {
            uint32_t e = SONG_END(&chain.config);
            if (!(e == SONG_FOREVER || (e >= 2u && chain.pass + 1u < e))) {   /* the song's end */
                chain.fin = 1;
                seq_stop();
                return;
            }
            if (chain.pass < 254u)
                chain.pass++;                         /* (its END: once more round) */
            next = 0;
        }
        chain_apply(next);
        return;
    }
    if (live.req >= 0) {                              /* a live jump */
        uint32_t s = (uint32_t)live.req;
        live.req = -1;
        song.rec = 0;                                 /* (a take does not run on into another part) */
        part_all(s);
    }
}
