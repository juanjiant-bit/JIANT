/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (JIANT EAR) The recordings kept: the flash bank, and the REC pages' DO (smp.c, smp_rec.c, ear.c).
 *
 * THE BANK: 0xD0000..0xD7FFF (the user wavetables' 32 KB in JIANT FM: WAVE is gone), above the second code segment
 * (0xC8000..0xCFFFF, the update loader's, untouched). 0xD0000 its directory (each slot's place, length, rate, root and
 * name, a CRC of the data), 0xD1000..0xD7FFF the data: the arena's recordings as they are in RAM, end to end, up to
 * 28 KB (a slot that does not fit whole stays unsaved, in RAM, until a RESET makes room). SAVE writes it (stopped only:
 * the audio is silent while a sector erases); power-on reads it back into the arena (smp_bank_load: never played from
 * the flash itself, which reads through the decryption outside the plain window, hal/fm1_xip.h).
 *
 * DO (EDIT 4 > DO, any of EAR's engines): REC arms the recorder into the engine's slot (SAMPLER and GRAIN: SLOT, GRAIN
 * on LIVE the slot 16; DRUM-S and EXT: TARGET) from SRC, BARS long, at RATE; SAVE the bank; RESET the slot its factory
 * sample. The knob goes back to "-" once done (smp_poll, the main loop). */
#define SB_DIR 0xD0000u
#define SB_DATA 0xD1000u
#define SB_SIZE (7u * 4096u)
#define SB_MAGIC 0x53524145u                            /* "EARS" */
typedef struct {
    uint32_t off;                                       /* in the data, bytes */
    uint16_t fr;
    uint8_t sh, root;
    char nm[6];
    uint8_t used, rsv;
} sb_ent_t;
typedef struct {
    uint32_t magic, len, crc, dcrc;                     /* the data's length and CRC; the directory's CRC (dcrc 0 in it) */
    sb_ent_t e[SMP_N];
} sb_dir_t;
_Static_assert(sizeof(sb_ent_t) == 16u && sizeof(sb_dir_t) == 16u + 16u * SMP_N, "the bank's directory");
static sb_dir_t sb_dir;

#if FELUCCA_FLASH
_Static_assert(FL_STORE_OK(SB_DIR, 0x8000u), "the sample bank: inside the store's flash, outside the code");
static uint32_t sb_crc(void)
{
    uint32_t c;
    sb_dir.dcrc = 0;
    c = st_crc32(&sb_dir, sizeof sb_dir);
    return c;
}
/* the arena's recordings -> the flash (main loop, stopped). 0 done */
static int smp_bank_save(void)
{
    uint32_t k, len = 0, a, rc = 0;
    memset(&sb_dir, 0, sizeof sb_dir);
    for (k = 0; k < SMP_N; k++) {                       /* the slots that fit whole */
        smp_t *s = &smp[k];
        uint32_t o, b;
        if (!s->user)
            continue;
        o = (uint32_t)(s->d - smp_arena);
        b = smp_bytes(s);
        if (o + b > SB_SIZE)
            continue;
        sb_dir.e[k].off = o;
        sb_dir.e[k].fr = s->fr;
        sb_dir.e[k].sh = s->sh;
        sb_dir.e[k].root = s->root;
        memcpy(sb_dir.e[k].nm, s->nm, sizeof sb_dir.e[k].nm);
        sb_dir.e[k].used = 1;
        if (o + b > len)
            len = o + b;
    }
    sb_dir.magic = SB_MAGIC;
    sb_dir.len = len;
    sb_dir.crc = st_crc32(smp_arena, len);
    for (a = 0; a < len && !rc; a += 4096u) {           /* the data, a sector at a time */
        uint32_t n = len - a < 4096u ? len - a : 4096u;
        rc = (uint32_t)st_erase(SB_DATA + a);
        if (!rc)
            rc = (uint32_t)st_prog(SB_DATA + a, smp_arena + a, n);
    }
    if (rc)
        return (int)rc;
    sb_dir.dcrc = sb_crc();
    if (st_erase(SB_DIR) || st_prog(SB_DIR, &sb_dir, sizeof sb_dir))
        return -1;
    for (k = 0; k < SMP_N; k++)
        smp[k].saved = sb_dir.e[k].used;
    return 0;
}
/* power-on: the bank into the arena, its slots on it */
static void smp_bank_load(void)
{
    uint32_t k, c;
    if (!flash_ok || st_read(SB_DIR, &sb_dir, sizeof sb_dir) || sb_dir.magic != SB_MAGIC || sb_dir.len > SB_SIZE ||
        sb_dir.len > SMP_ARENA)
        return;
    c = sb_dir.dcrc;
    if (sb_crc() != c)
        return;
    if (st_read(SB_DATA, smp_arena, sb_dir.len) || st_crc32(smp_arena, sb_dir.len) != sb_dir.crc)
        return;
    for (k = 0; k < SMP_N; k++) {
        const sb_ent_t *e = &sb_dir.e[k];
        smp_t *s = &smp[k];
        if (!e->used || !e->fr || e->fr > SMP_MAXFR || e->fr % SMP_BLK || e->off + (uint32_t)e->fr / SMP_BLK * SMP_BB >
            sb_dir.len)
            continue;
        s->d = smp_arena + e->off;
        s->fr = e->fr;
        s->sh = (uint8_t)(e->sh % 3u);
        s->root = e->root;
        s->user = 1;
        s->saved = 1;
        memcpy(s->nm, e->nm, sizeof s->nm);
        s->nm[sizeof s->nm - 1u] = 0;
    }
    smp_top = sb_dir.len;
}
#else
static int smp_bank_save(void) { return -1; }
static void smp_bank_load(void) {}
#endif

/* the slot an engine's REC records into */
static uint32_t ear_target(const track_t *t)
{
    switch (t->eng_req) {
    case ENGI_DRUM: return (uint32_t)ear_x(t, DRUMS_X, 3);
    case ENGI_INPUT: return (uint32_t)ear_x(t, EXT_X, 3);
    case ENGI_GRAIN: return (uint32_t)clamp(t->p[P_E0], 0, 15);   /* (LIVE: the slot 16) */
    default: return (uint32_t)clamp(t->p[P_E0], 0, 15);
    }
}

/* the main loop: a recording done, the pages' DO, the extras in their ranges */
static void smp_poll(void)
{
    uint32_t i, k;
    if (smp_rec_take())
        ui_message("REC DONE");
    for (i = 0; i < NTRK; i++) {
        track_t *t = &trk[i];
        const engine_t *e = ENGINES[eng_idx(t->eng_req)];
        int32_t d;
        if (!e->xd)
            continue;
        for (k = 0; k < 8u; k++)                        /* (a value another engine left: in range, the pages' names) */
            if (t->p[EAR_X[k]] < e->xd[k].min || t->p[EAR_X[k]] > e->xd[k].max)
                t->p[EAR_X[k]] = e->xd[k].def;
        d = t->p[EAR_X[EX_DO]];
        if (d == DO_NONE || i >= trk_live)
            continue;
        t->p[EAR_X[EX_DO]] = DO_NONE;
        switch (d) {
        case DO_REC:
            smp_rec_arm(ear_target(t), (uint32_t)ear_x(t, e->xd, EX_SRC), (uint32_t)ear_x(t, e->xd, EX_BARS),
                        (uint32_t)ear_x(t, e->xd, EX_RATE), i);
            ui_message(srec.st == RQ_OFF ? "NO ROOM: RESET A SLOT" : song.playing ? "REC AT NEXT BAR" : "RECORDING");
            break;
        case DO_SAVE:
            if (song.playing || srec.st != RQ_OFF)
                ui_message("STOP TO SAVE");
            else
                ui_message(smp_bank_save() ? "SAVE FAILED" : "SAMPLES SAVED");
            break;
        case DO_RESET:
            if (smp_rec_busy(ear_target(t)))
                srec.st = RQ_OFF;
            smp_free(ear_target(t));
            ui_message("SLOT RESET");
            break;
        default:
            break;
        }
    }
}
