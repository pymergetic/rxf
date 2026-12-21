/* pymergetic.rxf.intrinsic.compress.pack — a byte range to
 * sealed LZ4 bytes (the streaming compressor).
 *
 * The job (docs/specs/architecture/intrinsics.md — Compression):
 * pack exists so the floor can write a compressed image again.
 * Round 1's compressor is the honest simple LZ77 over a window:
 * a 4-byte-hash match search (the classic LZ4 greedy parser), the
 * longest match wins, literals fill the gaps. The seal (4 bytes)
 * names the law.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_COMPRESS_PACK_H
#define PYMERGETIC_RXF_INTRINSIC_COMPRESS_PACK_H

#include "pymergetic/rxf/intrinsic/compress/__init__.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Pack the byte range into sealed LZ4 bytes. dst's room names the
 * cap; the answer names the written length. Incompressible input
 * may exceed the room (the literals ride uncompressed): the
 * caller gives the cap src_len + src_len/255 + 16 for the worst
 * case. Returns 0 on success; -1 when the room is short. */
int pymergetic_rxf_intrinsic_compress_pack(
    const uint8_t *src, size_t src_len, uint8_t *dst, size_t dst_cap, size_t *out_len
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::compress {
static inline int pack(const uint8_t *src, size_t src_len, uint8_t *dst, size_t dst_cap,
                       size_t &out_len) {
    return pymergetic_rxf_intrinsic_compress_pack(src, src_len, dst, dst_cap, &out_len);
}
} /* namespace pymergetic::rxf::intrinsic::compress */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_COMPRESS_PACK_H */
