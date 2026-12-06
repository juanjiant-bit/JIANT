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

static int find_key(const uint16_t *arr, int n, uint16_t key)
{
    int i;
    for (i = 0; i < n; i++)
        if (arr[i] == key)
            return i;
    return -1;
}

int cap_phrase(const Cap *c, uint32_t gap, uint32_t *from)
{
    uint16_t held[CAP_N];
    uint32_t i, quiet = 0;
    int nheld = 0, found = 0, ever = 0;
    for (i = first(c); i < c->n; i++) {
        uint32_t slot = i % CAP_N;
        uint16_t key = (uint16_t)(((uint16_t)c->part[slot] << 7) | c->note[slot]);
        int idx = find_key(held, nheld, key);
        if (c->vel[slot]) {
            if (!nheld && (!ever || c->t[slot] - quiet >= gap)) {
                if (from)
                    *from = c->t[slot];
                found = 1;
            }
            ever = 1;
            if (idx < 0 && nheld < CAP_N)
                held[nheld++] = key;
        } else if (idx >= 0) {
            held[idx] = held[--nheld];
            if (nheld == 0)
                quiet = c->t[slot];
        }
    }
    return found;
}

int cap_take(const Cap *c, uint32_t from, uint32_t now, int pos_now, int need_pos,
             void (*emit)(const CapEv *e, void *ctx), void *ctx)
{
    uint16_t open[CAP_N];
    uint32_t i;
    int j, notes = 0, nopen = 0;
    CapEv ev;
    ev.rsv[0] = ev.rsv[1] = 0;
    for (i = first(c); i < c->n; i++) {
        uint32_t slot = i % CAP_N;
        uint32_t t = c->t[slot];
        uint16_t pos = c->pos[slot];
        uint8_t note = c->note[slot], vel = c->vel[slot], p = c->part[slot];
        uint16_t key;
        int idx;
        if (t < from || (need_pos && pos == CAP_NOPOS))
            continue;
        key = (uint16_t)(((uint16_t)p << 7) | note);
        idx = find_key(open, nopen, key);
        if (vel) {
            if (idx >= 0) {                      /* (on again on same part without an off between: first ends here) */
                if (emit) {
                    ev.t = t;
                    ev.pos = pos;
                    ev.note = note;
                    ev.on = ev.vel = 0;
                    ev.part = p;
                    emit(&ev, ctx);
                }
            } else if (nopen < CAP_N) {
                open[nopen++] = key;
            }
            notes++;
            if (emit) {
                ev.t = t;
                ev.pos = pos;
                ev.note = note;
                ev.on = 1;
                ev.vel = vel;
                ev.part = p;
                emit(&ev, ctx);
            }
        } else if (idx >= 0) {
            open[idx] = open[--nopen];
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
        for (j = 0; j < nopen; j++) {
            ev.note = (uint8_t)(open[j] & 127u);
            ev.part = (uint8_t)(open[j] >> 7);
            emit(&ev, ctx);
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
