/* The magic word: is this an RXF object at all? (object.words.header.magic)
 *
 * THE MAGIC IS A CAPABILITY: an object carries the word only when its bit is set. No
 * kind sets it but the root; a kind that must be recognisable anywhere - an object at
 * the edge of a region, a stream's frame - takes the bit, and the word becomes the
 * first of its body's words.
 *
 * THE MAGICS live here, as constants: one per thing that must be recognisable, each a
 * readable word whose bytes spell what it is - "rxf0bj!" is the object's own. */
#ifndef PYMERGETIC_RXF_OBJECT_WORDS_HEADER_MAGIC_H
#define PYMERGETIC_RXF_OBJECT_WORDS_HEADER_MAGIC_H

#include "../../../id/__init__.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* the object magic: "rxf0bj!" as a little-endian word */
#define PYMERGETIC_RXF_OBJECT_WORDS_HEADER_MAGIC_OBJECT 0x216a6230667872ull

/* the constants as functions, for the reader who asks a word what it is:
 * pymergetic_rxf_object_words_header_magic_object is pymergetic.rxf.object.words.header.magic.object. The magic is a
 * CAPABILITY (object.words.header.magic): an object carries the word only when its bit is set -
 * the root sets it today - THE ONE THING that must be recognisable anywhere. */

uint64_t pymergetic_rxf_object_words_header_magic_object(void); /* the magic the word answers, where the object has the bit at all */

typedef struct pymergetic_rxf_magic {
    uint64_t magic; /* one of the PYMERGETIC_RXF_MAGIC_* constants */
} pymergetic_rxf_object_words_header_magic_t;

/* the magic word's accessor - NAMES and SHAPES only, no bodies:
 * pymergetic_rxf_object_words_header_magic_is is pymergetic.rxf.object.words.header.magic.is. NOT every object has the word:
 * the magic is a capability like any other (object.words.header.magic): a thing takes it when
 * it must be recognisable anywhere - the band's edge, before all else. An
 * object without the bit has no magic word at all, and magic_is answers 0 for it. */

int pymergetic_rxf_object_words_header_magic_is(
    pymergetic_rxf_id_t object); /* 1: the word answers PYMERGETIC_RXF_OBJECT_WORDS_HEADER_MAGIC_OBJECT,
                                    0: another magic or no magic word at all */

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_OBJECT_WORDS_HEADER_MAGIC_H */
