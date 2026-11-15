/* The RXF object: words, and the first word says which words follow.
 *
 * THE CAPS ARE THEMSELVES A CAPABILITY (bit 0, always set): an object is nothing but a
 * row of words, and the first word - the CAPS - names the row, itself included. The
 * size of an object is therefore the set bits times 8: the count covers the caps
 * because the caps are one of the words. A word whose bit 0 is not set is not an
 * object.
 *
 * THE WORDS follow the caps inline, one uint64 per set bit, in bit order - the words
 * of the body. They live in words/, one file per thing (ring.h, hold.h, ...): the
 * READER'S structs over the words. Not a second format - handles with names.
 *
 * ONE OBJECT, NO SECOND LAYOUT: there is no ready-thing struct that lays an
 * object's words out again. A KIND is its caps constant plus its doors (and,
 * where it owns words no other kind carries, a typed view over its context):
 * the doors below are the ONE reader every kind shares - a group's words are
 * reached through the object's own caps, never through a per-kind struct. A
 * group whose bit is not set is NOT in the object, and its door answers none.
 *
 * Every reference is one 64-bit id (id/__init__.h), on every platform including the
 * 32-bit ones: an id is not an address, so its width never follows the seat.
 */
#ifndef PYMERGETIC_RXF_OBJECT_H
#define PYMERGETIC_RXF_OBJECT_H

#include "../id/__init__.h"
#include "words/header/caps.h"
#include "words/header/context.h"
#include "words/header/magic.h"
#include "words/alloc/alloc.h"
#include "words/identity/identity.h"
#include "words/ring/ring.h"
#include "words/hold/hold.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The object's first word, and the only one every object has: the CAPS. They name
 * the words that follow - themselves included, through bit 0. */
typedef struct pymergetic_rxf_object {
    pymergetic_rxf_object_words_header_cap_word_t caps; /* the caps: one bit per word, this word included */
} pymergetic_rxf_object_t;

/* The words' laws, as functions (a macro is not a door): the set bits count them, the
 * header among them; one bit is one uint64, the payload bit's word (the length)
 * included when it is set. THE ORDER OF THE TAIL: the caps-counted words first,
 * then the CONTEXT words (as many as the context word's count says), then the
 * payload bytes (as many as the payload word's count says) - the context first,
 * the data behind it. The payload offset therefore needs the context count: the
 * caps alone say the words, not the context that rides between them and the data. */

static inline uint64_t pymergetic_rxf_object_words_bytes(
    pymergetic_rxf_object_words_header_cap_word_t caps) {
    return 8 * (uint64_t)__builtin_popcountll((unsigned long long)caps);
}

static inline int pymergetic_rxf_object_has_payload(
    pymergetic_rxf_object_words_header_cap_word_t caps) {
    return (caps & pymergetic_rxf_object_words_header_payload) != 0;
}

/* has a context at all? the bit set means the length word rides among the
 * words - the count it says may be 0 (present and empty) */
static inline int pymergetic_rxf_object_has_context(
    pymergetic_rxf_object_words_header_cap_word_t caps) {
    return (caps & pymergetic_rxf_object_words_header_context) != 0;
}

/* the context words begin: right behind the caps-counted words */
static inline uint64_t pymergetic_rxf_object_words_header_context_offset(
    pymergetic_rxf_object_words_header_cap_word_t caps) {
    return 8 * (uint64_t)__builtin_popcountll((unsigned long long)caps);
}

/* how many bytes the context takes - THE OBJECT'S OWN ANSWER: its length word
 * sits at its bit's place and counts WORDS; the band speaks bytes, the *8 is
 * the law. 0 when the bit is not set: no context at all. THE PLACE: the body
 * begins 8 bytes behind the caps (the caps' own word), and the caps' bit 0
 * is excluded from the count - the mask counts the body words before the
 * context word. */
static inline uint64_t pymergetic_rxf_object_words_header_context_bytes(
    const pymergetic_rxf_object_t *object) {
    const pymergetic_rxf_object_words_header_cap_word_t caps = object->caps;
    if (!pymergetic_rxf_object_has_context(caps)) {
        return 0;
    }
    const uint64_t *word = (const uint64_t *)object
        + 1 /* the caps' own word: the body begins behind it */
        + (uint64_t)__builtin_popcountll((unsigned long long)(caps & (pymergetic_rxf_object_words_header_context - 1) & ~pymergetic_rxf_object_words_header_caps));
    return (*word) * 8;
}

/* how many bytes the payload takes - THE OBJECT'S OWN ANSWER: its length word
 * sits at its bit's place and counts BYTES already. 0 when the bit is not
 * set: no payload at all. THE BAND IS WORDS: the length word counts the
 * WORD-ROUNDED bytes - the walk steps whole words; the TRUE length is the
 * type's business (a string's reader knows the text ends at the type's law),
 * the band only needs the footprint. */
static inline uint64_t pymergetic_rxf_object_words_header_payload_bytes(
    const pymergetic_rxf_object_t *object) {
    const pymergetic_rxf_object_words_header_cap_word_t caps = object->caps;
    if (!pymergetic_rxf_object_has_payload(caps)) {
        return 0;
    }
    const uint64_t *word = (const uint64_t *)object
        + 1 /* the caps' own word: the body begins behind it */
        + (uint64_t)__builtin_popcountll((unsigned long long)(caps & (pymergetic_rxf_object_words_header_payload - 1) & ~pymergetic_rxf_object_words_header_caps));
    return (*word + 7) & ~(uint64_t)7; /* word-rounded: the band is words */
}

static inline uint64_t pymergetic_rxf_object_words_header_payload_offset(
    pymergetic_rxf_object_words_header_cap_word_t caps, uint64_t context_words) {
    return 8 * (uint64_t)__builtin_popcountll((unsigned long long)caps) + 8 * context_words;
}

