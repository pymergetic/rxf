/* Make an object, implemented: carve, write, thread, hook. */

#include "make.h"
#include "root.h"
#include "words/identity/identity.h"
#include "words/ring/ring.h"

#define W(name) pymergetic_rxf_object_words_header_word_##name

static uint64_t bit(pymergetic_rxf_object_words_header_word_t role) {
    return (uint64_t)1 << (int)role;
}

/* all the roles of a group are set, or none of them */
static int whole(uint64_t mask, uint64_t group) {
    return (mask & group) == 0 || (mask & group) == group;
}

int32_t pymergetic_rxf_object_make(
    uint8_t *arena, const pymergetic_rxf_object_spec_t *spec, uint64_t *id) {
    const uint64_t identity = bit(W(identity_me)) | bit(W(identity_prev)) | bit(W(identity_next));
    const uint64_t ring = bit(W(ring_parent)) | bit(W(ring_prev)) | bit(W(ring_next));
    const uint64_t hold = bit(W(hold_head)) | bit(W(hold_count));

    /* an object that is not the root has an identity and a place in a ring */
    if ((spec->word_mask & identity) != identity || (spec->word_mask & ring) != ring
        || !whole(spec->word_mask, hold)) {
        return pymergetic_rxf_object_status_invalid;
    }

    pymergetic_rxf_object_root_world_t *world;
    int32_t status = pymergetic_rxf_object_root_world_at(arena, &world);
    if (status != pymergetic_rxf_object_status_ok) {
        return status;
    }

    /* the parent must be there and hold: refused before anything is written */
    uint64_t parent_at;
    pymergetic_rxf_object_head_t parent_head;
    status = pymergetic_rxf_object_words_identity_locate(
        arena, spec->word[W(ring_parent)], &parent_at, &parent_head);
    if (status != pymergetic_rxf_object_status_ok) {
        return status;
    }
    if (!pymergetic_rxf_object_head_word_at(&parent_head, W(hold_head))
        || !pymergetic_rxf_object_head_word_at(&parent_head, W(hold_count))) {
        return pymergetic_rxf_object_status_invalid;
    }

    /* the words the arena gives start empty */
    pymergetic_rxf_object_spec_t own = *spec;
    own.word[W(identity_me)] = 0;
    own.word[W(identity_prev)] = 0;
    own.word[W(identity_next)] = 0;
    own.word[W(ring_prev)] = 0;
    own.word[W(ring_next)] = 0;
    if (own.word_mask & hold) {
        own.word[W(hold_head)] = 0;
        own.word[W(hold_count)] = 0;
    }

    pymergetic_rxf_object_head_t head;
    status = pymergetic_rxf_object_spec_plan(&own, &head);
    if (status != pymergetic_rxf_object_status_ok) {
        return status;
    }
    if ((own.word_mask & bit(W(alloc_span))) && own.word[W(alloc_span)] == 0) {
        own.word[W(alloc_span)] = head.size;
    }
    if (head.size > world->limit - world->frontier) {
        return pymergetic_rxf_object_status_no_space;
    }

    uint64_t at = world->frontier;
    int64_t written = pymergetic_rxf_object_spec_write(arena + at, world->limit - at, &own, &head);
    if (written < 0) {
        return (int32_t)-written;
    }

    uint64_t fresh;
    status = pymergetic_rxf_object_words_identity_thread(arena, at, &fresh);
    if (status != pymergetic_rxf_object_status_ok) {
        return status;
    }
    world->frontier += head.size;

    /* the anchor of the band points at the object behind it: the first one placed */
    uint64_t root_at;
    pymergetic_rxf_object_head_t root_head;
    uint64_t anchor;
    if (pymergetic_rxf_object_words_identity_locate(arena, 0, &root_at, &root_head)
            == pymergetic_rxf_object_status_ok
        && pymergetic_rxf_object_word_get(arena + root_at, &root_head, W(alloc_next), &anchor) == 0
        && anchor == 0) {
        pymergetic_rxf_object_word_set(arena + root_at, &root_head, W(alloc_next), at);
    }

    status = pymergetic_rxf_object_words_ring_push(arena, spec->word[W(ring_parent)], fresh);
    if (status != pymergetic_rxf_object_status_ok) {
        return status;
    }
    *id = fresh;
    return pymergetic_rxf_object_status_ok;
}
