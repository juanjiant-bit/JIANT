/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (JIANT EAR) The recordings kept: the flash bank, and the REC pages' DO (smp.c, smp_rec.c, ear.c).
 *
 * THE BANK: 0xA8000..0xD7FFF, 192 KB (storage.c FL_SAMPLES: after the songs 5..8's objects; once JIANT FM's songs, the
 * second code segment and the user wavetables, all gone in EAR). 0xA8000 its directory (each slot's place, length,
 * rate, format, root and name; the data's CRC, its own), 0xA9000..0xD7FFF the data, 188 KB: ~8.7 s of 8-bit at 22 kHz,
 * ~14 s of ADPCM (5 bits a frame). The slots it holds play from it IN PLACE, through
 * the plain XIP window (hal/fm1_flash.h fl_plain_window_init: 0x93000 up, as Sloop's samples and the old SAMPLE's): no
 * RAM spent on them, the arena free again for recording.
 *
 * SAVE (stopped only: the audio is silent while a sector erases) writes the bank anew: the directory erased first (a
 * power cut meanwhile: an empty bank, never a wrong one), then the slots it keeps (the bank's own, end to end, moved
 * down over the ones RESET left, in their order; then the arena's recordings, as many as fit), a sector at a time
 * through a 4 KB bounce (proj_scratch: main-loop work, never the audio's), then the directory. The arena's recordings
 * saved move to the bank (their slots play from the flash), the arena empties.
 *
 * DO (EDIT 4 > DO, any of EAR's engines): REC arms the recorder into the engine's slot (SAMPLER and GRAIN: SLOT, GRAIN
 * on LIVE the slot 16; DRUM-S and EXT: TARGET) from SRC, BARS long, at RATE; SAVE the bank; RESET the slot its factory
 * sample (a saved one: until power-on, unless SAVE follows); CHOP the slot's hits into the other kit (smp_chop.c). The
 * knob picks, OCT+ does it (turning to CHOP passes REC, SAVE and RESET: none of them done); the knob keeps it (OCT+
 * again: another take). */
#define SB_DIR FL_SAMPLES
#define SB_DATA (FL_SAMPLES + 0x1000u)
#define SB_END (FL_SAMPLES + FL_SAMPLES_SIZE)
#define SB_SIZE (SB_END - SB_DATA)
#define SB_MAGIC 0x33524145u                            /* "EAR3" (EAR2: the bank at 0xA0000) */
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
static sb_dir_t sb_dir;

#ifndef SB_FAILED
#define SB_FAILED "SAVE FAILED"
#endif
#if FELUCCA_FLASH && !(BOARD_SMK37 && !FELUCCA_SMK_FLASH)   /* (SMK-37 RAM-only: no bank, docs/SMK37-EAR.md) */
_Static_assert(FL_STORE_OK(SB_DIR, SB_END - SB_DIR), "the sample bank: inside the store's flash, outside the code");
_Static_assert(SB_DIR >= 0x93000u, "the sample bank: in the plain XIP window");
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
    for (pass = 0; pass < 2u; pass++) {                 /* the bank's own first (in their order: they only move down),
                                                         * then the arena's */
        for (;;) {
            uint32_t best = SMP_N;
            for (k = 0; k < SMP_N; k++) {
                const smp_t *s = &smp[k];
                if (!s->user || sb_dir.e[k].used || (pass ? !smp_in_arena(s) : smp_in_arena(s)))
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
            len += smp_bytes(&smp[k]);
        }
    }
    smp_busy = 1;                                       /* (the user slots silent while their bytes move) */
    if (st_erase(SB_DIR))
        rc = 1;
    for (a = 0; a < len && !rc; a += 4096u) {           /* the data, a sector at a time */
        uint32_t n = len - a < 4096u ? len - a : 4096u;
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
        for (k = 0; k < SMP_N; k++)                     /* (the bank's own are gone: the factory's back) */
            if (smp[k].user && !smp_in_arena(&smp[k]))
                smp_factory(k);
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
        s->user = 1;
        s->saved = 1;
        memcpy(s->nm, e->nm, sizeof s->nm);
        s->nm[sizeof s->nm - 1u] = 0;
    }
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

#include "smp_chop.c"                                   /* (CHOP: a loop into a kit) */

/* (beta42) TRIM's slot (THIS: the track's REC's) and its DO, OCT+ (ui_input.c tm_go): CUT the slot to START .. END
 * (the arena's room back, smp.c smp_trim), START and END back to the whole of what's left; SAVE the bank, stopped */
static uint32_t tm_slot(void)
{
    return tm_v[2] > 0 ? (uint32_t)(tm_v[2] - 1) % SMP_N : ear_target(TSEL) % SMP_N;
}
static void tm_poll(void)
{
    uint32_t k = tm_slot(), a, b;
    const smp_t *s = &smp[k];
    if (!tm_go)
        return;
    tm_go = 0;
    switch (tm_v[3]) {
    case 1:
        if (srec.st != RQ_OFF) { ui_message("REC IS ON: WAIT"); break; }
        a = (uint32_t)clamp(tm_v[0] < tm_v[1] ? tm_v[0] : tm_v[1], 0, 100);
        b = (uint32_t)clamp(tm_v[0] < tm_v[1] ? tm_v[1] : tm_v[0], 0, 100);
        switch (smp_trim(k, s->fr * a / 100u, s->fr * b / 100u)) {
        case 0: tm_v[0] = 0; tm_v[1] = 100; ui_message("CUT: SAVE TO KEEP"); break;
        case 1: ui_message("MOVE START OR END"); break;
        default: ui_message("NOTHING TO CUT"); break;
        }
        break;
    case 2:
        if (song.playing || srec.st != RQ_OFF)
            ui_message("STOP TO SAVE");
        else
            ui_message(smp_bank_save() ? SB_FAILED : "SAMPLES SAVED");
        break;
    default:
        ui_message("DO: CUT OR SAVE");
        break;
    }
}
/* (beta44) RESAMPLE's GO (OCT+, ui_input.c rs_go): SRC for BARS into TO (THIS: the track's REC slot), at the REC page's
 * RATE; the recording as REC's (smp_rec.c: at the next bar while playing) */
static void rs_poll(void)
{
    track_t *t = &trk[song.sel % NTRK];
    const engine_t *e = ENGINES[eng_idx(t->eng_req)];
    uint32_t k = rs_v[2] > 0 ? (uint32_t)(rs_v[2] - 1) % SMP_N : ear_target(t) % SMP_N;
    if (!rs_go)
        return;
    rs_go = 0;
    if (rs_v[3] != 1 || !e->xd) {
        ui_message("DO: GO, THEN OCT+");
        return;
    }
    if (srec.st != RQ_OFF) {
        ui_message("REC IS ON: WAIT");
        return;
    }
    smp_rec_arm(k, (uint32_t)clamp(rs_v[0], 0, 9), (uint32_t)clamp(rs_v[1], 0, 5), (uint32_t)ear_x(t, e->xd, EX_RATE),
                song.sel % NTRK);
    ui_message(srec.st == RQ_OFF ? "NO ROOM: SAVE OR RESET" : song.playing ? "RESAMPLE AT NEXT BAR" : "RESAMPLING");
}
/* the main loop: a recording done, the pages' DO, the extras in their ranges */
static uint8_t ear_dol[NTRK];                           /* each track's DO as last seen */
static void smp_poll(void)
{
    uint32_t i, k;
    if (smp_rec_take())
        ui_message("REC DONE");
    spec_poll();                                        /* (the shaping's picture: a moment of its slot) */
    tm_poll();
    rs_poll();
    smp_bank_pick((uint32_t)song.g[G_EBANK]);           /* (SAVE > TOOLS > BANK, or a song's own) */
    for (i = 0; i < NTRK; i++) {
        track_t *t = &trk[i];
        const engine_t *e = ENGINES[eng_idx(t->eng_req)];
        int32_t d;
        if (!e->xd)
            continue;
        for (k = 0; k < ear_nx(e); k++)                 /* (a value another engine left: in range, the pages' names) */
            if (t->p[EAR_X[k]] < e->xd[k].min || t->p[EAR_X[k]] > e->xd[k].max)
                t->p[EAR_X[k]] = e->xd[k].def;
        d = t->p[EAR_X[EX_DO]];
        if (d != ear_dol[i]) {                          /* (DO picks; OCT+ does it: turning to CHOP passes REC, SAVE ..) */
            ear_dol[i] = (uint8_t)d;
            if (d != DO_NONE && i == song.sel % NTRK) {
                static char m[16];
                str_cpy(m, "OCT+: ", sizeof m);
                str_cat(m, N_REC_DO[d], sizeof m);
                ui_message(m);
            }
        }
        if (d == DO_NONE || i >= trk_live || !ear_go || i != song.sel % NTRK)
            continue;
        ear_go = 0;
        switch (d) {
        case DO_REC:
            smp_rec_arm(ear_target(t), (uint32_t)ear_x(t, e->xd, EX_SRC), (uint32_t)ear_x(t, e->xd, EX_BARS),
                        (uint32_t)ear_x(t, e->xd, EX_RATE), i);
            ui_message(srec.st == RQ_OFF ? "NO ROOM: SAVE OR RESET" : srec_cut ? "CUT SHORT: TRY 4B OR 11K" :
                       song.playing ? "REC AT NEXT BAR" : "RECORDING");
            break;
        case DO_SAVE:
            if (song.playing || srec.st != RQ_OFF)
                ui_message("STOP TO SAVE");
            else
                ui_message(smp_bank_save() ? SB_FAILED : "SAMPLES SAVED");
            break;
        case DO_CHOP: {
            static char m[24];
            uint32_t d0;
            int32_t n;
            if (srec.st != RQ_OFF) { ui_message("REC IS ON: WAIT"); break; }
            n = smp_chop(ear_target(t), &d0);
            if (n > 0) {
                if (t->eng_req == ENGI_DRUM) t->p[P_E0] = d0 ? 1 : 0;   /* (DRUM-S: the kit the cuts went to) */
                str_cpy(m, "CHOP: ", sizeof m);
                fmt_cat(m, n);
                str_cat(m, chop_even ? (d0 ? " EVEN > 9-16" : " EVEN > 1-8") : d0 ? " HITS > 9-16" : " HITS > 1-8", sizeof m);
                ui_message(m);
            } else
                ui_message(n < 0 ? "NO ROOM: SAVE OR RESET" : "NO HITS FOUND");
            break;
        }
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
