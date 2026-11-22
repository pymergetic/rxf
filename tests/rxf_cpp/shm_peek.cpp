/* A C++ reader on a shared arena: it maps the file read-only, opens the band without copying it, and lists the
 * objects through the C++ views of the core, in the lines that `shm_tool peek` and the python reader print.
 *
 *   shm_peek PATH
 *
 * Built with the core and run by tests/test_rxf_shared.py. */

#include <cstdio>
#include <cstdlib>

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include "pymergetic/rxf/arena/__init__.hpp"

namespace arena = pymergetic::rxf::arena;
namespace object = pymergetic::rxf::object;

int main(int argc, char **argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: shm_peek PATH\n");
        return 2;
    }
    const int descriptor = open(argv[1], O_RDONLY);
    struct stat info {};
    if (descriptor < 0 || fstat(descriptor, &info) != 0) {
        std::perror("open");
        return 1;
    }
    const auto size = static_cast<size_t>(info.st_size);
    void *map = mmap(nullptr, size, PROT_READ, MAP_SHARED, descriptor, 0);
    if (map == MAP_FAILED) {
        std::perror("mmap");
        return 1;
    }
    const arena::band_t band{static_cast<uint8_t *>(map)};
    const int32_t status = band.open(size);
    if (status != pymergetic_rxf_object_status_ok) {
        std::fprintf(stderr, "open: status %d\n", static_cast<int>(status));
        return 1;
    }
    const uint64_t frontier = band.world(pymergetic_rxf_arena_world_frontier).value_or(0);
    std::printf("world %llu %llu %llu\n", static_cast<unsigned long long>(frontier),
                static_cast<unsigned long long>(band.world(pymergetic_rxf_arena_world_mint).value_or(0)),
                static_cast<unsigned long long>(band.world(pymergetic_rxf_arena_world_hole_count).value_or(0)));
    for (uint64_t at = 0; at < frontier;) {
        object::layout_t layout;
        if (band.layout_at(at, layout) != pymergetic_rxf_object_status_ok) {
            std::fprintf(stderr, "layout at %llu\n", static_cast<unsigned long long>(at));
            return 1;
        }
        const std::optional<uint64_t> id = band.at(at)->word(layout, pymergetic_rxf_object_word_identity_me);
        if (id) {
            std::printf("%llu %llu %llu %llu ", static_cast<unsigned long long>(*id),
                        static_cast<unsigned long long>(at), static_cast<unsigned long long>(layout.size),
                        static_cast<unsigned long long>(layout.type_width != 0 ? layout.type : 0));
            if (layout.has_name != 0) {
                std::fwrite(band.base + at + layout.name_at, 1, layout.name_len, stdout);
            }
            std::printf("\n");
        }
        at += layout.size;
    }
    return 0;
}
