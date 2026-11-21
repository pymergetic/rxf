/* The ring, implemented: push, unhook, next, find. */

#include "ring.h"
#include "../identity/identity.h"

#include <string.h>

#define W(name) pymergetic_rxf_object_words_header_word_##name

/* an object of the band: where it stands and its head */
typedef struct {
    uint64_t at;
    pymergetic_rxf_object_head_t head;
} located_t;

static int32_t locate(uint8_t *arena, uint64_t id, located_t *where) {
    return pymergetic_rxf_object_words_identity_locate(arena, id, &where->at, &where->head);
}

static int32_t get(uint8_t *arena, const located_t *where,
                   pymergetic_rxf_object_words_header_word_t role, uint64_t *value) {
    return pymergetic_rxf_object_word_get(arena + where->at, &where->head, role, value);
}

static int32_t set(uint8_t *arena, const located_t *where,
                   pymergetic_rxf_object_words_header_word_t role, uint64_t value) {
    return pymergetic_rxf_object_word_set(arena + where->at, &where->head, role, value);
}

/* the ring words of an object: all three, or the object is no ring member */
static int32_t has_ring(const located_t *where) {
    return pymergetic_rxf_object_head_word_at(&where->head, W(ring_parent)) != 0
        && pymergetic_rxf_object_head_word_at(&where->head, W(ring_prev)) != 0
        && pymergetic_rxf_object_head_word_at(&where->head, W(ring_next)) != 0;
}

/* the hold words of an object: both, or the object holds nothing */
static int32_t has_hold(const located_t *where) {
    return pymergetic_rxf_object_head_word_at(&where->head, W(hold_head)) != 0
        && pymergetic_rxf_object_head_word_at(&where->head, W(hold_count)) != 0;
}

int32_t pymergetic_rxf_object_words_ring_push(
    uint8_t *arena, uint64_t holder, uint64_t child) {
    located_t parent, member;
    int32_t status = locate(arena, holder, &parent);
    if (status == pymergetic_rxf_object_status_ok) {
        status = locate(arena, child, &member);
    }
    if (status != pymergetic_rxf_object_status_ok) {
        return status;
    }
    if (!has_hold(&parent) || !has_ring(&member)) {
        return pymergetic_rxf_object_status_invalid;
    }

    uint64_t head = 0;
    uint64_t count = 0;
    get(arena, &parent, W(hold_head), &head);
    get(arena, &parent, W(hold_count), &count);
    set(arena, &member, W(ring_parent), holder);
    if (head == 0) {
        /* the ring of one: the child closes the circle on itself */
        set(arena, &member, W(ring_prev), child);
        set(arena, &member, W(ring_next), child);
        set(arena, &parent, W(hold_head), child);
    } else {
        located_t first, last;
        uint64_t last_id = 0;
        status = locate(arena, head, &first);
        if (status != pymergetic_rxf_object_status_ok) {
            return status;
        }
        get(arena, &first, W(ring_prev), &last_id);
        status = locate(arena, last_id, &last);
        if (status != pymergetic_rxf_object_status_ok) {
            return status;
        }
        set(arena, &member, W(ring_prev), last_id);
        set(arena, &member, W(ring_next), head);
        set(arena, &last, W(ring_next), child);
        set(arena, &first, W(ring_prev), child);
    }
    set(arena, &parent, W(hold_count), count + 1);
    return pymergetic_rxf_object_status_ok;
}

int32_t pymergetic_rxf_object_words_ring_unhook(uint8_t *arena, uint64_t child) {
    located_t member;
    int32_t status = locate(arena, child, &member);
    if (status != pymergetic_rxf_object_status_ok) {
        return status;
    }
    if (!has_ring(&member)) {
        return pymergetic_rxf_object_status_invalid;
    }
    uint64_t parent_id = 0;
    uint64_t prev = 0;
    uint64_t next = 0;
    get(arena, &member, W(ring_parent), &parent_id);
    get(arena, &member, W(ring_prev), &prev);
    get(arena, &member, W(ring_next), &next);
    if (prev == 0) {
        return pymergetic_rxf_object_status_invalid; /* hooked children have a sibling: itself at least */
    }

    located_t parent;
    status = locate(arena, parent_id, &parent);
    if (status != pymergetic_rxf_object_status_ok) {
        return status;
    }
    uint64_t head = 0;
    uint64_t count = 0;
    get(arena, &parent, W(hold_head), &head);
    get(arena, &parent, W(hold_count), &count);

    if (prev == child && next == child) {
        set(arena, &parent, W(hold_head), 0); /* the ring of one unhooks into nothing */
    } else {
        located_t before, after;
        status = locate(arena, prev, &before);
        if (status == pymergetic_rxf_object_status_ok) {
            status = locate(arena, next, &after);
        }
        if (status != pymergetic_rxf_object_status_ok) {
            return status;
        }
        set(arena, &before, W(ring_next), next);
        set(arena, &after, W(ring_prev), prev);
        if (head == child) {
            set(arena, &parent, W(hold_head), next); /* the first one hands its place on */
        }
    }
    set(arena, &parent, W(hold_count), count ? count - 1 : 0);
    set(arena, &member, W(ring_parent), 0);
    set(arena, &member, W(ring_prev), 0);
    set(arena, &member, W(ring_next), 0);
    return pymergetic_rxf_object_status_ok;
}

int32_t pymergetic_rxf_object_words_ring_next(
    uint8_t *arena, uint64_t member, uint64_t *next) {
    located_t where;
    int32_t status = locate(arena, member, &where);
    if (status != pymergetic_rxf_object_status_ok) {
        return status;
    }
    return get(arena, &where, W(ring_next), next);
}

int32_t pymergetic_rxf_object_words_ring_find(
    uint8_t *arena, uint64_t holder, const uint8_t *name, uint64_t name_len,
    uint64_t *member) {
    located_t parent;
    int32_t status = locate(arena, holder, &parent);
    if (status != pymergetic_rxf_object_status_ok) {
        return status;
    }
    uint64_t first;
    status = get(arena, &parent, W(hold_head), &first);
    if (status != pymergetic_rxf_object_status_ok) {
        return status;
    }
    uint64_t id = first;
    while (id != 0) {
        located_t child;
        status = locate(arena, id, &child);
        if (status != pymergetic_rxf_object_status_ok) {
            return status;
        }
        if (child.head.has_name && child.head.name_len == name_len
            && memcmp(arena + child.at + child.head.name_at, name, name_len) == 0) {
            *member = id;
            return pymergetic_rxf_object_status_ok;
        }
        uint64_t next;
        if (get(arena, &child, W(ring_next), &next) != pymergetic_rxf_object_status_ok) {
            break;
        }
        if (next == first) {
            break; /* the round is over */
        }
        id = next;
    }
    return pymergetic_rxf_object_status_missing;
}
