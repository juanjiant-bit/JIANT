/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (V10.9) USB > HOST against a simulated device: firmware/src/usb_host.c's enumeration (uh_connect: uh_probe's EP0
 * requests), uh_start_ep and the TIMER5 poll (uh_poll), with the SIE modelled at sie_wr / sie_rd (EP0 control
 * transfers, RX slots EP1 / EP2 with their DMA buffers, ReqPkt / RxPktRdy). The device answers at its address only,
 * only once configured, and its isochronous audio only once its capture alternate setting is selected.
 *   another FM-1     usb.c's own descriptors (JIANT as a device: composite, UAC1 stereo 16 bit 44.1 / 48 kHz + MIDI):
 *                    both opened (slot EP1 the audio, EP2 the MIDI), clock / start / notes into the MIDI ring as a
 *                    keyboard's, the audio into the INPUT ring (uin_take) and out of uac_in_fill (eng_input's uin_l / r)
 *   a composite at 48 kHz only, mono (r48, each sample doubled)
 *   a keyboard (MIDI only), a UM2-like interface (audio only): the same SIE writes as before V10.9 (a hash of the whole
 *                    register trace, enumeration and polls, recorded from V10.8.99's usb_host.c: UH_GOLD=1 prints it)
 *   cc -O1 -w -o /tmp/uhduo tests/usb_host_duo_test.c -lm && /tmp/uhduo */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#ifndef HALF_FRAMES
#define HALF_FRAMES 128                                 /* (usb.c's device side only; core.h's) */
#endif
#define FELUCCA_UAC 1
#define FELUCCA_CDC 1
#define FELUCCA_OTA 0
#define FELUCCA_USB_HOST 0                              /* usb.c first, without the host: its SIE stays its own */
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
static void fm1_delay_ms(uint32_t ms) { (void)ms; }
#pragma GCC diagnostic ignored "-Wint-to-pointer-cast"
static uint32_t fm1_ticks(void) { return 0; }
static volatile uint8_t t_stems;
#define UAC_STEMS() t_stems
#define UAC_STEMS_SRC 1
static int32_t stem_buf[7][32], stem_fx[2][32];
static int32_t uin_l[64], uin_r[64];
static volatile uint8_t uin_on;
#define UIN_SRC 1
#include "../firmware/src/usb.c"

/* ---------------------------------------------------------------- the simulated SIE and device --- */
typedef struct {
    const uint8_t *dev, *cfg;
    uint32_t cfg_len;
    uint8_t addr, conf, alt[8], rate[3];
    uint8_t aud_iface, aud_ep, aud_ch;                 /* the capture interface (alt 1 streams), its endpoint, channels */
    uint8_t midi_ep;
    uint32_t aud_frames;                               /* frames a packet */
} dev_t;
static dev_t D;
static struct {
    uint8_t idx, faddr, csr0, count0, pend_addr, out_stage;
    const uint8_t *in_data;
    uint32_t in_left;
    struct { uint8_t type, ep, csr, req; uint16_t cnt; void *buf; } s[5];
    uint32_t enabled;
} S;
static uint32_t midi_q[256], midi_n, midi_at;           /* the device's MIDI IN packets, waiting */
static uint32_t aud_seq, aud_pkts;                      /* the audio: frame f holds L = f, R = -f (16 bit) */
static uint64_t trace;                                  /* FNV-1a of every SIE write and read */
static void tr(uint32_t a, uint32_t b)
{
    trace = (trace ^ (a * 0x10001u + b)) * 0x100000001B3ull;
}
static void t_rxbuf(uint32_t ep, void *p) { S.s[ep].buf = p; tr(0x100 + ep, 0); }
static void t_ep_enable(uint32_t m) { S.enabled |= m; tr(0x200, m); }
static uint32_t t_line(void) { return 1; }
static void t_nop(void) {}
static void t_attach(void *p) { (void)p; }
static void t_ep0_send(void *p, uint32_t n) { (void)p; (void)n; }

static void setup(void)                                 /* a SETUP packet in ep0buf */
{
    uint8_t rt = ep0buf[0], rq = ep0buf[1];
    uint16_t val = (uint16_t)(ep0buf[2] | ep0buf[3] << 8), idx = (uint16_t)(ep0buf[4] | ep0buf[5] << 8),
             len = (uint16_t)(ep0buf[6] | ep0buf[7] << 8);
    S.in_data = 0;
    S.in_left = 0;
    if (S.faddr != D.addr) {                            /* nobody there */
        S.csr0 = 0x10u;
        return;
    }
    S.csr0 = 0;
    if (rt == 0x80 && rq == 6) {
        S.in_data = val == 0x0100 ? D.dev : D.cfg;
        S.in_left = val == 0x0100 ? 18u : D.cfg_len;
        if (S.in_left > len) S.in_left = len;
    } else if (rt == 0 && rq == 5) {
        S.pend_addr = (uint8_t)val;
    } else if (rt == 0 && rq == 9) {
        D.conf = (uint8_t)val;
    } else if (rt == 1 && rq == 11) {
        if (idx < 8) D.alt[idx] = (uint8_t)val;
    } else if (rt == 0x22 && rq == 1) {
        S.out_stage = 1;
    } else
        S.csr0 = 0x04u;                                 /* stall */
}
static void deliver(uint32_t k)                         /* slot k asked: a packet of the device's endpoint, if one */
{
    uint32_t n = 0, i;
    if (S.faddr != D.addr || !D.conf || !S.s[k].buf)
        return;
    if (S.s[k].type == 1 && S.s[k].ep == D.aud_ep && D.aud_ep && D.alt[D.aud_iface] == 1) {
        uint8_t *b = S.s[k].buf;
        for (i = 0; i < D.aud_frames; i++, aud_seq++) {
            int16_t l = (int16_t)(aud_seq & 0x3FFF), r = (int16_t)-l;
            memcpy(b + n, &l, 2), n += 2;
            if (D.aud_ch == 2) memcpy(b + n, &r, 2), n += 2;
        }
        aud_pkts++;
    } else if (S.s[k].type == 2 && S.s[k].ep == D.midi_ep && D.midi_ep && midi_at < midi_n) {
        for (; midi_at < midi_n && n < 64u; midi_at++, n += 4)
            memcpy((uint8_t *)S.s[k].buf + n, &midi_q[midi_at], 4);
    } else
        return;
    S.s[k].cnt = (uint16_t)n;
    S.s[k].csr |= 1u;
    S.s[k].req = 0;
}
static void t_sie_wr(uint32_t r, uint32_t v)
{
    uint32_t k = S.idx;
    tr(r, v);
    if (r == S_FADDR) S.faddr = (uint8_t)v;
    else if (r == S_INDEX) S.idx = (uint8_t)v;
    else if (r == S_CSR0 && k == 0) {
        if (v == 0x0Au) setup();
        else if (v == 0x20u) {                          /* IN data */
            uint32_t n = S.in_left > 64u ? 64u : S.in_left;
            memcpy(ep0buf, S.in_data, n);
            S.in_data += n;
            S.in_left -= n;
            S.count0 = (uint8_t)n;
            S.csr0 = 0x01u;
        } else if (v == 0x02u) {                        /* OUT data (SET_CUR) */
            memcpy(D.rate, ep0buf, 3);
            S.out_stage = 0;
            S.csr0 = 0;
        } else if (v == 0x60u) {                        /* status IN */
            S.csr0 = 0x01u;
            if (S.pend_addr) D.addr = S.pend_addr, S.pend_addr = 0;
        } else
            S.csr0 = 0;
    } else if (r == 26u) S.s[k].type = (uint8_t)(v >> 4), S.s[k].ep = (uint8_t)(v & 15u);
    else if (r == S_RXCSR1) {
        if (v & 0x80u) S.s[k].csr = 0, S.s[k].req = 0;
        if (v & 0x10u) S.s[k].csr &= (uint8_t)~1u;
        if (v & 0x20u) S.s[k].req = 1;
    }
}
static uint32_t t_sie_rd(uint32_t r)
{
    uint32_t k = S.idx, v = 0;
    if (r == S_CSR0) v = S.csr0;
    else if (r == S_COUNT0 && k == 0) v = S.count0;    /* (COUNT0 is RXCOUNT1 of index 0) */
    else if (r == S_RXCSR1) {
        if (S.s[k].req && !(S.s[k].csr & 1u)) deliver(k);
        v = S.s[k].csr | (S.s[k].req ? 0x20u : 0u);
    } else if (r == S_RXCOUNT1) v = S.s[k].cnt & 0xFFu;
    else if (r == S_RXCOUNT2) v = S.s[k].cnt >> 8;
    tr(0x400 + r, v);
    return v;
}

#undef FELUCCA_USB_HOST
#define FELUCCA_USB_HOST 1
#define sie_wr t_sie_wr
#define sie_rd t_sie_rd
#define fm1_usb_ep_rxbuf t_rxbuf
#define fm1_usb_ep_enable t_ep_enable
#define fm1_usb_rx_sync() ((void)0)
#define fm1_usb_line t_line
#define fm1_usb_reset t_nop
#define fm1_usb_off t_nop
#define fm1_usb_host_attach t_attach
#define fm1_usb_ep0_send t_ep0_send
#define fm1_wdt_feed() ((void)fm1_ms++)
#ifndef UH_SRC
#define UH_SRC "../firmware/src/usb_host.c"
#endif
#include UH_SRC
#ifdef UH_GOLD                                          /* (V10.8.99's file: none of V10.9's names) */
#define UH_MSG_DUO 8
#define UH_AUD_MIDI 0x10u
#endif

static int bad;
static void check(const char *what, int ok) { printf("usbduo: %-76s %s\n", what, ok ? "ok" : "FAIL"); bad += !ok; }

static void plug(const uint8_t *dev, const uint8_t *cfg, uint32_t len)
{
    memset(&S, 0, sizeof S);
    memset(&uh, 0, sizeof uh);
    static uint8_t c[512];
    memcpy(c, cfg, len);                                /* wTotalLength: the whole of it */
    c[2] = (uint8_t)len, c[3] = (uint8_t)(len >> 8);
    D = (dev_t){.dev = dev, .cfg = c, .cfg_len = len};
    midi_n = midi_at = 0;
    mi_w = mi_r = 0;
    midi_in_overflow = 0;
    ui_w = ui_r = 0;
    memset(&uin, 0, sizeof uin);
    uh_aud_on = 0;
    uin_r48 = 0;
    aud_seq = aud_pkts = 0;
    trace = 0xCBF29CE484222325ull;
    uh.on = 1;
    uh_connect();
}
/* the endpoints the device answers on (the parsers' business: found from its descriptor by the test, as the device) */
static void polls(uint32_t n)                           /* TIMER5 at 2 kHz: the device sends a packet a frame (1 ms) */
{
    for (uint32_t i = 0; i < n; i++) {
        if (i & 1u) {                                   /* (iso: one per frame; a second ReqPkt in the frame finds none) */
            uint8_t e = D.aud_ep;
            D.aud_ep = 0;
            uh_poll();
            D.aud_ep = e;
        } else
            uh_poll();
    }
}

int main(void)
{
    static const uint8_t KDEV[18] = {18, 1, 0x10, 1, 0, 0, 0, 64, 1, 2, 3, 4, 0, 1, 1, 2, 0, 1};
    static const uint8_t KBD[] = {9, 2, 41, 0, 2, 1, 0, 0x80, 50,
                                  9, 4, 0, 0, 0, 1, 1, 0, 0,
                                  9, 4, 1, 0, 2, 1, 3, 0, 0,
                                  7, 5, 0x81, 2, 64, 0, 0,
                                  7, 5, 0x02, 2, 64, 0, 0};
    static const uint8_t UM2[] = {9, 2, 0, 0, 3, 1, 0, 0x80, 50,
                                  9, 4, 0, 0, 0, 1, 1, 0, 0,
                                  9, 4, 1, 0, 0, 1, 2, 0, 0,
                                  9, 4, 1, 1, 1, 1, 2, 0, 0,
                                  7, 0x24, 1, 1, 1, 1, 0,
                                  14, 0x24, 2, 1, 2, 2, 16, 2, 0x44, 0xAC, 0, 0x80, 0xBB, 0,
                                  9, 5, 0x01, 9, 192, 0, 1, 0, 0,
                                  9, 4, 2, 0, 0, 1, 2, 0, 0,
                                  9, 4, 2, 1, 1, 1, 2, 0, 0,
                                  7, 0x24, 1, 4, 1, 1, 0,
                                  14, 0x24, 2, 1, 2, 2, 16, 2, 0x44, 0xAC, 0, 0x80, 0xBB, 0,
                                  9, 5, 0x82, 5, 192, 0, 1, 0, 0};
    /* a composite at 48 kHz only, mono: MIDI streaming first (iface 1, bulk IN 0x83), then the capture (iface 2) */
    static const uint8_t DUO48[] = {9, 2, 0, 0, 3, 1, 0, 0x80, 50,
                                    9, 4, 0, 0, 0, 1, 1, 0, 0,
                                    9, 4, 1, 0, 2, 1, 3, 0, 0,
                                    7, 5, 0x03, 2, 64, 0, 0,
                                    7, 5, 0x83, 2, 64, 0, 0,
                                    9, 4, 2, 0, 0, 1, 2, 0, 0,
                                    9, 4, 2, 1, 1, 1, 2, 0, 0,
                                    7, 0x24, 1, 4, 1, 1, 0,
                                    11, 0x24, 2, 1, 1, 2, 16, 1, 0x80, 0xBB, 0,
                                    9, 5, 0x81, 5, 100, 0, 1, 0, 0};
    uint32_t i;
    uint64_t gold_kbd, gold_um2;

    /* a keyboard: MIDI only */
    plug(KDEV, KBD, sizeof KBD);
    D.midi_ep = 1;
    midi_q[midi_n++] = 0x643C9009u;
    midi_q[midi_n++] = 0x0000F80Fu;
    polls(40);
    gold_kbd = trace;
    check("a keyboard: MIDI ready, slot EP1 bulk IN 1, no audio, no slot EP2", uh.run && uh.msg == UH_MSG_MIDI &&
          !uh.aud && S.s[1].type == 2 && S.s[1].ep == 1 && S.s[1].buf == uh_rx && !S.s[2].buf && !uh_aud_on);
    check("a keyboard: its note and clock in the MIDI ring", mi_w == 2 && midi_in_q[0] == 0x643C9009u &&
          midi_in_q[1] == 0x0000F80Fu && midi_in_source[0] == 1);

    /* a UM2-like interface: audio only */
    plug(KDEV, UM2, sizeof UM2);
    D.aud_iface = 2, D.aud_ep = 2, D.aud_ch = 2, D.aud_frames = 44;
    polls(20);
    gold_um2 = trace;
    check("a UM2: AUDIO ready, slot EP1 iso IN 2 into ep4rx, no slot EP2, 44.1 set", uh.run && uh.msg == UH_MSG_AUDIO &&
          uh.aud == 2 && S.s[1].type == 1 && S.s[1].ep == 2 && S.s[1].buf == ep4rx && !S.s[2].buf && uh_aud_on &&
          D.rate[0] == 0x44 && D.rate[1] == 0xAC && !uin_r48);
    check("a UM2: 10 packets of 44 frames into the INPUT ring", aud_pkts == 10 && ui_w == 10u * 44u && !uin.overruns);
#ifdef UH_GOLD
    printf("#define GOLD_KBD 0x%016llxull\n#define GOLD_UM2 0x%016llxull\n", (unsigned long long)gold_kbd,
           (unsigned long long)gold_um2);
    return 0;
#else
    /* recorded from V10.8.99's usb_host.c (UH_GOLD=1, UH_SRC= that file): the very SIE writes and reads */
#define GOLD_KBD 0x3dfc31ddf8bfc12bull
#define GOLD_UM2 0x61db7d64bf14210cull
    check("a keyboard: the SIE trace as V10.8.99's (enumeration, start, 40 polls)", gold_kbd == GOLD_KBD);
    check("a UM2: the SIE trace as V10.8.99's (enumeration, SET_CUR, start, 20 polls)", gold_um2 == GOLD_UM2);
#endif

    /* another FM-1: usb.c's own descriptors (JIANT as a device: audio control, the input, MIDI streaming, CDC) */
    plug(DEV_DESC, CFG_DESC, sizeof CFG_DESC);
    {
        uh_midi_t m;
        uh_aud_t a;
        uh_parse_midi(CFG_DESC, sizeof CFG_DESC, &m);
        uh_parse_uac(CFG_DESC, sizeof CFG_DESC, &a);
        D.midi_ep = m.in_ep;
        D.aud_iface = a.iface, D.aud_ep = a.ep, D.aud_ch = 2, D.aud_frames = 44;
        check("another FM-1: its MIDI IN (bulk 0x81) and its capture (iso 0x84, stereo 16 bit) in one configuration",
              m.in_ep == 1 && m.in_type == 2 && a.ep == 4 && a.ch == 2 && a.cfg == m.cfg && a.iface != m.iface);
    }
    check("another FM-1: MIDI + AUDIO ready, both slots (EP1 iso 4 -> ep4rx, EP2 bulk 1 -> uh_rx), one address",
          uh.run && uh.msg == UH_MSG_DUO && uh.aud == (2u | UH_AUD_MIDI) && S.s[1].type == 1 && S.s[1].ep == 4 &&
          S.s[1].buf == ep4rx && S.s[2].type == 2 && S.s[2].ep == 1 && S.s[2].buf == uh_rx && S.enabled == 6u &&
          uh.dev == D.addr && uh_aud_on && uin_feed);
    check("another FM-1: configured, its capture alt selected, 44.1 kHz set (it offers 44.1 and 48)",
          D.conf == 1 && D.alt[D.aud_iface] == 1 && D.rate[0] == 0x44 && D.rate[1] == 0xAC && !uin_r48);
    midi_q[midi_n++] = 0x0000FA0Fu;                     /* start, 24 clocks, a note on and off, stop */
    for (i = 0; i < 24; i++)
        midi_q[midi_n++] = 0x0000F80Fu;
    midi_q[midi_n++] = 0x7F3C9009u;
    midi_q[midi_n++] = 0x003C8008u;
    midi_q[midi_n++] = 0x0000FE0Fu;                     /* active sensing: filtered */
    midi_q[midi_n++] = 0x0000FC0Fu;
    for (i = 0; i < 200u; i++) {                   /* 200 ms; the sequencer and the reader drain the rings meanwhile */
        polls(2);
        mi_r = mi_w;
        ui_r = ui_w;
    }
    {
        uint32_t clocks = 0, starts = 0, stops = 0, on = 0, off = 0, other = 0;
        for (i = 0; i < mi_w; i++) {
            uint32_t p = midi_in_q[i % MQ];
            if (p == 0x0000F80Fu) clocks++;
            else if (p == 0x0000FA0Fu) starts++;
            else if (p == 0x0000FC0Fu) stops++;
            else if (p == 0x7F3C9009u) on++;
            else if (p == 0x003C8008u) off++;
            else other++;
        }
        check("another FM-1: start, 24 clocks, note on / off, stop into the MIDI ring (USB source), sensing dropped",
              mi_w == 28 && starts == 1 && clocks == 24 && on == 1 && off == 1 && stops == 1 && !other &&
              midi_in_source[(mi_w - 1u) % MQ] == 1 && !midi_in_overflow && !uh.fault);
    }
    check("another FM-1: 200 packets of 44 frames into the INPUT ring meanwhile", aud_pkts == 200 && uin.pkts == 200 &&
          uin.frames == 200u * 44u && !uin.bad && !uin.overruns);
    {
        uint32_t w = ui_w, good = 1, f0 = 200u * 44u - UI_N;   /* the ring's last UI_N frames: L = f, R = -f */
        for (i = 0; i < UI_N; i++) {
            uint32_t v = ui_ring[(w - UI_N + i) & (UI_N - 1u)], f = (f0 + i) & 0x3FFFu;
            good &= (int16_t)v == (int16_t)f && (int16_t)(v >> 16) == (int16_t)-(int16_t)f;
        }
        check("another FM-1: the samples as sent, L and R in place", good);
    }
    {
        int32_t any = 0, neg = 1;
        ui_r = ui_w - 300u;                             /* (the reader primed from a fill of 300) */
        uin.gen_seen = uin.gen;
        uac_in_fill(32);
        uac_in_fill(32);
        for (i = 0; i < 32u; i++) {
            any |= uin_l[i];
            neg &= uin_l[i] >= 0 && uin_r[i] <= 0;
        }
        check("another FM-1: uac_in_fill takes it (uin_on: an INPUT track's uin_l / uin_r)", uin_on && any && neg);
    }
    S.s[2].csr |= 0x40u;                                /* the MIDI endpoint stalls: the whole device is lost */
    polls(1);
    check("another FM-1: a stall of its MIDI IN: a fault (the main loop resets the bus, looks again)", uh.fault && !uh.run);

    /* a composite at 48 kHz only, mono */
    plug(KDEV, DUO48, sizeof DUO48);
    D.midi_ep = 3, D.aud_iface = 2, D.aud_ep = 1, D.aud_ch = 1, D.aud_frames = 48;
    midi_q[midi_n++] = 0x0000F80Fu;
    polls(20);
    check("a composite, mono at 48 kHz only: both (EP1 iso 1, EP2 bulk 3), r48, no SET_CUR (one rate)",
          uh.msg == UH_MSG_DUO && uh.aud == (1u | UH_AUD_MIDI) && S.s[1].ep == 1 && S.s[2].ep == 3 && uin_r48 &&
          !D.rate[0] && mi_w == 1);
    check("a composite, mono: each sample doubled (L = R), 48 frames a packet",
          ui_w == 10u * 48u && (int16_t)ui_ring[47] == 47 && (int16_t)(ui_ring[47] >> 16) == 47);

    /* a composite whose capture is in another configuration: MIDI only, as before */
    {
        static const uint8_t TWO[] = {9, 2, 0, 0, 2, 1, 0, 0x80, 50,
                                      9, 4, 1, 0, 1, 1, 3, 0, 0,
                                      7, 5, 0x81, 2, 64, 0, 0,
                                      9, 2, 0, 0, 1, 2, 0, 0x80, 50,
                                      9, 4, 2, 1, 1, 1, 2, 0, 0,
                                      11, 0x24, 2, 1, 2, 2, 16, 1, 0x44, 0xAC, 0,
                                      9, 5, 0x82, 5, 192, 0, 1, 0, 0};
        plug(KDEV, TWO, sizeof TWO);
        check("MIDI in configuration 1, the capture in 2: MIDI only (as before)", uh.msg == UH_MSG_MIDI && !uh.aud &&
              !S.s[2].buf);
    }
    printf("usbduo: %s\n", bad ? "FAILED" : "all ok");
    return bad != 0;
}
