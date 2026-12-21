/* The C++ face of the bootstrap: the same chain through the
 * namespaces pymergetic::rxf::intrinsic::{core,band,bootstrap}.
 *
 * loader bytes → unpack → setup → init — the same image as
 * bootstrap.c, here through the namespaced faces. Built and run
 * by tests/test_rxf_bootstrap.py as C++20.
 */

#include "pymergetic/rxf/intrinsic/band/__init__.h"
#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/bootstrap/__init__.h"
#include "pymergetic/rxf/intrinsic/bootstrap/pack.h"
#include "pymergetic/rxf/intrinsic/bootstrap/setup.h"
#include "pymergetic/rxf/intrinsic/bootstrap/unpack.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/call.h"
#include "pymergetic/rxf/intrinsic/core/init.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/types/object.h"

#include <cstdint>
#include <cstdio>
#include <cstring>

namespace core = pymergetic::rxf::intrinsic::core;
namespace band = pymergetic::rxf::intrinsic::band;
namespace boot = pymergetic::rxf::intrinsic::bootstrap;
namespace bits = pymergetic::rxf::types::object;

static int failures;

static void check(bool ok, const char *what) {
    if (!ok) {
        std::printf("FAIL: %s\n", what);
        ++failures;
    }
}

int main() {
    /* the smallest band that carries the init tree: root,
     * pymergetic, rxf, intrinsic, the init Face, its Impl, its
     * Binary — the same shape as bootstrap.c, built through the
     * namespaced faces */
    static uint8_t band_buf[4096];
    std::memset(band_buf, 0, sizeof(band_buf));
    size_t frontier = 0;

    auto root_spec = [] {
        core::make_t s;
        std::memset(&s, 0, sizeof(s));
        s.len.face_is_set = 1;
        s.len.type_face = 12;
        s.len.payload_long = 1;
        s.len.payload_bytes = 16 * 8;
        unsigned w = 0;
        s.words[w++] = {2, bits::caps2_identity_me, 0};
        s.words[w++] = {2, bits::caps2_index_size, 8};
        s.words[w++] = {2, bits::caps2_index_count, 0};
        s.words[w++] = {3, bits::caps3_bag_head, 1};
        s.words[w++] = {3, bits::caps3_bag_count, 1};
        s.words[w++] = {6, bits::caps6_border_weight, 255};
        s.words[w++] = {6, bits::caps6_world_offset, 0};
        s.words[w++] = {6, bits::caps6_world_mint, 7};
        s.words[w++] = {6, bits::caps6_world_size, 0};
        s.words[w++] = {6, bits::caps6_magic_value, band::magic};
        s.nwords = w;
        return s;
    };

    auto bag_spec = [](uint64_t me, uint64_t parent, uint64_t head, uint64_t count,
                       const char *name, uint64_t current = 0) {
        core::make_t s;
        std::memset(&s, 0, sizeof(s));
        s.len.name_len_is_set = 1;
        s.len.name = (const uint8_t *)name;
        s.len.name_bytes = std::strlen(name);
        unsigned w = 0;
        s.words[w++] = {2, bits::caps2_identity_me, me};
        s.words[w++] = {3, bits::caps3_item_prev, me};
        s.words[w++] = {3, bits::caps3_item_next, me};
        s.words[w++] = {3, bits::caps3_link_parent, parent};
        if (head || count) {
            s.words[w++] = {3, bits::caps3_bag_head, head};
            s.words[w++] = {3, bits::caps3_bag_count, count};
        }
        if (current) {
            s.words[w++] = {4, bits::caps4_version_face_current, current};
        }
        s.nwords = w;
        return s;
    };

    uint8_t obj[512];
    size_t obj_len = 0;
    size_t off = 0;

    auto lay = [&](core::make_t &s) {
        core::make_measure(s, obj_len);
        core::make_write(s, obj, sizeof(obj));
        band::write(band_buf, sizeof(band_buf), frontier, obj, obj_len, off);
    };

    auto root = root_spec();
    lay(root);
    auto pymergetic = bag_spec(1, 0, 2, 1, "pymergetic");
    lay(pymergetic);
    auto rxf = bag_spec(2, 1, 3, 1, "rxf");
    lay(rxf);
    auto intrinsic = bag_spec(3, 2, 4, 1, "intrinsic");
    lay(intrinsic);
    auto init = bag_spec(4, 3, 0, 0, "init", 5);
    lay(init);

    /* the Impl: binary pair (arch 40 → 6) */
    uint8_t bin_pairs[16];
    core::word_write(bin_pairs, 8, 40);
    core::word_write(bin_pairs + 8, 8, 6);
    core::make_t impl;
    std::memset(&impl, 0, sizeof(impl));
    impl.words[0] = {2, bits::caps2_identity_me, 5};
    impl.words[1] = {7, bits::caps7_binary_count, 1};
    impl.nwords = 2;
    impl.pairs = bin_pairs;
    impl.pairs_bytes = sizeof(bin_pairs);
    lay(impl);

    /* the Binary: arch 40, entry 0x2000, use.count 0 */
    core::make_t binary;
    std::memset(&binary, 0, sizeof(binary));
    binary.words[0] = {2, bits::caps2_identity_me, 6};
    binary.words[1] = {7, bits::caps7_binary_arch, 40};
    binary.words[2] = {7, bits::caps7_binary_entry, 0x2000};
    binary.words[3] = {7, bits::caps7_use_count, 0};
    binary.nwords = 4;
    lay(binary);

    /* setup → pack → unpack → init */
    check(boot::setup(band_buf, sizeof(band_buf), frontier, 0x40000000) == 0,
          "setup: the band becomes usable");

    static uint8_t image[8192];
    std::memset(image, 0xAB, 64);
    size_t band_off = 0;
    check(boot::pack(image, sizeof(image), 64, band_buf, frontier, band_off) == 0,
          "pack: the band lands behind the seat bytes");

    boot::unpacked_t unpacked;
    check(boot::unpack(image, sizeof(image), unpacked) == 0, "unpack: the scan finds the band");
    check(unpacked.band_off == 64, "unpack: the band offset");
    check(unpacked.opened.world_offset == 0x40000000, "unpack: world.offset");

    core::call_t bind;
    uint64_t pin = 0;
    check(core::init(image + unpacked.band_off, frontier, 40, bind, pin) == 0,
          "init: the hand-off binds the floor's own entry");
    check(bind.impl_id == 5, "init: current names Impl 5");
    check(bind.entry == 0x2000, "init: the entry word");
    check(pin == 1, "init: pinned once");

    if (failures != 0) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("bootstrap (C++ face): all samples pass\n");
    return 0;
}
