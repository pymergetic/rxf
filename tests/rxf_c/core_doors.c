/* The core doors against the byte diagrams of the docs.
 *
 * Every vector here is a sample of the specs, byte for byte:
 * the string `rxf` (docs/specs/architecture/object/caps/payload.md
 * — A string), the short size with reserve (docs/specs/
 * architecture/object/caps/size.md — A short size), the Impl
 * «mapping@V1» (docs/specs/architecture/object/caps/inherit.md —
 * Where the pairs land), and the caps samples (docs/specs/
 * architecture/object/caps/index.md — Samples). Built and run by
 * tests/test_rxf_core_doors.py in both C11 and C++20.
 */

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/bytes_get.h"
#include "pymergetic/rxf/intrinsic/core/bytes_set.h"
#include "pymergetic/rxf/intrinsic/core/len_get.h"
#include "pymergetic/rxf/intrinsic/core/measure.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/core/word_set.h"
#include "pymergetic/rxf/types/object.h"

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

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

static void check_eq_i64(int64_t got, int64_t want, const char *what) {
    if (got != want) {
        printf("FAIL: %s: got %" PRId64 ", want %" PRId64 "\n", what, got, want);
        ++failures;
    }
}

/* the string `rxf` (payload.md — A string):
 *   05 11 17 00*7 03 72 78 66 00 00  (pad to 16)
 * gate 05 = anchor + caps1; caps1 11 = type.face + payload.short;
 * face id 23; payload length 3; payload `rxf`; the object has no
 * words, so the payload follows the prefix directly (14 bytes,
 * padded to 16). */
static void test_string_sample(void) {
    uint8_t obj[16] = {0};
    obj[0] = 0x05;
    obj[1] = 0x11;
    obj[2] = 23; /* type.face: id 23 */
    obj[10] = 3; /* payload length */
    obj[11] = 'r';
    obj[12] = 'x';
    obj[13] = 'f';

    uint64_t size = 0;
    check(pymergetic_rxf_intrinsic_core_measure(obj, &size) == 0, "string: measure runs");
    check_eq_u64(size, 16, "string: the object pads to 16");

    uint64_t plen = 0;
    check(
        pymergetic_rxf_intrinsic_core_len_get(obj, pymergetic_rxf_intrinsic_core_len_payload, &plen) == 0,
        "string: len_get payload runs"
    );
    check_eq_u64(plen, 3, "string: payload length is 3");

    uint8_t buf[8] = {0};
    int64_t n = pymergetic_rxf_intrinsic_core_bytes_get(
        obj, pymergetic_rxf_intrinsic_core_bytes_payload, buf, sizeof(buf)
    );
    check_eq_i64(n, 3, "string: bytes_get copies 3");
    check(buf[0] == 'r' && buf[1] == 'x' && buf[2] == 'f', "string: the payload reads rxf");

    /* a small dst: the cursor answers what fits */
    n = pymergetic_rxf_intrinsic_core_bytes_get(
        obj, pymergetic_rxf_intrinsic_core_bytes_payload, buf, 2
    );
    check_eq_i64(n, 2, "string: bytes_get honours a small dst");

    /* the payload overwrite (the caller holds the lock) */
    uint8_t repl[3] = {'R', 'X', 'F'};
    n = pymergetic_rxf_intrinsic_core_bytes_set(
        obj, pymergetic_rxf_intrinsic_core_bytes_set_payload, repl, 3
    );
    check_eq_i64(n, 3, "string: bytes_set writes 3");
    check(obj[11] == 'R' && obj[12] == 'X' && obj[13] == 'F', "string: the payload reads RXF");

    /* no words: every word bit fails */
    uint64_t wv = 0;
    check(
        pymergetic_rxf_intrinsic_core_word_get(
            obj, 2, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, &wv
        ) == -1,
        "string: no words, word_get fails"
    );

    /* size is off: len_get size fails */
    check(
        pymergetic_rxf_intrinsic_core_len_get(obj, pymergetic_rxf_intrinsic_core_len_size, &plen) == -1,
        "string: size off, len_get size fails"
    );
}

/* the short size with reserve (size.md — A short size):
 *   05 15 05 00*7 14 03 00*8 72 78 66 00  (24 bytes)
 * gate 05; caps1 15 = type.face + size.short + payload.short;
 * face id 5; size 0x14 = 20 (payload at 20); payload length 3;
 * 8 spare; payload `rxf` at 20; pad to 24. The doc shows the size
 * as hex 14 — twenty bytes after the gate. */
