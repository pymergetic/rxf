/* Round S1 — the LZ4 payload seal (intrinsics.md — Compression).
 *
 * The seal's byte layout (the S1 design decision, documented in
 * intrinsics.md): a sealed payload starts with a 16-byte header —
 *   bytes 0..7   the magic "RXFLZ4__" (underscores pad)
 *   bytes 8..15  original_len, u64 little endian
 *   bytes 16..   the LZ4 block stream (compress.pack's output,
 *                itself sealed 'lz40' — the law named twice: the
 *                payload shape outside, the compression law inside)
 * A reader: the magic matches -> unpack the stream behind the header
 * and check the length; no match -> a plain payload (the seal is
 * opt-in, the law lives in the payload). Built and run by
 * tests/test_rxf_living_band.py in C11 under the strict flags.
 */

#include "pymergetic/rxf/intrinsic/compress/pack.h"
#include "pymergetic/rxf/intrinsic/compress/unpack.h"

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int failures;

static void check(int ok, const char *what) {
    if (!ok) {
        printf("FAIL: %s\n", what);
        ++failures;
    }
}

static void check_eq_u64(uint64_t got, uint64_t want, const char *what) {
    if (got != want) {
        printf("FAIL: %s: got %" PRIu64 ", want %" PRIu64 "\n", what, got, want);
        ++failures;
    }
}

/* the seal's magic: 8 bytes, 'R' 'X' 'F' 'L' 'Z' '4' '_' '_' */
static const uint8_t SEAL_MAGIC[8] = {'R', 'X', 'F', 'L', 'Z', '4', '_', '_'};

static int sealed_is(const uint8_t *payload, size_t len) {
    return len >= 16u && memcmp(payload, SEAL_MAGIC, 8u) == 0;
}

/* the payload seal: header (magic + original_len) + the pack stream */
static size_t seal(const uint8_t *src, size_t src_len, uint8_t *dst, size_t dst_cap) {
    size_t stream_len = 0u;
    if (pymergetic_rxf_intrinsic_compress_pack(src, src_len, dst + 16u, dst_cap - 16u,
                                               &stream_len)
        != 0) {
        return 0u; /* the room was short */
    }
    memcpy(dst, SEAL_MAGIC, 8u);
    for (unsigned i = 0u; i < 8u; ++i) {
        dst[8u + i] = (uint8_t)(((uint64_t)src_len >> (8u * i)) & 0xFFu);
    }
    return 16u + stream_len;
}

/* the reader: magic -> unpack (the length must match the header);
 * no magic -> the plain payload law: the bytes stand as they are */
static int payload_read(const uint8_t *payload, size_t len, uint8_t *out, size_t out_cap,
                       size_t *out_len) {
    if (!sealed_is(payload, len)) {
        /* a plain payload: copy what fits, the law is opt-in */
        if (len > out_cap) {
            return -1;
        }
        memcpy(out, payload, len);
        *out_len = len;
        return 0;
    }
    uint64_t original_len = 0u;
    for (unsigned i = 0u; i < 8u; ++i) {
        original_len |= (uint64_t)payload[8u + i] << (8u * i);
    }
    if (original_len > out_cap) {
        return -1; /* the room is short for the named length */
    }
    size_t got = out_cap;
    if (pymergetic_rxf_intrinsic_compress_unpack(payload + 16u, len - 16u, out, &got) != 0) {
        return -1; /* the stream refuses */
    }
    if ((uint64_t)got != original_len) {
        return -1; /* the header lied */
    }
    *out_len = got;
    return 0;
}

int main(void) {
    /* the source payload: repeated text (compressible) + a tail of
     * literals (the honest mixed shape) */
    static const uint8_t text[] =
        "the band is the law the band is the law the band is the law the band is "
        "the law the band is the law the band is the law the band is the law the "
        "band is the law rxf rxf rxf rxf rxf rxf rxf rxf";

    /* ---- the seal round trip: pack, seal, read back, byte-identical ---- */
    static uint8_t sealed[1024];
    size_t sealed_len = seal(text, sizeof(text) - 1u, sealed, sizeof(sealed));
    check(sealed_len > 0u, "seal: the payload seals");
    check(sealed_len < sizeof(text) - 1u, "seal: repeated text shrinks");
    check(sealed_is(sealed, sealed_len), "seal: the magic answers");
    {
        /* the header spells the layout: magic 8, original_len u64 LE */
        check(memcmp(sealed, "RXFLZ4__", 8u) == 0, "seal: the magic is RXFLZ4__");
        uint64_t told = 0u;
        for (unsigned i = 0u; i < 8u; ++i) {
            told |= (uint64_t)sealed[8u + i] << (8u * i);
        }
        check_eq_u64(told, (uint64_t)(sizeof(text) - 1u),
                     "seal: the header names the original length");
    }
    static uint8_t back[1024];
    size_t back_len = sizeof(back);
    check(payload_read(sealed, sealed_len, back, sizeof(back), &back_len) == 0,
          "seal: the reader opens the sealed payload");
    check_eq_u64((uint64_t)back_len, (uint64_t)(sizeof(text) - 1u),
                 "seal: the original length answers");
    check(memcmp(back, text, sizeof(text) - 1u) == 0, "seal: the bytes round-trip");

    /* ---- the plain payload law: no magic -> the bytes stand as they are ---- */
    check(!sealed_is(text, sizeof(text) - 1u), "plain: no magic, no seal");
    {
        size_t plain_len = 0u;
        check(payload_read(text, sizeof(text) - 1u, back, sizeof(back), &plain_len) == 0,
              "plain: a non-magic payload reads as plain");
        check_eq_u64((uint64_t)plain_len, (uint64_t)(sizeof(text) - 1u),
                     "plain: the plain payload is byte-identical");
        check(memcmp(back, text, plain_len) == 0, "plain: no refuse, no unpack");
    }

    /* ---- the refuse laws: a wrong magic never unpacks, a lying
     * header never answers ---- */
    {
        /* a payload with a wrong magic: still plain (the law: the
         * magic names the seal, anything else is payload) */
        uint8_t wrong[64];
        memcpy(wrong, "RXFLZ4!_", 8u); /* one byte off */
        memset(wrong + 8u, 0, 56u);
        size_t got = sizeof(back);
        check(payload_read(wrong, sizeof(wrong), back, sizeof(back), &got) == 0,
              "refuse: a wrong magic is a plain payload, never a seal");
        check_eq_u64((uint64_t)got, sizeof(wrong), "refuse: plain reads its own length");
    }
    {
        /* a lying header: the magic says sealed but the length word
         * names another length than the stream answers */
        uint8_t lying[1024];
        size_t lying_len = seal(text, sizeof(text) - 1u, lying, sizeof(lying));
        check(lying_len > 16u, "refuse: the lying payload sealed");
        lying[8u] ^= 0x01u; /* the length word lies by one */
        size_t got = sizeof(back);
        check(payload_read(lying, lying_len, back, sizeof(back), &got) == -1,
              "refuse: a lying length header is refused");
    }
    {
        /* a truncated header (under 16 bytes): never a seal */
        uint8_t tiny[8];
        memcpy(tiny, "RXFLZ4__", 8u);
        size_t got = sizeof(back);
        check(payload_read(tiny, sizeof(tiny), back, sizeof(back), &got) == 0,
              "refuse: a truncated header is a plain payload");
        check_eq_u64((uint64_t)got, 8u, "refuse: the 8 magic bytes read as payload");
    }

    if (failures != 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    printf("seal: all samples pass\n");
    return 0;
}
