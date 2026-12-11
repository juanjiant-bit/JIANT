/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* The second code segment: flash 0xC8000..0xCFFFF (32 KiB, the first half of the old songs 7-8 reserve; hal/
 * fm1_flash.h FL_SEG2_*), linked at its XIP address 0x020C4000 (app.ld C2SEG). It holds the app's cold main-loop code
 * (core.h C2_FN / C2_IN / C2_RO: the editor protocol's commands and pushes, GEN's generators), run in place through
 * the plain XIP window exactly as the Bluetooth segment (bt_hw.c) is: the same cache, the same window (set by
 * fl_plain_window_init before the first read), direct calls both ways (the whole XIP window is well inside a call's
 * +-4 MiB reach). Nothing of the sound runs there: tools/build.py fails the build if an interrupt or core 1 can reach it.
 *
 * Written only by the update loader (firmware/loader/ldr_core.c, the package's c2.bin: the whole 32 KiB, its sectors past
 * the segment 0xFF); the app never erases or programs it (FL_STORE_OK leaves it out). Its header, first in it: magic,
 * payload length, CRC-32 of the payload (zlib), written by tools/build.py, which also writes the same length and CRC-32
 * into this image's c2_want. The app runs the segment's code only once bt_hw_seg() said both segments are this build's
 * (bt_hw.c: c2_seg_ok, checked once at power-on); a segment missing, torn or another build's (an older package, an
 * install cut short, another flashing tool) leaves GEN, the editor's commands and the rest behind that check off, the
 * screen saying FLASH PART MISSING / REINSTALL (ui.c seg_missing, ui_draw.c seg_screen). A firmware before the
 * segment (V10.8.81 and older) never reads or writes this flash (its storage keeps no object there), so going back to
 * one needs nothing. */
#define C2_SEG_MAGIC 0x3243424Au                       /* "JBC2" */
__attribute__((section(".c2_head"), used)) static const uint32_t c2_head[8] = {C2_SEG_MAGIC, 0, 0, 0, 0, 0, 0, 0};
extern const volatile uint32_t _c2_start[];            /* (app.ld: the header as installed, read through the plain window) */
/* build.py finds this by name and writes the segment's payload length and CRC-32 into the image (a section of its own,
 * after the code, as bt_want) */
__attribute__((used, section(".rodata.c2want"))) static const volatile uint32_t c2_want[3] = {0x544E5743u, 0u, 0u};   /* CWNT */

/* the segment installed is this build's: its header and the CRC-32 of its payload as read in place equal c2_want (the
 * plain window already set: bt_hw_seg) */
#ifndef FL_C2_END
#define FL_C2_END FL_SEG2_HI                           /* (the SMK-37's RAM-only build: its VM part too, fm1_flash_map.h) */
#endif
static int c2_seg_ok(void)
{
    uint32_t len = c2_want[1];
    (void)c2_head;
    return c2_want[0] == 0x544E5743u && len && len <= FL_C2_END - FL_SEG2_LO - 32u && _c2_start[0] == C2_SEG_MAGIC &&
           _c2_start[1] == len && _c2_start[2] == c2_want[2] &&
           st_crc32((const uint8_t *)(uintptr_t)_c2_start + 32u, len) == c2_want[2];
}
#if BOARD_SMK37 && !FELUCCA_BT
/* (SMK-37) no Bluetooth segment: the second code segment alone, in flash.bin's tail (hal/fm1_flash_map.h FL_SEG2_*:
 * written with the app by any installer, enciphered with the chip key as the rest of the app area, so read deciphered
 * through XIP as app.bin is: below the plain window, FL_PLAIN_LO 0x9D000), checked once at power-on (main.c fm1_main,
 * before felucca_init) as bt_hw.c checks both on the FM-1; the plain XIP window set here (WAVE's user tables, store B,
 * read through it) */
static uint8_t c2_seg_st;                              /* 0 not checked, 1 this build's, 3 not */
static int bt_hw_seg(void)
{
    if (!c2_seg_st) {
        fl_plain_window_init();
        c2_seg_st = c2_seg_ok() ? 1u : 3u;
    }
    return c2_seg_st == 1u;
}
#endif
