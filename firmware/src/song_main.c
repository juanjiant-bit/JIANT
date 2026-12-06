/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
 * JIANT (FELUCCA TONIC): the song's design inspired by SLOOP 2.4.1's (Andre Rezemini, isod89/sloop-fm1, GPL-3.0),
 * written anew on Felucca's song chain state (song_chain.c). (JIANT EAR) the light song. */
/* The song, the main loop's part (song_chain.c: what it is). Included by project.c. */
static uint8_t song_idx_dirty;                    /* the index changed (rows, scenes), not in flash yet */
static uint32_t song_idx_t;                       /* .. since (fm1_ms): written once the rows rest a while */

static void song_rows_fix(chain_config_t *c)      /* a song's rows as chain_config takes them */
{
    if (!chain_valid(c))
        chain_defaults(c);
}
/* persist_boot: the index from flash (none or broken: song 1, no rows). Versions 1..4 (JIANT FM, EAR before the light
 * song: the same layout, a part each since) taken with what they lack empty */
static void song_index_load(void)
{
    uint32_t k;
#if FELUCCA_FLASH
    int n = st_load(OBJ_SONGIDX, &song_idx, sizeof song_idx);
    if (song_idx.magic == SONG_MAGIC && song_idx.cur < NSONG_IDX &&
        ((song_idx.version == SONG_IDX_V && n == (int)sizeof song_idx) ||
         (song_idx.version == 4u && n == (int)__builtin_offsetof(song_index_t, tslot)) ||
         (song_idx.version == 3u && n == (int)__builtin_offsetof(song_index_t, tvar)) ||
         (song_idx.version == 2u && n == (int)__builtin_offsetof(song_index_t, tsrc)) ||
         (song_idx.version == 1u && n == (int)__builtin_offsetof(song_index_t, scene)))) {
        if (song_idx.version == 1u)
            memset(song_idx.scene, 0, sizeof song_idx.scene);
        if (song_idx.version < 3u)
            memset(song_idx.tsrc, 0, sizeof song_idx.tsrc);
        if (song_idx.version < 4u)
            memset(song_idx.tvar, 0, sizeof song_idx.tvar);
        if (song_idx.version < 5u)
            memset(song_idx.tslot, 0, sizeof song_idx.tslot);
        song_idx.version = SONG_IDX_V;
        for (k = 0; k < NSONG_IDX; k++)
            song_rows_fix(&song_idx.rows[k]);
        song_cur = song_idx.cur < NSONG ? song_idx.cur : 0u;
        return;
    }
#endif
    memset(&song_idx, 0, sizeof song_idx);
    song_idx.magic = SONG_MAGIC;
    song_idx.version = SONG_IDX_V;
    for (k = 0; k < NSONG_IDX; k++)
        chain_defaults(&song_idx.rows[k]);
    song_cur = 0;
}
static void song_index_boot(void)                 /* persist_boot, after: the current song's rows */
{
    char b[PROJ_NAME_LEN + 1u];
    chain_config = song_idx.rows[song_cur];
    song_mode_restore();
    song_stored = (uint8_t)lib_scan(song_cur, b);
}
/* the current song's name, else SONG n (b: PROJ_NAME_LEN + 1 bytes) */
static void song_name(char *b)
{
    str_cpy(b, proj_name, PROJ_NAME_LEN + 1u);
    if (!b[0]) {
        str_cpy(b, "SONG ", PROJ_NAME_LEN + 1u);
        b[5] = (char)('1' + song_cur);
        b[6] = 0;
    }
}

/* PARTS / TIMELINE: part s's tracks that play (steps on its page, or a short pattern's; not muted: bit k). The music
 * as edited (song_base while parts play) */
static uint32_t part_scan(uint32_t s)
{
    uint32_t k, i, m = 0;
    for (k = 0; k < NTRK; k++) {
        const step_t *st = song_base.on ? song_base.step[k] : trk[k].step;
        uint32_t len = (uint32_t)clamp(song_base.on ? song_base.slen[k] : trk[k].p[P_SLEN], 1, NSTEP);
        uint32_t a = s < PART_ALL && len > s * PART_STEPS ? s * PART_STEPS : 0u;
        uint32_t b = s < PART_ALL && len > s * PART_STEPS ? (a + PART_STEPS < len ? a + PART_STEPS : len) : len;
        for (i = a; i < b && st[i].time != ST_NOTE; i++) {}
        if (i < b && !(song_base.on ? song_base.mute[k] : trk[k].p[P_MUTE]))
            m |= 1u << k;
    }
    return m;
}
static int part_used(uint32_t s) { return part_scan(s) != 0; }

