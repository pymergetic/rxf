/* rxf rx — the rxf language's doors as commands.
 *
 *   rxf rx compile <mod.rx> [-b base.band] [-o out.band] [--module name]
 *   rxf rx print <band> <module>
 *   rxf rx run <band> <module> <def> [name=value ...] [--steps N]
 *
 * compile: flow.lower lays the text under the module (a fresh
 * `main` node when -b rides no base; the base band extended when
 * it does), save, the bytes to -o (or stdout).
 *
 * run: find the module, walk the bag to the def's Face, current
 * to the Impl, bind the named params (the proven bind_params
 * idiom — the frame objects under the Impl), run_of, print the
 * answer.
 */

#include "pymergetic/rxf/intrinsic/band/__init__.h" /* opened_t */
#include "pymergetic/rxf/intrinsic/band/open.h"
#include "pymergetic/rxf/intrinsic/band/save.h"
#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/bootstrap/setup.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/find.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/core/word_set.h"
#include "pymergetic/rxf/intrinsic/flow/__init__.h" /* value_word_write */
#include "pymergetic/rxf/intrinsic/flow/lower.h"
#include "pymergetic/rxf/intrinsic/flow/print.h"
#include "pymergetic/rxf/intrinsic/flow/run.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/intrinsic/index/next.h"
#include "pymergetic/rxf/types/object.h"

#include "cli_util.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

/* walk a bag: the named child's offset (band, the node's offset) */
static bool find_child(const uint8_t *band, size_t band_len, size_t node_off, const char *name,
                       size_t *out_off) {
    pymergetic::rxf::intrinsic::core::layout_t lay;
    if (pymergetic::rxf::intrinsic::core::layout_read(band + node_off, lay) != 0) {
        return false;
    }
    uint64_t head = 0;
    uint64_t count = 0;
    if (pymergetic::rxf::intrinsic::core::word_get(band + node_off, 3u,
                                                   PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD,
                                                   head)
            != 0
        || pymergetic::rxf::intrinsic::core::word_get(
               band + node_off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, count)
               != 0) {
        return false;
    }
    const size_t name_len = std::strlen(name);
    for (uint64_t i = 0; i < count; ++i) {
        size_t coff = 0;
        if (pymergetic::rxf::intrinsic::index::lookup(band, band_len, head, coff) != 0) {
            return false;
        }
        pymergetic::rxf::intrinsic::core::layout_t clay;
        if (pymergetic::rxf::intrinsic::core::layout_read(band + coff, clay) != 0) {
            return false;
        }
        if (clay.name_bytes == name_len
            && std::memcmp(band + coff + clay.name_off, name, name_len) == 0) {
            *out_off = coff;
            return true;
        }
        if (pymergetic::rxf::intrinsic::core::word_get(
                band + coff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, head)
            != 0) {
            return false;
        }
    }
    return false;
}

