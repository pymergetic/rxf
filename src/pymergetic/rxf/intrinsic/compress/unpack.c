/* pymergetic.rxf.intrinsic.compress.unpack — the unit.
 *
 * The header is the ABI (unpack.h); this unit includes it and the
 * snippet primitives (the byte law). The LZ4 BLOCK decode, plain
 * arithmetic, no libc — the snippet law.
 */
#include "pymergetic/rxf/intrinsic/compress/unpack.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/compress/__init__.h"
#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_compress_unpack(
    const uint8_t *src, size_t src_len, uint8_t *out, size_t *io_out_len
) {
    /* the seal: 4 bytes naming the law */
    if (src_len < 4u) {
        return -1;
    }
    uint64_t seal = pymergetic_rxf_intrinsic_core_word_read(src, 4u);
    if (seal != PYMERGETIC_RXF_INTRINSIC_COMPRESS_SEAL) {
        return -1; /* another law's seal: refused */
    }
    size_t at = 4u;        /* the read cursor */
    size_t put = 0u;       /* the write cursor */
    size_t cap = *io_out_len;

    while (at < src_len) {
        /* the token */
        uint8_t token = pymergetic_rxf_intrinsic_core_byte_get(
            pymergetic_rxf_intrinsic_core_ptr_add(src, at)
        );
        ++at;
        uint32_t lit_len = (uint32_t)(token >> 4);
        uint32_t match_len = (uint32_t)(token & 0x0Fu);

        /* the literal length's extra bytes (15 means more) */
        if (lit_len == 15u) {
            for (;;) {
                if (at >= src_len) {
                    return -1;
                }
                uint8_t b = pymergetic_rxf_intrinsic_core_byte_get(
                    pymergetic_rxf_intrinsic_core_ptr_add(src, at)
                );
                ++at;
                lit_len += b;
                if (b != 255u) {
                    break;
                }
            }
        }
        /* the literals */
        if (lit_len > src_len - at || lit_len > cap - put) {
            return -1; /* malformed or the room is short */
        }
        for (uint32_t i = 0; i < lit_len; ++i) {
            pymergetic_rxf_intrinsic_core_byte_set(
                pymergetic_rxf_intrinsic_core_ptr_add_mut(out, put),
                pymergetic_rxf_intrinsic_core_byte_get(
                    pymergetic_rxf_intrinsic_core_ptr_add(src, at + i)
                )
            );
            ++put;
        }
        at += lit_len;

        /* the last sequence holds only literals */
        if (at == src_len) {
            break;
        }
        /* the match offset */
        if (at + 2u > src_len) {
            return -1;
        }
        uint32_t offset = (uint32_t)pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(src, at), 2u
        );
        at += 2u;
        if (offset == 0u || offset > put) {
            return -1; /* an offset before the start: malformed */
        }
        /* the match length's extra bytes (4 + the token's low nibble) */
        uint32_t mlen = match_len + 4u;
        if (match_len == 15u) {
            for (;;) {
                if (at >= src_len) {
                    return -1;
                }
                uint8_t b = pymergetic_rxf_intrinsic_core_byte_get(
                    pymergetic_rxf_intrinsic_core_ptr_add(src, at)
                );
                ++at;
                mlen += b;
                if (b != 255u) {
                    break;
                }
            }
        }
        /* the match: copy from out's past (overlapping copies run
         * byte by byte — the honest LZ4 law) */
        if (mlen > cap - put) {
            return -1;
        }
        for (uint32_t i = 0; i < mlen; ++i) {
            uint8_t b = pymergetic_rxf_intrinsic_core_byte_get(
                pymergetic_rxf_intrinsic_core_ptr_add(out, put - offset)
            );
            pymergetic_rxf_intrinsic_core_byte_set(
                pymergetic_rxf_intrinsic_core_ptr_add_mut(out, put), b
            );
            ++put;
        }
    }
    *io_out_len = put;
    return 0;
}
