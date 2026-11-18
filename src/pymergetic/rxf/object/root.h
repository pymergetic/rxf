/* The root: the first object of an arena, and the world it carries.
 *
 * The arena is plain space: no header, nothing lives in it. Its capacity and
 * how much of it is filled are data of the root object, kept as its context.
 * The root lies at arena byte 0. It has the identity id 0 (the beginning of
 * the circle), holds the first children, carries the allocator's anchors and
 * the magic that says "one of ours", and its context is the world:
 *
 *   limit        the capacity of the arena in bytes
 *   frontier     the fill marker: where the next object is placed
 *   mint         the next id to hand out
 *   wreck_head   the first wreck of the wreck register (0: none)
 *   wreck_count  how many wrecks the register holds
 *
 * Positions are bytes from arena byte 0. */
#ifndef PYMERGETIC_RXF_OBJECT_ROOT_H
#define PYMERGETIC_RXF_OBJECT_ROOT_H

#include "head.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* "rxf0bj!" as a little-endian word: the root says it is one of ours */
#define PYMERGETIC_RXF_OBJECT_ROOT_MAGIC 0x216a6230667872ull

/* the world, the root's context in the order of its words */
typedef struct pymergetic_rxf_object_root_world {
    uint64_t limit;
    uint64_t frontier;
    uint64_t mint;
    uint64_t wreck_head;
    uint64_t wreck_count;
} pymergetic_rxf_object_root_world_t;

/* place the root at arena byte 0 of an empty arena of `capacity` bytes; it is
 * an instance of the type `type` */
int32_t pymergetic_rxf_object_root_make(
    uint8_t *arena, uint64_t capacity, uint64_t type);

/* the world of an arena whose root is placed (the pointer lies in the arena) */
int32_t pymergetic_rxf_object_root_world_at(
    uint8_t *arena, pymergetic_rxf_object_root_world_t **world);

/* move the mint forward: the ids in between are never handed out */
int32_t pymergetic_rxf_object_root_mint_set(uint8_t *arena, uint64_t mint);

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_OBJECT_ROOT_H */
