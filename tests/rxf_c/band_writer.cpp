/* The C++ face of the writer: the same cycle through the
 * namespaces pymergetic::rxf::intrinsic::{core,band,index}.
 *
 * make writes, band.write lays, band.save freezes, the reader
 * proves it back — the same objects as band_writer.c, here
 * through the namespaced faces. Built and run by
 * tests/test_rxf_band_writer.py as C++20.
 */

#include "pymergetic/rxf/intrinsic/band/__init__.h"
#include "pymergetic/rxf/intrinsic/band/open.h"
#include "pymergetic/rxf/intrinsic/band/save.h"
#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/core/find.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/core/word_set.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/intrinsic/index/next.h"

#include <cstdint>
#include <cstdio>
#include <cstring>

namespace core = pymergetic::rxf::intrinsic::core;
namespace band = pymergetic::rxf::intrinsic::band;
namespace idx = pymergetic::rxf::intrinsic::index;
namespace bits = pymergetic::rxf::types::object;

static int failures;

static void check(bool ok, const char *what) {
    if (!ok) {
        std::printf("FAIL: %s\n", what);
        ++failures;
    }
}

int main() {
    static uint8_t band_buf[8192];
    std::memset(band_buf, 0, sizeof(band_buf));
    size_t frontier = 0;

    /* the root: identity, index, bag, border, world, magic */
    core::make_t spec;
    std::memset(&spec, 0, sizeof(spec));
    spec.len.face_is_set = 1;
    spec.len.type_face = 12;
    spec.len.payload_long = 1;
    spec.len.payload_bytes = 16 * 8; /* room for 8 pairs */
    unsigned w = 0;
    spec.words[w++] = {2, bits::caps2_identity_me, 0};
    spec.words[w++] = {2, bits::caps2_index_size, 8};
    spec.words[w++] = {2, bits::caps2_index_count, 0};
    spec.words[w++] = {3, bits::caps3_bag_head, 1};
    spec.words[w++] = {3, bits::caps3_bag_count, 1};
    spec.words[w++] = {6, bits::caps6_border_weight, 255};
    spec.words[w++] = {6, bits::caps6_world_mint, 2};
    spec.words[w++] = {6, bits::caps6_magic_value, band::magic};
    spec.nwords = w;

    uint8_t obj[512];
    size_t obj_len = 0;
    check(core::make_measure(spec, obj_len) == 0, "make: the root measures");
    check(core::make_write(spec, obj, sizeof(obj)) == 0, "make: the root writes");
    size_t off_root = 0;
    check(band::write(band_buf, sizeof(band_buf), frontier, obj, obj_len, off_root) == 0,
          "write: the root lands");

    /* the child `rxf`: id 1, the head of the root's ring */
    std::memset(&spec, 0, sizeof(spec));
    spec.len.name_len_is_set = 1;
    const char *name = "rxf";
    spec.len.name = (const uint8_t *)name;
    spec.len.name_bytes = 3;
    w = 0;
    spec.words[w++] = {2, bits::caps2_identity_me, 1};
    spec.words[w++] = {3, bits::caps3_item_prev, 1};
    spec.words[w++] = {3, bits::caps3_item_next, 1};
    spec.words[w++] = {3, bits::caps3_link_parent, 0};
    spec.nwords = w;
    core::make_measure(spec, obj_len);
    core::make_write(spec, obj, sizeof(obj));
    size_t off_rxf = 0;
    band::write(band_buf, sizeof(band_buf), frontier, obj, obj_len, off_rxf);

    /* save: the pairs from a walk, freeze */
    check(band::save(band_buf, sizeof(band_buf), frontier) == 0, "save: the band freezes");

    /* open proves the writer */
    band::opened_t opened;
    check(band::open(band_buf, frontier, opened) == 0, "open: the band opens");
    check(opened.world_mint == 2, "open: world.mint is 2");

    /* lookup answers the id */
    size_t off = 0;
    check(idx::lookup(band_buf, frontier, 1, off) == 0, "lookup: id 1");
    check(off == off_rxf, "lookup: rxf's offset");

    /* find resolves the path */
    check(core::find(band_buf, frontier, (const uint8_t *)"rxf", 3, off) == 0, "find: rxf");
    check(off == off_rxf, "find: rxf's offset");

    /* M1 — the mint overflow law: a doctored band answers a free
     * id. world.mint is moved back onto the LIVING id 1 (rxf) —
     * the shape of a world that wrapped; the mint probes the
     * index, walks past the taken id, and answers the free one
     * above the honest frontier (2). */
    check(core::word_set(band_buf, 6, bits::caps6_world_mint, 1) == 0,
          "mint-law: word_set doctors world.mint onto id 1");
    uint64_t id = 0;
    check(idx::next(band_buf, frontier, id) == 0, "mint-law: next reads the doctored word");
    check(id == 1, "mint-law: the word names the taken id");
    check(idx::mint(band_buf, frontier, id) == 0, "mint-law: the mint answers");
    check(id == 2, "mint-law: the mint walked past the taken id (2)");
    check(idx::next(band_buf, frontier, id) == 0, "mint-law: next reads the moved word");
    check(id == 3, "mint-law: the frontier moved past the answer");

    if (failures != 0) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("band writer (C++ face): all samples pass\n");
    return 0;
}