static void test_short_size_sample(void) {
    uint8_t obj[24] = {0};
    obj[0] = 0x05;
    obj[1] = 0x15;
    obj[2] = 5;  /* type.face: id 5 */
    obj[10] = 20; /* size: gate to payload (doc hex 14) */
    obj[11] = 3;  /* payload length */
    /* 8 spare bytes: 12..19 */
    obj[20] = 'r';
    obj[21] = 'x';
    obj[22] = 'f';

    uint64_t size = 0;
    check(pymergetic_rxf_intrinsic_core_measure(obj, &size) == 0, "size sample: measure runs");
    check_eq_u64(size, 24, "size sample: the object pads to 24");

    uint64_t sval = 0;
    check(
        pymergetic_rxf_intrinsic_core_len_get(obj, pymergetic_rxf_intrinsic_core_len_size, &sval) == 0,
        "size sample: len_get size runs"
    );
    check_eq_u64(sval, 20, "size sample: size is 20 (doc hex 14)");

    uint8_t buf[8] = {0};
    int64_t n = pymergetic_rxf_intrinsic_core_bytes_get(
        obj, pymergetic_rxf_intrinsic_core_bytes_payload, buf, sizeof(buf)
    );
    check_eq_i64(n, 3, "size sample: bytes_get copies 3");
    check(buf[0] == 'r' && buf[1] == 'x' && buf[2] == 'f', "size sample: the payload reads rxf at the size offset");
}

/* the Impl «mapping@V1» (inherit.md — Where the pairs land):
 *   gate 35, caps1 01, caps3 c0, caps4 f8, face 4, pad to 16,
 *   words: bases.count=2 (16), reverse.count=0 (24), prev=25 (32),
 *   next=25 (40), bind=9 (48), hold head=0 (56), hold count=0 (64),
 *   pairs: (4,41) at 72, (6,24) at 88; total 104. */
static void test_mapping_sample(void) {
    uint8_t obj[104] = {0};
    obj[0] = 0x35; /* gate: caps 1, 3, 4 */
    obj[1] = 0x01; /* caps1: type.face */
    obj[2] = 0xc0; /* caps3: inherit.bases.count + inherit.reverse.count */
    obj[3] = 0xf8; /* caps4: impl prev, next, bind + hold head, count */
    obj[4] = 4;    /* type.face: id 4 */
    /* prefix is 12 bytes, padded to 16 */
    obj[16] = 2;   /* bases.count */
    /* reverse.count = 0 at 24 */
    obj[32] = 25;  /* impl.prev */
    obj[40] = 25;  /* impl.next */
    obj[48] = 9;   /* impl.bind */
    /* hold head = 0 at 56, hold count = 0 at 64 */
    /* pairs: (4, 41) at 72, (6, 24) at 88 */
    obj[72] = 4;
    obj[80] = 41;
    obj[88] = 6;
    obj[96] = 24;

    uint64_t size = 0;
    check(pymergetic_rxf_intrinsic_core_measure(obj, &size) == 0, "mapping: measure runs");
    check_eq_u64(size, 104, "mapping: the object is 104 bytes");

    /* the words, each at its derived place */
    uint64_t wv = 0;
    check(
        pymergetic_rxf_intrinsic_core_word_get(
            obj, 3, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT, &wv
        ) == 0,
        "mapping: word_get bases.count runs"
    );
    check_eq_u64(wv, 2, "mapping: bases.count is 2");
    check(
        pymergetic_rxf_intrinsic_core_word_get(
            obj, 4, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND, &wv
        ) == 0,
        "mapping: word_get impl.bind runs"
    );
    check_eq_u64(wv, 9, "mapping: impl.bind is 9");

    /* the write side: hold count +1 (the run count law, caps 7 bit 6
     * is the binary one; hold count is caps 4 bit 7 — an ordinary
     * word write under the lock) */
    check(
        pymergetic_rxf_intrinsic_core_word_set(
            obj, 4, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_HOLD_INST_COUNT, 7
        ) == 0,
        "mapping: word_set hold count runs"
    );
    check(obj[64] == 7, "mapping: hold count lands at 64");
    check(
        pymergetic_rxf_intrinsic_core_word_get(
            obj, 4, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_HOLD_INST_COUNT, &wv
        ) == 0,
        "mapping: word_get hold count runs"
    );
    check_eq_u64(wv, 7, "mapping: hold count is 7");
}

/* the caps samples (caps/index.md — Samples): the header walk —
 * gate, extension, caps in number order. */
