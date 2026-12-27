/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (V10.9.73) SAMPLER's recorder (JIANT EAR beta128 smp_rec.c, cut down): after seq.c (the tempo, the transport's clock);
 * audio.c audio_block feeds it the main out and the input after the mix (smp_tap), smp_bank.c smp_poll arms it and
 * takes what it recorded.
 *
 * Armed from SAMPLER's pages (DO = REC, OCT+): it waits for the next bar while the song plays (at once stopped), records
 * BARS of the tempo from IN (the USB audio input: an interface on the USB host port, or the computer's), MAIN (the main
 * out: resampling) or IN+MAIN into the arena, and when done the slot plays it. Its rate the best that fits the arena's
 * room: 22 kHz 8-bit, else 22 kHz ADPCM, else 11 kHz ADPCM (the take cut short when even that is too long) */
enum { RS_IN, RS_MST, RS_BOTH, RS_N };                  /* SRC */
enum { RQ_OFF, RQ_WAIT, RQ_REC, RQ_DONE };              /* the recorder's state */
typedef struct {
    volatile uint8_t st;
    uint8_t slot, src, sh, ph, cut;
    int32_t acc;
    uint32_t want;                                      /* frames to record */
    uint32_t pk;                                        /* the take's peak */
    senc_t e;
} srec_t;
static srec_t srec __attribute__((section(".pool")));   /* (zeroed at boot: RQ_OFF) */

/* (audio.c audio_block, after the mix: out = the main out, interleaved Q15, before the click) */
static void smp_tap(const int32_t *out, uint32_t n)
{
    uint32_t i;
    if (srec.st == RQ_WAIT) {                           /* the next bar's first block (stopped: at once) */
        if (song.playing && !(clk_pos != CLK_START && (clk_step & 15u) == 0u && clk_pos < n))
            return;
        srec.st = RQ_REC;
    }
    if (srec.st != RQ_REC)
        return;
    for (i = 0; i < n && srec.e.n < srec.want; i++) {
        int32_t m = (out[2u * i] + out[2u * i + 1u]) >> 1, in = uin_on ? (uin_l[i] + uin_r[i]) >> 1 : 0,
                x = srec.src == RS_MST ? m : srec.src == RS_BOTH ? (in + m) >> 1 : in;
        srec.acc += x;
        if (++srec.ph >= 1u << srec.sh) {
            int32_t y = srec.acc >> srec.sh, a = y < 0 ? -y : y;
            if ((uint32_t)a > srec.pk)
                srec.pk = (uint32_t)a;
            senc_put(&srec.e, y);
            srec.acc = 0;
            srec.ph = 0;
        }
    }
    if (srec.e.n >= srec.want)
        srec.st = RQ_DONE;
}

/* arm: slot k, from src, bars of the tempo (0 a beat .. 4 4 bars). The slot's old recording goes first. Main loop.
 * The rate: 0 22K 8B, 1 22K 4B, 2 11K 4B, the first that fits; 0xFF none (no room) */
static const uint8_t SREC_BEATS[5] = {1, 2, 4, 8, 16};
static uint32_t smp_rec_arm(uint32_t k, uint32_t src, uint32_t bars)
{
    uint32_t room, beat = beat_real(), want, r;
    k %= SMP_N;
    srec.st = RQ_OFF;
    smp_free(k);
    room = SMP_ARENA - smp_top;
    want = beat * SREC_BEATS[bars % 5u];                /* (the DAC's samples, 44.1 kHz) */
    for (r = 0; r < 3u; r++) {
        uint32_t sh = r < 2u ? 1u : 2u, fr = ((want >> sh) + SMP_BLK - 1u) & ~(SMP_BLK - 1u);
        if (fr <= SMP_MAXFR && smp_fbytes(fr, r ? SMP_ADPCM : SMP_ULAW) <= room)
            break;
    }
    srec.cut = r == 3u;
    if (r == 3u)                                        /* (too long even so: 11K 4B, cut to the room) */
        r = 2u;
    srec.sh = r < 2u ? 1u : 2u;
    srec.e.u = r == 0u;
    want = ((want >> srec.sh) + SMP_BLK - 1u) & ~(SMP_BLK - 1u);
    {
        uint32_t cap = (srec.e.u ? room : room / SMP_BB * SMP_BLK) & ~(SMP_BLK - 1u);
        if (want > cap) want = cap;
        if (want > SMP_MAXFR) want = SMP_MAXFR;
    }
    srec.slot = (uint8_t)k;
    srec.src = (uint8_t)(src % RS_N);
    srec.ph = 0;
    srec.acc = 0;
    srec.want = want;
    srec.e.d = smp_arena + smp_top;
    srec.e.n = 0;
    srec.e.idx = 24;                                    /* (a mid step: a steep start overloads less) */
    srec.e.pred = 0;
    srec.pk = 0;
    if (!want)
        return 0xFFu;
    srec.st = RQ_WAIT;
    return r;
}
/* the recording done: the slot plays it (main loop). Its name "REC" and the slot's number; 1 taken */
static uint32_t smp_rec_take(void)
{
    smp_t *s;
    uint32_t fr;
    if (srec.st != RQ_DONE)
        return 0;
    fr = srec.e.n & ~(SMP_BLK - 1u);
    s = &smp[srec.slot % SMP_N];
    srec.st = RQ_OFF;
    if (!fr)
        return 0;
    fm1_irq_off();
    s->d = srec.e.d;
    s->fr = (uint16_t)fr;
    s->sh = srec.sh;
    s->fmt = srec.e.u ? SMP_ULAW : SMP_ADPCM;
    s->root = 60;
    s->saved = 0;
    s->nm[0] = 'R'; s->nm[1] = 'E'; s->nm[2] = 'C'; s->nm[3] = ' ';
    s->nm[4] = (char)('1' + srec.slot % SMP_N);
    s->nm[5] = 0;
    smp_top += smp_fbytes(fr, s->fmt);
    fm1_irq_on();
    return 1;
}
static int smp_rec_busy(uint32_t k) { return srec.st != RQ_OFF && srec.slot == k % SMP_N; }
static uint32_t smp_rec_pct(void)                       /* how far the recording is, % (0 waiting) */
{
    return srec.st == RQ_REC && srec.want ? srec.e.n * 100u / srec.want : 0u;
}
