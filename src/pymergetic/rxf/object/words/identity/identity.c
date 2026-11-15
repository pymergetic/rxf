/* The identity doors, implemented: place, find, mint, unlink.
 *
 * AN ID IS A COUNTER, NEVER A PLACE: the root is 0, the mint hands out 1, 2,
 * 3 - plain counting (the mint is the root's own world word). The BAND is the
 * memory: resolution WALKS the band from byte 0, reads each object's me, and
 * steps on by the object's whole footprint - the identity resolves THROUGH
 * the allocator's arithmetic (object.words_bytes, object.context_bytes,
 * object.payload_bytes), never with an id of its own.
 *
 * THE CHAIN IS A CIRCLE, like the children's ring: the root's next is the
 * newest node (the head), the root's prev is the oldest (the tail), and the
 * tail's next closes the circle back at the root. No next is ever none - the
 * walk ends by coming home, not by falling off. A freed node is cut out and
 * smashed: the circle closes over the gap, and a stale id is never found,
 * loudly.
 *
 * THE ME WORD IS THE EXISTENCE CHECK: the scan reads me first - only a living
 * me (me == the id asked for) is a hit; a wreck's smashed words never match. */

#include "identity.h"
#include "../../__init__.h" /* the object's laws: the scan steps by them, the block is reached through the caps */
#include "../../root.h"     /* the root kind's doors: the world carries the mint, the limit, the frontier */

#include <string.h>

/* the identity block of an object at a place: the ONE door every reader
 * shares - the object's own caps name its place. */
static pymergetic_rxf_object_words_identity_t *block_at(uint8_t *arena, uint64_t at) {
    pymergetic_rxf_object_t *header = (pymergetic_rxf_object_t *)(arena + at);
    return pymergetic_rxf_object_identity_at(header);
}

/* the band scan: where does this id live? walks from byte 0, reads each
 * object's me, steps on by the whole footprint. 0 when the band ends. */
uint64_t pymergetic_rxf_object_words_identity_place(
    uint8_t *arena, pymergetic_rxf_id_t wanted) {
    uint64_t limit = pymergetic_rxf_object_root_limit(arena);
    uint64_t frontier = pymergetic_rxf_object_root_frontier(arena);
    uint64_t at = 0;
    while (at < frontier && at < limit) {
        pymergetic_rxf_object_t *header = (pymergetic_rxf_object_t *)(arena + at);
        if ((header->caps & pymergetic_rxf_object_words_header_caps) == 0) {
            break; /* no object here: the band's carved part ends */
        }
        pymergetic_rxf_object_words_identity_t *block = block_at(arena, at);
        if (block->me == wanted) {
            return at; /* the existence check answers: the id lives here */
        }
        uint64_t step = pymergetic_rxf_object_bytes(header);
        if (step == 0) {
            break; /* a wreck or a lie: the walk ends, loudly */
        }
        at += step; /* the whole footprint */
    }
    return 0; /* the band ends: not found */
}

pymergetic_rxf_id_t pymergetic_rxf_object_words_identity_type_of(
    uint8_t *arena, pymergetic_rxf_id_t handle) {
    uint64_t at = pymergetic_rxf_object_words_identity_place(arena, handle);
    if (at == 0 && handle != 0) {
        return PYMERGETIC_RXF_ID_NONE; /* not found: no type to answer */
    }
    return block_at(arena, at)->type;
}

/* the find: ONE PASS over the band - the scan reads each object's me, and
 * that IS the existence check. The chain is the ORDER truth (next/prev),
 * not a faster finder: walking it would re-scan per step (the chain holds
 * ids, and every id resolves by the scan). Until the index weave lands
 * (docs: the alloc page), the band pass is the honest finder. */