static void test_header_walk(void) {
    /* gate alone: 01 — no caps byte */
    const uint8_t gate_only[8] = {0x01, 0, 0, 0, 0, 0, 0, 0};
    pymergetic_rxf_intrinsic_core_header_t h;
    check(
        pymergetic_rxf_intrinsic_core_header_read(gate_only, &h) == 0,
        "walk: the gate alone reads"
    );
    check(h.ncaps == 0, "walk: the gate alone has no caps");

    /* gate 85, ext 04, caps1 11, caps6 05 (index.md sample):
     * bit 2 of ext names caps 6 — [ gate ][ ext ][ caps1 ][ caps6 ] */
    const uint8_t ext_sample[16] = {0x85, 0x04, 0x11, 0x05, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    check(
        pymergetic_rxf_intrinsic_core_header_read(ext_sample, &h) == 0,
        "walk: the extension sample reads"
    );
    check(h.ncaps == 2, "walk: the extension sample has caps 1 and 6");
    check(
        pymergetic_rxf_intrinsic_core_caps_get(&h, 1u) == 0x11,
        "walk: caps 1 is 11 in number order"
    );
    check(
        pymergetic_rxf_intrinsic_core_caps_get(&h, 6u) == 0x05,
        "walk: caps 6 is 05 in number order"
    );

    /* locked, caps 1+2, extension for caps 6 and 7 (index.md):
     *   8F 0C 05 0F xx xx — gate, ext, caps1, caps2, caps6, caps7 */
    const uint8_t ext2_sample[16] = {0x8F, 0x0C, 0x05, 0x0F, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    check(
        pymergetic_rxf_intrinsic_core_header_read(ext2_sample, &h) == 0,
        "walk: the two-extension-caps sample reads"
    );
    check(h.ncaps == 4, "walk: caps 1, 2, 6, 7 all present");
    check(pymergetic_rxf_intrinsic_core_caps_get(&h, 1u) == 0x05, "walk: caps 1 is 05");
    check(pymergetic_rxf_intrinsic_core_caps_get(&h, 2u) == 0x0F, "walk: caps 2 is 0F");
    check(pymergetic_rxf_intrinsic_core_caps_get(&h, 6u) == 0x00, "walk: caps 6 is 00");
    check(pymergetic_rxf_intrinsic_core_caps_get(&h, 7u) == 0x00, "walk: caps 7 is 00");

    /* refused: an extension byte with bit 0 set is not a header */
    const uint8_t bad_ext[4] = {0x85, 0x05, 0, 0};
    check(
        pymergetic_rxf_intrinsic_core_header_read(bad_ext, &h) == -1,
        "walk: an ext byte with bit 0 set is refused"
    );

    /* refused: a byte with no anchor is not an object start */
    const uint8_t no_anchor[4] = {0x00, 0, 0, 0};
    check(
        pymergetic_rxf_intrinsic_core_header_read(no_anchor, &h) == -1,
        "walk: no anchor, no object"
    );

    /* refused: both bits of a length pair set (size 0x0C) */
    uint8_t bad_pair[16] = {0};
    bad_pair[0] = 0x05;
    bad_pair[1] = 0x0C; /* size.short + size.long */
    uint64_t size = 0;
    check(
        pymergetic_rxf_intrinsic_core_measure(bad_pair, &size) == -1,
        "walk: both size bits set is refused"
    );

    /* the chain of header.md — Extension: `84 08` names caps 12
     * (the second byte takes 11–15). The chain is open; the walk
     * holds what the docs demonstrate. The caps bytes stand in
     * number order after the whole chain: caps 1, caps 6, caps 12. */
    const uint8_t deep_sample[16] = {0x85, 0x84, 0x08, 0x11, 0x22, 0x33, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    check(
        pymergetic_rxf_intrinsic_core_header_read(deep_sample, &h) == 0,
        "walk: the two-byte chain reads"
    );
    check(h.ncaps == 3, "walk: caps 1, 6 and 12 are present");
    check(h.nexts == 2, "walk: two extension bytes");
    check(pymergetic_rxf_intrinsic_core_caps_get(&h, 1u) == 0x11, "walk: caps 1 is 11");
    check(pymergetic_rxf_intrinsic_core_caps_get(&h, 6u) == 0x22, "walk: caps 6 is 22");
    check(pymergetic_rxf_intrinsic_core_caps_get(&h, 12u) == 0x33, "walk: caps 12 is 33");
    check(
        pymergetic_rxf_intrinsic_core_header_grammar(&h) == -1,
        "walk: caps 12 names no bit — the grammar refuses"
    );

    /* the full demonstrated chain: `84 80 80 40` names caps 25 —
     * four extension bytes, the middle two only continue it. The
     * caps bytes stand after all four: caps 1, caps 6, caps 25. */
    const uint8_t full_sample[16] = {0x85, 0x84, 0x80, 0x80, 0x40, 0x11, 0x22, 0x33,
                                     0, 0, 0, 0, 0, 0, 0, 0};
    check(
        pymergetic_rxf_intrinsic_core_header_read(full_sample, &h) == 0,
        "walk: the four-byte chain reaches caps 25"
    );
    check(h.nexts == 4, "walk: four extension bytes");
    check(h.ncaps == 3, "walk: caps 1, 6 and 25 are present");
    check(pymergetic_rxf_intrinsic_core_caps_get(&h, 1u) == 0x11, "walk: caps 1 is 11");
    check(pymergetic_rxf_intrinsic_core_caps_get(&h, 6u) == 0x22, "walk: caps 6 is 22");
    check(pymergetic_rxf_intrinsic_core_caps_get(&h, 25u) == 0x33, "walk: caps 25 is 33");
    check(
        pymergetic_rxf_intrinsic_core_header_grammar(&h) == -1,
        "walk: caps 25 names no bit — the grammar refuses"
    );

    /* the chain past the demonstrated reach: refused (the walk's
     * space ends, not the format's) */
    const uint8_t past_sample[16] = {0x85, 0x84, 0x84, 0x80, 0x80, 0x80, 0x40, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    check(
        pymergetic_rxf_intrinsic_core_header_read(past_sample, &h) == -1,
        "walk: a chain past MAX_EXT is refused"
    );

    /* a free bit must be 0 (bit-map.md): caps 5 bits 2–7 are free */
    uint8_t free_bit[16] = {0};
    free_bit[0] = 0x1D; /* gate: caps 1, 2, 3 */
    free_bit[1] = 0x11; /* caps1: type.face + payload.short */
    free_bit[2] = 0x00; /* caps2 */
    free_bit[3] = 0x00; /* caps3 */
    free_bit[4] = 0x04; /* caps4 — not present! wait: gate names 1,2,3 */
    /* rebuild: gate 0x15 names caps 1 and 5 only */
    free_bit[0] = 0x45; /* gate: anchor + caps1 (bit2) + caps5 (bit6) */
    free_bit[1] = 0x04; /* caps4? no: caps1 — size.short */
    free_bit[2] = 0x04; /* caps5: layout.width — named by the grammar now */
    check(
        pymergetic_rxf_intrinsic_core_header_read(free_bit, &h) == 0,
        "walk: the header with a named caps 5 bit reads"
    );
    check(
        pymergetic_rxf_intrinsic_core_header_grammar(&h) == 0,
        "walk: a named bit of caps 5 is accepted (layout.width — bit-map.md names it)"
    );
    free_bit[2] = 0x00; /* nothing free left: every caps 5 bit is named */
    check(
        pymergetic_rxf_intrinsic_core_measure(free_bit, &size) == -1,
        "walk: measure still refuses the shape (words missing — grammar passes, layout fails)"
    );
}

/* the name end (bit-map.md: name_len rides caps 2 bit 3, the name
 * bytes follow the payload): measure, len_get and bytes_get of the
 * name. No words follow, so the payload stands right after the
 * prefix — no pad. */
static void test_name_end(void) {
    /* gate 0D (caps 1 + 2), caps1 51 (type.face + payload.short +
     * trash.short), caps2 08 (name_len): header 3, face id 8,
     * payload len 1, trash len 1, name len 1, payload `rxf`,
     * name `map`, trash 0 */
    uint8_t obj[32] = {0};
    obj[0] = 0x0D;
    obj[1] = 0x51; /* type.face + payload.short + trash.short */
    obj[2] = 0x08; /* name_len */
    obj[3] = 25;   /* type.face id (8 bytes: 3..10) */
    obj[11] = 3;   /* payload length */
    obj[12] = 0;   /* trash length */
    obj[13] = 3;   /* name length */
    obj[14] = 'r';
    obj[15] = 'x';
    obj[16] = 'f';
    obj[17] = 'm';
    obj[18] = 'a';
    obj[19] = 'p';

    uint64_t size = 0;
    check(pymergetic_rxf_intrinsic_core_measure(obj, &size) == 0, "name: measure runs");
    check_eq_u64(size, 24, "name: the object pads to 24");

    uint64_t nlen = 0;
    check(
        pymergetic_rxf_intrinsic_core_len_get(obj, pymergetic_rxf_intrinsic_core_len_name, &nlen) == 0,
        "name: len_get name runs"
    );
    check_eq_u64(nlen, 3, "name: the name length is 3");

    uint8_t buf[8] = {0};
    int64_t n = pymergetic_rxf_intrinsic_core_bytes_get(
        obj, pymergetic_rxf_intrinsic_core_bytes_name, buf, sizeof(buf)
    );
    check_eq_i64(n, 3, "name: bytes_get copies 3");
    check(buf[0] == 'm' && buf[1] == 'a' && buf[2] == 'p', "name: the name reads map");
}

int main(void) {
    test_string_sample();
    test_short_size_sample();
    test_mapping_sample();
    test_header_walk();
    test_name_end();
    if (failures != 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    printf("core doors: all samples pass\n");
    return 0;
}
