/* pymergetic.rxf.intrinsic.compress.inflate — raw DEFLATE
 * bytes to a byte range (RFC 1951, the full decoder).
 *
 * The job (docs/specs/architecture/intrinsics.md — Compression):
 * the DEFLATE law's read side. The decoder reads the WHOLE
 * standard — stored blocks, fixed Huffman blocks, dynamic
 * Huffman blocks (the code-length alphabet included) — because
 * the point of a standard is that the floor reads what any
 * writer writes: the floor's own deflate door (the simple
 * subset), and the streams real zlib emits too. The asymmetry
 * is the law: write simple, read standard.
 *
 * The stream is RAW DEFLATE (RFC 1951): no zlib wrapper — the
 * payload seal (intrinsics.md — Compression) names the law
 * outside, this door reads from the first block header.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_COMPRESS_INFLATE_H
#define PYMERGETIC_RXF_INTRINSIC_COMPRESS_INFLATE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Inflate the raw DEFLATE bytes to the original range. The
 * caller's room (io_out_len in) names the cap, the answer names
 * the written length — the same streaming shape unpack carries
 * (a seal that names its original length hands the cap; an
 * unknown stream retries with more). Returns 0 on success; -1
 * when the stream is malformed (a bad code, a distance before
 * the start, a lying stored length) or the room is short. */
int pymergetic_rxf_intrinsic_compress_inflate(
    const uint8_t *src, size_t src_len, uint8_t *out, size_t *io_out_len
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::compress {
static inline int inflate(const uint8_t *src, size_t src_len, uint8_t *out,
                          size_t &io_out_len) {
    return pymergetic_rxf_intrinsic_compress_inflate(src, src_len, out, &io_out_len);
}
} /* namespace pymergetic::rxf::intrinsic::compress */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_COMPRESS_INFLATE_H */
