/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (V10.9.00) USER KITS: a DRUM user preset carries the section's DRUM-X kit (up_fm6.c upk_*), against the NOR mock */
typedef struct {
    dx_lane_t kit[8];
    uint8_t lay[8], snd[8], tone, hands, mot[4], fml[8], frt[8];
    int16_t glue, gain, p[P_COUNT];
} kit_snap_t;

static void kit_snap(kit_snap_t *s)
{
    memset(s, 0, sizeof *s);
    memcpy(s->kit, dx_kit, sizeof dx_kit); memcpy(s->lay, dx_lay, 8); memcpy(s->snd, dx_snd, 8);
    s->tone = dx_tone; s->hands = dx_hands; s->glue = dx_glue; s->gain = dx_gain;
    memcpy(s->mot, dx_mot, 4); memcpy(s->fml, dx_fml, 8); memcpy(s->frt, dx_frt, 8);
    for (uint32_t i = 0; i < P_COUNT; i++) s->p[i] = param_kept(i) ? 0 : trk[0].p[i];
}

static void kit_scramble(void)                       /* another factory kit, everything else of the kit off */
{
    dx_kit_load(1);
    dx_tone = 0; dx_hands = 0; dx_glue = 0; dx_gain = 0;
    memset(dx_mot, 0, 4); memset(dx_fml, 0, 8); memset(dx_frt, 0, 8);
    trk[0].p[P_E1] = 10; trk[0].p[P_E3] = 120;
}

static uint32_t kit_render(void)                     /* a fixed groove on every lane from silence: FNV of the samples */
{
    static int32_t blk[CTL];
    static const uint8_t NOTES[8] = {36, 38, 39, 42, 46, 45, 37, 56};
    static track_t base, keep;
    static int have;
    uint32_t h = 2166136261u, b, k, e = 0;
    if (!have) { base = trk[0]; have = 1; }          /* every render from the same track state, the kit's values its own */
    keep = trk[0];
    trk[0] = base;
    memcpy(trk[0].p, keep.p, sizeof keep.p);
    trk[0].engine = trk[0].eng_req = keep.eng_req;
    memset(drum_kit, 0, sizeof drum_kit); memset(dx_core, 0, sizeof dx_core); memset(dx_pcur, 0, sizeof dx_pcur);
    memset(glue_g, 0, sizeof glue_g); dx_mot_v = 0; dx_in_tch = dx_in_rat = 0;
    rng_state = 0x1234567u; dx_mot_rng = 0x9E3779B9u;
    for (b = 0; b < 64u; b++) track_render(&trk[0], blk, CTL);
    for (b = 0; b < 640u; b++) {
        if (b % 40u == 0u) trk_note_on(&trk[0], NOTES[(b / 40u) % 8u], 100);
        if (b % 40u == 20u) trk_note_off(&trk[0], NOTES[(b / 40u) % 8u]);
        memset(blk, 0, sizeof blk);
        track_render(&trk[0], blk, CTL);
        for (k = 0; k < CTL; k++) { h = (h ^ (uint32_t)blk[k]) * 16777619u; e |= blk[k] != 0; }
    }
    trk[0] = keep;
    return e ? h : 0u;
}

