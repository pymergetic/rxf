/* The ring doors, implemented: push, unhook, find.
 *
 * THE ARENA is the first argument, the way every door takes its subject first.
 * The ring words (parent, prev, next) hold IDS - logical names - and every
 * place resolves through the identity scan: the ring is the graph's truth, the
 * band is where it lives.
 *
 * THE RULES (words/ring/ring.h): the head child's prev is the last child; next
 * from the last returns to the head. Push: last.next = new, new.prev = last,
 * new.next = head, head.prev = new, count += 1. Unhook: prev.next = next,
 * next.prev = prev, count -= 1; when the child was the head, the parent's head
 * becomes its next (0 when the ring ends). */

#include "ring.h"
#include "../hold/hold.h"
#include "../identity/identity.h"
#include "../../__init__.h"

/* the ring words of an object at a place: the ONE door every reader shares */
static pymergetic_rxf_object_words_ring_t *ring_at(uint8_t *arena, uint64_t at) {
    pymergetic_rxf_object_t *header = (pymergetic_rxf_object_t *)(arena + at);
    return pymergetic_rxf_object_ring_at(header);
}

/* the hold words of a holder at a place: the ONE door every reader shares */
static pymergetic_rxf_object_words_hold_t *hold_at(uint8_t *arena, uint64_t at) {
    pymergetic_rxf_object_t *header = (pymergetic_rxf_object_t *)(arena + at);
    return pymergetic_rxf_object_hold_at(header);
}

void pymergetic_rxf_object_words_ring_push(
    uint8_t *arena, pymergetic_rxf_id_t holder, pymergetic_rxf_id_t child) {
    uint64_t holder_at = pymergetic_rxf_object_words_identity_place(arena, holder);
    uint64_t child_at = pymergetic_rxf_object_words_identity_place(arena, child);
    pymergetic_rxf_object_words_ring_t *child_ring = ring_at(arena, child_at);
    pymergetic_rxf_object_words_hold_t *holder_hold = hold_at(arena, holder_at);

    pymergetic_rxf_id_t head = holder_hold->head;
    child_ring->parent = holder;
    if (head == PYMERGETIC_RXF_ID_NONE) {
        /* the ring of one: the child closes on itself */
        child_ring->prev = child;
        child_ring->next = child;
        holder_hold->head = child;
    } else {
        /* the ring of many: the last child's next closes back at the head */
        uint64_t head_at = pymergetic_rxf_object_words_identity_place(arena, head);
        pymergetic_rxf_object_words_ring_t *head_ring = ring_at(arena, head_at);
        pymergetic_rxf_id_t last = head_ring->prev;
        uint64_t last_at = pymergetic_rxf_object_words_identity_place(arena, last);
        pymergetic_rxf_object_words_ring_t *last_ring = ring_at(arena, last_at);

        child_ring->prev = last;
        child_ring->next = head;
        last_ring->next = child;
        head_ring->prev = child;
    }
    holder_hold->count += 1; /* cached: the ring is the truth, the count is its shadow */
}

void pymergetic_rxf_object_words_ring_unhook(
    uint8_t *arena, pymergetic_rxf_id_t child) {
    uint64_t child_at = pymergetic_rxf_object_words_identity_place(arena, child);
    pymergetic_rxf_object_words_ring_t *child_ring = ring_at(arena, child_at);
    pymergetic_rxf_id_t parent = child_ring->parent;
    pymergetic_rxf_id_t prev = child_ring->prev;
    pymergetic_rxf_id_t next = child_ring->next;

    /* THE PARENT IS THE PARENT, 0 INCLUDED: the root's id is 0, and 0 is a
     * valid parent - only a child that was never pushed has no ring at all.
     * The child's own words answer whether it was hooked: a pushed child
     * carries prev/next (itself, at least, in the ring of one). A child
     * standing alone (all three words 0 after a prior unhook) hooks nothing
     * and unhooks nothing - the caller asked for a stone to leave a room. */
    int hooked = (child_ring->parent != PYMERGETIC_RXF_ID_NONE)
              || (child_ring->prev != PYMERGETIC_RXF_ID_NONE)
              || (child_ring->next != PYMERGETIC_RXF_ID_NONE)
              || (prev == child); /* the ring of one: parent 0, prev/next itself */

    /* the ring of one unhooks into nothing */
    if (prev == child && next == child) {
        if (hooked) {
            uint64_t parent_at = pymergetic_rxf_object_words_identity_place(arena, parent);
            pymergetic_rxf_object_words_hold_t *parent_hold = hold_at(arena, parent_at);
            parent_hold->head = PYMERGETIC_RXF_ID_NONE;
            if (parent_hold->count > 0) {
                parent_hold->count -= 1;
            }
        }
        child_ring->parent = PYMERGETIC_RXF_ID_NONE;
        child_ring->prev = PYMERGETIC_RXF_ID_NONE;
        child_ring->next = PYMERGETIC_RXF_ID_NONE;
        return;
    }

    /* the ring of many: patch the neighbours */
    uint64_t prev_at = pymergetic_rxf_object_words_identity_place(arena, prev);
    uint64_t next_at = pymergetic_rxf_object_words_identity_place(arena, next);
    ring_at(arena, prev_at)->next = next;
    ring_at(arena, next_at)->prev = prev;

    if (hooked) {
        uint64_t parent_at = pymergetic_rxf_object_words_identity_place(arena, parent);
        pymergetic_rxf_object_words_hold_t *parent_hold = hold_at(arena, parent_at);
        if (parent_hold->head == child) {
            parent_hold->head = next; /* the head hands its place to its next */
        }
        if (parent_hold->count > 0) {
            parent_hold->count -= 1;
        }
    }
    child_ring->parent = PYMERGETIC_RXF_ID_NONE;
    child_ring->prev = PYMERGETIC_RXF_ID_NONE;
    child_ring->next = PYMERGETIC_RXF_ID_NONE;
}

pymergetic_rxf_id_t pymergetic_rxf_object_words_ring_find(
    uint8_t *arena, pymergetic_rxf_id_t holder, pymergetic_rxf_id_t name) {
    uint64_t holder_at = pymergetic_rxf_object_words_identity_place(arena, holder);
    pymergetic_rxf_object_words_hold_t *holder_hold = hold_at(arena, holder_at);
    pymergetic_rxf_id_t at = holder_hold->head;
    if (at == PYMERGETIC_RXF_ID_NONE) {
        return PYMERGETIC_RXF_ID_NONE; /* empty: nothing to find */
    }
    /* walk the ring once: the head's prev is the last, so one round is all */
    for (;;) {
        uint64_t member_at = pymergetic_rxf_object_words_identity_place(arena, at);
        pymergetic_rxf_object_words_ring_t *member_ring = ring_at(arena, member_at);
        if (member_ring->parent != holder) {
            break; /* the ring broke: not our member */
        }
        /* the name ask is the member's own (words/hold/hold.h): a member is
         * known by its name object. THE MEMBER'S identity.name word carries
         * it - this door compares the WALKED member's name against the one
         * asked, so the caller passes the NAME OBJECT's id, not the member's. */
        pymergetic_rxf_object_words_identity_t *member_block =
            pymergetic_rxf_object_identity_at(
                (pymergetic_rxf_object_t *)(arena + member_at));
        if (member_block->name == name) {
            return at; /* the name answers: this member is the one asked */
        }
        pymergetic_rxf_id_t next = member_ring->next;
        if (next == holder_hold->head) {
            return PYMERGETIC_RXF_ID_NONE; /* the round is over: not in it */
        }
        at = next;
    }
    return PYMERGETIC_RXF_ID_NONE;
}