/* Main loop only: PLAY the song from row r0. 0 = armed, 1 = no rows, 2 = busy */
static uint32_t chain_prepare_at(uint32_t r0)
{
    if (transport_busy())
        return 2;
    if (!chain_valid(&chain_config) || r0 >= chain_config.count)
        return 1;
    fm1_irq_off();
    chain.config = chain_config;
    chain.row0 = (uint8_t)r0;
    chain.pass = 0;
    chain.ended = 0;
    chain.armed = 1;
    fm1_irq_on();
    transport_req = 1;
    return 0;
}
/* what plays stops being the song (the parts it brought play on, the mutes its scenes set too; the song's REC arming
 * back); a live jump asked for forgotten */
static void chain_cut(void)
{
    fm1_irq_off();
    if (chain.running) {
        song.rec = chain.rec;
        scene_pfx = 0;
    }
    chain.running = 0;
    chain.armed_bar = 0;
    chain.hold = 0;
    live.req = -1;
    fm1_irq_on();
}
/* the song from row r (PARTS' OCT-, TIMELINE's PLAY): playing, on the next bar; stopped, now. hold: that row round and
 * round until PLAY lets it go (tl_play). 0 done */
static int chain_goto(uint32_t r, uint32_t hold)
{
    if (!song.playing) {
        uint32_t rc = chain_prepare_at(r);
        if (rc) {
            ui_message(rc == 1u ? "ADD A SONG ROW" : "STOP FIRST");
            return 1;
        }
    } else {
        if (r >= chain_config.count || !chain_valid(&chain_config)) { ui_message("ADD A SONG ROW"); return 1; }
        fm1_irq_off();
        chain.config = chain_config;
        chain.row0 = (uint8_t)r;
        chain.pass = 0;
        live.req = -1;
        chain.armed_bar = 1;                          /* (chain_tick: on the next bar) */
        fm1_irq_on();
    }
    chain.hold = (uint8_t)hold;
    return 0;
}
/* the song layer (ui_layer.c), main loop: every track to part s (0..3; the part playing again, or PART_ALL: the whole
 * patterns), on the next bar (stopped: now). 0 done */
static int section_jump(uint32_t s)
{
    char b[12] = "A";
    if (chain.running) {
        ui_message("STOP THE SONG FIRST");
        return 1;
    }
    if (s < PART_ALL && live.cur == (int8_t)s)
        s = PART_ALL;                                 /* (the part again: ALL) */
    if (s < PART_ALL && !part_used(s)) {
        b[0] = (char)('A' + s);
        ui_say(b, " IS EMPTY");
        return 1;
    }
    str_cpy(b, str_nth(PART_NAME, s > PART_ALL ? PART_ALL : s), sizeof b);
    if (!song.playing) {
        fm1_irq_off();
        part_all(s);
        fm1_irq_on();
        ui_say("PART ", b);
        return 0;
    }
    live.req = (int8_t)s;
    ui_say(b, " NEXT BAR");
    return 0;
}
/* project_capture (under its motion_guard: IRQs off): the music as edited (the base and what plays of it) into p */
static void song_base_into(project_t *p)
{
    uint32_t k;
    if (!song_base.on)
        return;
    for (k = 0; k < NTRK; k++) {
        part_put_back(k);
        memcpy(p->t[k].step, song_base.step[k], sizeof p->t[k].step);
        p->t[k].p[P_SLEN] = song_base.slen[k];
        p->t[k].p[P_E0] = song_base.e0[k];
        if (chain.running)
            p->t[k].p[P_MUTE] = song_base.mute[k];
    }
    if (chain.running)
        p->dx_mute = song_base.dxm;
}

/* (JIANT) the index changed outside the rows (a scene): into flash as the rows go (song_poll) */
static void song_idx_touch(void)
{
    song_idx_dirty = 1;
    song_idx_t = fm1_ms;
}
/* the index into flash (the songs' rows, the current song): 0 done (or no flash) */
static int song_index_save(void)
{
    song_idx.rows[song_cur] = chain_config;
    song_idx.cur = song_cur;
#if FELUCCA_FLASH
    if (flash_ok && st_save(OBJ_SONGIDX, &song_idx, sizeof song_idx))
        return 1;
#endif
    song_idx_dirty = 0;
    return 0;
}

