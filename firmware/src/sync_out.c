/* SPDX-License-Identifier: GPL-3.0-only */
/* MENU > AUDIO > SYNC OUT, SYNC PPQN, SYNC INVERT: an analog sync out of the line out / headphone jack, for gear that
 * follows pulses in its audio input (a Teenage Engineering Pocket Operator in SY4: sync on the left, audio on the right,
 * 2 pulses a quarter note; a Volca, a modular's clock input, through a cable split into L and R). Ported from Skiff.
 *   SYNC OUT   OFF                    the line out as always
 *              L SYNC: MONO/SYNC      the pulses on the left, the music summed to mono on the right (the PO's)
 *              R SYNC: SYNC/MONO      the music summed to mono on the left, the pulses on the right
 *              STEREO                 the pulses on both sides and no music: the line out is only the sync, the music
 *                                     goes over USB audio
 *   SYNC PPQN  1..24                  pulses a quarter note (2: the PO's and the Volca's; 24: MIDI clock's rate)
 *   SYNC INVERT ON, OFF               the pulse upside down: the FM-1's headphone amp inverts, so ON (the default)
 *                                     gives the PO a rising edge; OFF for an output that doesn't (the emulator's)
 * The unit's settings, one byte, favorites.factory[15][29] (ui.c ui_sync; STYLE's, retired, which only ever held 0..2):
 * bit 7 INVERT OFF, SYNC OUT in bits 5..6, SYNC PPQN in bits 0..4: 0 is 2, else PPQN + 2 (3..26); 1, 2 and 27..31 (a STYLE
 * kept) read as 2. 0 (a new unit, RESET SETTINGS, older settings) = OFF, 2 PPQN, INVERT ON; MENU writes it (menu_items.c).
 * ui.c rp_apply copies it every UI frame into syo_cfg, which the audio ISR reads (as click.c's settings).
 * The pulses keep the sequencer's own grid as the click does (seq.c): the first with step 0, each at its sample in the
 * block, PPQN of them to 4 x div_samples(1/16), the internal clock's or an external clock's. Only while the transport
 * runs: a PO starts with the first pulse and stops when they stop, so none in a count-in or while stopped. The pulse's
 * shape is PocketSync's (github.com/chr15m/PocketSync, a phone app the POs follow), as JAN3000 found it
 * (github.com/JanSchulten/JAN3000-M-Wave-Firmware, commit d06f34e, GPL-3.0; its PO INV is SYNC INVERT ON here):
 * SYO_PULSE_MS at full scale (half the period at most: 24 PPQN, a fast tempo), and between the pulses -1 % of it, never
 * 0: the FM-1's I2S DAC mutes a channel that stays at 0, so a pulse from 0 came out of a muted channel, ramped up, a
 * tick in the phones and no edge for the PO. After the click and the DAC words (fx.c dac_block, called from audio.c audio_block): MASTER does
 * not scale it, USB audio stays stereo and pulse-free, the HOME scope shows the music */
enum { SO_OFF, SO_LEFT, SO_RIGHT, SO_BOTH };               /* SYNC OUT: off; sync left, music right; the other way; the
                                                            * pulses on both sides, no music (the music over USB) */
/* (their own section, as the engines' (.bss.swarm ..): out of the merged statics, whose 8-bit displacements from the base
 * register clay_stop and others reach by a few bytes: 8 more and clay_stop grew, the pinned layout with it) */
#define SYO_RAM __attribute__((section(".bss.syo")))
static volatile uint8_t syo_cfg SYO_RAM;                    /* the settings byte (ui.c rp_apply copies ui_sync) */
#define SYO_BYTE syo_cfg
#define SYO_NORMAL 0x80u                                    /* (SYNC INVERT OFF: the pulse upward) */
#define SYO_PULSE_MS 20u                                    /* the pulse's width (PocketSync's) */
#define SYO_W (FS * SYO_PULSE_MS / 1000u)                    /* .. in samples */
#define SYO_LEVEL ((1 << 23) - 128)                         /* the pulse: the DAC's 24-bit full scale (JAN3000's) */
#define SYO_IDLE (-SYO_LEVEL / 100)                          /* .. between the pulses: -1 %, the DAC kept live (INVERT
                                                            * OFF; ON both the other way) */
