/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (JIANT EAR) SAVE > PROJECT > SAVE, ERASE: a song is one flash object (storage.c song_obj) and its rows in the index.
 * Main loop, stopped only (a flash erase silences the audio). The object has the storage layer's A/B protection; the
 * object and the index are two writes (a power cut between: the song saved, its rows the ones before). */

/* the music now (its parts as edited: song_base_into), named `name` (0: its own), into song target; the rows, scenes,
 * parts, variations and slots of the song open become target's. 0 saved */
static __attribute__((noinline)) int song_save_as(uint32_t target, const char *name)
{
    project_t *p = &proj_scratch;
    char b[4];
    if (transport_busy()) { ui_message("STOP TO SAVE"); return 1; }
    if (target >= NSONG) { ui_message("CHOOSE ANOTHER PROJECT"); return 1; }
#if FELUCCA_FLASH
    if (!flash_ok) { ui_message("NO FLASH: NOT SAVED"); return 1; }
#endif
    if (!chain_valid(&chain_config)) { ui_message("INVALID ARRANGEMENT"); return 2; }
    project_capture(p);
    p->chain = chain_config;
    p->chain.rsv[1] = 0;
    p->chain.rsv[2] = SONG_MODE_TAG | (live.mode ? 1u : 0u);
    if (!proj_name_pack(p, name)) return 2;
#if FELUCCA_FLASH
    if (st_save(song_obj(target), &proj_wire, sizeof proj_wire)) { ui_message("SAVE ERROR: RETRY"); return 2; }
    (void)st_save(OBJ_AUTOSAVE, &proj_wire, sizeof proj_wire);   /* (RESTORE LAST: this music, not one before) */
#endif
    if (target != song_cur) {                         /* the rows go with the music */
        song_idx.rows[target] = chain_config;
        memcpy(song_idx.scene[target], song_idx.scene[song_cur], sizeof song_idx.scene[target]);
        memcpy(song_idx.tsrc[target], song_idx.tsrc[song_cur], sizeof song_idx.tsrc[target]);
        memcpy(song_idx.tvar[target], song_idx.tvar[song_cur], sizeof song_idx.tvar[target]);
        memcpy(song_idx.tslot[target], song_idx.tslot[song_cur], sizeof song_idx.tslot[target]);
    }
    song_cur = (uint8_t)target;
    song_draft = 0;
    song_stored = 1;
    proj_name_get(proj_name, (const uint8_t *)p->name);
    proj_cur = 0;
    if (song_index_save()) { song_idx_touch(); ui_message("SAVE INDEX ERROR: RETRY"); return 2; }
    proj_wire_gen++;
    fmt_int(b, (int32_t)target + 1);
    ui_say("SAVED SONG ", b);
    ui.force = 1;
    return 0;
}

/* song target erased (its object and its rows); `parts` (bit s: part s) instead: those pages of the music emptied
 * (the open song only, in RAM: SAVE keeps it). 0 done */
static int song_erase_parts(uint32_t target, uint32_t parts)
{
    uint32_t k, s;
    if (target >= NSONG || transport_busy()) { ui_message("STOP TO ERASE"); return 1; }
    if (parts) {
        if (target != song_cur) return 1;
        fm1_irq_off();
        song_base_end(0);
        for (k = 0; k < NTRK; k++)
            for (s = 0; s < PART_ALL; s++)
                if ((parts >> s) & 1u)
                    for (uint32_t i = s * PART_STEPS; i < (s + 1u) * PART_STEPS; i++)
                        { memset(&trk[k].step[i], 0, sizeof(step_t)); trk[k].step[i].time = ST_REST; }
        fm1_irq_on();
        ui.force = 1;
        ui_message("PART ERASED");
        return 0;
    }
#if FELUCCA_FLASH
    if (!flash_ok) { ui_message("NO FLASH: NOT ERASED"); return 1; }
    if (st_save(song_obj(target), 0, 0)) { ui_message("ERASE ERROR: RETRY"); return 2; }
#endif
    chain_defaults(&song_idx.rows[target]);
    memset(song_idx.scene[target], 0, sizeof song_idx.scene[target]);
    memset(song_idx.tsrc[target], 0, sizeof song_idx.tsrc[target]);
    memset(song_idx.tvar[target], 0, sizeof song_idx.tvar[target]);
    memset(song_idx.tslot[target], 0, sizeof song_idx.tslot[target]);
    if (target == song_cur) {                         /* the open song: its music goes too */
#if FELUCCA_FLASH
        (void)st_save(OBJ_AUTOSAVE, 0, 0);
#endif
        chain_config = song_idx.rows[target];
        live.mode = 0;
        fm1_irq_off();
        song_base.on = 0;
        live.cur = live.req = -1;
        fm1_irq_on();
        system_init();
        proj_cur = PROJ_NO_SLOT;
        song_stored = 0;
        ui.song_row = 0;
    }
    if (song_index_save()) song_idx_touch();
    proj_wire_gen++; ui.force = 1;
    ui_message("PROJECT ERASED");
    return 0;
}
