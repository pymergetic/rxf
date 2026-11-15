/* The root kind: the world's own module, placed at the band's base to open
 * an arena. THE ONLY ROOT THERE IS - no struct, no template: a kind is its
 * caps constant plus its doors, and the words are read through the ONE
 * doors every kind shares (object/__init__.h) - there is no second layout.
 *
 * THE ROOT IS NOT A MODULE - IT IS THE WORLD: it holds children like one and
 * answers a name word like one, but nothing contains the beginning, and no
 * type object may claim it (the type would have to contain itself - the
 * first circular lie). Its type word is the ROOT TYPE: type id 0, spelled
 * out in words/type.h - the one type that is not an object but a reserved
 * word of the type space, the "this is the beginning" answer. A real module
 * (the pymergetic package) says type ⟨module type⟩; the root says 0.
 *
 * THE BAND'S BEGINNING CARRIES THE ALLOCATOR'S WORDS (words/alloc/alloc.h), all
 * four: the weight at max - PINNED, the beginning never moves, the packer's
 * fixed point; the span - the root's whole footprint, where the free band
 * begins; and the two anchors - nothing before it, nothing behind it yet.
 * Every other object omits what the band does not ask of it; the beginning,
 * as the band's anchor, is born with the full set.
 *
 * THE WORLD IS THE ROOT'S CONTEXT, carried by object.context (cap bit 3):
 * the length word says six, six words of the root's own context ride
 * between the model's words and the payload. The caps name the words EVERY
 * object may carry; the world - where the band begins, how big it is, where
 * the next newborn is carved, the wreck register - is this ONE kind's own
 * context. The world knows its place on bare metal: base says where the
 * band begins - the address behind the bootloader (on the host the arena
 * pointer itself, on metal the linker's gift); limit says how big the band
 * is. A firmware block later uses the same door: its boot words ride as
 * ITS context.
 *
 * THE ROOT CARRIES THE MAGIC (words/magic.h): it is the superblock of our
 * scheme - the first thing a bootloader or a host sees at the band's base,
 * and the one object that must be recognisable anywhere, before any chain
 * can be walked and before any type is known. The magic word rides as the
 * first of its body's words and answers "rxf0bj!": this is one of ours.
 *
 * THE WHOLE OBJECT, laid open - every word of it, in the order it lies in memory:
 *
 *     word 0  header.caps
 *     word 1  header.magic
 *     word 2  header.context
 *     word 3  alloc.weight
 *     word 4  alloc.span
 *     word 5  alloc.prev
 *     word 6  alloc.next
 *     word 7  identity.me
 *     word 8  identity.type
 *     word 9  identity.prev
 *     word 10 identity.next
 *     word 11 identity.name
 *     word 12 hold.head
 *     word 13 hold.count
 *     word 14 world.base        (the context's six words)
 *     word 15 world.limit
 *     word 16 world.frontier
 *     word 17 world.mint
 *     word 18 world.wreck_head
 *     word 19 world.wreck_count
 *     then    the payload, if any (the root sets none) */
#ifndef PYMERGETIC_RXF_OBJECT_ROOT_H
#define PYMERGETIC_RXF_OBJECT_ROOT_H

#include "../id/__init__.h"
#include "__init__.h"
#include "words/alloc/alloc.h"
#include "words/header/context.h"
#include "words/header/magic.h"
#include "words/hold/hold.h"
#include "words/identity/identity.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* the root's caps: the ONE map of its words - 14 caps words, the world's
 * six behind them as the context. THE LAW OF THE BIT ORDER holds: every
 * group's bits sit in its octet, and the popcount places every word. */
#ifdef __cplusplus
static const pymergetic_rxf_object_words_header_cap_t pymergetic_rxf_object_root_caps =
    static_cast<pymergetic_rxf_object_words_header_cap_t>(pymergetic_rxf_object_words_header_caps | pymergetic_rxf_object_words_header_magic | pymergetic_rxf_object_words_header_context | pymergetic_rxf_object_words_alloc_weight | pymergetic_rxf_object_words_alloc_span | pymergetic_rxf_object_words_alloc_prev | pymergetic_rxf_object_words_alloc_next | pymergetic_rxf_object_words_identity_me | pymergetic_rxf_object_words_identity_type | pymergetic_rxf_object_words_identity_prev | pymergetic_rxf_object_words_identity_next | pymergetic_rxf_object_words_identity_name | pymergetic_rxf_object_words_hold_head | pymergetic_rxf_object_words_hold_count);
#else
enum { pymergetic_rxf_object_root_caps = pymergetic_rxf_object_words_header_caps | pymergetic_rxf_object_words_header_magic | pymergetic_rxf_object_words_header_context | pymergetic_rxf_object_words_alloc_weight | pymergetic_rxf_object_words_alloc_span | pymergetic_rxf_object_words_alloc_prev | pymergetic_rxf_object_words_alloc_next | pymergetic_rxf_object_words_identity_me | pymergetic_rxf_object_words_identity_type | pymergetic_rxf_object_words_identity_prev | pymergetic_rxf_object_words_identity_next | pymergetic_rxf_object_words_identity_name | pymergetic_rxf_object_words_hold_head | pymergetic_rxf_object_words_hold_count };
#endif

/* the world: the root's context, in their order - THE TYPED VIEW over the
 * context words, not a second layout. pymergetic_rxf_object_context_at
 * answers where they begin; the root's doors read them through this view. */
typedef struct pymergetic_rxf_root_world {
    uint64_t base;        /* where the band begins - the address behind the bootloader (host: the arena itself) */
    uint64_t limit;       /* the band's bytes */
    uint64_t frontier;    /* the bump frontier: the next free byte */
    uint64_t mint;        /* the next id to hand out: the root is 0, then 1, 2, 3 - plain counting, never a place */
    uint64_t wreck_head;  /* the wreck register: the first wreck's byte offset (0 = none) */
    uint64_t wreck_count; /* how many wrecks the register holds */
} pymergetic_rxf_object_root_world_t;

/* the root's doors - NAMES and SHAPES only, no bodies.
 * pymergetic_rxf_object_root_open is pymergetic.rxf.object.root.open - the door
 * every band opens with. */

void pymergetic_rxf_object_root_open(
    uint8_t *arena, uint64_t bytes); /* place the root object at byte 0: the superblock,
                                        the loop-of-one chain, the world */

/* the world, as the root's typed view over its context - the ONE handle the
 * root's doors (and every future kind's) read the context words through */
static inline pymergetic_rxf_object_root_world_t *pymergetic_rxf_object_root_world_at(
    uint8_t *arena) {
    return (pymergetic_rxf_object_root_world_t *)pymergetic_rxf_object_context_at(
        (pymergetic_rxf_object_t *)arena);
}

uint64_t pymergetic_rxf_object_root_limit(
    uint8_t *arena); /* the band's bytes - the world's size word, answered */

uint64_t pymergetic_rxf_object_root_frontier(
    uint8_t *arena); /* the bump frontier: where the next newborn is carved */

void pymergetic_rxf_object_root_grow(
    uint8_t *arena, uint64_t bytes); /* the band grew: the limit word follows
                                       (the frontier stays - the carve walks it) */

pymergetic_rxf_id_t pymergetic_rxf_object_root_first_child(
    uint8_t *arena); /* the first child of the tree (the hold's head), none when the
                       ring is empty */

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_OBJECT_ROOT_H */
