/* Markov: a tiny (~240 B RAM) 1st-order Markov model of your note transitions and timing, so the synth can
 * answer your phrases in your own style (call & response). Portable C99, no libc, no malloc, nothing of any
 * one firmware's. From fm1-lab modules/markov (MIT, see its README). */
#pragma once
#include <stdint.h>

#define MARKOV_PCS 12                            /* pitch classes 0..11 (C..B) */
#define MARKOV_IOI 8                             /* quantized inter-onset-interval bins */

typedef struct Markov {
    uint8_t pc[MARKOV_PCS][MARKOV_PCS];          /* 144 B: pitch-class transition counts */
    uint8_t ioi[MARKOV_IOI][MARKOV_IOI];         /*  64 B: rhythm transition counts */
    uint32_t rng;                                /* xorshift32 state */
    uint32_t last_t;                             /* timestamp of last fed note-on */
    uint8_t last_pc;                             /* 0..11 */
    uint8_t last_ioi;                            /* 0..7 */
    uint8_t min_note, max_note;                  /* observed MIDI note range */
    uint8_t vel_ema;                             /* running velocity estimate (1..127) */
    uint8_t has_last;                            /* 0: fresh/break, 1: have prev note */
    uint8_t rsv[2];
} Markov;

/* Reset the model and seed its PRNG (seed 0 uses a non-zero default). */
void markov_init(Markov *m, uint32_t seed);

/* Start a new phrase without forgetting what was learned (breaks the transition from the previous note). */
void markov_break(Markov *m);

/* Feed a live or captured note-on. 'beat' is ticks per quarter note (1..UINT32_MAX/4).
 * Gaps >= 4 * beat automatically break the transition so silences don't pollute rhythm. */
void markov_feed(Markov *m, uint32_t t, uint32_t beat, int note, int vel);

/* Generate 'count' response notes starting from 'seed_note' (masked to 0..127) and 'beat' ticks/quarter (1..UINT32_MAX/4).
 * Calls emit(dt_ticks, note, vel, ctx) for each generated note. Returns number of notes emitted
 * (0 if the model has not learned any transitions yet, count <= 0, or beat is out of range). */
int markov_reply(Markov *m, int seed_note, uint32_t beat, int count,
                 void (*emit)(uint32_t dt, uint8_t note, uint8_t vel, void *ctx), void *ctx);
