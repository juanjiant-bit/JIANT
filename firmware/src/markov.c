/* Markov: compact pitch-class + rhythm transition model (markov.h). From fm1-lab modules/markov (MIT). */
#include "markov.h"

/* IOI bin multipliers in 1/16ths of a beat: 1/4, 1/2, 3/4, 1, 1.5, 2, 3, 4 beats?
 * Better: musical subdivisions of a quarter note (beat): 1/4 (16th), 1/2 (8th), 3/4 (dotted 16th/8th),
 * 1 (quarter), 1.5 (dotted quarter), 2 (half), 3 (dotted half), 4 (whole) -> in 16ths of a beat:
 * 4, 8, 12, 16, 24, 32, 48, 64. */
static const uint8_t ioi_sixteenths[MARKOV_IOI] = {4, 8, 12, 16, 24, 32, 48, 64};

static uint32_t xorshift32(uint32_t *s)
{
    uint32_t x = *s ? *s : 0x6D2B79F5u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *s = x;
    return x;
}

static uint8_t quantize_ioi(uint32_t dt, uint32_t beat)
{
    uint8_t b;
    /* Compare dt against midpoints between adjacent bins without overflow */
    for (b = 0; b + 1 < MARKOV_IOI; b++) {
        uint32_t mid_16 = (uint32_t)(ioi_sixteenths[b] + ioi_sixteenths[b + 1]); /* in 32nds of a beat */
        uint32_t thresh = (beat / 32u) * mid_16 + ((beat % 32u) * mid_16) / 32u;
        if (dt <= thresh)
            return b;
    }
    return MARKOV_IOI - 1;
}

static uint32_t ioi_to_ticks(uint8_t bin, uint32_t beat)
{
    uint32_t s = ioi_sixteenths[bin < MARKOV_IOI ? bin : MARKOV_IOI - 1];
    uint32_t t = (beat / 16u) * s + ((beat % 16u) * s) / 16u;
    return t ? t : 1u;
}

static void bump_row(uint8_t *row, int n, int col)
{
    int i;
    if (row[col] == 255u) {                      /* age row on saturation so model keeps adapting */
        for (i = 0; i < n; i++)
            row[i] >>= 1;
    }
    row[col]++;
}

static int sample_row(const uint8_t *row, int n, uint32_t *rng)
{
    uint32_t sum = 0, pick, acc = 0;
    int i;
    for (i = 0; i < n; i++)
        sum += row[i];
    if (!sum)
        return -1;
    pick = xorshift32(rng) % sum;
    for (i = 0; i < n; i++) {
        acc += row[i];
        if (pick < acc)
            return i;
    }
    return n - 1;
}

static uint8_t nearest_octave(int cur_note, int target_pc, uint8_t lo, uint8_t hi)
{
    int first = (int)lo + ((target_pc - ((int)lo % 12) + 12) % 12);
    int best = -1, best_d = 128, cand;
    for (cand = first; cand <= (int)hi; cand += 12) {
        int d = cand - cur_note;
        if (d < 0)
            d = -d;
        if (d < best_d) {
            best_d = d;
            best = cand;
        }
    }
    if (best < 0) {                              /* lo..hi narrower than an octave without target_pc */
        int base = ((int)lo / 12) * 12 + target_pc;
        best = base < (int)lo ? base + 12 : base;
        if (best > 127)
            best = target_pc;
    }
    return (uint8_t)(best & 127);
}

void markov_init(Markov *m, uint32_t seed)
{
    int i, j;
    for (i = 0; i < MARKOV_PCS; i++)
        for (j = 0; j < MARKOV_PCS; j++)
            m->pc[i][j] = 0;
    for (i = 0; i < MARKOV_IOI; i++)
        for (j = 0; j < MARKOV_IOI; j++)
            m->ioi[i][j] = 0;
    m->rng = seed ? seed : 0x6D2B79F5u;
    m->last_t = 0;
    m->last_pc = 0;
    m->last_ioi = 1;
    m->min_note = 127;
    m->max_note = 0;
    m->vel_ema = 96;
    m->has_last = 0;
    m->rsv[0] = m->rsv[1] = 0;
}

void markov_break(Markov *m)
{
    m->has_last = 0;
}

void markov_feed(Markov *m, uint32_t t, uint32_t beat, int note, int vel)
{
    uint8_t n = (uint8_t)(note & 127);
    uint8_t pc = (uint8_t)(n % 12u);
    uint8_t v = (uint8_t)(vel < 1 ? 1 : vel > 127 ? 127 : vel);
    if (!beat || beat > UINT32_MAX / 4u)
        return;
    if (n < m->min_note)
        m->min_note = n;
    if (n > m->max_note)
        m->max_note = n;
    m->vel_ema = (uint8_t)((m->vel_ema * 3u + v) >> 2);
    if (m->has_last) {
        uint32_t dt = t - m->last_t;
        if (dt < beat * 4u) {
            uint8_t bin = quantize_ioi(dt, beat);
            bump_row(m->pc[m->last_pc], MARKOV_PCS, pc);
            if (m->has_last >= 2u)
                bump_row(m->ioi[m->last_ioi], MARKOV_IOI, bin);
            m->last_ioi = bin;
            m->has_last = 2u;
        } else {
            m->has_last = 1u;
        }
    } else {
        m->has_last = 1u;
    }
    m->last_t = t;
    m->last_pc = pc;
}

int markov_reply(Markov *m, int seed_note, uint32_t beat, int count,
                 void (*emit)(uint32_t dt, uint8_t note, uint8_t vel, void *ctx), void *ctx)
{
    int i, cur_note = seed_note & 127, cur_pc = cur_note % 12, cur_ioi = m->last_ioi;
    uint8_t lo = m->min_note <= m->max_note ? m->min_note : 36;
    uint8_t hi = m->min_note <= m->max_note ? m->max_note : 84;
    int emitted = 0;
    if (!beat || beat > UINT32_MAX / 4u || count <= 0)
        return 0;
    for (i = 0; i < count; i++) {
        int next_pc = sample_row(m->pc[cur_pc], MARKOV_PCS, &m->rng);
        int next_ioi;
        uint8_t out_note, out_vel;
        uint32_t dt;
        if (next_pc < 0) {                       /* fallback: pick any row that has data */
            int r;
            for (r = 0; r < MARKOV_PCS && next_pc < 0; r++)
                next_pc = sample_row(m->pc[r], MARKOV_PCS, &m->rng);
            if (next_pc < 0)
                break;
        }
        next_ioi = sample_row(m->ioi[cur_ioi], MARKOV_IOI, &m->rng);
        if (next_ioi < 0)
            next_ioi = cur_ioi;
        out_note = nearest_octave(cur_note, next_pc, lo, hi);
        dt = ioi_to_ticks((uint8_t)next_ioi, beat);
        /* subtle velocity humanization (+/- 7) */
        {
            int jitter = (int)(xorshift32(&m->rng) & 15u) - 7;
            int v = (int)m->vel_ema + jitter;
            out_vel = (uint8_t)(v < 1 ? 1 : v > 127 ? 127 : v);
        }
        if (emit)
            emit(dt, out_note, out_vel, ctx);
        cur_note = out_note;
        cur_pc = next_pc;
        cur_ioi = next_ioi;
        emitted++;
    }
    return emitted;
}
