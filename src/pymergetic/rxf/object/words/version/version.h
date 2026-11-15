/* The versions: current, back, next, prev.
 * (object.words.version.current/back/next/prev)
 *
 * CURRENT is the word every reader asks first: a reader holds it, reads, and
 * repeats when the word moved; a writer writes the change, then moves it.
 * BACK answers the undo, PREV the version before the change (the history),
 * NEXT the redo (the way forward): the directions in chronological order,
 * back to next. The words have names, not numbers: what
 * "moved" means is the carrier's to define - the words are the reader's
 * foothold, not a policy. */
#ifndef PYMERGETIC_RXF_OBJECT_WORDS_VERSION_H
#define PYMERGETIC_RXF_OBJECT_WORDS_VERSION_H

#include "../../../id/__init__.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct pymergetic_rxf_version {
    uint64_t current; /* the version the reader holds - asked first, the group's question */
    uint64_t back;    /* the version to fall back to (the undo's answer) */
    uint64_t prev;    /* the version before the change (the history word) */
    uint64_t next;    /* the version to move forward to (the redo's answer) */
} pymergetic_rxf_object_words_version_t;

/* the version words' accessors - NAMES and SHAPES only, no bodies:
 * pymergetic_rxf_object_words_version_hold is pymergetic.rxf.object.words.version.hold.
 * A READER holds (version_hold), reads, and repeats while (version_moved);
 * a WRITER writes the change, then ends (version_end); the undo/redo pair
 * answers the two directions of movement. */

uint64_t pymergetic_rxf_object_words_version_hold(
    uint8_t *arena, pymergetic_rxf_id_t object); /* the current version, as the reader found it */

int pymergetic_rxf_object_words_version_moved(
    uint8_t *arena, pymergetic_rxf_id_t object, uint64_t held); /* 1: repeat the read, 0: the answer holds */

void pymergetic_rxf_object_words_version_end(
    uint8_t *arena, pymergetic_rxf_id_t object); /* the writer wrote the change: current moves,
                                    back keeps the undo's answer, next the redo's */

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_OBJECT_WORDS_VERSION_H */
