/* The root, implemented: place it, find the world. */

#include "root.h"
#include "spec.h"

#include <string.h>

/* the root has a fixed set of fields, so its size is known before an arena
 * is: it is read with this many bytes */
#define ROOT_AVAIL 256u

#define WORLD_WORDS (sizeof(pymergetic_rxf_object_root_world_t) / 8u)

int32_t pymergetic_rxf_object_root_make(
    uint8_t *arena, uint64_t capacity, uint64_t type) {
    pymergetic_rxf_object_spec_t spec;
    pymergetic_rxf_object_head_t head;
    pymergetic_rxf_object_root_world_t world;

    pymergetic_rxf_object_spec_init(&spec);
    spec.has_type = 1;
    spec.type = type;
    spec.has_context = 1;
    spec.context = (const uint64_t *)&world;
    spec.context_words = WORLD_WORDS;
    /* identity id 0, the circle of one: it is its own head and tail */
    pymergetic_rxf_object_spec_word(&spec, pymergetic_rxf_object_words_header_word_identity_me, 0);
    pymergetic_rxf_object_spec_word(&spec, pymergetic_rxf_object_words_header_word_identity_prev, 0);
    pymergetic_rxf_object_spec_word(&spec, pymergetic_rxf_object_words_header_word_identity_next, 0);
    pymergetic_rxf_object_spec_word(&spec, pymergetic_rxf_object_words_header_word_hold_head, 0);
    pymergetic_rxf_object_spec_word(&spec, pymergetic_rxf_object_words_header_word_hold_count, 0);
    /* the anchor of the band: pinned (the heaviest weight), nothing before it */
    pymergetic_rxf_object_spec_word(&spec, pymergetic_rxf_object_words_header_word_alloc_weight, UINT64_MAX);
    pymergetic_rxf_object_spec_word(&spec, pymergetic_rxf_object_words_header_word_alloc_span, 0);
    pymergetic_rxf_object_spec_word(&spec, pymergetic_rxf_object_words_header_word_alloc_prev, 0);
    pymergetic_rxf_object_spec_word(&spec, pymergetic_rxf_object_words_header_word_alloc_next, 0);
    pymergetic_rxf_object_spec_word(&spec, pymergetic_rxf_object_words_header_word_magic,
                                    PYMERGETIC_RXF_OBJECT_ROOT_MAGIC);

    memset(&world, 0, sizeof(world));
    int32_t status = pymergetic_rxf_object_spec_plan(&spec, &head);
    if (status != pymergetic_rxf_object_status_ok) {
        return status;
    }
    if (head.size > ROOT_AVAIL || capacity < head.size) {
        return pymergetic_rxf_object_status_no_space;
    }
    spec.word[pymergetic_rxf_object_words_header_word_alloc_span] = head.size;
    world.limit = capacity & ~(uint64_t)7;
    world.frontier = head.size;
    world.mint = 1; /* the root is 0, the next is 1 */

    memset(arena, 0, capacity);
    int64_t written = pymergetic_rxf_object_spec_write(arena, capacity, &spec, &head);
    return written < 0 ? (int32_t)-written : pymergetic_rxf_object_status_ok;
}

int32_t pymergetic_rxf_object_root_world_at(
    uint8_t *arena, pymergetic_rxf_object_root_world_t **world) {
    pymergetic_rxf_object_head_t head;
    int32_t status = pymergetic_rxf_object_head_read(arena, ROOT_AVAIL, &head);
    if (status != pymergetic_rxf_object_status_ok) {
        return status;
    }
    uint64_t magic = 0;
    if (!head.has_context || head.context_len != WORLD_WORDS
        || pymergetic_rxf_object_word_get(
               arena, &head, pymergetic_rxf_object_words_header_word_magic, &magic) != 0
        || magic != PYMERGETIC_RXF_OBJECT_ROOT_MAGIC) {
        return pymergetic_rxf_object_status_missing; /* not a root */
    }
    *world = (pymergetic_rxf_object_root_world_t *)(arena + head.context_at);
    return pymergetic_rxf_object_status_ok;
}

int32_t pymergetic_rxf_object_root_mint_set(uint8_t *arena, uint64_t mint) {
    pymergetic_rxf_object_root_world_t *world;
    int32_t status = pymergetic_rxf_object_root_world_at(arena, &world);
    if (status != pymergetic_rxf_object_status_ok) {
        return status;
    }
    if (mint < world->mint) {
        return pymergetic_rxf_object_status_invalid; /* ids are never given back */
    }
    world->mint = mint;
    return pymergetic_rxf_object_status_ok;
}
