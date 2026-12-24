/* rxf band — the band doors as commands.
 *
 *   rxf band genesis [-o out.band]     build + save the genesis band
 *   rxf band info <band> [--find p]    open + world words + census
 *
 * genesis without -o writes the bytes to stdout (for pipes).
 */

#include "pymergetic/rxf/intrinsic/band/__init__.h" /* opened_t, step_t */
#include "pymergetic/rxf/intrinsic/band/open.h"
#include "pymergetic/rxf/intrinsic/band/walk.h"
#include "pymergetic/rxf/intrinsic/core/find.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h" /* layout_read */

#include "cli_util.hpp"
#include "genesis.hpp"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

int cmd_band(int argc, char **argv) {
    const std::string verb(argv[0]);
    if (verb == "genesis") {
        const char *out_path = nullptr;
        for (int i = 1; i < argc; ++i) {
            if (std::strcmp(argv[i], "-o") == 0 && i + 1 < argc) {
                out_path = argv[++i];
            }
        }
        std::vector<uint8_t> band(32768, 0);
        const size_t frontier = rxf_genesis::build(band.data(), band.size());
        if (frontier == 0u) {
            std::fprintf(stderr, "rxf band genesis: the band does not lay\n");
            return 1;
        }
        if (out_path != nullptr) {
            if (!rxf_write_file(out_path, band.data(), frontier)) {
                return 1;
            }
            std::fprintf(stderr, "rxf band genesis: %zu bytes -> %s\n", frontier, out_path);
        } else {
            std::fwrite(band.data(), 1, frontier, stdout);
        }
        return 0;
    }

    if (verb == "info") {
        if (argc < 2) {
            std::fprintf(stderr, "usage: rxf band info <band> [--find path]\n");
            return 2;
        }
        std::vector<uint8_t> band;
        if (rxf_read_file(argv[1], &band) != 0) {
            return 1;
        }
        pymergetic::rxf::intrinsic::band::opened_t opened;
        if (pymergetic::rxf::intrinsic::band::open(band.data(), band.size(), opened) != 0) {
            std::fprintf(stderr, "rxf band info: not a band (the stamp refuses)\n");
            return 1;
        }
        std::printf("band:        %s (%zu bytes)\n", argv[1], band.size());
        std::printf("world.offset %llu\n", (unsigned long long)opened.world_offset);
        std::printf("world.size   %llu\n", (unsigned long long)opened.world_size);
        std::printf("world.mint   %llu\n", (unsigned long long)opened.world_mint);
        std::printf("world.end    %llu\n", (unsigned long long)opened.world_end);
        std::printf("border.weight %llu\n", (unsigned long long)opened.border_weight);

        /* the census: walk the objects */
        {
            pymergetic::rxf::intrinsic::band::walk_t cursor{0, opened.world_size};
            pymergetic::rxf::intrinsic::band::step_t step;
            size_t objects = 0;
            while (pymergetic::rxf::intrinsic::band::walk(band.data(), band.size(), cursor,
                                                           step)
                   == 1) {
                ++objects;
            }
            std::printf("objects      %zu\n", objects);
        }

        for (int i = 2; i < argc; ++i) {
            if (std::strcmp(argv[i], "--find") == 0 && i + 1 < argc) {
                const char *path = argv[++i];
                size_t off = 0;
                if (pymergetic::rxf::intrinsic::core::find(band.data(), band.size(),
                                                            (const uint8_t *)path,
                                                            std::strlen(path), off)
                    != 0) {
                    std::printf("find %s: not found\n", path);
                    return 1;
                }
                pymergetic::rxf::intrinsic::core::layout_t lay;
                if (pymergetic::rxf::intrinsic::core::layout_read(band.data() + off, lay) != 0) {
                    std::printf("find %s: offset %zu (the header does not read)\n", path, off);
                    return 0;
                }
                std::printf("find %s: offset %zu, %zu bytes\n", path, off, lay.total_len);
                if (lay.name_bytes > 0) {
                    std::string name((const char *)band.data() + off + lay.name_off,
                                    lay.name_bytes);
                    std::printf("  name: %s\n", name.c_str());
                }
            }
        }
        return 0;
    }

    std::fprintf(stderr, "usage: rxf band <genesis|info> ...\n");
    return 2;
}
