/* The module kind: a node in the tree - a package, the language's own
 * shape. `import pymergetic` IS this object at the root's ring; `import
 * pymergetic.rxf` IS this object at pymergetic's ring - the dotted name is
 * the path of ring.parents up to the root.
 *
 * A MODULE IS A NODE, NOT THE WORLD: unlike the root it hangs in a ring
 * (ring.parent names its holder), it carries no alloc words (the band asks
 * nothing of it today), no magic (only the beginning must speak first),
 * no context (the world is the root's own). What it carries is the node's
 * own: the identity block (me, type, the circle's prev/next, the name) and
 * the hold (head, count) - a module HOLDS its members.
 *
 * A KIND IS ITS CAPS PLUS ITS DOORS (object/__init__.h): the words are read
 * through the ONE doors every kind shares - no struct lays them out twice.
 *
 * THE DOORS ARE THE USER'S ASKS, NOT THE BUILDER'S (python's own measure):
 * finding a member (the __dict__ ask), iterating the members (pkgutil's
 * walk), walking a dotted path (the import ask), counting. BUILDING is the
 * loader's business - the boot and the import machine, never the module's.
 *
 * THE WHOLE OBJECT, laid open - every word of it, in the order it lies in memory:
 *
 *     word 0  header.caps
 *     word 1  identity.me
 *     word 2  identity.type
 *     word 3  identity.prev
 *     word 4  identity.next
 *     word 5  identity.name
 *     word 6  ring.parent
 *     word 7  ring.prev
 *     word 8  ring.next
 *     word 9  hold.head
 *     word 10 hold.count
 *     then    the payload, if any (a module sets none) */
#ifndef PYMERGETIC_RXF_OBJECT_MODULE_H
#define PYMERGETIC_RXF_OBJECT_MODULE_H

#include "../id/__init__.h"
#include "__init__.h"
#include "words/hold/hold.h"
#include "words/identity/identity.h"
#include "words/ring/ring.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* the module's caps: the ONE map of its words - 11 words, no context, no
 * payload. THE LAW OF THE BIT ORDER holds: every group's bits sit in its
 * octet, and the popcount places every word. */
#ifdef __cplusplus
static const pymergetic_rxf_object_words_header_cap_t pymergetic_rxf_object_module_caps =
    static_cast<pymergetic_rxf_object_words_header_cap_t>(pymergetic_rxf_object_words_header_caps | pymergetic_rxf_object_words_identity_me | pymergetic_rxf_object_words_identity_type | pymergetic_rxf_object_words_identity_prev | pymergetic_rxf_object_words_identity_next | pymergetic_rxf_object_words_identity_name | pymergetic_rxf_object_words_ring_parent | pymergetic_rxf_object_words_ring_prev | pymergetic_rxf_object_words_ring_next | pymergetic_rxf_object_words_hold_head | pymergetic_rxf_object_words_hold_count);
#else
enum { pymergetic_rxf_object_module_caps = pymergetic_rxf_object_words_header_caps | pymergetic_rxf_object_words_identity_me | pymergetic_rxf_object_words_identity_type | pymergetic_rxf_object_words_identity_prev | pymergetic_rxf_object_words_identity_next | pymergetic_rxf_object_words_identity_name | pymergetic_rxf_object_words_ring_parent | pymergetic_rxf_object_words_ring_prev | pymergetic_rxf_object_words_ring_next | pymergetic_rxf_object_words_hold_head | pymergetic_rxf_object_words_hold_count };
#endif

/* the module kind's doors - NAMES AND SHAPES only, no bodies. THE MAKER
 * first: a module spawns a module (the tree grows - the ring takes the
 * newborn, the circle threads it), then THE USER'S ASKS: find a member,
 * iterate the members, walk the circle, count. */

pymergetic_rxf_id_t pymergetic_rxf_object_module_spawn(
    uint8_t *arena, pymergetic_rxf_id_t parent, pymergetic_rxf_id_t type,
    pymergetic_rxf_id_t name); /* cut at the frontier, mint, push: its id,
                                  none when the band is full */

pymergetic_rxf_id_t pymergetic_rxf_object_module_member_find(
    uint8_t *arena, pymergetic_rxf_id_t module, pymergetic_rxf_id_t name);
/* the member of that name object: the ring walked once, none when absent */

pymergetic_rxf_id_t pymergetic_rxf_object_module_member_first(
    uint8_t *arena, pymergetic_rxf_id_t module);
/* the ring's start: hold.head, none when the module holds nothing */

pymergetic_rxf_id_t pymergetic_rxf_object_module_member_next(
    uint8_t *arena, pymergetic_rxf_id_t module, pymergetic_rxf_id_t member);
/* the next member in ring order; the FIRST again when the round is over
 * (the ring closes - the walker decides where to stop) */

uint64_t pymergetic_rxf_object_module_count(
    uint8_t *arena, pymergetic_rxf_id_t module);
/* the cached count (the ring is the truth) */

pymergetic_rxf_id_t pymergetic_rxf_object_module_peer_next(
    uint8_t *arena, pymergetic_rxf_id_t module);
/* the next NODE in the circle, mint-order; the root when the round is over
 * (the circle closes - "list all modules" walks it) */

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_OBJECT_MODULE_H */
