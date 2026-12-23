/* pymergetic.rxf.intrinsic.compress.deflate — a byte range to
 * raw DEFLATE bytes (RFC 1951, the fixed-Huffman encoder).
 *
 * The job (docs/specs/architecture/intrinsics.md — Compression):
 * DEFLATE is the second compression law beside LZ4 — the
 * standard for Source and Header payloads (higher compression,
 * the seal names the law). The ENCODER writes the honest simple
 * subset: stored blocks and fixed-Huffman blocks — a greedy LZ77
 * match search over the 32 KiB window (a hash chain, the head
 * and the links), the longest match wins, literals fill the
 * gaps, no dynamic trees (the compression ratio is modest but
 * real; the DECODER reads the whole standard — the asymmetry is
 * the law: write simple, read standard).
 *
 * The stream is RAW DEFLATE (RFC 1951): no zlib wrapper, no
 * gzip header — the seal of the payload (intrinsics.md —
 * Compression) names the law outside, the stream stands on its
 * own.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_COMPRESS_DEFLATE_H
#define PYMERGETIC_RXF_INTRINSIC_COMPRESS_DEFLATE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Deflate the byte range into raw DEFLATE bytes. ctx is the
 * CALLER'S working room — deflate_room() names its size;
 * allocate that many bytes (align 8), stack or heap, and hand
 * the pointer. The door touches only the ctx room and the dst
 * range: two doors with two contexts in one process race
 * nothing (round N1 — the floor goes reentrant). dst's room
 * names the cap; the answer names the written length. The
 * encoder falls back to stored blocks when the window finds
 * nothing (the incompressible case rides plain, 5 bytes
 * overhead a block), so the worst case is src_len + 5 per 65535
 * bytes plus the tail — the caller gives the cap src_len +
 * src_len/65535*5 + 16. Returns 0 on success; -1 on a malformed
 * call or short room. */
int pymergetic_rxf_intrinsic_compress_deflate(
    void *ctx,
    const uint8_t *src, size_t src_len, uint8_t *dst, size_t dst_cap, size_t *out_len
);

/* the byte count the deflate door's ctx must hold */
size_t pymergetic_rxf_intrinsic_compress_deflate_room(void);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::compress {
static inline int deflate(void *ctx, const uint8_t *src, size_t src_len, uint8_t *dst,
                         size_t dst_cap, size_t &out_len) {
    return pymergetic_rxf_intrinsic_compress_deflate(ctx, src, src_len, dst, dst_cap, &out_len);
}
} /* namespace pymergetic::rxf::intrinsic::compress */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_COMPRESS_DEFLATE_H */
