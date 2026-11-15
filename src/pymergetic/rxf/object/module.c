/* The module kind's doors, implemented: the maker and the user's asks.
 *
 * SPAWN cuts a module at the frontier, mints it into the circle, pushes it
 * into the parent's ring - the tree grows, one call. FIND walks the hold's
 * ring once (the __dict__ ask). FIRST and NEXT make the ring an iterator
 * (pkgutil's walk) - no list is built, the ring IS the iteration. PEER
 * NEXT walks the circle (mint-order: every node). THE WORDS ARE READ
 * THROUGH THE ONE DOORS (object/__init__.h): no struct lays them out twice. */

#include "module.h"
#include "root.h"
#include "words/identity/identity.h"
#include "words/ring/ring.h"

/* the object at a place (the scan's answer) */
static pymergetic_rxf_object_t *the_object(uint8_t *arena, uint64_t at) {
    return (pymergetic_rxf_object_t *)(arena + at);
}

pymergetic_rxf_id_t pymergetic_rxf_object_module_spawn(
    uint8_t *arena, pymergetic_rxf_id_t parent, pymergetic_rxf_id_t type,
    pymergetic_rxf_id_t name) {
    pymergetic_rxf_object_root_world_t *world = pymergetic_rxf_object_root_world_at(arena);
    const uint64_t whole = pymergetic_rxf_object_whole_bytes(
        pymergetic_rxf_object_module_caps, 0, 0);
    if (world->frontier + whole > world->limit) {
        return PYMERGETIC_RXF_ID_NONE; /* the band is full: no module */
    }
    pymergetic_rxf_object_t *fresh = the_object(arena, world->frontier);
    fresh->caps = pymergetic_rxf_object_module_caps;
    pymergetic_rxf_object_identity_at(fresh)->type = type;
    pymergetic_rxf_object_identity_at(fresh)->name = name;
    pymergetic_rxf_object_identity_at(fresh)->prev = 0;
    pymergetic_rxf_object_identity_at(fresh)->next = 0;
    pymergetic_rxf_object_ring_at(fresh)->parent = 0;
    pymergetic_rxf_object_ring_at(fresh)->prev = 0;
    pymergetic_rxf_object_ring_at(fresh)->next = 0;
    pymergetic_rxf_object_hold_at(fresh)->head = 0;
    pymergetic_rxf_object_hold_at(fresh)->count = 0;
    uint64_t at = world->frontier;
    world->frontier += whole; /* the bump: the next newborn is carved here */
    pymergetic_rxf_id_t id = pymergetic_rxf_object_words_identity_mint(arena, at);
    pymergetic_rxf_object_words_ring_push(arena, parent, id);
    return id;
}

pymergetic_rxf_id_t pymergetic_rxf_object_module_member_find(
    uint8_t *arena, pymergetic_rxf_id_t module, pymergetic_rxf_id_t name) {
    return pymergetic_rxf_object_words_ring_find(arena, module, name);
}

pymergetic_rxf_id_t pymergetic_rxf_object_module_member_first(
    uint8_t *arena, pymergetic_rxf_id_t module) {
    uint64_t at = pymergetic_rxf_object_words_identity_place(arena, module);
    if (at == 0 && module != 0) {
        return PYMERGETIC_RXF_ID_NONE; /* not in the band: no members */
    }
    pymergetic_rxf_object_words_hold_t *hold =
        pymergetic_rxf_object_hold_at_or_null(the_object(arena, at));
    if (hold == 0) {
        return PYMERGETIC_RXF_ID_NONE; /* no bit, no hold: the law */
    }
    return hold->head;
}

pymergetic_rxf_id_t pymergetic_rxf_object_module_member_next(
    uint8_t *arena, pymergetic_rxf_id_t module, pymergetic_rxf_id_t member) {
    /* the module names the ring the walker walks (its head ends the round);
     * the member's own words answer the next */
    (void)module;
    uint64_t at = pymergetic_rxf_object_words_identity_place(arena, member);
    if (at == 0 && member != 0) {
        return PYMERGETIC_RXF_ID_NONE; /* not in the band: no next */
    }
    pymergetic_rxf_object_words_ring_t *ring =
        pymergetic_rxf_object_ring_at_or_null(the_object(arena, at));
    if (ring == 0) {
        return PYMERGETIC_RXF_ID_NONE; /* no bit, no ring: the law */
    }
    return ring->next;
}

uint64_t pymergetic_rxf_object_module_count(
    uint8_t *arena, pymergetic_rxf_id_t module) {
    uint64_t at = pymergetic_rxf_object_words_identity_place(arena, module);
    if (at == 0 && module != 0) {
        return 0; /* not in the band: no members to count */
    }
    pymergetic_rxf_object_words_hold_t *hold =
        pymergetic_rxf_object_hold_at_or_null(the_object(arena, at));
    if (hold == 0) {
        return 0; /* no bit, no hold: the law */
    }
    return hold->count;
}

pymergetic_rxf_id_t pymergetic_rxf_object_module_peer_next(
    uint8_t *arena, pymergetic_rxf_id_t module) {
    uint64_t at = pymergetic_rxf_object_words_identity_place(arena, module);
    if (at == 0 && module != 0) {
        return PYMERGETIC_RXF_ID_NONE; /* not in the band: no peer */
    }
    pymergetic_rxf_object_words_identity_t *block =
        pymergetic_rxf_object_identity_at_or_null(the_object(arena, at));
    if (block == 0) {
        return PYMERGETIC_RXF_ID_NONE; /* no bit, no block: the law */
    }
    return block->next;
}
