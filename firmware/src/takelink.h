/* Takelink: compact binary + Base64URL encoder/decoder for sharing a captured take as a short URL.
 * Portable C99, no libc, no malloc. From fm1-lab modules/takelink (MIT, see its README).
 *
 * Wire format (before Base64URL, no padding):
 *   byte 0: version (1)
 *   varint: bpm (0..65535)
 *   varint: tpqn (ticks per quarter note, 1..65535)
 *   repeated events:
 *     varint: dt (ticks since previous event)
 *     byte:   (on ? 0x80 : 0) | (note & 0x7F)
 *     byte:   (has_part ? 0x80 : 0) | (vel & 0x7F)
 *     [byte]: part (only present when has_part == 1; otherwise inherits previous event's part, initially 0)
 */
#pragma once
#include <stddef.h>
#include <stdint.h>

#define TLINK_VERSION 1u

typedef struct TLinkEv {
    uint32_t t;                                  /* absolute tick (monotonic, >= 0) */
    uint8_t note;                                /* 0..127 */
    uint8_t on;                                  /* 0 or 1 */
    uint8_t vel;                                 /* 0..127 */
    uint8_t part;                                /* 0..255 */
} TLinkEv;

/* Encode 'n' events into a NUL-terminated Base64URL string in 'out' (capacity 'out_cap' bytes).
 * Returns encoded string length (excluding NUL), or 0 on error (buffer too small / invalid args). */
size_t tlink_encode(uint16_t bpm, uint16_t tpqn, const TLinkEv *ev, size_t n,
                    char *out, size_t out_cap);

/* Decode a Base64URL string 'in' of length 'in_len' and emit each event via callback.
 * Writes header fields to *bpm and *tpqn if non-NULL.
 * Returns number of decoded events (>= 0), or -1 on malformed/truncated/unsupported input.
 * Note: on failure, *bpm and *tpqn may already have been written and earlier emit callbacks are not undone;
 * call with NULL outputs and NULL emit first to validate the whole token before applying it. */
int tlink_decode(const char *in, size_t in_len, uint16_t *bpm, uint16_t *tpqn,
                 void (*emit)(const TLinkEv *e, void *ctx), void *ctx);
