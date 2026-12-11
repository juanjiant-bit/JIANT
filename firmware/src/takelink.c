/* Takelink: Base64URL take encoder/decoder (takelink.h). From fm1-lab modules/takelink (MIT). */
#include "takelink.h"

static const char b64u_enc[64] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

static int b64u_val(char c)
{
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return 26 + (c - 'a');
    if (c >= '0' && c <= '9') return 52 + (c - '0');
    if (c == '-') return 62;
    if (c == '_') return 63;
    return -1;
}

typedef struct {
    char *out;
    size_t cap, len;
    uint32_t bitbuf;
    int bits;
    int err;
} Enc;

static void enc_byte(Enc *e, uint8_t b)
{
    if (e->err)
        return;
    e->bitbuf = (e->bitbuf << 8) | b;
    e->bits += 8;
    while (e->bits >= 6) {
        e->bits -= 6;
        if (e->len + 1 >= e->cap) {
            e->err = 1;
            return;
        }
        e->out[e->len++] = b64u_enc[(e->bitbuf >> e->bits) & 63u];
    }
}

static void enc_varint(Enc *e, uint32_t v)
{
    do {
        uint8_t b = (uint8_t)(v & 0x7Fu);
        v >>= 7;
        if (v)
            b |= 0x80u;
        enc_byte(e, b);
    } while (v && !e->err);
}

static size_t enc_finish(Enc *e)
{
    if (e->err)
        return 0;
    if (e->bits > 0) {
        if (e->len + 1 >= e->cap) {
            e->err = 1;
            return 0;
        }
        e->out[e->len++] = b64u_enc[(e->bitbuf << (6 - e->bits)) & 63u];
    }
    if (e->len >= e->cap)
        return 0;
    e->out[e->len] = '\0';
    return e->len;
}

size_t tlink_encode(uint16_t bpm, uint16_t tpqn, const TLinkEv *ev, size_t n,
                    char *out, size_t out_cap)
{
    Enc e;
    size_t i;
    uint32_t prev_t = 0;
    uint8_t cur_part = 0;
    if (!out || out_cap < 2 || !tpqn || (n > 0 && !ev))
        return 0;
    e.out = out;
    e.cap = out_cap;
    e.len = 0;
    e.bitbuf = 0;
    e.bits = 0;
    e.err = 0;

    enc_byte(&e, (uint8_t)TLINK_VERSION);
    enc_varint(&e, bpm);
    enc_varint(&e, tpqn);

    for (i = 0; i < n && !e.err; i++) {
        uint32_t dt = ev[i].t >= prev_t ? ev[i].t - prev_t : 0u;
        uint8_t on = ev[i].on ? 1u : 0u;
        uint8_t note = (uint8_t)(ev[i].note & 127u);
        uint8_t vel = (uint8_t)(ev[i].vel & 127u);
        uint8_t has_part = (ev[i].part != cur_part) ? 1u : 0u;
        enc_varint(&e, dt);
        enc_byte(&e, (uint8_t)((on << 7) | note));
        enc_byte(&e, (uint8_t)((has_part << 7) | vel));
        if (has_part) {
            enc_byte(&e, ev[i].part);
            cur_part = ev[i].part;
        }
        prev_t = ev[i].t;
    }
    return enc_finish(&e);
}

typedef struct {
    const char *in;
    size_t len, pos;
    uint32_t bitbuf;
    int bits;
    int err;
} Dec;

static int dec_byte(Dec *d, uint8_t *out)
{
    while (d->bits < 8) {
        int v;
        if (d->pos >= d->len)
            return 0;
        v = b64u_val(d->in[d->pos++]);
        if (v < 0) {
            d->err = 1;
            return 0;
        }
        d->bitbuf = (d->bitbuf << 6) | (uint32_t)v;
        d->bits += 6;
    }
    d->bits -= 8;
    *out = (uint8_t)((d->bitbuf >> d->bits) & 0xFFu);
    return 1;
}

static int dec_varint(Dec *d, uint32_t *out)
{
    uint32_t v = 0;
    int shift = 0;
    for (;;) {
        uint8_t b;
        if (!dec_byte(d, &b))
            return 0;
        if (shift > 28 || (shift == 28 && (b & 0xF0u))) {
            d->err = 1;
            return 0;
        }
        v |= (uint32_t)(b & 0x7Fu) << shift;
        if (!(b & 0x80u)) {
            *out = v;
            return 1;
        }
        shift += 7;
    }
}

int tlink_decode(const char *in, size_t in_len, uint16_t *bpm, uint16_t *tpqn,
                 void (*emit)(const TLinkEv *e, void *ctx), void *ctx)
{
    Dec d;
    uint8_t ver, b1, b2, cur_part = 0;
    uint32_t v_bpm, v_tpqn, cur_t = 0;
    int count = 0;
    if (!in || in_len == 0)
        return -1;
    d.in = in;
    d.len = in_len;
    d.pos = 0;
    d.bitbuf = 0;
    d.bits = 0;
    d.err = 0;

    if (!dec_byte(&d, &ver) || ver != TLINK_VERSION)
        return -1;
    if (!dec_varint(&d, &v_bpm) || v_bpm > 0xFFFFu)
        return -1;
    if (!dec_varint(&d, &v_tpqn) || v_tpqn == 0 || v_tpqn > 0xFFFFu)
        return -1;
    if (bpm)
        *bpm = (uint16_t)v_bpm;
    if (tpqn)
        *tpqn = (uint16_t)v_tpqn;

    for (;;) {
        uint32_t dt;
        TLinkEv ev;
        /* Check if we are cleanly at EOF (no remaining full bytes, trailing pad bits zero) */
        if (d.pos >= d.len && d.bits < 8) {
            if (d.bits > 0 && (d.bitbuf & ((1u << d.bits) - 1u)) != 0)
                return -1;
            break;
        }
        if (!dec_varint(&d, &dt))
            return -1;
        if (!dec_byte(&d, &b1) || !dec_byte(&d, &b2))
            return -1;
        if (b2 & 0x80u) {
            if (!dec_byte(&d, &cur_part))
                return -1;
        }
        if (dt > UINT32_MAX - cur_t)
            return -1;
        cur_t += dt;
        ev.t = cur_t;
        ev.on = (uint8_t)(b1 >> 7);
        ev.note = (uint8_t)(b1 & 0x7Fu);
        ev.vel = (uint8_t)(b2 & 0x7Fu);
        ev.part = cur_part;
        if (emit)
            emit(&ev, ctx);
        count++;
    }
    return d.err ? -1 : count;
}
