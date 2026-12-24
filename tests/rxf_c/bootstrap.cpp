/* The C++ face of the bootstrap: the same chain through the
 * namespaces pymergetic::rxf::intrinsic::{core,band,bootstrap}.
 *
 * loader bytes → unpack → setup → init — the same image as
 * bootstrap.c, here through the namespaced faces. Built and run
 * by tests/test_rxf_bootstrap.py as C++20.
 */

#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/bootstrap/__init__.h"
#include "pymergetic/rxf/intrinsic/bootstrap/pack.h"
#include "pymergetic/rxf/intrinsic/bootstrap/setup.h"
#include "pymergetic/rxf/intrinsic/bootstrap/unpack.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/call.h"
#include "pymergetic/rxf/intrinsic/core/init.h"
#include "pymergetic/rxf/intrinsic/core/make.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <sys/mman.h>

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

    /* ROUND S6 — THE EMIT READS THE NAME: the band carries the
     * named arch object (id 40, the seed's x86_64 word) — the
     * setup resolves the id to this object's NAME */
    {
        core::make_t s;
        std::memset(&s, 0, sizeof(s));
        s.len.name_len_is_set = 1;
        s.len.name = reinterpret_cast<const uint8_t *>("x86_64");
        s.len.name_bytes = 6;
        s.words[0] = {2, bits::caps2_identity_me, 40};
        s.nwords = 1;
        lay(s);
    }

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

    /* ---- the self-build through the namespaced face: setup_arch
     * compiles the floor's sources — the same proof as bootstrap.c */
    {
        static uint8_t sb[8192];
        std::memset(sb, 0, sizeof(sb));
        size_t sb_frontier = 0;
        size_t sb_off = 0;

        auto lay_sb = [&](core::make_t &s) {
            size_t len = 0;
            check(core::make_measure(s, len) == 0, "setup_arch: measure");
            static uint8_t sb_obj[512];
            check(core::make_write(s, sb_obj, sizeof(sb_obj)) == 0, "setup_arch: write");
            check(band::write(sb, sizeof(sb), sb_frontier, sb_obj, len, sb_off) == 0,
                  "setup_arch: the object lands");
        };

        /* the root */
        {
            core::make_t s;
            std::memset(&s, 0, sizeof(s));
            s.len.face_is_set = 1;
            s.len.type_face = 12;
            s.len.payload_long = 1;
            s.len.payload_bytes = 16 * 8;
            s.words[0] = {2, bits::caps2_identity_me, 0};
            s.words[1] = {2, bits::caps2_index_size, 8};
            s.words[2] = {2, bits::caps2_index_count, 0};
            s.words[3] = {3, bits::caps3_bag_head, 1};
            s.words[4] = {3, bits::caps3_bag_count, 1};
            s.words[5] = {6, bits::caps6_border_weight, 255};
            s.words[6] = {6, bits::caps6_world_offset, 0};
            s.words[7] = {6, bits::caps6_world_mint, 7};
            s.words[8] = {6, bits::caps6_world_size, 0};
            s.words[9] = {6, bits::caps6_magic_value, band::magic};
            s.nwords = 10;
            lay_sb(s);
        }

        /* ROUND S6 — THE EMIT READS THE NAME: the band carries the
         * named arch object (id 40, the seed's x86_64 word) — the
         * self-build resolves the id to this object's NAME */
        {
            core::make_t s;
            std::memset(&s, 0, sizeof(s));
            s.len.name_len_is_set = 1;
            s.len.name = reinterpret_cast<const uint8_t *>("x86_64");
            s.len.name_bytes = 6;
            s.words[0] = {2, bits::caps2_identity_me, 40};
            s.nwords = 1;
            lay_sb(s);
        }

        /* the Source: id 100, the unit text */
        static const char unit[] = "uint64_t f(uint64_t a, uint64_t b) { return (a + b) * 2; }";
        size_t sb_impl_off = 0;
        {
            core::make_t s;
            std::memset(&s, 0, sizeof(s));
            s.words[0] = {2, bits::caps2_identity_me, 100};
            s.nwords = 1;
            s.len.payload = reinterpret_cast<const uint8_t *>(unit);
            s.len.payload_bytes = sizeof(unit) - 1;
            s.len.payload_short = 1;
            lay_sb(s);
        }

        /* the Impl: id 101, source.text -> 100, binary count 1 with
         * the placeholder pair */
        {
            core::make_t s;
            std::memset(&s, 0, sizeof(s));
            static uint8_t pairs[16];
            std::memset(pairs, 0, sizeof(pairs));
            s.words[0] = {2, bits::caps2_identity_me, 101};
            s.words[1] = {7, bits::caps7_source_text, 100};
            s.words[2] = {7, bits::caps7_binary_count, 1};
            s.nwords = 3;
            s.pairs = pairs;
            s.pairs_bytes = sizeof(pairs);
            sb_impl_off = sb_frontier;
            lay_sb(s);
        }

        /* the self-build */
        uint64_t compiled = 0;
        check(boot::setup_arch(sb, sizeof(sb), sb_frontier, 0x40000000, 40, compiled) == 0,
              "setup_arch: the self-build runs");
        check(compiled == 1, "setup_arch: exactly one unit compiled");

        /* the pair names the arch and the binary */
        core::layout_t sb_lay;
        check(core::layout_read(sb + sb_impl_off, sb_lay) == 0, "setup_arch: the impl reads back");
        size_t pair_at = sb_impl_off + sb_lay.words_start + sb_lay.words_len;
        uint64_t pair_arch = core::word_read(sb + pair_at, 8);
        uint64_t binary_id = core::word_read(sb + pair_at + 8, 8);
        check(pair_arch == 40, "setup_arch: the pair names the arch");
        check(binary_id != 0, "setup_arch: the pair names the binary");

        /* the binary's payload runs: the save wrote world.size (the
         * grown frontier), the walk finds it, mmap executes it */
        core::layout_t root_lay;
        check(core::layout_read(sb, root_lay) == 0, "setup_arch: the root reads back");
        size_t ws_place = 0;
        check(core::word_place(root_lay, 6, bits::caps6_world_size, ws_place) == 0,
              "setup_arch: the root carries world.size");
        size_t new_front = static_cast<size_t>(core::word_read(sb + ws_place, 8));
        check(new_front > sb_frontier, "setup_arch: the frontier grew");

        size_t binary_off = 0;
        for (size_t at = 0; at < new_front;) {
            core::layout_t walk_lay;
            if (core::layout_read(sb + at, walk_lay) != 0) {
                break;
            }
            if ((core::caps_get(walk_lay.header, 2) & bits::caps2_identity_me) != 0) {
                size_t place = 0;
                if (core::word_place(walk_lay, 2, bits::caps2_identity_me, place) == 0) {
                    if (core::word_read(sb + at + place, 8) == binary_id) {
                        binary_off = at;
                        break;
                    }
                }
            }
            at += walk_lay.total_len;
        }
        check(binary_off != 0, "setup_arch: the binary is in the band");

        core::layout_t bin_lay;
        check(core::layout_read(sb + binary_off, bin_lay) == 0, "setup_arch: the binary reads");
        const uint8_t *code = sb + binary_off + bin_lay.payload_off;
        check(code[0] == 0x55, "setup_arch: the payload opens with push rbp");

        void *page = mmap(nullptr, 4096, PROT_READ | PROT_WRITE | PROT_EXEC,
                          MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        check(page != MAP_FAILED, "setup_arch: the page maps");
        if (page != MAP_FAILED) {
            std::memcpy(page, code, bin_lay.payload_bytes);
            union {
                void *data;
                uint64_t (*fn)(uint64_t, uint64_t);
            } cast;
            cast.data = page;
            check(cast.fn(3, 4) == 14, "setup_arch: (3+4)*2 answers 14");
            check(cast.fn(10, 20) == 60, "setup_arch: (10+20)*2 answers 60");
            munmap(page, 4096);
        }
    }

    if (failures != 0) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("bootstrap (C++ face): all samples pass\n");
    return 0;
}
