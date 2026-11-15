/* The payload: the object's own bytes.
 * (object.words.header.payload - the word the bit names IS the length)
 *
 * How many payload bytes follow the words. 0 is allowed and means a payload that is
 * present and empty; the bit not set means the object has no payload word at all. */
#ifndef PYMERGETIC_RXF_OBJECT_WORDS_HEADER_PAYLOAD_H
#define PYMERGETIC_RXF_OBJECT_WORDS_HEADER_PAYLOAD_H

#include "../../../id/__init__.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct pymergetic_rxf_payload {
    uint64_t bytes; /* how many payload bytes follow the words (0: empty) */
} pymergetic_rxf_object_words_header_payload_t;

/* The operations on the word - NAMES and SHAPES only, no bodies. A name reads as its
 * path: pymergetic_rxf_object_words_header_payload_set is pymergetic.rxf.object.words.header.payload.set. */

void pymergetic_rxf_object_words_header_payload_set(
    pymergetic_rxf_id_t object, const void *bytes, uint64_t count); /* sets the length word too */

const void *pymergetic_rxf_object_words_header_payload_of(
    pymergetic_rxf_id_t object); /* the bytes behind the length word, or 0 when no bit */

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_OBJECT_WORDS_HEADER_PAYLOAD_H */
