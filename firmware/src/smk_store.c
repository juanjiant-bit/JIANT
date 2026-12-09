/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
 * After the JIANT FM SMK-37 port's storage.c (BOARD_SMK37), itself after Melodee's store:
 *   Copyright (C) 2026 Kerem Kilic (Ellic Studio); SMK-37 port: Copyright (C) 2026 M. Geisler (genkigenki/makkuro) */
/* (JIANT EAR on the SMK-37, docs/SMK37-EAR.md; included by storage.c in place of the FM-1's st_sector) The SMK-37's
 * stock region table keeps the head, BTIF / USRTRIM 0xC0000..0xC1FFF (the keys' factory calibration), USR
 * 0xF4000..0xFDFFF and key_mac, and its app area runs to 0x9D000; EAR's objects are the FM-1's, only their places
 * differ, in the windows of hal/fm1_flash_map.h:
 *   store A, FL_DATA 0x9D000..0xBAFFF (the stock VM, 30 sectors): 0x9D000 the settings pair; 0x9F000..0xA6FFF the four
 *     project slots (songs 1..4); 0xA7000 / 0xA8000 the user presets' FM6 patches (OBJ_UPFM6, OBJ_FM6BANK's pair);
 *     0xA9000 / 0xAA000 the autosave; 0xAB000 spare (JIANT FM's voice bank there); 0xAC000 / 0xAD000 the song index;
 *     0xAE000 (A) + 0xBA000 (B) song 5; 0xAF000 the store owner tag (st_owner_check); 0xB0000..0xB3FFF the user preset
 *     banks; 0xB4000..0xB9FFF songs 6..8
 *   store B, FL_UFL 0xC2000..0xE9FFF (USRFLASH below its end marker, 40 sectors): THE SAMPLE BANK (smp_bank.c,
 *     storage.c FL_SAMPLES): its directory at 0xC2000, 156 KiB of data (the FM-1's: 188 KiB)
 *   0xEA000 the stock end marker's sector: never data (FL_STOCKTAG, only erased whole as the release below)
 *   store C, FL_GAP 0xEB000..0xF3FFF (unlisted, below USR): spare (cleared with the store, never written by EAR)
 * Nothing of this is written unless the build is FELUCCA_SMK_FLASH=1 (storage_hw.c SMK_MAY_WRITE).
 * tests/smk_flash_test.c checks every object's pair against the windows, the tag, the bank and each other. */
#define ST_SMK_TAG 0xAF000u
static uint32_t st_sector(uint32_t obj, uint32_t copy)  /* flash offset of copy A (0) / B (1) */
{
    if (obj == OBJ_SETTINGS)
        return 0x9D000u + copy * ST_SECTOR;
    if (obj == OBJ_FM6BANK || obj == OBJ_UPFM6)          /* (the same pair, as the FM-1's) */
        return 0xA7000u + copy * ST_SECTOR;
    if (obj == OBJ_AUTOSAVE)
        return 0xA9000u + copy * ST_SECTOR;
    if (obj == OBJ_SONGIDX)
        return 0xAC000u + copy * ST_SECTOR;
    if (obj >= OBJ_SONG1) {                              /* songs 5..8 */
        uint32_t j = (obj - OBJ_SONG1) % (OBJ_COUNT - OBJ_SONG1);
        if (!j)
            return copy ? 0xBA000u : 0xAE000u;
        return 0xB4000u + (j - 1u) * 2u * ST_SECTOR + copy * ST_SECTOR;
    }
    if (obj >= OBJ_UPRESET0)
        return 0xB0000u + (obj - OBJ_UPRESET0) * 2u * ST_SECTOR + copy * ST_SECTOR;
    return 0x9F000u + (obj - OBJ_PROJECT0) * 2u * ST_SECTOR + copy * ST_SECTOR;
}
_Static_assert(OBJ_COUNT - OBJ_SONG1 == 4u && OBJ_UPRESET0 - OBJ_PROJECT0 == 4u && OBJ_FM6BANK - OBJ_UPRESET0 == 2u &&
               OBJ_UPFM6 == OBJ_FM6BANK + 1u && OBJ_AUTOSAVE == OBJ_UPFM6 + 1u && OBJ_SONGIDX == OBJ_AUTOSAVE + 1u &&
               OBJ_SONG1 == OBJ_SONGIDX + 1u,
               "SMK store: st_sector's table is laid out for 4 project slots, 2 preset banks and songs 5..8");
_Static_assert(FL_SAMPLES == FL_UFL_LO && FL_SAMPLES + FL_SAMPLES_SIZE == FL_UFL_HI && FL_SAMPLES >= FL_PLAIN_LO &&
               ST_SMK_TAG >= FL_DATA_LO && ST_SMK_TAG < FL_DATA_HI && 0xBA000u + ST_SECTOR == FL_DATA_HI,
               "SMK store: the windows and the table disagree");