/* the object's WHOLE footprint: the caps-counted words, the context bytes,
 * the payload bytes - the number the allocator carves and alloc.span says.
 * The three parts are the three measures of the tail, added up. */
static inline uint64_t pymergetic_rxf_object_whole_bytes(
    pymergetic_rxf_object_words_header_cap_word_t caps, uint64_t context_words,
    uint64_t payload_bytes) {
    return pymergetic_rxf_object_words_header_payload_offset(caps, context_words) + payload_bytes;
}

/* the object's whole footprint, read from its OWN words: the kernel law
 * above fed by the object's two length doors - the one call the allocator
 * and the packer make. */
static inline uint64_t pymergetic_rxf_object_bytes(
    const pymergetic_rxf_object_t *object) {
    return pymergetic_rxf_object_words_bytes(object->caps)
         + pymergetic_rxf_object_words_header_context_bytes(object)
         + pymergetic_rxf_object_words_header_payload_bytes(object);
}

/* THE GROUP DOORS: a group's words, reached through the object's own caps -
 * the set bits strictly below the group's first word, the header's own bit
 * excluded (the body begins 8 bytes behind the caps). THE LAW: the door
 * answers a live view only when the bit stands - a group whose bit is not
 * set is not in the object, and reading where it would be lands on the NEXT
 * group's words (the popcount skips the absent group, it does not reserve
 * its place). The unchecked doors are for the hot paths that KNOW the kind
 * (the scan, the carve); every reader that asks a stranger calls the
 * checked sibling, which answers 0 when the group is absent. */
static inline uint64_t pymergetic_rxf_object_before(
    const pymergetic_rxf_object_t *object,
    pymergetic_rxf_object_words_header_cap_word_t group) {
    return 8 + 8 * (uint64_t)__builtin_popcountll(
        (unsigned long long)(object->caps & (group - 1)
            & ~pymergetic_rxf_object_words_header_caps));
}

/* the magic word: the question at the edge - none when the bit stands not */
static inline pymergetic_rxf_object_words_header_magic_t *
pymergetic_rxf_object_magic_at(
    const pymergetic_rxf_object_t *object) {
    return (pymergetic_rxf_object_words_header_magic_t *)
        ((uint8_t *)object + pymergetic_rxf_object_before(
            object, pymergetic_rxf_object_words_header_magic));
}

/* the alloc words: the band's asks - none when the bits stand not */
static inline pymergetic_rxf_object_words_alloc_t *
pymergetic_rxf_object_alloc_at(
    const pymergetic_rxf_object_t *object) {
    return (pymergetic_rxf_object_words_alloc_t *)
        ((uint8_t *)object + pymergetic_rxf_object_before(
            object, pymergetic_rxf_object_words_alloc_weight));
}

/* the identity block: who, what, the circle - none when the bits stand not */
static inline pymergetic_rxf_object_words_identity_t *
pymergetic_rxf_object_identity_at(
    const pymergetic_rxf_object_t *object) {
    return (pymergetic_rxf_object_words_identity_t *)
        ((uint8_t *)object + pymergetic_rxf_object_before(
            object, pymergetic_rxf_object_words_identity_me));
}

static inline pymergetic_rxf_object_words_identity_t *
pymergetic_rxf_object_identity_at_or_null(
    const pymergetic_rxf_object_t *object) {
    if ((object->caps & pymergetic_rxf_object_words_identity_me) == 0) {
        return 0; /* no bit, no block - the law, answered loudly */
    }
    return pymergetic_rxf_object_identity_at(object);
}

/* the ring words: the place among siblings - none when the bits stand not */
static inline pymergetic_rxf_object_words_ring_t *
pymergetic_rxf_object_ring_at(
    const pymergetic_rxf_object_t *object) {
    return (pymergetic_rxf_object_words_ring_t *)
        ((uint8_t *)object + pymergetic_rxf_object_before(
            object, pymergetic_rxf_object_words_ring_parent));
}

static inline pymergetic_rxf_object_words_ring_t *
pymergetic_rxf_object_ring_at_or_null(
    const pymergetic_rxf_object_t *object) {
    if ((object->caps & pymergetic_rxf_object_words_ring_parent) == 0) {
        return 0; /* no bit, no ring - the law, answered loudly */
    }
    return pymergetic_rxf_object_ring_at(object);
}

/* the hold words: the children this object holds - none when the bits stand not */
static inline pymergetic_rxf_object_words_hold_t *
pymergetic_rxf_object_hold_at(
    const pymergetic_rxf_object_t *object) {
    return (pymergetic_rxf_object_words_hold_t *)
        ((uint8_t *)object + pymergetic_rxf_object_before(
            object, pymergetic_rxf_object_words_hold_head));
}

static inline pymergetic_rxf_object_words_hold_t *
pymergetic_rxf_object_hold_at_or_null(
    const pymergetic_rxf_object_t *object) {
    if ((object->caps & pymergetic_rxf_object_words_hold_head) == 0) {
        return 0; /* no bit, no hold - the law, answered loudly */
    }
    return pymergetic_rxf_object_hold_at(object);
}

/* THE CONTEXT WORDS: a kind's own, behind the model's words - where they
 * begin (their length word says how many follow). NULL when the bit stands
 * not; the caller casts to the kind's own view (the root's world). */
static inline void *pymergetic_rxf_object_context_at(
    const pymergetic_rxf_object_t *object) {
    if ((object->caps & pymergetic_rxf_object_words_header_context) == 0) {
        return 0; /* no bit, no context - the law, answered loudly */
    }
    return (uint8_t *)object
        + pymergetic_rxf_object_words_header_context_offset(object->caps);
}

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_OBJECT_H */
