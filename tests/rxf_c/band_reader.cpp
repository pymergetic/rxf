/* The C++ face of the band reader: the same doc samples through
 * the namespaces pymergetic::rxf::intrinsic::{band,core} and the
 * bit-map constants of pymergetic::rxf::types::object.
 *
 * The C seat (band_reader.c) proves the C names; this file proves
 * the namespaced face of the same headers. Built and run by
 * tests/test_rxf_band_reader.py as C++20.
 */

#include "pymergetic/rxf/intrinsic/band/__init__.h"
#include "pymergetic/rxf/intrinsic/band/open.h"
#include "pymergetic/rxf/intrinsic/band/walk.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/find.h"
#include "pymergetic/rxf/types/object.h"

#include <cstdint>
#include <cstdio>

namespace band = pymergetic::rxf::intrinsic::band;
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
    /* the smallest band: a root with the stamp, world words and one
     * named child; open + walk + find through the namespace */
    uint8_t buf[512] = {0};
    size_t len = 0;
    /* root: gate anchor+c1+c2+c3+ext; ext caps6; caps1 face+payload.short;
     * caps2 me+index; caps3 bag; caps6 world+magic */
    buf[len++] = 0x9Du;
    buf[len++] = 0x04u;  /* ext: caps 6 */
    buf[len++] = 0x11u;  /* caps1: type.face + payload.short */
    buf[len++] = 0xF7u;  /* caps2: identity + index */
    buf[len++] = 0x03u;  /* caps3: bag */
    buf[len++] = 0xFFu;  /* caps6: border + world words + magic */
    for (unsigned i = 0; i < 8u; ++i) buf[len++] = 0; /* type.face */
    buf[len++] = 16u;    /* payload.short: one pair */
    while (len & 7u) ++len;
    /* the words in bit order: identity me/prev/next (3), index
     * size/count/prev/next (4), bag head/count (2), border
     * weight/reserve (2), world offset/size/mint/density/end (5),
     * magic (1) — 17 words */
    len += 8 * 17;
    len += 16; /* the pair */
    size_t child = len;
    /* the child named `rxf`, id 1, the head of the root's ring */
    buf[len++] = 0x01u | 0x08u | 0x10u;
    buf[len++] = 0x0Fu; /* caps2: me prev next name_len */
    buf[len++] = 0x1Cu; /* caps3: item + link */
    buf[len++] = 3;    /* name_len */
    while (len & 7u) ++len;
    len += 8; /* me */
    len += 8; len += 8; len += 8; len += 8; /* prev next item.prev item.next */
    len += 8; /* parent */
    buf[len++] = 'r';
    buf[len++] = 'x';
    buf[len++] = 'f';
    while (len & 7u) ++len;

    /* fill the words through the C++ face */
    core::layout_t lay;
    check(core::layout_read(buf, lay) == 0, "layout: the root reads");
    size_t place = 0;
    check(core::word_place(lay, 6, bits::caps6_magic_value, place) == 0, "place: magic");
    core::word_write(buf + place, 8, band::magic);
    check(core::word_place(lay, 6, bits::caps6_world_offset, place) == 0, "place: world.offset");
    core::word_write(buf + place, 8, 0x40000000ull);
    check(core::word_place(lay, 6, bits::caps6_world_mint, place) == 0, "place: world.mint");
    core::word_write(buf + place, 8, 2);
    check(core::word_place(lay, 6, bits::caps6_world_size, place) == 0, "place: world.size");
    core::word_write(buf + place, 8, (uint64_t)len);
    check(core::word_place(lay, 3, bits::caps3_bag_head, place) == 0, "place: bag.head");
    core::word_write(buf + place, 8, 1);
    check(core::word_place(lay, 3, bits::caps3_bag_count, place) == 0, "place: bag.count");
    core::word_write(buf + place, 8, 1);
    /* the index words: size and count 1 (one pair), the ring closes
     * on the root itself */
    check(core::word_place(lay, 2, bits::caps2_index_size, place) == 0, "place: index.size");
    core::word_write(buf + place, 8, 1);
    check(core::word_place(lay, 2, bits::caps2_index_count, place) == 0, "place: index.count");
    core::word_write(buf + place, 8, 1);
    /* the pair: id 1 at the child's offset */
    core::word_write(buf + lay.payload_off, 8, 1);
    core::word_write(buf + lay.payload_off + 8, 8, (uint64_t)child);

    /* open */
    band::opened_t opened;
    check(band::open(buf, len, opened) == 0, "open: the band opens");
    check(opened.world_offset == 0x40000000ull, "open: world.offset");
    check(opened.world_mint == 2, "open: world.mint");

    /* walk */
    band::walk_t cursor = {0, len};
    band::step_t step;
    int rc = band::walk(buf, len, cursor, step);
    check(rc == 1, "walk: the root steps");
    check(step.off == 0, "walk: the root first");
    rc = band::walk(buf, len, cursor, step);
    check(rc == 1, "walk: the child steps");
    check(step.off == child, "walk: the child second");
    rc = band::walk(buf, len, cursor, step);
    check(rc == 0, "walk: the walk ends");

    /* find */
    size_t off = 0;
    check(core::find(buf, len, (const uint8_t *)"rxf", 3, off) == 0, "find: rxf");
    check(off == child, "find: the child's offset");
    check(core::find(buf, len, (const uint8_t *)"nope", 4, off) == -1, "find: no match");

    if (failures != 0) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("band reader (C++ face): all samples pass\n");
    return 0;
}