static int drum_kit_user_test(void)
{
    int bad = 0;
    kit_snap_t a, b, now;
    uint32_t ra, ra2, rb, total, pos;
    char nm[16];
    reset(); upf_empty();
    song.sel = 0;
    set_engine_of(&trk[0], ENGI_DRUM); trk[0].engine = ENGI_DRUM;
    set_engine_of(&trk[1], ENGI_ANALOG); trk[1].engine = ENGI_ANALOG;
    dx_kit_load(3);                                  /* a factory kit, then a few of everything turned */
    dx_kit[0].mode |= DX_DRIVE; dx_kit[2].a[DXP_DECAY] = 99; dx_kit[7].b[DXP_COLOR] = 127; dx_kit[4].b[DXP_PITCH] = 1;
    dx_lay[1] = 0x35; dx_snd[0] = (2u << 6) | 20u; dx_snd[6] = 0xFF; dx_tone = 0x47; dx_hands = 5; dx_glue = 9; dx_gain = 7;
    dx_mot[XM_RATE] = 3; dx_mot[XM_DPTH] = 90; dx_mot[XM_SHPE] = 2; dx_mot[XM_RAND] = 40;
    dx_fml[4] = 33; dx_frt[4] = 17; dx_fml[7] = 48; dx_frt[0] = 23;
    trk[0].p[P_E0] = 30; trk[0].p[P_E1] = 80; trk[0].p[P_E5] = 44;
    kit_snap(&a);
    ra = kit_render();
    ra2 = kit_render();
    bad += check("USER KIT: the render is deterministic and sounds", ra && ra == ra2);
    bad += check("USER KIT: SAVE > USER on a DRUM track stores the kit beside the record",
                 !up_store(0, "MY KIT") && up_used(0) && up_rec(0)->engine == ENGI_DRUM && ((upf.used >> 0) & 1u));
    kit_scramble();
    kit_snap(&now);
    bad += check("  .. the sounds changed (another kit, the rest off)", memcmp(&now, &a, sizeof a) != 0 && kit_render() != ra);
    bad += check("  .. LOAD restores every value of the kit and the sound", !up_load(0) && (kit_snap(&now), !memcmp(&now, &a, sizeof a)));
    bad += check("  .. and renders identically", kit_render() == ra);
    eng_list_pos(&total);
    pos = eng_list_pos(&total);
    bad += check("  .. listed after the factory kits (EDIT KNOB 2), as the current one",
                 total == preset_shown(ENGI_DRUM) + 1u && pos == preset_shown(ENGI_DRUM) && trk[0].user == 1u);
    kit_scramble();
    memset(up_bank, 0, sizeof up_bank); memset(&upf, 0, sizeof upf);
    up_boot();                                       /* a power cycle: RAM lost, the stores read from the NOR */
    bad += check("USER KIT: survives a power cycle (NOR), loads exactly",
                 !up_load(0) && (kit_snap(&now), !memcmp(&now, &a, sizeof a)) && kit_render() == ra);
    bad += check("USER KIT: a rename keeps the kit", !up_rename(0, "RENAMED") && (kit_scramble(), !up_load(0)) &&
                 (kit_snap(&now), !memcmp(&now, &a, sizeof a)));
    dx_kit[5].b[DXP_DECAY] = 11; dx_lay[5] = 0x0F; dx_gain = 12; trk[0].p[P_E2] = 3;   /* overwrite slot 1 */
    kit_snap(&b);
    rb = kit_render();
    bad += check("USER KIT: overwrite", !up_store(0, "KIT B") && rb != ra);
    kit_scramble();
    memset(up_bank, 0, sizeof up_bank); memset(&upf, 0, sizeof upf);
    up_boot();
    bad += check("  .. the new kit after a power cycle, not the old", !up_load(0) &&
                 (kit_snap(&now), !memcmp(&now, &b, sizeof b)) && kit_render() == rb);
    bad += check("USER KIT: the automatic name KIT nn", !up_store(1, 0) && (up_name(1, nm), !strcmp(nm, "KIT 02")));
    {   /* a DRUM preset of before (no kit beside it: UP_PUT from an editor): the section's kit untouched */
        up_rec_t legacy = *up_rec(0);
        kit_scramble(); kit_snap(&b);
        bad += check("USER KIT: a DRUM preset of before loads as it did (the kit untouched)",
                     !up_put(5, &legacy) && !up_load(5) && (kit_snap(&now), !memcmp(now.kit, b.kit, sizeof b.kit) &&
                     !memcmp(now.lay, b.lay, 8) && now.gain == b.gain));
    }
    {   /* the kit is the section's: another DRUM track's stays (as a factory kit's) */
        set_engine_of(&trk[1], ENGI_DRUM); trk[1].engine = ENGI_DRUM;
        kit_scramble(); kit_snap(&b);
        bad += check("USER KIT: another DRUM track plays: the section's kit kept",
                     !up_load(0) && (kit_snap(&now), !memcmp(now.kit, b.kit, sizeof b.kit)));
        set_engine_of(&trk[1], ENGI_ANALOG); trk[1].engine = ENGI_ANALOG;
    }
    {   /* projects: a project's kit loads as saved, whatever the user kits */
        kit_scramble(); dx_kit[3].a[DXP_NOISE] = 77; dx_gain = 4;
        kit_snap(&b);
        bad += check("USER KIT: a project saved with its kit", !project_save(1));
        up_load(0);
        project_load(1);
        kit_snap(&now);
        bad += check("  .. loads its own kit, not the user kit loaded since", !memcmp(now.kit, b.kit, sizeof b.kit) &&
                     !memcmp(now.lay, b.lay, 8) && now.gain == 4);
    }
    bad += check("USER KIT: erase", !up_put(0, 0) && !up_used(0) && up_load(0) == 1);
    {   /* another engine's payload is never read as a kit, a kit never as FM6 */
        uint8_t pk[FM6_PACKED];
        bad += check("USER KIT: payload types not confused", upf_get(1, pk) && !upf_lyric(1)[0]);
    }
    return bad;
}
