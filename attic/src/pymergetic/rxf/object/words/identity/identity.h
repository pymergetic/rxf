/* The identity words: who an object is, and the circle of all of them.
 * (identity.me, identity.prev, identity.next)
 *
 * An id is a counter and never a place: the root is 0, the mint hands out the
 * next number (the world's mint word). Finding an id is a walk over the band
 * from byte 0: each object is read, its me is the existence check, and the
 * next object stands where the size of this one ends.
 *
 * The identity words are a circle through all objects that have them, in the
 * order they were made: the root's next is the oldest, its prev the newest,
 * and the newest one's next closes the circle at the root. A released object
 * is cut out of the circle and its three words become the wreck mark (all
 * bits set), so its id is never found again. */
#ifndef PYMERGETIC_RXF_OBJECT_WORDS_IDENTITY_H
#define PYMERGETIC_RXF_OBJECT_WORDS_IDENTITY_H

#include "../../head.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* the identity words of a released object */
#define PYMERGETIC_RXF_OBJECT_WORDS_IDENTITY_WRECK UINT64_MAX

/* where an id lives (bytes from arena byte 0) and its head: ok or missing */
int32_t pymergetic_rxf_object_words_identity_locate(
    uint8_t *arena, uint64_t id, uint64_t *at, pymergetic_rxf_object_head_t *head);

/* where an id lives: ok, or missing when the band has no such object */
int32_t pymergetic_rxf_object_words_identity_place(
    uint8_t *arena, uint64_t id, uint64_t *at);

/* the object at `at` joins the circle at its end and gets the next id */
int32_t pymergetic_rxf_object_words_identity_thread(
    uint8_t *arena, uint64_t at, uint64_t *id);

/* the next id in the circle, the root's 0 when the round is over */
int32_t pymergetic_rxf_object_words_identity_next(
    uint8_t *arena, uint64_t id, uint64_t *next);

/* cut an object out of the circle and mark it as a wreck */
int32_t pymergetic_rxf_object_words_identity_unlink(uint8_t *arena, uint64_t id);

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_OBJECT_WORDS_IDENTITY_H */
