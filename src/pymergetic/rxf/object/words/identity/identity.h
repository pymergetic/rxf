/* The identity words: the node's chain, and the type every object carries.
 * (object.words.identity.me, object.words.identity.type, object.words.identity.prev, object.words.identity.next, object.words.identity.name)
 *
 * THE IDENTITY BLOCK is a NODE'S OWN: me (my own id), the type (what this is),
 * the node chain (prev, next), and the name (how I am called in my parent).
 * A module, a class, the root - the things a naked handle must reach. THE
 * RING MEMBER CARRIES NO BLOCK: its existence is its place in the parent's
 * ring (object.words.ring.*); what it is says its type word, which rides
 * alone. THE BLOCK IS REACHED THROUGH THE OBJECT'S OWN CAPS
 * (object/__init__.h): the group door is the ONE reader - no struct lays
 * the words out twice.
 *
 * THE ME WORD IS THE EXISTENCE CHECK: a probe or a chain walk that lands at an
 * address reads me first - only a living me (me == the id asked for) is worth a
 * type. A freed place is unlinked and smashed - its me word is wreckage, not
 * an answer.
 *
 * THE CHAIN IS A CIRCLE, like the children's ring: the root's next is the
 * OLDEST node (the head, the first minted), the root's prev is the NEWEST
 * (the tail, the last minted - the mint appends AT THE TAIL, so the circle
 * reads in MINT-ORDER: root → pymergetic → rxf → home), and the tail's
 * next closes the circle back at the root - no next is ever an end.
 * THE MINT IS THE WORLD'S COUNTER: the root's id is 0, and the mint
 * (the root's own world word) hands out 1, 2, 3 - plain counting, never a
 * place; the ids are NAMES, and a freed name stays dead. FREED UNLINKS: a
 * released node is cut from the chain and its head smashed - a stale id is
 * never found, loudly. */
#ifndef PYMERGETIC_RXF_OBJECT_WORDS_IDENTITY_H
#define PYMERGETIC_RXF_OBJECT_WORDS_IDENTITY_H

#include "../../../id/__init__.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* the identity block, at a node: me, type, prev, next, name - one struct, five words */
typedef struct pymergetic_rxf_identity {
    pymergetic_rxf_id_t me;   /* who lives here: my own id (the root's is 0) - the existence check */
    pymergetic_rxf_id_t type; /* the type object that says what this is */
    pymergetic_rxf_id_t prev; /* the predecessor on the node chain (none at the head) */
    pymergetic_rxf_id_t next; /* the successor on the node chain (none at the tail) */
    pymergetic_rxf_id_t name; /* the name object this is known by in its parent, 0 none */
} pymergetic_rxf_object_words_identity_t;

/* the identity block's doors - NAMES and SHAPES only, no bodies:
 * pymergetic_rxf_object_words_identity_place is pymergetic.rxf.object.words.identity.place.
 *
 * AN ID IS A COUNTER, NEVER A PLACE: the root is 0, the mint hands out 1, 2,
 * 3 (the mint is the root's own world word). Resolution WALKS the band from
 * byte 0 - each object's me is the existence check, each step is the
 * object's whole footprint: the identity resolves THROUGH the allocator's
 * arithmetic, never with an id of its own. */

uint64_t pymergetic_rxf_object_words_identity_place(
    uint8_t *arena, pymergetic_rxf_id_t wanted); /* where the id lives, in bytes from
                                    the band's base - the scan answers, 0 for
                                    the root and NONE-walkers alike read 0 as
                                    "the root", so callers check the id first */

pymergetic_rxf_id_t pymergetic_rxf_object_words_identity_type_of(
    uint8_t *arena, pymergetic_rxf_id_t handle); /* the type word of a LIVE node - the scan
                                    finds it, the type answers what it is */

pymergetic_rxf_id_t pymergetic_rxf_object_words_identity_find(
    uint8_t *arena, pymergetic_rxf_id_t wanted); /* the chain walk: is the id in the chain?
                                    each step resolves its place by the scan */

pymergetic_rxf_id_t pymergetic_rxf_object_words_identity_mint(
    uint8_t *arena, uint64_t at); /* a fresh id from the world's counter - plain counting,
                       never a place - written at the carved place, threaded at
                       the chain's head behind the root */

void pymergetic_rxf_object_words_identity_unlink(
    uint8_t *arena, pymergetic_rxf_id_t doomed); /* cut from the chain (the neighbours patched) and
                                    smash the words: a stale id never resolves */

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_OBJECT_WORDS_IDENTITY_H */
