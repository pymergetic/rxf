/* rxf image — the ship format as commands.
 *
 *   rxf image pack <band> [--arch x86_64|aarch64] [--seat seat.c] [-o img]
 *   rxf image unpack <img>
 *
 * pack: pack_seated cross-emits the seat for the TARGET arch and
 * lays [seat][band]. The seat text comes from --seat (pack never
 * reads the filesystem); the default points at the package's
 * own seat unit.
 */

#include "pymergetic/rxf/intrinsic/bootstrap/__init__.h" /* unpacked_t */
#include "pymergetic/rxf/intrinsic/bootstrap/pack.h"
#include "pymergetic/rxf/intrinsic/bootstrap/unpack.h"
#include "pymergetic/rxf/intrinsic/compiler/emit.h"

#include "cli_util.hpp"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

int cmd_image(int argc, char **argv) {
    const std::string verb(argv[0]);

    if (verb == "pack") {
        if (argc < 2) {
            std::fprintf(stderr,
                         "usage: rxf image pack <band> [--arch A] [--seat seat.c] [-o img]\n");
            return 2;
        }
        /* ROUND S6 — THE EMIT READS THE NAME: pack_seated takes the
         * arch ID (a band word) and resolves it to the arch
         * object's NAME on the band it ships; the seed's 40/41
         * are the words the CLI hands (the name decides). */
        uint64_t arch = 40u; /* the seed's x86_64 word */
        const char *seat_path = nullptr;
        const char *out_path = nullptr;
        for (int i = 2; i < argc; ++i) {
            if (std::strcmp(argv[i], "--arch") == 0 && i + 1 < argc) {
                const std::string a(argv[++i]);
                if (a == "x86_64") {
                    arch = 40u; /* the seed's x86_64 word */
                } else if (a == "aarch64") {
                    arch = 41u; /* the seed's aarch64 word */
                } else {
                    std::fprintf(stderr, "rxf image pack: unknown arch (x86_64|aarch64)\n");
                    return 2;
                }
            } else if (std::strcmp(argv[i], "--seat") == 0 && i + 1 < argc) {
                seat_path = argv[++i];
            } else if (std::strcmp(argv[i], "-o") == 0 && i + 1 < argc) {
                out_path = argv[++i];
            }
        }
        std::vector<uint8_t> band;
        if (rxf_read_file(argv[1], &band) != 0) {
            return 1;
        }
        std::vector<uint8_t> seat;
        if (seat_path != nullptr) {
            if (rxf_read_file(seat_path, &seat) != 0) {
                return 1;
            }
        } else {
            std::fprintf(stderr,
                         "rxf image pack: --seat is required (pack never reads the filesystem;"
                         " the package ships src/pymergetic/rxf/intrinsic/bootstrap/seat.c)\n");
            return 2;
        }
        std::vector<uint8_t> image(16u * 1024u + band.size(), 0);
        size_t band_off = 0;
        if (pymergetic::rxf::intrinsic::bootstrap::pack_seated(
                image.data(), image.size(), band.data(), band.size(), seat.data(), seat.size(),
                arch, band_off)
            != 0) {
            std::fprintf(stderr, "rxf image pack: the pack refuses (text, arch, or room)\n");
            return 1;
        }
        if (out_path != nullptr) {
            if (!rxf_write_file(out_path, image.data(), band_off + band.size())) {
                return 1;
            }
            std::fprintf(stderr, "rxf image pack: seat %zu + band %zu -> %s\n", band_off,
                         band.size(), out_path);
        } else {
            std::fwrite(image.data(), 1, band_off + band.size(), stdout);
        }
        return 0;
    }

    if (verb == "unpack") {
        if (argc < 2) {
            std::fprintf(stderr, "usage: rxf image unpack <img>\n");
            return 2;
        }
        std::vector<uint8_t> image;
        if (rxf_read_file(argv[1], &image) != 0) {
            return 1;
        }
        pymergetic::rxf::intrinsic::bootstrap::unpacked_t out;
        if (pymergetic::rxf::intrinsic::bootstrap::unpack(image.data(), image.size(), out) != 0) {
            std::fprintf(stderr, "rxf image unpack: the image holds no band\n");
            return 1;
        }
        std::printf("band offset  %zu\n", out.band_off);
        std::printf("world.offset %llu\n", (unsigned long long)out.opened.world_offset);
        std::printf("world.size   %llu\n", (unsigned long long)out.opened.world_size);
        std::printf("world.mint   %llu\n", (unsigned long long)out.opened.world_mint);
        return 0;
    }

    std::fprintf(stderr, "usage: rxf image <pack|unpack> ...\n");
    return 2;
}
