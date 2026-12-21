/* pymergetic.rxf.intrinsic.compress — the C face of the LZ4
 * sealed bytes.
 *
 * The cluster (docs/specs/architecture/intrinsics.md —
 * Compression): pack, unpack. Intrinsic sources rarely travel
 * alone; they ship as an image. An image may carry sealed bytes:
 * payload of an object compressed as a whole, the law of the
 * compression named inside the seal. The floor offers LZ4 (the
 * leaf names the job, the module the law — compress.pack,
 * compress.unpack). Both are streaming (the floor law): a
 * cursor in, a cursor out, a block at a time.
 *
 * The seal lives in the object's payload — no caps bit, no
 * format rule: compression is a payload shape (intrinsics.md —
 * Compression). Round 1 carries the raw LZ4 BLOCK format
 * (reference: the LZ4 block format — a sequence of token
 * byte, literals, match offset, match length); the frame layer
 * and the streaming windows are later rounds.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_COMPRESS_PACKAGE_H
#define PYMERGETIC_RXF_INTRINSIC_COMPRESS_PACKAGE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* the LZ4 block format's law: a sequence of
 *   token (high 4 bits: literal length, low 4: match length - 4)
 *   literals, [offset u16], [extra length bytes]
 * the last sequence holds only literals (match length 0).
 * The 4-byte header of the seal names the law: 'l', 'z', '4',
 * 0x00 — the caller checks it before unpacking. */
#define PYMERGETIC_RXF_INTRINSIC_COMPRESS_SEAL 0x30346C7Aull /* "lz40" little endian */

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::compress {
inline constexpr uint64_t seal = PYMERGETIC_RXF_INTRINSIC_COMPRESS_SEAL;
} /* namespace pymergetic::rxf::intrinsic::compress */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_COMPRESS_PACKAGE_H */