/* the music stops being a saved song's (GEN, CLEAR): SAVE says where it goes */
static int song_draft_begin(void)
{
    if (transport_busy()) { ui_message("STOP TO GENERATE"); return 1; }
    song_draft = 1;
    dice_secs = 0;
    fm1_irq_off();
    live.cur = live.req = -1;
    song_base.on = 0;
    fm1_irq_on();
    proj_cur = PROJ_NO_SLOT; proj_name[0] = 0;
    proj_wire_gen++;
    return 0;
}

/* song n from flash: 0 stored (proj_scratch holds it), 1 none, 2 an old one */
static int song_fetch(uint32_t n)
{
#if FELUCCA_FLASH
    int len;
    if (!flash_ok || n >= NSONG)
        return 1;
    len = st_load(song_obj(n), &proj_wire, sizeof proj_wire);
    if (!proj_import(&proj_scratch, &proj_wire, len))
        return proj_sl_found == 2 || proj_old(&proj_wire, len) ? 2 : 1;
    proj_bound(&proj_scratch);
    return 0;
#else
    (void)n;
    return 1;
#endif
}

#include "song_save.c"

/* song n in, stopped only: its rows, and (load) its music; else (SAVE > PROJECT) the music stays as it is, to be saved
 * into n. 0 done */
static int song_switch(uint32_t n, int load)
{
    char nm[PROJ_NAME_LEN + 1u];
    int rc = 1;
    if (n >= NSONG || (n == song_cur && !song_draft && !load))
        return 1;
    if (transport_busy()) {
        ui_message(load ? "STOP TO CHANGE SONG" : "STOP TO CHANGE PROJECT");
        return 1;
    }
    if (load && (rc = song_fetch(n)) == 2) {
        ui_message("OLD PROJECT: OPEN IN STUDIO");
        return 1;
    }
    song_idx.rows[song_cur] = chain_config;
    song_cur = (uint8_t)n;
    chain_config = song_idx.rows[n];
    if (song_index_save())                            /* (failed: written again by song_poll) */
        song_idx_touch();
    ui.song_row = 0;
    if (load && !rc && !project_restore_runtime(&proj_scratch)) {
        song_draft = 0;
        proj_cur = 0;
    } else if (load) {                                /* an empty song: the music stays, saved into it by SAVE */
        fm1_irq_off();
        song_base_end(0);
        fm1_irq_on();
    }
    song_mode_restore();
    song_stored = (uint8_t)lib_scan(n, nm);
    sv_ok = 0;
    proj_wire_gen++;
    ui.force = 1;
    song_name(nm);
    {
        char b[12] = "SONG  ";
        b[5] = (char)('1' + n);
        ui_say(b, nm);
    }
    return 0;
}
static int song_select(uint32_t n) { return song_switch(n, 1); }   /* (the song layer's KNOB 1, LIBRARY's LOAD) */
static int song_open(uint32_t n) { return song_switch(n, 0); }     /* (SAVE > PROJECT's KNOB 1) */

/* Main loop, each pass: the screen after a row; the music back after the song; the rows into flash once at rest */
static void song_poll(void)
{
    if (chain.applied) {
        chain.applied = 0;
        sync_reload = 1;
        ui.force = 1;
    }
    if (chain.ended && !song.playing) {
        uint32_t fin = chain.fin;
        chain.ended = 0;
        chain.fin = 0;
        fm1_irq_off();
        song_base_end(1);
        fm1_irq_on();
        ui.force = 1;
        sync_reload = 1;
        if (fin)
            ui_message("SONG END");
    }
    chain_config.rsv[2] = SONG_MODE_TAG | (live.mode ? 1u : 0u);
    if (memcmp(&chain_config, &song_idx.rows[song_cur], sizeof chain_config)) {   /* the rows or PLAY mode changed */
        song_idx.rows[song_cur] = chain_config;
        song_idx_touch();
    }
#if FELUCCA_FLASH
    if (song_idx_dirty && flash_ok && !transport_busy() && (uint32_t)(fm1_ms - song_idx_t) >= 2000u &&
        song_index_save())
        song_idx_t = fm1_ms;                          /* (failed: tried again later) */
#else
    song_idx_dirty = 0;
#endif
}
