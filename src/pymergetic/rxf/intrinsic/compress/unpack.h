/* pymergetic.rxf.intrinsic.compress.unpack — sealed bytes to a
 * byte range (the streaming decompressor).
 *
 * The job (docs/specs/architecture/intrinsics.md — Compression):
 * unpack is enough for the seat to read a compressed image; pack
 * exists so the floor can write one again. This leaf carries the
 * LZ4 BLOCK decode: the seal (4 bytes: the law's name) then the
 * block sequence — token, literals, offset, match length. The
 * decompression is the honest streaming shape: a cursor in, a
 * cursor out, a sequence at a time.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_COMPRESS_UNPACK_H
#define PYMERGETIC_RXF_INTRINSIC_COMPRESS_UNPACK_H

#include "pymergetic/rxf/intrinsic/compress/__init__.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Unpack the sealed bytes: the seal (the law's name) then the
 * LZ4 block. out answers the original bytes; the caller's room
 * (out_len in) names the cap, the answer names the written
 * length. Returns 0 on success; -1 when the seal is wrong, the
 * block is malformed, or the room is short. */
int pymergetic_rxf_intrinsic_compress_unpack(
    const uint8_t *src, size_t src_len, uint8_t *out, size_t *io_out_len
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::compress {
static inline int unpack(const uint8_t *src, size_t src_len, uint8_t *out, size_t &io_out_len) {
    return pymergetic_rxf_intrinsic_compress_unpack(src, src_len, out, &io_out_len);
}
} /* namespace pymergetic::rxf::intrinsic::compress */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_COMPRESS_UNPACK_H */
