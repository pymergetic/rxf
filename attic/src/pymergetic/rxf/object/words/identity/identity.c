/* The identity words, implemented: find an id, thread an object, unlink it. */

#include "identity.h"
#include "../../root.h"

#define ROLE_ME pymergetic_rxf_object_words_header_word_identity_me
#define ROLE_PREV pymergetic_rxf_object_words_header_word_identity_prev
#define ROLE_NEXT pymergetic_rxf_object_words_header_word_identity_next

int32_t pymergetic_rxf_object_words_identity_locate(
    uint8_t *arena, uint64_t id, uint64_t *at, pymergetic_rxf_object_head_t *head) {
    pymergetic_rxf_object_root_world_t *world;
    int32_t status = pymergetic_rxf_object_root_world_at(arena, &world);
    if (status != pymergetic_rxf_object_status_ok) {
        return status;
    }
    uint64_t pos = 0;
    while (pos < world->frontier) {
        status = pymergetic_rxf_object_head_read(arena + pos, world->limit - pos, head);
        if (status != pymergetic_rxf_object_status_ok) {
            return status;
        }
        uint64_t me;
        if (pymergetic_rxf_object_word_get(arena + pos, head, ROLE_ME, &me) == 0 && me == id) {
            *at = pos;
            return pymergetic_rxf_object_status_ok;
        }
        pos += head->size;
    }
    return pymergetic_rxf_object_status_missing;
}

int32_t pymergetic_rxf_object_words_identity_place(
    uint8_t *arena, uint64_t id, uint64_t *at) {
    pymergetic_rxf_object_head_t head;
    return pymergetic_rxf_object_words_identity_locate(arena, id, at, &head);
}

/* the three identity words of the object with an id */
static int32_t words_of(uint8_t *arena, uint64_t id, uint64_t *me_prev_next) {
    uint64_t at;
    pymergetic_rxf_object_head_t head;
    int32_t status = pymergetic_rxf_object_words_identity_locate(arena, id, &at, &head);
    if (status != pymergetic_rxf_object_status_ok) {
        return status;
    }
    pymergetic_rxf_object_word_get(arena + at, &head, ROLE_ME, &me_prev_next[0]);
    pymergetic_rxf_object_word_get(arena + at, &head, ROLE_PREV, &me_prev_next[1]);
    return pymergetic_rxf_object_word_get(arena + at, &head, ROLE_NEXT, &me_prev_next[2]);
}

/* set prev or next of the object with an id */
static int32_t set_link(uint8_t *arena, uint64_t id,
                        pymergetic_rxf_object_words_header_word_t role, uint64_t value) {
    uint64_t at;
    pymergetic_rxf_object_head_t head;
    int32_t status = pymergetic_rxf_object_words_identity_locate(arena, id, &at, &head);
    if (status != pymergetic_rxf_object_status_ok) {
        return status;
    }
    return pymergetic_rxf_object_word_set(arena + at, &head, role, value);
}

int32_t pymergetic_rxf_object_words_identity_thread(
    uint8_t *arena, uint64_t at, uint64_t *id) {
    pymergetic_rxf_object_root_world_t *world;
    int32_t status = pymergetic_rxf_object_root_world_at(arena, &world);
    if (status != pymergetic_rxf_object_status_ok) {
        return status;
    }
    pymergetic_rxf_object_head_t head;
    status = pymergetic_rxf_object_head_read(arena + at, world->limit - at, &head);
    if (status != pymergetic_rxf_object_status_ok) {
        return status;
    }
    uint64_t fresh = world->mint++;

    /* the root's own words: its next is the oldest, its prev the newest */
    uint64_t root[3] = {0, 0, 0};
    status = words_of(arena, 0, root);
    if (status != pymergetic_rxf_object_status_ok) {
        world->mint--;
        return status;
    }
    uint64_t old_tail = root[1];
    pymergetic_rxf_object_word_set(arena + at, &head, ROLE_ME, fresh);
    pymergetic_rxf_object_word_set(arena + at, &head, ROLE_NEXT, 0); /* closes at the root */
    if (old_tail == 0) {
        pymergetic_rxf_object_word_set(arena + at, &head, ROLE_PREV, 0);
        set_link(arena, 0, ROLE_NEXT, fresh); /* the first one: the root's oldest */
    } else {
        pymergetic_rxf_object_word_set(arena + at, &head, ROLE_PREV, old_tail);
        set_link(arena, old_tail, ROLE_NEXT, fresh);
    }
    set_link(arena, 0, ROLE_PREV, fresh); /* the newest */
    *id = fresh;
    return pymergetic_rxf_object_status_ok;
}

int32_t pymergetic_rxf_object_words_identity_next(
    uint8_t *arena, uint64_t id, uint64_t *next) {
    uint64_t words[3] = {0, 0, 0};
    int32_t status = words_of(arena, id, words);
    if (status == pymergetic_rxf_object_status_ok) {
        *next = words[2];
    }
    return status;
}

int32_t pymergetic_rxf_object_words_identity_unlink(uint8_t *arena, uint64_t id) {
    uint64_t at;
    pymergetic_rxf_object_head_t head;
    if (id == 0) {
        return pymergetic_rxf_object_status_invalid; /* the root is never released */
    }
    int32_t status = pymergetic_rxf_object_words_identity_locate(arena, id, &at, &head);
    if (status != pymergetic_rxf_object_status_ok) {
        return status;
    }
    uint64_t prev = 0;
    uint64_t next = 0;
    if (pymergetic_rxf_object_word_get(arena + at, &head, ROLE_PREV, &prev) != 0
        || pymergetic_rxf_object_word_get(arena + at, &head, ROLE_NEXT, &next) != 0) {
        return pymergetic_rxf_object_status_invalid; /* no identity words: not in the circle */
    }

    /* the circle closes over the gap: the neighbours point at each other */
    set_link(arena, prev, ROLE_NEXT, next);
    set_link(arena, next, ROLE_PREV, prev);

    pymergetic_rxf_object_word_set(arena + at, &head, ROLE_ME,
                                   PYMERGETIC_RXF_OBJECT_WORDS_IDENTITY_WRECK);
    pymergetic_rxf_object_word_set(arena + at, &head, ROLE_PREV,
                                   PYMERGETIC_RXF_OBJECT_WORDS_IDENTITY_WRECK);
    pymergetic_rxf_object_word_set(arena + at, &head, ROLE_NEXT,
                                   PYMERGETIC_RXF_OBJECT_WORDS_IDENTITY_WRECK);
    return pymergetic_rxf_object_status_ok;
}
