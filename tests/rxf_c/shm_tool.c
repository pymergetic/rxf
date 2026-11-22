/* A second process on a shared arena: it maps the file where it is, opens the band without copying it, and
 * either lists the objects (peek) or makes one (make). The file is the one that python made.
 *
 *   shm_tool peek PATH               world line, then one line per object: id at size type name
 *   shm_tool find PATH HOLDER NAME   the id of the child of HOLDER with NAME, or "none"
 *   shm_tool make PATH PARENT TYPE NAME
 *                                    one object under PARENT, an instance of TYPE: its id
 *
 * Built with the core and run by tests/test_rxf_shared.py. */

#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include "pymergetic/rxf/arena/__init__.h"

enum { ROLE_ME = pymergetic_rxf_object_word_identity_me };

static int fail(const char *what, int32_t status) {
    fprintf(stderr, "%s: status %d\n", what, (int)status);
    return 1;
}

static int peek(uint8_t *band) {
    uint64_t frontier = 0;
    uint64_t mint = 0;
    uint64_t holes = 0;
    pymergetic_rxf_arena_world_get(band, pymergetic_rxf_arena_world_frontier, &frontier);
    pymergetic_rxf_arena_world_get(band, pymergetic_rxf_arena_world_mint, &mint);
    pymergetic_rxf_arena_world_get(band, pymergetic_rxf_arena_world_hole_count, &holes);
    printf("world %llu %llu %llu\n", (unsigned long long)frontier, (unsigned long long)mint,
           (unsigned long long)holes);
    for (uint64_t at = 0; at < frontier;) {
        pymergetic_rxf_object_layout_t layout;
        int32_t status = pymergetic_rxf_arena_layout_at(band, at, &layout);
        if (status != pymergetic_rxf_object_status_ok) {
            return fail("layout", status);
        }
        const uint64_t offset = pymergetic_rxf_object_word_offset(&layout, ROLE_ME);
        if (offset != 0) {
            printf("%llu %llu %llu %llu ", (unsigned long long)pymergetic_rxf_object_load(band + at + offset, 8),
                   (unsigned long long)at, (unsigned long long)layout.size,
                   (unsigned long long)(layout.type_width ? layout.type : 0));
            if (layout.has_name) {
                fwrite(band + at + layout.name_at, 1, layout.name_len, stdout);
            }
            printf("\n");
        }
        at += layout.size;
    }
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: shm_tool peek|find|make PATH ...\n");
        return 2;
    }
    const int writes = strcmp(argv[1], "make") == 0;
    const int descriptor = open(argv[2], writes ? O_RDWR : O_RDONLY);
    struct stat info;
    if (descriptor < 0 || fstat(descriptor, &info) != 0) {
        perror("open");
        return 1;
    }
    const size_t size = (size_t)info.st_size;
    void *map = mmap(NULL, size, writes ? PROT_READ | PROT_WRITE : PROT_READ, MAP_SHARED, descriptor, 0);
    if (map == MAP_FAILED) {
        perror("mmap");
        return 1;
    }
    uint8_t *band = (uint8_t *)map;
    int32_t status = pymergetic_rxf_arena_open(band, size);
    if (status != pymergetic_rxf_object_status_ok) {
        return fail("open", status);
    }

    if (strcmp(argv[1], "peek") == 0) {
        return peek(band);
    }
    if (strcmp(argv[1], "find") == 0 && argc == 5) {
        uint64_t id;
        status = pymergetic_rxf_arena_find(
            band, strtoull(argv[3], NULL, 10), (const uint8_t *)argv[4], strlen(argv[4]), &id);
        if (status == pymergetic_rxf_object_status_missing) {
            printf("none\n");
            return 0;
        }
        if (status != pymergetic_rxf_object_status_ok) {
            return fail("find", status);
        }
        printf("%llu\n", (unsigned long long)id);
        return 0;
    }
    if (strcmp(argv[1], "make") == 0 && argc == 6) {
        pymergetic_rxf_arena_spec_t spec;
        pymergetic_rxf_arena_spec_init(&spec);
        for (unsigned role = pymergetic_rxf_object_word_ring_parent;
             role <= pymergetic_rxf_object_word_identity_next; role++) {
            pymergetic_rxf_object_form_word(&spec.form, role);
        }
        if (strlen(argv[5]) > 255) {
            fprintf(stderr, "a name has at most 255 bytes\n");
            return 2;
        }
        pymergetic_rxf_object_form_type(&spec.form, strtoull(argv[4], NULL, 10));
        pymergetic_rxf_object_form_name(&spec.form, (uint8_t)strlen(argv[5]));
        spec.name = (const uint8_t *)argv[5];
        spec.word[pymergetic_rxf_object_word_ring_parent] = strtoull(argv[3], NULL, 10);
        uint64_t id;
        status = pymergetic_rxf_arena_make(band, &spec, &id);
        if (status != pymergetic_rxf_object_status_ok) {
            return fail("make", status);
        }
        printf("%llu\n", (unsigned long long)id);
        return 0;
    }
    fprintf(stderr, "usage: shm_tool peek|find|make PATH ...\n");
    return 2;
}