#define SYO_START 0xFFFFFFFFu                               /* (seq.c seq_start) the next block pulses at its start */
static uint32_t syo_clk SYO_RAM;                            /* samples x PPQN into the pulse's period (4 x a 1/16) */
static uint32_t syo_at SYO_RAM;                             /* this block: the sample its pulse starts at, plus 1; 0 none */
static uint32_t syo_hi SYO_RAM, syo_w SYO_RAM;               /* the pulse's samples still high; its width (syo_tick sets it) */
static uint32_t syo_ppqn(uint32_t b)                        /* SYNC PPQN of the byte b: 1..24 */
{
    b &= 31u;
    return b >= 3u && b <= 26u ? b - 2u : 2u;
}
static uint32_t syo_mode(uint32_t b) { return b >> 5 & 3u; }   /* SO_* of the byte b */

/* the transport ran adv samples on in a block of n (seq.c events_block, after the click): its pulse, if one falls in it.
 * (As mo_block_begin's MIDI clock, with PPQN for 24 and the beat for the 1/16: at 24 PPQN and 240 BPM a pulse every
 * 459 samples, so at most one a block.) With NO SYNC too, so SYNC OUT switched on while playing pulses on the beat at
 * once (syo_render passes syo_at over). Out of line: inlined, events_block's loops grew (tests/target_budget.py) */
static __attribute__((noinline)) void syo_tick(uint32_t adv, uint32_t n)
{
    uint32_t q = 4u * div_samples(2), ppqn = syo_ppqn(SYO_BYTE), c0, at;
    if (!clk_pos && !clk_n)                                /* (the click's grid, click_tick just ran: its first block, step 0 of
                                                            * this PLAY: the first pulse with it. seq_start does not set it: that
                                                            * grew a pinned function, and with it the sound's layout) */
        syo_clk = SYO_START;
    syo_w = q / ppqn / 2u < SYO_W ? q / ppqn / 2u : SYO_W;   /* (half the period at most) */
    c0 = syo_clk < q ? syo_clk : q;                          /* (q: due on this block's first sample; SYO_START, a tempo
                                                            * raised, a catch-up: so, no burst of pulses) */
    syo_clk = c0 + ppqn * adv;
    at = (q - c0 + ppqn - 1u) / ppqn;                      /* (the sample it is due on) */
    if (at < adv) {                                        /* (one of this block's samples, not the next's) */
        syo_clk -= q;
        syo_at = (at < n ? at : n - 1u) + 1u;
    }
}

/* the DAC's block (24-bit stereo, audio.c, last): in LEFT / RIGHT SYNC the music summed to mono on one side, the pulse
 * on the other; in STEREO the pulse on both and no music. Out of line, a loop only with a sync on (OFF: the block as it was, bit for bit) */
static __attribute__((noinline)) void syo_render(int32_t *out, uint32_t n)
{
    uint32_t b = SYO_BYTE, i, m = syo_mode(b), s;
    int32_t hi = SYO_LEVEL, lo = SYO_IDLE;                   /* (SYNC INVERT OFF; ON both the other way) */
    if (m == SO_OFF) {
        syo_at = 0;
        return;
    }
    s = m == SO_LEFT ? 0u : 1u;                            /* (the pulse's side; SO_BOTH: both) */
    if (!(b & SYO_NORMAL)) {
        hi = -hi;
        lo = -lo;
    }
    for (i = 0; i < n; i++) {
        int32_t mono = (out[2u * i] + out[2u * i + 1u]) >> 1, pulse;
        if (i + 1u == syo_at)
            syo_hi = syo_w;
        pulse = syo_hi ? hi : lo;
        out[2u * i + s] = pulse;
        out[2u * i + (s ^ 1u)] = m == SO_BOTH ? pulse : mono;
        syo_hi -= syo_hi != 0u;
    }
    syo_at = 0;
}