/* The owner of the store (after Melodee's storage.c st_owner_check). Several FM-1 firmwares are ported to the SMK-37
 * with the same store windows, each with its own formats: a firmware must never parse another's data. The sector
 * 0xAF000 (the same in every port) holds "SMK37DATA" + the firmware's family: JIANT FM's "JIANT", EAR's "JIANT-E" (its
 * songs, its sample bank in store B: not JIANT FM's formats). Ours: load as ever. Erased or another family's: clear the
 * whole store (A, B unless the stock mapping is intact there, and C) and take it. BTIF, USRTRIM, USR, key_mac and the
 * head lie outside the three windows: never touched. */
#define ST_DATA_FAMILY "JIANT-E"
#ifndef ST_IDLE
#define ST_IDLE() ((void)0)                        /* (the firmware: the watchdog, storage_hw.c) */
#endif
/* The stock firmware's mapping in USRFLASH (global settings at 0xC2000, magic A3 3A; 8 presets from 0xC3000 every
 * 0x5000, the rest erased; the end marker "usrdata\0" at 0xEAFF8, FL_STOCKTAG): the stock firmware trusts the area
 * while the marker is there and never rebuilds it, so after a return to stock EAR's sample bank would be read as its
 * key mapping. So an intact stock mapping is kept (the bank reads as empty: no "EAR3" directory there), and the
 * marker is released (its sector erased: the stock firmware rebuilds its factory mapping at its next start) before
 * the first erase or program in USRFLASH (storage_hw.c) and at boot when it stands over anything else. */
static int st_stock_tagged(void)
{
    static const uint8_t TAG[8] = {'u', 's', 'r', 'd', 'a', 't', 'a', 0};
    uint8_t t[8];
    uint32_t i;
    if (st_read(FL_STOCKTAG_OFF, t, 8))
        return 0;
    for (i = 0; i < 8u; i++)
        if (t[i] != TAG[i])
            return 0;
    return 1;
}
static int st_stock_intact(void)                /* the marker over the stock layout */
{
    uint8_t b[8];
    uint32_t n, k, i, ff;
    if (!st_stock_tagged() || st_read(FL_UFL_LO, b, 2) || b[0] != 0xA3u || b[1] != 0x3Au)
        return 0;
    for (n = 0; n < 8u; n++)                    /* each preset: its head written, its last two sectors erased */
        for (k = 0; k < 3u; k++) {
            if (st_read(FL_UFL_LO + 0x1000u + n * 0x5000u + (k ? 0x2000u + k * 0x1000u : 0u), b, 8))
                return 0;
            for (ff = 1, i = 0; i < 8u; i++)
                ff &= b[i] == 0xFFu;
            if (ff != (k != 0u))
                return 0;
        }
    return 1;
}
#ifndef ST_ERASE_MARKER
#define ST_ERASE_MARKER() st_erase(FL_STOCKTAG_LO)   /* (host tests; the firmware: storage_hw.c, the raw erase) */
#endif
static void st_stock_release(void)              /* erase the marker's sector, once: later calls find no marker */
{
    if (st_stock_tagged())
        (void)ST_ERASE_MARKER();
}
static int st_in_usrflash(uint32_t off) { return off >= FL_UFL_LO && off < FL_STOCKTAG_LO; }
static uint8_t st_foreign __attribute__((unused));   /* the store could not be cleared: RAM-only this boot (persist_boot) */
static int st_owner_check(void)                 /* 0 ours; 1 another firmware's (or untagged) store was cleared; -1 an
                                                 * erase failed: not tagged as ours, so the next boot clears it again */
{
    static const char FAM[] = ST_DATA_FAMILY;
    uint8_t tag[16], want[16];
    uint32_t i, ours = 1, s, keep, bad = 0;
    _Static_assert(sizeof FAM - 1u <= 7u, "the tag: SMK37DATA + at most 7 bytes");
    for (i = 0; i < 16u; i++)
        want[i] = i < 9u ? (uint8_t)"SMK37DATA"[i] : i - 9u < sizeof FAM - 1u ? (uint8_t)FAM[i - 9u] : 0u;
    if (!st_stock_intact())
        st_stock_release();                     /* the marker over anything but the stock mapping: let it rebuild */
    if (st_read(ST_SMK_TAG, tag, 16))
        return -1;
    for (i = 0; i < 16u; i++)
        ours &= tag[i] == want[i];
    if (ours)
        return 0;
    for (s = FL_DATA_LO; s < FL_DATA_HI; s += ST_SECTOR)
        if (s != ST_SMK_TAG) {
            bad |= st_erase(s) != 0;
            ST_IDLE();
        }
    keep = st_stock_intact();                   /* the stock mapping: kept until EAR writes there */
    for (s = FL_UFL_LO; !keep && s < FL_UFL_HI; s += ST_SECTOR) {
        bad |= st_erase(s) != 0;
        ST_IDLE();
    }
    for (s = FL_GAP_LO; s < FL_GAP_HI; s += ST_SECTOR) {
        bad |= st_erase(s) != 0;
        ST_IDLE();
    }
    if (bad || st_erase(ST_SMK_TAG) || st_prog(ST_SMK_TAG, want, 16))
        return -1;                              /* the tag only over a store that is all ours */
    return 1;
}
