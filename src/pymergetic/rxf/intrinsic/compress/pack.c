/* pymergetic.rxf.intrinsic.compress.pack — the unit.
 *
 * The header is the ABI (pack.h); this unit includes it and the
 * snippet primitives. The greedy LZ77 parser of round 1: at each
 * position the longest match in the window wins, the literals
 * fill the gaps. The window is the whole past (round 1 keeps the
 * law simple — a hash chain is a later round's speed).
 */
#include "pymergetic/rxf/intrinsic/compress/pack.h"

#include "pymergetic/rxf/intrinsic/compress/__init__.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include <stddef.h>
#include <stdint.h>

/* how far back a match may sit (the LZ4 window: 64 KiB — the
 * offset rides the stream as a u16, so the honest reach is
 * 65535: a match EXACTLY 65536 back would write offset 0x10000,
 * truncating to 0 in the two-byte store (the malformed stream
 * unpack then refuses — the round-S1 seal proof caught it on
 * the fat sources past 100 KiB). The window keeps the u16's own
 * law: every match offset packs lossless.) */
#define WINDOW 65535u

/* the room check */
static int room(size_t put, size_t dst_cap, size_t n) {
    return put + n <= dst_cap;
}

/* the match: at least 4 bytes (the LZ4 law), the longest wins */
static size_t best_match(const uint8_t *src, size_t src_len, size_t at, size_t *out_offset) {
    size_t best_len = 0u;
    size_t best_off = 0u;
    size_t start = at > WINDOW ? at - WINDOW : 0u;
    for (size_t cand = start; cand + 4u <= at; ++cand) {
        /* the first 4 bytes must match (the cheap gate) */
        if (src[cand] != src[at] || src[cand + 1u] != src[at + 1u] ||
            src[cand + 2u] != src[at + 2u] || src[cand + 3u] != src[at + 3u]) {
            continue;
        }
        size_t len = 4u;
        while (at + len < src_len && src[cand + len] == src[at + len] && len < (1u << 18)) {
            ++len;
        }
        if (len > best_len) {
            best_len = len;
            best_off = at - cand;
        }
    }
    *out_offset = best_off;
    return best_len;
}

int pymergetic_rxf_intrinsic_compress_pack(const uint8_t *src, size_t src_len, uint8_t *dst,
                                           size_t dst_cap, size_t *out_len) {
    size_t at = 0u;  /* the read cursor */
    size_t put = 0u; /* the write cursor */

    /* the seal */
    if (!room(put, dst_cap, 4u)) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_word_write(pymergetic_rxf_intrinsic_core_ptr_add_mut(dst, put),
                                             4u, PYMERGETIC_RXF_INTRINSIC_COMPRESS_SEAL);
    put += 4u;

    while (at < src_len) {
        /* the literals run to the next match (or the end) */
        size_t lit_start = at;
        size_t match_off = 0u;
        size_t match_len = 0u;
        for (;;) {
            if (at + 4u > src_len) {
                break; /* not enough for a match: the rest is literals */
            }
            size_t off = 0u;
            size_t len = best_match(src, src_len, at, &off);
            if (len >= 4u) {
                match_len = len;
                match_off = off;
                break;
            }
            ++at;
        }
        /* the last sequence holds only literals: a tail too short for
         * a match rides as the final literal run (round S1's seal proof
         * caught the tail loss: bytes [at, src_len) never rode) */
        if (match_len == 0u) {
            at = src_len;
        }
        size_t lit_len = at - lit_start;

        /* the token: the literal length's high nibble (15 means
         * more), the match length's low nibble (len - 4, 15 more) */
        size_t lit_field = lit_len < 15u ? lit_len : 15u;
        size_t ml_field = 0u;
        if (match_len != 0u) {
            size_t ml = match_len - 4u;
            ml_field = ml < 15u ? ml : 15u;
        }
        if (!room(put, dst_cap, 1u)) {
            return -1;
        }
        pymergetic_rxf_intrinsic_core_byte_set(pymergetic_rxf_intrinsic_core_ptr_add_mut(dst, put),
                                               (uint8_t)((lit_field << 4u) | ml_field));
        ++put;
        /* the extra literal length bytes */
        if (lit_len >= 15u) {
            size_t rest = lit_len - 15u;
            for (;;) {
                if (!room(put, dst_cap, 1u)) {
                    return -1;
                }
                pymergetic_rxf_intrinsic_core_byte_set(
                    pymergetic_rxf_intrinsic_core_ptr_add_mut(dst, put),
                    (uint8_t)(rest >= 255u ? 255u : rest));
                ++put;
                if (rest < 255u) {
                    break;
                }
                rest -= 255u;
            }
        }
        /* the literals */
        if (!room(put, dst_cap, lit_len)) {
            return -1;
        }
        for (size_t i = 0; i < lit_len; ++i) {
            pymergetic_rxf_intrinsic_core_byte_set(
                pymergetic_rxf_intrinsic_core_ptr_add_mut(dst, put + i), src[lit_start + i]);
        }
        put += lit_len;

        /* the match (the last sequence holds none) */
        if (match_len == 0u) {
            break;
        }
        if (!room(put, dst_cap, 2u)) {
            return -1;
        }
        pymergetic_rxf_intrinsic_core_word_write(
            pymergetic_rxf_intrinsic_core_ptr_add_mut(dst, put), 2u, (uint64_t)match_off);
        put += 2u;
        size_t ml_rest = match_len - 4u;
        if (ml_field == 15u) {
            size_t rest = ml_rest - 15u;
            for (;;) {
                if (!room(put, dst_cap, 1u)) {
                    return -1;
                }
                pymergetic_rxf_intrinsic_core_byte_set(
                    pymergetic_rxf_intrinsic_core_ptr_add_mut(dst, put),
                    (uint8_t)(rest >= 255u ? 255u : rest));
                ++put;
                if (rest < 255u) {
                    break;
                }
                rest -= 255u;
            }
        }
        at += match_len;
    }
    *out_len = put;
    return 0;
}
