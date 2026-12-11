/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 phixofor (fm1-lab) */
/* TAKELINK (fm1-lab #17): compact Base64URL take serializer/deserializer for captured phrases.
 *   cap_export_link: encodes the latest captured phrase into a Base64URL token (0 B static RAM).
 *   cap_import_link: validates a token whole-token first, then writes its notes into a track's steps.
 * The codec is fm1-lab's portable module (takelink.c, 0 B static). Included by seq.c after seq_markov.c. */
#include "takelink.c"

enum { TLINK_MAX_EV = 64 };

typedef struct {
    TLinkEv ev[TLINK_MAX_EV];
    uint32_t n;
    uint32_t t0;
    uint32_t beat;
    uint8_t has_t0;
    uint8_t overflow;
} TLinkCollect;

static void tlink_collect_cb(const CapEv *e, void *p)
{
    TLinkCollect *c = (TLinkCollect *)p;
    uint32_t dt_samp, tick;
    if (c->n >= TLINK_MAX_EV) {
        c->overflow = 1u;
        return;
    }
    if (!c->has_t0) {
        c->t0 = e->t;
        c->has_t0 = 1u;
    }
    dt_samp = e->t - c->t0;
    tick = c->beat ? (uint32_t)(((uint64_t)dt_samp * 96u) / c->beat) : 0u;
    c->ev[c->n].t = tick;
    c->ev[c->n].note = e->note;
    c->ev[c->n].vel = e->vel;
    c->ev[c->n].on = e->on;
    c->ev[c->n].part = e->part;
    c->n++;
}

/* encode the latest captured phrase into a Base64URL token; returns length or 0 if empty/overflow */
static uint32_t cap_export_link(char *out, uint32_t out_cap)
{
    uint32_t g = motion_guard(), now = cap_clk, from = 0u, bar, beat, len;
    TLinkCollect c;
    if (!out || !out_cap) {
        motion_unguard(g);
        return 0u;
    }
    beat = div_samples(2) * 4u;
    bar = 4u * beat;
    if (!cap_phrase(&cap, 2u * bar, &from)) {
        motion_unguard(g);
        return 0u;
    }
    memset(&c, 0, sizeof c);
    c.beat = beat;
    cap_take(&cap, from, now, -1, 0, tlink_collect_cb, &c);
    motion_unguard(g);
    if (!c.n || c.overflow)
        return 0u;
    len = tlink_encode((uint16_t)song.g[G_BPM], 96u, c.ev, c.n, out, out_cap);
    return len;
}

typedef struct {
    track_t *t;
    uint32_t len;
    uint16_t tpqn;
    uint32_t written;
} TLinkImport;

static void tlink_import_cb(const TLinkEv *e, void *p)
{
    TLinkImport *im = (TLinkImport *)p;
    uint64_t u64;
    uint32_t u;
    if (!e->on || !im->tpqn)
        return;
    u64 = ((uint64_t)e->t * 4u) / (uint64_t)im->tpqn;
    if (u64 >= im->len)
        return;
    u = (uint32_t)u64;
    if (drum_track(im->t)) {
        uint8_t tc = dx_in_tch, ra = dx_in_rat;
        dx_in_tch = dx_in_rat = 0;
        rec_drum(im->t, &im->t->step[seq_src(im->t, u)], e->note, e->vel, 0);
        dx_in_tch = tc;
        dx_in_rat = ra;
    } else {
        rec_put(im->t, &im->t->step[seq_src(im->t, u)], e->note, e->vel, 0);
    }
    im->written++;
}

/* validate a Base64URL take token whole-token first, then write its notes into track t */
static uint32_t cap_import_link(const char *tok, uint32_t tok_len, track_t *t)
{
    uint16_t bpm = 0u, tpqn = 0u;
    int n;
    uint32_t g;
    TLinkImport im;
    if (!tok || !tok_len || !t)
        return 0u;
    /* Pass 1: validate entire token before mutating track */
    n = tlink_decode(tok, tok_len, &bpm, &tpqn, NULL, NULL);
    if (n <= 0 || !tpqn)
        return 0u;
    /* Pass 2: decode into track steps */
    g = motion_guard();
    memset(&im, 0, sizeof im);
    im.t = t;
    im.len = cap_len(t);
    im.tpqn = tpqn;
    n = tlink_decode(tok, tok_len, NULL, NULL, tlink_import_cb, &im);
    if (n <= 0) {
        motion_unguard(g);
        return 0u;
    }
    if (im.written)
        t->seq_active = 1;
    motion_unguard(g);
    return (uint32_t)n;
}
