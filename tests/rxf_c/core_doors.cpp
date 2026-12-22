/* The C++ face of the core doors: the same doc samples through the
 * namespace pymergetic::rxf::intrinsic::core and the bit-map
 * constants of pymergetic::rxf::types::object.
 *
 * The C seat (core_doors.c) proves the C names; this file proves
 * the namespaced face of the same headers — both faces live in
 * the same leaf headers (docs/specs/architecture/module-layout.md).
 * Built and run by tests/test_rxf_c_doors.py as C++20.
 */

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/bytes_get.h"
#include "pymergetic/rxf/intrinsic/core/bytes_set.h"
#include "pymergetic/rxf/intrinsic/core/len_get.h"
#include "pymergetic/rxf/intrinsic/core/measure.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/core/word_set.h"
#include "pymergetic/rxf/types/object.h"

#include <cstdint>
#include <cstdio>

namespace core = pymergetic::rxf::intrinsic::core;
namespace bits = pymergetic::rxf::types::object;

static int failures;

static void check(bool ok, const char *what) {
    if (!ok) {
        std::printf("FAIL: %s\n", what);
        ++failures;
    }
}

int main() {
    /* the string `rxf` (payload.md — A string) */
    uint8_t obj[16] = {0};
    obj[0] = 0x05;
    obj[1] = 0x11;
    obj[2] = 23;
    obj[10] = 3;
    obj[11] = 'r';
    obj[12] = 'x';
    obj[13] = 'f';

    uint64_t size = 0;
    check(core::measure(obj, size) == 0, "string: measure runs");
    check(size == 16, "string: the object pads to 16");

    uint64_t plen = 0;
    check(core::len_get(obj, core::len_payload, plen) == 0, "string: len_get runs");
    check(plen == 3, "string: payload length is 3");

    uint8_t buf[8] = {0};
    int64_t n = core::bytes_get(obj, core::bytes_payload, buf, sizeof(buf));
    check(n == 3, "string: bytes_get copies 3");
    check(buf[0] == 'r' && buf[1] == 'x' && buf[2] == 'f', "string: rxf");

    uint8_t repl[3] = {'R', 'X', 'F'};
    n = core::bytes_set(obj, core::bytes_set_payload, repl, 3);
    check(n == 3, "string: bytes_set writes 3");
    check(obj[11] == 'R', "string: the overwrite lands");

    uint64_t wv = 0;
    check(core::word_get(obj, 2, bits::caps2_identity_me, wv) == -1, "string: no words");

    /* the Impl «mapping@V1» (inherit.md — Where the pairs land) */
    uint8_t map[104] = {0};
    map[0] = 0x35;
    map[1] = 0x01;
    map[2] = 0xc0;
    map[3] = 0xf8;
    map[4] = 4;
    map[16] = 2;  /* bases.count */
    map[32] = 25; /* impl.prev */
    map[40] = 25; /* impl.next */
    map[48] = 9;  /* impl.bind */
    map[72] = 4;
    map[80] = 41; /* pair 0 */
    map[88] = 6;
    map[96] = 24; /* pair 1 */

    check(core::measure(map, size) == 0, "mapping: measure runs");
    check(size == 104, "mapping: the object is 104 bytes");
    check(core::word_get(map, 3, bits::caps3_inherit_bases_count, wv) == 0, "mapping: bases.count runs");
    check(wv == 2, "mapping: bases.count is 2");
    check(core::word_get(map, 4, bits::caps4_version_impl_bind, wv) == 0, "mapping: impl.bind runs");
    check(wv == 9, "mapping: impl.bind is 9");
    check(core::word_set(map, 4, bits::caps4_hold_inst_count, 7) == 0, "mapping: word_set runs");
    check(map[64] == 7, "mapping: hold count lands at 64");

    /* the header walk through the namespace */
    core::header_t h;
    const uint8_t ext_sample[16] = {0x85, 0x04, 0x11, 0x05, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    check(core::header_read(ext_sample, h) == 0, "walk: the extension sample reads");
    check(h.ncaps == 2, "walk: caps 1 and 6");
    check(core::caps_get(h, 1u) == 0x11, "walk: caps 1 is 11");
    check(core::caps_get(h, 6u) == 0x05, "walk: caps 6 is 05");

    /* the chain of header.md: `84 08` reaches caps 12 — the walk
     * holds the open chain; the grammar refuses the unnamed byte */
    const uint8_t deep_sample[16] = {0x85, 0x84, 0x08, 0x11, 0x22, 0x33, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    check(core::header_read(deep_sample, h) == 0, "walk: the two-byte chain reads");
    check(h.nexts == 2, "walk: two extension bytes");
    check(core::caps_get(h, 12u) == 0x33, "walk: caps 12 is 33");
    check(core::header_grammar(h) == -1, "walk: the grammar refuses the unnamed caps 12");

    /* caps 5 is full of named bits now: bit 2 is layout.width and the
     * grammar accepts it (bit-map.md — caps 5 holds the type family);
     * the refusal moves to the unnamed bytes, where it always lived */
    uint8_t free_bit[16] = {0};
    free_bit[0] = 0x45; /* gate: anchor + caps1 + caps5 */
    free_bit[1] = 0x04; /* caps1: size.short */
    free_bit[2] = 0x04; /* caps5: layout.width — named, accepted */
    check(core::header_read(free_bit, h) == 0, "walk: the layout.width header reads");
    check(core::header_grammar(h) == 0, "walk: the named caps 5 bit passes the grammar");

    if (failures != 0) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("core doors (C++ face): all samples pass\n");
    return 0;
}
