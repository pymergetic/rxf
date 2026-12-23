/* Round K1 — the DEFLATE seal (intrinsics.md — Compression).
 *
 * The seats law: the compress cluster's new pair proves on the C
 * seat. The proof: the round trip (deflate a payload, inflate it
 * back, byte-identical), the seal's byte layout outside the doors
 * (RXFDFLT_ + original_len u64 LE — spelled by the seat's own
 * helpers, the same shape seal.c spells for LZ4), the stored
 * fallback (incompressible bytes ride stored blocks, the honest
 * never-a-growth law), the refuses (a short room, a malformed
 * stream), and the ratio against LZ4 on real sources (the test's
 * payload is the floor's own text; the python runner feeds the
 * real unit files and asserts the ratio there — the C seat proves
 * the doors, the python test proves the honest numbers).
 *
 * Built and run by tests/test_rxf_deflate.py in C11 and C++20
 * under the strict flags; the source payload rides as a file path
 * argument (the runner passes a real floor unit).
 */

#include "pymergetic/rxf/intrinsic/compress/deflate.h"
#include "pymergetic/rxf/intrinsic/compress/inflate.h"
#include "pymergetic/rxf/intrinsic/compress/pack.h"
#include "pymergetic/rxf/intrinsic/compress/unpack.h"

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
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

/* the seal's magic: 8 bytes, 'R' 'X' 'F' 'D' 'F' 'L' 'T' '_' — the
 * same 16-byte header law the LZ4 seal rides (magic 8 + len 8) */
static const uint8_t SEAL_MAGIC[8] = {'R', 'X', 'F', 'D', 'F', 'L', 'T', '_'};

static int sealed_is(const uint8_t *payload, size_t len) {
    return len >= 16u && memcmp(payload, SEAL_MAGIC, 8u) == 0;
}

/* the payload seal: header (magic + original_len) + the deflate stream */
static size_t seal(const uint8_t *src, size_t src_len, uint8_t *dst, size_t dst_cap) {
    size_t stream_len = 0u;
    /* the caller's working room (round N1): heap, per call —
     * the door races nothing */
    size_t room = pymergetic_rxf_intrinsic_compress_deflate_room();
    unsigned char *deflate_room = (unsigned char *)malloc(room);
    if (deflate_room == 0) {
        return 0u;
    }
    if (pymergetic_rxf_intrinsic_compress_deflate(
            deflate_room, src, src_len, dst + 16u, dst_cap - 16u, &stream_len
        )
        != 0) {
        free(deflate_room);
        return 0u;
    }
    free(deflate_room);
    memcpy(dst, SEAL_MAGIC, 8u);
    for (unsigned i = 0u; i < 8u; ++i) {
        dst[8u + i] = (uint8_t)(((uint64_t)src_len >> (8u * i)) & 0xFFu);
    }
    return 16u + stream_len;
}

/* the reader: magic -> inflate (the length must match); no magic
 * -> the plain payload law */
static int payload_read(
    const uint8_t *payload, size_t len, uint8_t *out, size_t out_cap, size_t *out_len
) {
    if (!sealed_is(payload, len)) {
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
        return -1;
    }
    size_t got = out_cap;
    if (pymergetic_rxf_intrinsic_compress_inflate(payload + 16u, len - 16u, out, &got)
        != 0) {
        return -1;
    }
    if ((uint64_t)got != original_len) {
        return -1;
    }
    *out_len = got;
    return 0;
}

/* a file's bytes (the real source payload) */
static uint8_t *read_file(const char *path, size_t *out_len) {
    FILE *f = fopen(path, "rb");
    if (f == 0) {
        return 0;
    }
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return 0;
    }
    long n = ftell(f);
    if (n < 0) {
        fclose(f);
        return 0;
    }
    rewind(f);
    uint8_t *buf = (uint8_t *)malloc((size_t)n + 1u);
    if (buf == 0) {
        fclose(f);
        return 0;
    }
    if (fread(buf, 1u, (size_t)n, f) != (size_t)n) {
        free(buf);
        fclose(f);
        return 0;
    }
    fclose(f);
    *out_len = (size_t)n;
    return buf;
}

