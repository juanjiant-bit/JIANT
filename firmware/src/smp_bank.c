/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (V10.9.73) SAMPLER's recordings kept: the flash bank, and its pages' DO (JIANT EAR beta128 smp_bank.c, cut down).
 *
 * THE BANK (FELUCCA_SAMPLER 1; 2: songs 3 .. 6's, 0xA8000..0xC7FFF, 128 KB; 3: the user wavetables', 0xD0000..0xD7FFF,
 * 32 KB): songs 5 and 6's flash, 0xB8000..0xC7FFF, 64 KB (storage.c ST_OBJ_SMP: no song object there in a SAMPLER
 * firmware). 0xB8000 its directory (each slot's place, length, rate, format, root and name; the data's CRC, its own),
 * 0xB9000..0xC7FFF the data, 60 KB: ~2.8 s of 8-bit at 22 kHz, ~4.5 s of ADPCM. The slots it holds play from it IN
 * PLACE, through the plain XIP window: no RAM spent on them, the arena free again for recording. A firmware without
 * SAMPLER finds no song there (no commit record: smp data is none), songs 5 and 6 empty, the samples gone at its first
 * save of those songs.
 *
 * SAVE (stopped only: the audio is silent while a sector erases) writes the bank anew: the directory erased first (a
 * power cut meanwhile: an empty bank, never a wrong one), then the slots it keeps (the bank's own, end to end, moved
 * down over the ones RESET left, in their order; then the arena's recordings, as many as fit), a sector at a time
 * through a 4 KB bounce (proj_scratch: main-loop work, never the audio's), then the directory. The arena's recordings
 * saved move to the bank (their slots play from the flash), the arena empties. */
#if FELUCCA_SAMPLER == 3
#define SB_DIR 0xD0000u                                 /* (the user wavetables' flash: their tables and directory) */
#define SB_END 0xD8000u
#elif FELUCCA_SAMPLER == 2
#define SB_DIR 0xA8000u                                 /* (songs 3 .. 6's) */
#define SB_END 0xC8000u
#else
#define SB_DIR 0xB8000u                                 /* (songs 5, 6's) */
#define SB_END 0xC8000u
#endif
#define SB_DATA (SB_DIR + 0x1000u)
#define SB_SIZE (SB_END - SB_DATA)
#define SB_MAGIC 0x31534D4Au                            /* "JMS1" */
typedef struct {
    uint32_t off;                                       /* in the data, bytes */
    uint16_t fr;
    uint8_t sh, root;
    char nm[6];
    uint8_t used, fmt;
} sb_ent_t;
typedef struct {
    uint32_t magic, len, crc, dcrc;                     /* the data's length and CRC; the directory's CRC (dcrc 0 in it) */
    sb_ent_t e[SMP_N];
} sb_dir_t;
_Static_assert(sizeof(sb_ent_t) == 16u && sizeof(sb_dir_t) == 16u + 16u * SMP_N, "the bank's directory");
static sb_dir_t sb_dir __attribute__((section(".pool")));

#if FELUCCA_FLASH
_Static_assert(FL_STORE_OK(SB_DIR, SB_END - SB_DIR), "the sample bank: inside the store's flash, outside the code");
_Static_assert(FELUCCA_SAMPLER == 3 ? SB_DIR == FL_SAMPLES + FL_SAMPLES_SIZE / 2u && SB_END == FL_SAMPLES + FL_SAMPLES_SIZE :
               SB_DIR == 0xA0000u + (NSONG_USE - 1u) * 4u * 2u * ST_SECTOR && SB_END == FL_SAMPLES,
               "the sample bank: the songs' sectors left out, or the user wavetables' (storage.c ST_OBJ_SMP)");
_Static_assert(sizeof proj_scratch >= 4096u, "the bank's bounce: a sector");
static uint32_t sb_crc(void)
{
    sb_dir.dcrc = 0;
    return st_crc32(&sb_dir, sizeof sb_dir);
}
/* the recordings -> the bank (main loop, stopped). 0 done */
static int smp_bank_save(void)
{
    const uint8_t *src[SMP_N];
    uint32_t k, len = 0, a, rc = 0, pass;
    uint8_t *bb = (uint8_t *)(void *)&proj_scratch;
    memset(&sb_dir, 0, sizeof sb_dir);
    memset(src, 0, sizeof src);
    for (pass = 0; pass < 2u; pass++) {                 /* the bank's own first (in their order: they only move down),
                                                         * then the arena's */
        for (;;) {
            uint32_t best = SMP_N;
            for (k = 0; k < SMP_N; k++) {
                const smp_t *s = &smp[k];
                if (!s->fr || sb_dir.e[k].used || (pass ? !smp_in_arena(s) : smp_in_arena(s)))
                    continue;
                if (best == SMP_N || s->d < smp[best].d)
                    best = k;
            }
            if (best == SMP_N)
                break;
            k = best;
            sb_dir.e[k].used = 2;                       /* (2: looked at; 1: kept) */
            if (len + smp_bytes(&smp[k]) > SB_SIZE)
                continue;                               /* (doesn't fit: stays in the arena, unsaved) */
            src[k] = smp[k].d;
            sb_dir.e[k].off = len;
            sb_dir.e[k].fr = smp[k].fr;
            sb_dir.e[k].sh = smp[k].sh;
            sb_dir.e[k].fmt = smp[k].fmt;
            sb_dir.e[k].root = smp[k].root;
            memcpy(sb_dir.e[k].nm, smp[k].nm, sizeof sb_dir.e[k].nm);
            sb_dir.e[k].used = 1;
            len += (smp_bytes(&smp[k]) + 3u) & ~3u;     /* (each on a word: the readers' words) */
        }
    }
    smp_busy = 1;                                       /* (the slots silent while their bytes move) */
    if (st_erase(SB_DIR))
        rc = 1;
    for (a = 0; a < len && !rc; a += 4096u) {           /* the data, a sector at a time */
        uint32_t n = len - a < 4096u ? len - a : 4096u;
        memset(bb, 0, n);
        for (k = 0; k < SMP_N; k++) {                   /* the sector's bytes from where they are now */
            uint32_t o = sb_dir.e[k].off, b = sb_dir.e[k].used == 1u ? smp_fbytes(sb_dir.e[k].fr, sb_dir.e[k].fmt) : 0u;
            uint32_t lo = o > a ? o : a, hi = o + b < a + n ? o + b : a + n, j;
            for (j = lo; j < hi; j++)                   /* (a moved slot reads at or above where it goes: unwritten) */
                bb[j - a] = src[k][j - o];
        }
        rc = (uint32_t)st_erase(SB_DATA + a);
        if (!rc)
            rc = (uint32_t)st_prog(SB_DATA + a, bb, n);
    }
    sb_dir.magic = SB_MAGIC;
    sb_dir.len = len;
    sb_dir.crc = st_crc32(fm1_xip_ptr(SB_DATA), len);
    for (k = 0; k < SMP_N; k++)
        if (sb_dir.e[k].used != 1u)
            memset(&sb_dir.e[k], 0, sizeof sb_dir.e[k]);
    if (!rc) {
        sb_dir.dcrc = sb_crc();
        rc = st_prog(SB_DIR, &sb_dir, sizeof sb_dir) ? 1u : 0u;
    }
    fm1_irq_off();
    if (!rc) {
        uint32_t top = 0;
        for (k = 0; k < SMP_N; k++) {                   /* the saved ones play from the bank */
            if (!sb_dir.e[k].used)
                continue;
            smp[k].d = fm1_xip_ptr(SB_DATA + sb_dir.e[k].off);
            smp[k].saved = 1;
        }
        for (k = 0; k < SMP_N; k++)                     /* the arena: what didn't fit, moved down */
            if (smp_in_arena(&smp[k])) {
                uint32_t b = smp_bytes(&smp[k]), j, o = (uint32_t)(smp[k].d - smp_arena);
                for (j = 0; j < b; j += 4u)             /* (down, or in place: a forward copy of words) */
                    *(uint32_t *)(void *)(smp_arena + top + j) = *(const uint32_t *)(const void *)(smp_arena + o + j);
                smp[k].d = smp_arena + top;
                top += b;
            }
        smp_top = top;
    } else {
        for (k = 0; k < SMP_N; k++)                     /* (the bank's own are gone: empty) */
            if (smp[k].fr && !smp_in_arena(&smp[k]))
                smp_empty(&smp[k]);
    }
    smp_busy = 0;
    fm1_irq_on();
    return (int)rc;
}
/* power-on: the bank's slots, played from it */
static void smp_bank_load(void)
{
    uint32_t k, c;
    if (!flash_ok)
        return;
#if !FELUCCA_BT
    fl_plain_window_init();                             /* (with Bluetooth: bt_hw_seg did, before) */
#endif
    if (st_read(SB_DIR, &sb_dir, sizeof sb_dir) || sb_dir.magic != SB_MAGIC || sb_dir.len > SB_SIZE)
        return;
    c = sb_dir.dcrc;
    if (sb_crc() != c || st_crc32(fm1_xip_ptr(SB_DATA), sb_dir.len) != sb_dir.crc)
        return;
    for (k = 0; k < SMP_N; k++) {
        const sb_ent_t *e = &sb_dir.e[k];
        smp_t *s = &smp[k];
        if (!e->used || !e->fr || e->fr > SMP_MAXFR || e->fr % SMP_BLK || e->fmt > SMP_ULAW || e->off % 4u ||
            e->off + smp_fbytes(e->fr, e->fmt) > sb_dir.len)
            continue;
        s->d = fm1_xip_ptr(SB_DATA + e->off);
        s->fr = e->fr;
        s->sh = (uint8_t)(e->sh % 3u);
        s->fmt = e->fmt;
        s->root = e->root;
        s->saved = 1;
        memcpy(s->nm, e->nm, sizeof s->nm);
        s->nm[sizeof s->nm - 1u] = 0;
    }
}
#else
static int smp_bank_save(void) { return -1; }
static void smp_bank_load(void) {}
#endif

/* the main loop: a recording done, OCT+ / OCT- on SAMPLER's pages (ui_input.c smp_go) */
static void smp_poll(void)
{
    uint32_t g = smp_go, k, r;
    static char m[24];
    if (smp_rec_take()) {
        str_cpy(m, "REC DONE > SLOT ", sizeof m);
        fmt_cat(m, (int32_t)(srec.slot % SMP_N) + 1);
        ui_message(m);
    }
    if (!g)
        return;
    smp_go = SG_NONE;
    if (g == SG_STOP) {
        if (srec.st != RQ_OFF) { srec.st = RQ_OFF; ui_message("REC CALLED OFF"); }
        return;
    }
    if (TSEL->eng_req != ENGI_SAMPLE)
        return;
    k = (uint32_t)clamp(TSEL->p[P_E0], 0, SMP_N - 1);
    switch (clamp(TSEL->p[P_E7], 0, 2)) {
    case SD_REC:
        if (srec.st != RQ_OFF) { ui_message("REC IS ON: WAIT"); break; }
        r = smp_rec_arm(k, (uint32_t)clamp(TSEL->p[P_E5], 0, RS_N - 1), (uint32_t)clamp(TSEL->p[P_E6], 0, 4));
        ui_message(r == 0xFFu ? "NO ROOM: SAVE OR RESET" : srec.cut ? "CUT SHORT: NO MORE ROOM" :
                   song.playing ? (r ? "REC AT NEXT BAR (4-BIT)" : "REC AT NEXT BAR") :
                   r ? "RECORDING (4-BIT)" : "RECORDING");
        break;
    case SD_SAVE:
        if (song.playing || srec.st != RQ_OFF)
            ui_message("STOP TO SAVE");
        else
            ui_message(smp_bank_save() ? "SAVE FAILED" : "SAMPLES SAVED");
        break;
    default:
        if (srec.st != RQ_OFF) { ui_message("REC IS ON: WAIT"); break; }
        smp_free(k);
        ui_message("SLOT EMPTIED");
        break;
    }
}
