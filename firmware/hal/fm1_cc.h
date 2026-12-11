/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Portions Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* FM1_INLINE: register helpers that must inline into their caller, so the
 * SFR access sequence (and its timing, in ISRs and IRQ-off sections) is the
 * one written at the call site; -Os would otherwise out-line a helper with
 * several callers. RAM-resident code (.ram_text) may only use these, never
 * a called helper (build.py checks .ram_text for calls). */
#pragma once

#define FM1_INLINE static inline __attribute__((always_inline))
/* FM1_OPAQUE(v): v as the compiler cannot know it (an empty asm): a function pointer through it is called through a
 * register, never as a direct call (JIANT 0.9.9-snd8: RAM code reaching a function in the flash past the tables, out of
 * a direct call's reach) */
#define FM1_OPAQUE(v) __asm__("" : "+r"(v))
/* FM1_ADDR(p, g): p = &g, taken by the symbol's name on the device (no new use of g the compiler sees, so its globals
 * merge as before and the sound's pinned code stays where tools/audio_layout.txt has it: WAVE's span, src/mod.c) */
#if defined(__clang__) && !defined(__EMSCRIPTEN__) && !defined(__x86_64__) && !defined(__aarch64__) && !defined(__i386__)
#define FM1_ADDR(p, g) __asm__("%0 = " #g : "=r"(p))
#else
#define FM1_ADDR(p, g) ((p) = (const void *)&(g))
#endif
/* fm1_pad2(): two bytes of code on the device (one nop, one cycle), nothing on the host: a pinned function of the
 * sound kept at its recorded size after a change, so what follows it stays where tools/audio_layout.txt has it
 * (V10.8.87: fx.c dac_block's call in audio.c fm1_alnk0_irq) */
#if defined(__clang__) && !defined(__EMSCRIPTEN__) && !defined(__x86_64__) && !defined(__aarch64__) && !defined(__i386__)
FM1_INLINE void fm1_pad2(void) { __asm__ volatile("nop"); }
#else
FM1_INLINE void fm1_pad2(void) {}
#endif
/* FM1_PAD(n): n bytes of filler in a function of its own (never called), nothing on the host: a recorded section of the
 * sound kept at its size after its code changed (V10.8.98: the ARP's, seq.c ARP_LAY) */
#if defined(__clang__) && !defined(__EMSCRIPTEN__) && !defined(__x86_64__) && !defined(__aarch64__) && !defined(__i386__)
#define FM1_PAD(n) __asm__ volatile(".space " #n)
#else
#define FM1_PAD(n) ((void)0)
#endif
/* FM1_KEEP(x): x's address handed to an empty asm, so the compiler keeps x as it is, used or not, and its layout with
 * it (V10.8.99: SCENE's RAM, kept for the sound's pinned code that still reads it, seq.c scene_ram_kept) */
#define FM1_KEEP(x) __asm__("" : : "r"(&(x)))   /* (no outputs: volatile all the same) */

/* (JIANT, after Melodee's BOARD_SMK37) the target board: 0 the M-VAVE FM-1 (the default; its build gets no new flag
 * and stays byte-identical), 1 the M-VAVE SMK-37 Pro / Elite (same AC791N; tools/build.py --board smk37 sets
 * -DBOARD_SMK37=1, docs/SMK37.md). Every SMK difference is behind #if BOARD_SMK37. */
#ifndef BOARD_SMK37
#define BOARD_SMK37 0
#endif
#if BOARD_SMK37
#ifndef SMK_MODEL
#define SMK_MODEL "SMK-37 Pro"                     /* build.py --model elite: -DSMK_MODEL="SMK-37 Elite" */
#endif
#endif