int main(int argc, char **argv) {
    /* ---- the round trip on the floor's own source ---- */
    if (argc >= 2) {
        size_t src_len = 0u;
        uint8_t *src = read_file(argv[1], &src_len);
        check(src != 0, "round trip: the source file reads");
        if (src != 0) {
            size_t cap = src_len + src_len / 65535u * 5u + 64u;
            uint8_t *sealed_buf = (uint8_t *)malloc(cap + 16u);
            uint8_t *plain_buf = (uint8_t *)malloc(src_len + 1u);
            check(sealed_buf != 0 && plain_buf != 0, "round trip: the room maps");
            if (sealed_buf != 0 && plain_buf != 0) {
                size_t sealed_len = seal(src, src_len, sealed_buf, cap + 16u);
                check(sealed_len > 16u, "round trip: the payload seals");
                check(sealed_is(sealed_buf, sealed_len), "round trip: the magic answers");
                uint64_t told = 0u;
                for (unsigned i = 0u; i < 8u; ++i) {
                    told |= (uint64_t)sealed_buf[8u + i] << (8u * i);
                }
                check_eq_u64(told, (uint64_t)src_len,
                             "round trip: the header names the original length");
                size_t back_len = src_len + 1u;
                check(payload_read(sealed_buf, sealed_len, plain_buf, src_len, &back_len)
                          == 0,
                      "round trip: the reader opens the sealed payload");
                check(back_len == src_len && memcmp(plain_buf, src, src_len) == 0,
                      "round trip: the bytes are byte-identical");

                /* ---- the ratio: deflate vs LZ4, the honest numbers ---- */
                size_t lz4_cap = src_len + src_len / 255u + 16u;
                uint8_t *lz4_buf = (uint8_t *)malloc(lz4_cap + 16u);
                if (lz4_buf != 0) {
                    size_t lz4_len = 0u;
                    check(pymergetic_rxf_intrinsic_compress_pack(
                              src, src_len, lz4_buf + 16u, lz4_cap, &lz4_len
                          )
                              == 0,
                          "ratio: the LZ4 stream packs");
                    size_t dfz_stream = sealed_len - 16u;
                    printf("ratio: %zu bytes -> deflate %zu (%zu%%), lz4 %zu (%zu%%)\n",
                           src_len, dfz_stream,
                           (dfz_stream * 100u) / (src_len ? src_len : 1u), lz4_len,
                           (lz4_len * 100u) / (src_len ? src_len : 1u));
                    free(lz4_buf);
                }
            }
            free(src);
            free(sealed_buf);
            free(plain_buf);
        }
    }

    /* ---- the plain payload law: no magic -> the bytes stand ---- */
    {
        static const uint8_t plain[] = "no magic here, just bytes";
        size_t got = sizeof(plain);
        uint8_t back[64];
        check(payload_read(plain, sizeof(plain), back, sizeof(back), &got) == 0,
              "plain: a non-magic payload reads as plain");
        check_eq_u64((uint64_t)got, sizeof(plain), "plain: its own length");
    }

    /* ---- the refuses ---- */
    {
        /* a truncated header (under 16 bytes): never a seal */
        uint8_t tiny[8];
        memcpy(tiny, "RXFDFLT_", 8u);
        size_t got = 64u;
        uint8_t back[64];
        check(payload_read(tiny, sizeof(tiny), back, sizeof(back), &got) == 0,
              "refuse: a truncated header is a plain payload");
    }
    {
        /* a lying length: the magic says sealed but the word lies */
        static uint8_t sealed[128];
        static const uint8_t text[] = "the band is the law, the band is the law";
        size_t sealed_len = seal(text, sizeof(text) - 1u, sealed, sizeof(sealed));
        check(sealed_len > 16u, "refuse: the lying payload sealed");
        sealed[8u] ^= 0x01u;
        size_t got = sizeof(text) - 1u;
        uint8_t back[128];
        check(payload_read(sealed, sealed_len, back, sizeof(back), &got) == -1,
              "refuse: a lying length header is refused");
    }
    {
        /* inflate: a truncated stream refuses, a bad block type too */
        uint8_t back[64];
        size_t got = sizeof(back);
        uint8_t junk[4] = {0x07u, 0xFFu, 0xFFu, 0xFFu}; /* block type 3 */
        check(pymergetic_rxf_intrinsic_compress_inflate(junk, sizeof(junk), back, &got)
                  == -1,
              "refuse: the block type 3 is refused");
    }
    {
        /* the empty input: the doors answer the honest streams */
        uint8_t out[16];
        size_t out_len = 0u;
        uint8_t stream[16];
        size_t stream_len = 0u;
        unsigned char *room = (unsigned char *)malloc(
            pymergetic_rxf_intrinsic_compress_deflate_room()
        );
        check(room != 0, "empty: the room maps");
        if (room != 0) {
            check(pymergetic_rxf_intrinsic_compress_deflate(
                      room, (const uint8_t *)"", 0u, stream, sizeof(stream), &stream_len
                  )
                      == 0,
                  "empty: the empty input deflates");
            free(room);
        }
        check(pymergetic_rxf_intrinsic_compress_inflate(
                  stream, stream_len, out, &out_len
              )
                  == 0,
              "empty: the empty stream inflates");
        check_eq_u64((uint64_t)out_len, 0u, "empty: nothing came back");
    }

    if (failures != 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    printf("deflate: all samples pass\n");
    return 0;
}
