/* The root kind's doors, implemented: the band's own words and the tree's
 * ring. The object lies at the band's base; the world rides as its context,
 * read through the ONE doors (object/__init__.h) - no second layout. */

#include "root.h"

#include <string.h>

/* open: place the root at byte 0 of a fresh band - the superblock with its
 * magic, the loop-of-one chain, the world's six context words (base, limit,
 * frontier, mint, the wreck register) */
void pymergetic_rxf_object_root_open(
    uint8_t *arena, uint64_t bytes) {
    memset(arena, 0, bytes);
    pymergetic_rxf_object_t *root = (pymergetic_rxf_object_t *)arena;
    root->caps = pymergetic_rxf_object_root_caps;
    pymergetic_rxf_object_magic_at(root)->magic =
        PYMERGETIC_RXF_OBJECT_WORDS_HEADER_MAGIC_OBJECT;
    /* the context length word sits at ITS bit's place (bit 3, behind magic) */
    {
        const pymergetic_rxf_object_words_header_cap_word_t before_context =
            (pymergetic_rxf_object_words_header_context - 1)
            & ~pymergetic_rxf_object_words_header_caps;
        *(uint64_t *)((uint8_t *)root + 8
            + 8 * (uint64_t)__builtin_popcountll(
                root->caps & before_context)) = 6;
    }
    pymergetic_rxf_object_identity_at(root)->me = 0;   /* the root: id 0, the band's beginning */
    pymergetic_rxf_object_identity_at(root)->type = 0; /* the ROOT TYPE: the world, not a module */
    /* the band's anchor is born with the full alloc set (the doc's promise,
     * now kept): weight at max - PINNED, the beginning never moves; span -
     * the whole footprint, written below once the world is known; the two
     * anchors - nothing before, nothing behind */
    pymergetic_rxf_object_alloc_at(root)->weight = ~pymergetic_rxf_object_words_alloc_weight; /* PINNED: max */
    pymergetic_rxf_object_alloc_at(root)->prev = 0; /* nothing before the beginning */
    pymergetic_rxf_object_alloc_at(root)->next = 0; /* nothing behind it yet: the free band */
    pymergetic_rxf_object_root_world_t *world = pymergetic_rxf_object_root_world_at(arena);
    world->base = (uint64_t)(uintptr_t)arena;
    world->limit = bytes;
    world->frontier = pymergetic_rxf_object_whole_bytes(root->caps, 6, 0);
    /* the span says the whole footprint in WORDS: 14 caps words + 6 context */
    pymergetic_rxf_object_alloc_at(root)->span =
        (world->frontier + 7) / 8;
    world->mint = 1; /* the root is 0; the next is 1 */
}

uint64_t pymergetic_rxf_object_root_limit(uint8_t *arena) {
    return pymergetic_rxf_object_root_world_at(arena)->limit;
}

uint64_t pymergetic_rxf_object_root_frontier(uint8_t *arena) {
    return pymergetic_rxf_object_root_world_at(arena)->frontier;
}

void pymergetic_rxf_object_root_grow(uint8_t *arena, uint64_t bytes) {
    pymergetic_rxf_object_root_world_at(arena)->limit = bytes;
}

pymergetic_rxf_id_t pymergetic_rxf_object_root_first_child(uint8_t *arena) {
    return pymergetic_rxf_object_hold_at((pymergetic_rxf_object_t *)arena)->head;
}
