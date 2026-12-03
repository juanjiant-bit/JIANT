/* Capture: the ring of what was played, and the notes taken back out of it (capture.h). From fm1-lab
 * modules/capture (MIT, see its README). */
#include "capture.h"

void cap_clear(Cap *c) { c->n = c->taken = 0; }
void cap_consume(Cap *c) { c->taken = c->n; }

static uint16_t clamp_pos(int pos)
{
    return (uint16_t)(pos >= 0 && pos < (int)CAP_NOPOS ? pos : (int)CAP_NOPOS);
}

void cap_put(Cap *c, uint32_t t, int note, int on, int vel, int part, int pos)
{
    uint32_t slot = c->n % CAP_N;
    c->t[slot] = t;
    c->pos[slot] = clamp_pos(pos);
    c->note[slot] = (uint8_t)(note & 127);
    c->vel[slot] = (uint8_t)(on ? (vel < 1 ? 1 : vel > 127 ? 127 : vel) : 0);
    c->part[slot] = (uint8_t)part;
    c->n++;
}

static uint32_t first(const Cap *c)             /* the oldest event kept and not taken */
{
    uint32_t i = c->n > CAP_N ? c->n - CAP_N : 0u;
    return i > c->taken ? i : c->taken;
}

#define HELD(b, n) ((b)[(n) >> 5] >> ((n) & 31) & 1u)
#define SET(b, n) ((b)[(n) >> 5] |= 1u << ((n) & 31))
#define UNSET(b, n) ((b)[(n) >> 5] &= ~(1u << ((n) & 31)))

int cap_phrase(const Cap *c, uint32_t gap, uint32_t *from)
{
    uint32_t held[4] = {0, 0, 0, 0}, i, quiet = 0;
    int nheld = 0, found = 0, ever = 0;
    for (i = first(c); i < c->n; i++) {
        uint32_t slot = i % CAP_N;
        uint8_t note = c->note[slot];
        if (c->vel[slot]) {
            if (!nheld && (!ever || c->t[slot] - quiet >= gap)) {
                if (from)
                    *from = c->t[slot];
                found = 1;
            }
            ever = 1;
            if (!HELD(held, note)) {
                SET(held, note);
                nheld++;
            }
        } else if (HELD(held, note)) {
            UNSET(held, note);
            if (--nheld == 0)
                quiet = c->t[slot];
        }
    }
    return found;
}

int cap_take(const Cap *c, uint32_t from, uint32_t now, int pos_now, int need_pos,
             void (*emit)(const CapEv *e, void *ctx), void *ctx)
{
    uint32_t open[4] = {0, 0, 0, 0}, i;
    uint8_t part[128];                           /* each open note's part: its note-off at now carries it */
    int n, w, notes = 0, nopen = 0;
    CapEv ev;
    ev.rsv[0] = ev.rsv[1] = 0;
    for (i = first(c); i < c->n; i++) {
        uint32_t slot = i % CAP_N;
        uint32_t t = c->t[slot];
        uint16_t pos = c->pos[slot];
        uint8_t note = c->note[slot], vel = c->vel[slot], p = c->part[slot];
        if (t < from || (need_pos && pos == CAP_NOPOS))
            continue;
        if (vel) {
            if (HELD(open, note)) {              /* (on again without an off between: the first ends here) */
                if (emit) {
                    ev.t = t;
                    ev.pos = pos;
                    ev.note = note;
                    ev.on = ev.vel = 0;
                    ev.part = part[note];
                    emit(&ev, ctx);
                }
            } else {
                SET(open, note);
                nopen++;
            }
            notes++;
            part[note] = p;
            if (emit) {
                ev.t = t;
                ev.pos = pos;
                ev.note = note;
                ev.on = 1;
                ev.vel = vel;
                ev.part = p;
                emit(&ev, ctx);
            }
        } else if (HELD(open, note)) {
            UNSET(open, note);
            nopen--;
            if (emit) {
                ev.t = t;
                ev.pos = pos;
                ev.note = note;
                ev.on = ev.vel = 0;
                ev.part = p;
                emit(&ev, ctx);
            }
        }
    }
    if (nopen && emit) {                         /* still held: the note ends now */
        ev.t = now;
        ev.pos = clamp_pos(pos_now);
        ev.on = ev.vel = 0;
        for (w = 0; w < 4; w++) {
            uint32_t mask = open[w];
            if (!mask)
                continue;
            for (n = w << 5; mask; n++, mask >>= 1)
                if (mask & 1u) {
                    ev.note = (uint8_t)n;
                    ev.part = part[n];
                    emit(&ev, ctx);
                }
        }
    }
    return notes;
}

uint32_t cap_loop_len(uint32_t span, uint32_t bar, uint32_t max_bars)
{
    uint32_t bars = 1;
    if (!bar || !max_bars)
        return 0;
    while (bars < max_bars && span > 0 && bars <= (span - 1u) / bar) {
        if (bars > max_bars / 2u) {
            bars = max_bars;
            break;
        }
        bars <<= 1;
    }
    return bars * bar;
}