int cmd_rx(int argc, char **argv) {
    const std::string verb(argv[0]);

    /* ---- compile ---- */
    if (verb == "compile") {
        if (argc < 2) {
            std::fprintf(stderr,
                         "usage: rxf rx compile <mod.rx> [-b base.band] [-o out.band]"
                         " [--module name]\n");
            return 2;
        }
        const char *base_path = nullptr;
        const char *out_path = nullptr;
        const char *module_name = "main";
        for (int i = 2; i < argc; ++i) {
            if (std::strcmp(argv[i], "-b") == 0 && i + 1 < argc) {
                base_path = argv[++i];
            } else if (std::strcmp(argv[i], "-o") == 0 && i + 1 < argc) {
                out_path = argv[++i];
            } else if (std::strcmp(argv[i], "--module") == 0 && i + 1 < argc) {
                module_name = argv[++i];
            }
        }
        std::vector<uint8_t> text;
        if (rxf_read_file(argv[1], &text) != 0) {
            return 1;
        }

        /* the base band: load, or lay the empty module when none */
        std::vector<uint8_t> band(65536, 0);
        size_t frontier = 0;
        uint64_t module_id = 0;
        size_t module_off = 0;
        if (base_path != nullptr) {
            std::vector<uint8_t> base;
            if (rxf_read_file(base_path, &base) != 0) {
                return 1;
            }
            if (base.size() > band.size()) {
                band.resize(base.size() * 2, 0);
            }
            std::memcpy(band.data(), base.data(), base.size());
            pymergetic::rxf::intrinsic::band::opened_t opened;
            if (pymergetic::rxf::intrinsic::band::open(band.data(), band.size(), opened) != 0) {
                std::fprintf(stderr, "rxf rx compile: the base is not a band\n");
                return 1;
            }
            frontier = opened.world_size;
            /* the module: an existing child of the root, or a fresh node */
            if (pymergetic::rxf::intrinsic::core::find(
                    band.data(), band.size(), (const uint8_t *)module_name,
                    std::strlen(module_name), module_off)
                == 0) {
                if (pymergetic::rxf::intrinsic::core::word_get(
                        band.data() + module_off, 2u,
                        PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, module_id)
                    != 0) {
                    std::fprintf(stderr, "rxf rx compile: the module does not read\n");
                    return 1;
                }
            } else {
                /* a fresh module node under the root: mint + lay + ring */
                if (pymergetic::rxf::intrinsic::index::mint(band.data(), band.size(), module_id)
                    != 0) {
                    return 1;
                }
                pymergetic::rxf::intrinsic::core::make_t spec;
                std::memset(&spec, 0, sizeof(spec));
                size_t w = 0;
                spec.words[w].caps_k = 2u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
                spec.words[w].value = module_id;
                ++w;
                spec.words[w].caps_k = 3u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV;
                spec.words[w].value = module_id;
                ++w;
                spec.words[w].caps_k = 3u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT;
                spec.words[w].value = module_id;
                ++w;
                spec.words[w].caps_k = 3u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT;
                spec.words[w].value = 0u; /* the root */
                ++w;
                spec.words[w].caps_k = 3u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD;
                spec.words[w].value = 0u;
                ++w;
                spec.words[w].caps_k = 3u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT;
                spec.words[w].value = 0u;
                ++w;
                spec.nwords = w;
                spec.len.name_len_is_set = 1u;
                spec.len.name = (const uint8_t *)module_name;
                spec.len.name_bytes = std::strlen(module_name);
                size_t obj_len = 0;
                if (pymergetic::rxf::intrinsic::core::make_measure(spec, obj_len) != 0) {
                    return 1;
                }
                std::vector<uint8_t> buf(obj_len, 0);
                if (pymergetic::rxf::intrinsic::core::make_write(spec, buf.data(), buf.size())
                    != 0) {
                    return 1;
                }
                if (pymergetic::rxf::intrinsic::band::write(band.data(), band.size(), frontier,
                                                            buf.data(), obj_len, module_off)
                    != 0) {
                    return 1;
                }
                frontier = module_off + obj_len;
                /* splice into the root's ring: root bag head/count */
                uint64_t rhead = 0;
                uint64_t rcount = 0;
                if (pymergetic::rxf::intrinsic::core::word_get(
                        band.data(), 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, rhead)
                        != 0
                    || pymergetic::rxf::intrinsic::core::word_get(
                           band.data(), 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, rcount)
                           != 0
                    || rcount == 0u) {
                    std::fprintf(stderr, "rxf rx compile: the root's bag does not read\n");
                    return 1;
                }
                /* close the ring: prev of head = us, our next = head */
                size_t head_off = 0;
                if (pymergetic::rxf::intrinsic::index::lookup(band.data(), band.size(), rhead,
                                                               head_off)
                    != 0) {
                    return 1;
                }
                if (pymergetic::rxf::intrinsic::core::word_set(
                        band.data() + module_off, 3u,
                        PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, rhead)
                        != 0
                    || pymergetic::rxf::intrinsic::core::word_set(
                           band.data() + module_off, 3u,
                           PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, rhead)
                           != 0) {
                    return 1;
                }
                /* find the old tail (the head's prev) */
                uint64_t tail = 0;
                if (pymergetic::rxf::intrinsic::core::word_get(
                        band.data() + head_off, 3u,
                        PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, tail)
                    != 0) {
                    return 1;
                }
                if (tail != rhead) {
                    size_t tail_off = 0;
                    if (pymergetic::rxf::intrinsic::index::lookup(band.data(), band.size(), tail,
                                                                   tail_off)
                        != 0) {
                        return 1;
                    }
                    if (pymergetic::rxf::intrinsic::core::word_set(
                            band.data() + tail_off, 3u,
                            PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, module_id)
                        != 0) {
                        return 1;
                    }
                }
                if (pymergetic::rxf::intrinsic::core::word_set(
                        band.data() + head_off, 3u,
                        PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, module_id)
                        != 0) {
                    return 1;
                }
            }
        } else {
            /* no base: lay the root + the module, the writer's way */
            pymergetic::rxf::intrinsic::core::make_t rspec;
            std::memset(&rspec, 0, sizeof(rspec));
            rspec.len.payload_long = 1;
            rspec.len.payload_bytes = 64u * 16u;
            size_t w = 0;
            rspec.words[w].caps_k = 2u;
            rspec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
            rspec.words[w].value = 0u;
            ++w;
            rspec.words[w].caps_k = 2u;
            rspec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE;
            rspec.words[w].value = 64u;
            ++w;
            rspec.words[w].caps_k = 2u;
            rspec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT;
            rspec.words[w].value = 0u;
            ++w;
            rspec.words[w].caps_k = 3u;
            rspec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD;
            rspec.words[w].value = 1u;
            ++w;
            rspec.words[w].caps_k = 3u;
            rspec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT;
            rspec.words[w].value = 1u;
            ++w;
            rspec.words[w].caps_k = 6u;
            rspec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_BORDER_WEIGHT;
            rspec.words[w].value = 255u;
            ++w;
            rspec.words[w].caps_k = 6u;
            rspec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_OFFSET;
            rspec.words[w].value = 0u;
            ++w;
            rspec.words[w].caps_k = 6u;
            rspec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_MINT;
            rspec.words[w].value = 2u;
            ++w;
            rspec.words[w].caps_k = 6u;
            rspec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE;
            rspec.words[w].value = 0u;
            ++w;
            rspec.words[w].caps_k = 6u;
            rspec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_MAGIC_VALUE;
            rspec.words[w].value = 0x216A6230667872ull;
            ++w;
            rspec.nwords = w;
            size_t rlen = 0;
            if (pymergetic::rxf::intrinsic::core::make_measure(rspec, rlen) != 0) {
                return 1;
            }
            std::vector<uint8_t> rbuf(rlen, 0);
            if (pymergetic::rxf::intrinsic::core::make_write(rspec, rbuf.data(), rbuf.size())
                != 0) {
                return 1;
            }
            size_t root_off = 0;
            if (pymergetic::rxf::intrinsic::band::write(band.data(), band.size(), frontier,
                                                        rbuf.data(), rlen, root_off)
                != 0) {
                return 1;
            }
            frontier = root_off + rlen;
            module_id = 1u;
            module_off = 0;
            pymergetic::rxf::intrinsic::core::make_t mspec;
            std::memset(&mspec, 0, sizeof(mspec));
            w = 0;
            mspec.words[w].caps_k = 2u;
            mspec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
            mspec.words[w].value = module_id;
            ++w;
            mspec.words[w].caps_k = 3u;
            mspec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV;
            mspec.words[w].value = module_id;
            ++w;
            mspec.words[w].caps_k = 3u;
            mspec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT;
            mspec.words[w].value = module_id;
            ++w;
            mspec.words[w].caps_k = 3u;
            mspec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT;
            mspec.words[w].value = 0u;
            ++w;
            mspec.nwords = w;
            mspec.len.name_len_is_set = 1u;
            mspec.len.name = (const uint8_t *)module_name;
            mspec.len.name_bytes = std::strlen(module_name);
            size_t mlen = 0;
            if (pymergetic::rxf::intrinsic::core::make_measure(mspec, mlen) != 0) {
                return 1;
            }
            std::vector<uint8_t> mbuf(mlen, 0);
            if (pymergetic::rxf::intrinsic::core::make_write(mspec, mbuf.data(), mbuf.size())
                != 0) {
                return 1;
            }
            if (pymergetic::rxf::intrinsic::band::write(band.data(), band.size(), frontier,
                                                        mbuf.data(), mlen, module_off)
                != 0) {
                return 1;
            }
            frontier = module_off + mlen;
        }

        /* THE LOWERING */
        pymergetic::rxf::intrinsic::flow::lowered_t made;
        if (pymergetic::rxf::intrinsic::flow::lower(band.data(), band.size(), frontier, module_id,
                                                    text.data(), text.size(), made)
            != 0) {
            std::fprintf(stderr, "rxf rx compile: the door refuses\n");
            return 1;
        }
        if (made.refuse != 0u) {
            std::fprintf(stderr, "rxf rx compile: refused: %s\n", rxf_refuse_name(made.refuse));
            return 1;
        }
        frontier = made.frontier;

        /* freeze: the pairs follow the objects */
        if (pymergetic::rxf::intrinsic::bootstrap::setup(band.data(), band.size(), frontier,
                                                         0x40000000u)
            != 0
            || pymergetic::rxf::intrinsic::band::save(band.data(), band.size(), frontier) != 0) {
            std::fprintf(stderr, "rxf rx compile: the save refuses\n");
            return 1;
        }
        if (out_path != nullptr) {
            if (!rxf_write_file(out_path, band.data(), frontier)) {
                return 1;
            }
            std::fprintf(stderr, "rxf rx compile: %zu objects, %zu bytes -> %s\n",
                         (size_t)made.nobjects, frontier, out_path);
        } else {
            std::fwrite(band.data(), 1, frontier, stdout);
        }
        return 0;
    }

    /* ---- print ---- */
    if (verb == "print") {
        if (argc < 3) {
            std::fprintf(stderr, "usage: rxf rx print <band> <module>\n");
            return 2;
        }
        std::vector<uint8_t> band;
        if (rxf_read_file(argv[1], &band) != 0) {
            return 1;
        }
        size_t module_off = 0;
        if (pymergetic::rxf::intrinsic::core::find(band.data(), band.size(),
                                                   (const uint8_t *)argv[2],
                                                   std::strlen(argv[2]), module_off)
            != 0) {
            std::fprintf(stderr, "rxf rx print: the module does not resolve\n");
            return 1;
        }
        uint64_t module_id = 0;
        if (pymergetic::rxf::intrinsic::core::word_get(
                band.data() + module_off, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME,
                module_id)
            != 0) {
            std::fprintf(stderr, "rxf rx print: the module does not read\n");
            return 1;
        }
        std::vector<uint8_t> out(65536, 0);
        pymergetic::rxf::intrinsic::flow::printed_t printed;
        if (pymergetic::rxf::intrinsic::flow::print(band.data(), band.size(), module_id,
                                                    out.data(), out.size(), printed)
            != 0) {
            std::fprintf(stderr, "rxf rx print: the door refuses\n");
            return 1;
        }
        if (printed.refuse != 0u) {
            std::fprintf(stderr, "rxf rx print: refused (word %llu)\n",
                         (unsigned long long)printed.refuse);
            return 1;
        }
        std::fwrite(out.data(), 1, printed.text_len, stdout);
        return 0;
    }

    /* ---- run ---- */
    if (verb == "run") {
        if (argc < 4) {
            std::fprintf(stderr,
                         "usage: rxf rx run <band> <module> <def> [name=value ...]"
                         " [--steps N]\n");
            return 2;
        }
        std::vector<uint8_t> band;
        if (rxf_read_file(argv[1], &band) != 0) {
            return 1;
        }
        const size_t steps_max = 100000u;
        struct bind {
            std::string name;
            uint64_t value;
        };
        std::vector<bind> binds;
        for (int i = 4; i < argc; ++i) {
            const char *eq = std::strchr(argv[i], '=');
            if (eq == nullptr) {
                std::fprintf(stderr, "rxf rx run: params bind by name=value (got %s)\n", argv[i]);
                return 2;
            }
            binds.push_back({std::string(argv[i], (size_t)(eq - argv[i])),
                             (uint64_t)std::strtoull(eq + 1, nullptr, 0)});
        }

        size_t module_off = 0;
        if (pymergetic::rxf::intrinsic::core::find(band.data(), band.size(),
                                                   (const uint8_t *)argv[2],
                                                   std::strlen(argv[2]), module_off)
            != 0) {
            std::fprintf(stderr, "rxf rx run: the module does not resolve\n");
            return 1;
        }
        size_t face_off = 0;
        if (!find_child(band.data(), band.size(), module_off, argv[3], &face_off)) {
            std::fprintf(stderr, "rxf rx run: the def %s does not hang under the module\n",
                         argv[3]);
            return 1;
        }
        uint64_t impl_id = 0;
        if (pymergetic::rxf::intrinsic::core::word_get(
                band.data() + face_off, 4u,
                PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, impl_id)
            != 0) {
            std::fprintf(stderr, "rxf rx run: the def carries no current Impl\n");
            return 1;
        }
        size_t impl_off = 0;
        if (pymergetic::rxf::intrinsic::index::lookup(band.data(), band.size(), impl_id, impl_off)
            != 0) {
            std::fprintf(stderr, "rxf rx run: the Impl does not resolve\n");
            return 1;
        }

        /* bind the named params: the frame objects under the Impl */
        for (const bind &b : binds) {
            pymergetic::rxf::intrinsic::core::layout_t ilay;
            if (pymergetic::rxf::intrinsic::core::layout_read(band.data() + impl_off, ilay) != 0) {
                return 1;
            }
            uint64_t cur = 0;
            uint64_t count = 0;
            if (pymergetic::rxf::intrinsic::core::word_get(
                    band.data() + impl_off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, cur)
                    != 0
                || pymergetic::rxf::intrinsic::core::word_get(
                       band.data() + impl_off, 3u,
                       PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, count)
                       != 0) {
                std::fprintf(stderr, "rxf rx run: the Impl's bag does not read\n");
                return 1;
            }
            bool bound = false;
            for (uint64_t i = 0; i < count; ++i) {
                size_t coff = 0;
                if (pymergetic::rxf::intrinsic::index::lookup(band.data(), band.size(), cur, coff)
                    != 0) {
                    return 1;
                }
                pymergetic::rxf::intrinsic::core::layout_t clay;
                if (pymergetic::rxf::intrinsic::core::layout_read(band.data() + coff, clay) != 0) {
                    return 1;
                }
                if (clay.name_bytes == b.name.size()
                    && std::memcmp(band.data() + coff + clay.name_off, b.name.data(),
                                   b.name.size())
                           == 0) {
                        if (pymergetic_rxf_intrinsic_flow_value_word_write(
                            band.data(), band.size(), cur, b.value)
                        != 0) {
                        std::fprintf(stderr, "rxf rx run: the param %s does not bind\n",
                                     b.name.c_str());
                        return 1;
                    }
                    bound = true;
                    break;
                }
                if (pymergetic::rxf::intrinsic::core::word_get(
                        band.data() + coff, 3u,
                        PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, cur)
                    != 0) {
                    break;
                }
            }
            if (!bound) {
                std::fprintf(stderr, "rxf rx run: the param %s does not hang under the def\n",
                             b.name.c_str());
                return 1;
            }
        }

        /* THE RUN: pure composition, the operator doors through the
         * alias table, arch 40 (x86_64) */
        pymergetic::rxf::intrinsic::flow::ran_t ran;
        if (pymergetic::rxf::intrinsic::flow::run_of(band.data(), band.size(), impl_id, nullptr,
                                                     nullptr, steps_max, 40u, ran)
            != 0) {
            std::fprintf(stderr, "rxf rx run: the run refuses\n");
            return 1;
        }
        if (ran.ended == 0) {
            std::fprintf(stderr, "rxf rx run: the cap hit (%zu steps)\n", ran.steps_run);
            return 1;
        }
        std::printf("%llu\n", (unsigned long long)ran.last_word);
        return 0;
    }

    std::fprintf(stderr, "usage: rxf rx <compile|print|run> ...\n");
    return 2;
}