pymergetic_rxf_id_t pymergetic_rxf_object_words_identity_find(
    uint8_t *arena, pymergetic_rxf_id_t wanted) {
    if (wanted == 0) {
        return 0; /* the root: the beginning is always found */
    }
    uint64_t limit = pymergetic_rxf_object_root_limit(arena);
    uint64_t frontier = pymergetic_rxf_object_root_frontier(arena);
    uint64_t at = 0;
    while (at < frontier && at < limit) {
        pymergetic_rxf_object_t *header = (pymergetic_rxf_object_t *)(arena + at);
        if ((header->caps & pymergetic_rxf_object_words_header_caps) == 0) {
            break; /* no object here: the carved band ends */
        }
        if (block_at(arena, at)->me == wanted) {
            return wanted; /* in the band: the node lives */
        }
        uint64_t step = pymergetic_rxf_object_bytes(header);
        if (step == 0) {
            break; /* a wreck or a lie: the pass ends */
        }
        at += step;
    }
    return PYMERGETIC_RXF_ID_NONE; /* the band ends: not in it */
}

/* the mint: a fresh id from the world's counter, threaded into the circle
 * AT THE TAIL - the circle reads in MINT-ORDER: root → pymergetic → rxf →
 * home, oldest first, the way they were born. The counter never gives
 * back - ids are names, and a freed name stays dead. */
pymergetic_rxf_id_t pymergetic_rxf_object_words_identity_mint(
    uint8_t *arena, uint64_t at) {
    pymergetic_rxf_object_root_world_t *world = pymergetic_rxf_object_root_world_at(arena);
    pymergetic_rxf_id_t fresh = (pymergetic_rxf_id_t)world->mint;
    world->mint += 1; /* plain counting, never a place */

    pymergetic_rxf_object_words_identity_t *root_id = block_at(arena, 0);
    pymergetic_rxf_object_words_identity_t *fresh_id = block_at(arena, at);
    fresh_id->me = fresh;

    /* splice in at the tail, into the circle: the old tail's next becomes
     * the newborn; the newborn's next closes the circle back at the root */
    pymergetic_rxf_id_t old_tail = root_id->prev;
    if (old_tail == 0) {
        /* the empty circle: the newborn closes it on itself through the root */
        fresh_id->prev = 0; /* behind the root */
        fresh_id->next = 0; /* and back at the root: the circle of root and one */
        root_id->next = fresh; /* the newborn is head AND tail */
    } else {
        uint64_t place = pymergetic_rxf_object_words_identity_place(arena, old_tail);
        pymergetic_rxf_object_words_identity_t *tail_id = block_at(arena, place);
        fresh_id->prev = old_tail;      /* behind the old tail */
        fresh_id->next = 0;             /* the newborn closes at the root */
        tail_id->next = fresh;          /* the old tail points at the newborn */
    }
    root_id->prev = fresh; /* the tail is the newborn: the circle grew at its end */
    return fresh;
}

void pymergetic_rxf_object_words_identity_unlink(
    uint8_t *arena, pymergetic_rxf_id_t doomed) {
    uint64_t at = pymergetic_rxf_object_words_identity_place(arena, doomed);
    pymergetic_rxf_object_words_identity_t *id = block_at(arena, at);
    pymergetic_rxf_id_t prev = id->prev;
    pymergetic_rxf_id_t next = id->next;

    /* patch the neighbours (their places resolve by the scan); the circle
     * closes over the gap */
    if (prev != PYMERGETIC_RXF_ID_NONE) {
        uint64_t place = pymergetic_rxf_object_words_identity_place(arena, prev);
        block_at(arena, place)->next = next;
    }
    if (next != PYMERGETIC_RXF_ID_NONE) {
        uint64_t place = pymergetic_rxf_object_words_identity_place(arena, next);
        block_at(arena, place)->prev = prev;
    }
    if (prev == 0 && next == 0) {
        /* the node was the circle's only member: the root stands alone again */
        pymergetic_rxf_object_words_identity_t *root_id = block_at(arena, 0);
        root_id->next = 0;
        root_id->prev = 0;
    }

    /* smash: the identity block becomes wreckage - the scan reads a me that
     * no mint ever handed out again, so the id is never found, loudly */
    memset(id, 0, sizeof(*id));
}
