/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
 * After the JIANT FM SMK-37 port (felucca.c's BOARD_SMK37 options), itself after Melodee's BOARD_SMK37
 * (SMK-37 port: Copyright (C) 2026 M. Geisler (genkigenki/makkuro), https://github.com/genkigenki/fm1-to-smk37). */
/* (JIANT EAR on the SMK-37, docs/SMK37-EAR.md) the SMK-37 board's build options, read by felucca.c before its own
 * defaults (only when tools/build.py --board smk37 passes -DBOARD_SMK37=1; the FM-1 build never includes this file). */
#pragma once

#define FELUCCA_EAR_SMK 1        /* (the SMK-37 build of JIANT EAR: smp_bank.c's bank in store B, docs/SMK37-EAR.md) */
#ifndef FELUCCA_UART
#define FELUCCA_UART 0           /* (SMK-37, after Melodee) PH8 is key-matrix row 6 there: no TRS MIDI IN */
#endif
#if FELUCCA_UART
#error "SMK-37: PH8 is a key-matrix row; FELUCCA_UART must be 0"
#endif
#ifndef FELUCCA_BT
#define FELUCCA_BT 0             /* off: the Bluetooth segment's sectors (0xEA000..) are the SMK's USRFLASH marker, store C
                                  * and USR (docs/SMK37.md); its pairing lives in BTIF, never written */
#endif
#if FELUCCA_BT
#error "SMK-37: the Bluetooth segment would land on the SMK's USRFLASH / USR; FELUCCA_BT must be 0"
#endif
#ifndef FELUCCA_SMK_TRS
#define FELUCCA_SMK_TRS 1        /* TRS MIDI OUT on the 3.5 mm jack (UART1 TX, PC7: src/smk_midi_out.h) */
#endif
#ifndef FELUCCA_USB_HOST
#define FELUCCA_USB_HOST 0       /* off: the keybed is the keyboard, and the flash it takes is needed */
#endif
#ifndef FELUCCA_SMK_FLASH
#define FELUCCA_SMK_FLASH 0      /* (docs/SMK37.md) 1: settings / songs / samples / updates on the SMK's flash (its own
                                  * part 0xEB6014 only, the SMK map); 0: RAM-only, nothing is ever written */
#endif
#if !FELUCCA_SMK_FLASH
#define SB_FAILED "RAM ONLY: NOT KEPT"   /* (smp_bank.c: SAVE of the samples in the RAM-only build; lost at power-off) */
#endif
#ifndef FELUCCA_FLASH
#define FELUCCA_FLASH 1         /* (the driver and the store's code; RAM-only unless FELUCCA_SMK_FLASH: storage_hw.c) */
#endif
#ifndef FELUCCA_SEG2
#define FELUCCA_SEG2 FELUCCA_FLASH   /* the second code segment in the app area's tail, flash 0x93000 (hal/fm1_flash_map.h
                                  * FL_SEG2_*, inside flash.bin, enciphered as the app): the code EAR keeps in the FM-1's
                                  * Bluetooth segment (C2_FN, .btapp) runs from there, behind seg2.c's bt_hw_seg() */
#endif
#if !defined FELUCCA_ID
#define FELUCCA_ID SMK_MODEL "-EAR_900"   /* (build.py passes the identity anyway) */
#endif
