/* The object's context: the words of ONE kind of object.
 * (object.words.header.context)
 *
 * The caps name the words EVERY object may carry; what only one kind carries
 * - the root's world, a firmware's boot words, a platform's registers - rides
 * as the object's OWN context between the model's words and the payload. This
 * is the length word that says them: THE WORD IS THE COUNT, in words. 0 is
 * allowed - the bit set, the header present and empty. */
#ifndef PYMERGETIC_RXF_OBJECT_WORDS_HEADER_CONTEXT_H
#define PYMERGETIC_RXF_OBJECT_WORDS_HEADER_CONTEXT_H

#include "../../../id/__init__.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct pymergetic_rxf_context {
    uint64_t words; /* the context's word count (0: empty) */
} pymergetic_rxf_object_words_header_context_t;

/* the context's accessors - NAMES and SHAPES only, no bodies:
 * pymergetic_rxf_object_words_header_context_of is pymergetic.rxf.object.words.header.context.of.
 * Every object answers its own header's size; what the words MEAN is the
 * owner's to define (the root's world, a firmware's boot words). */

uint64_t pymergetic_rxf_object_words_header_context_of(
    pymergetic_rxf_id_t object); /* the context's word count, 0 when no bit */

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_OBJECT_WORDS_HEADER_CONTEXT_H */
