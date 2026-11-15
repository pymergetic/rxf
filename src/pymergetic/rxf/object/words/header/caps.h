/* The RXF object's caps: one word of capability bits, one bit per word of the object.
 *
 * Every bit names ONE word of the object, in the order the words follow the caps.
 * What an object holds is exactly what its header says, word for word. Where the payload
 * starts is counting the set bits and multiplying by 8.
 *
 * THE OCTETS: the 64 bits are eight groups of eight, one byte per group. Each group
 * fills its octet from the bottom and keeps the rest as ITS OWN RESERVE - a group
 * grows inside its byte and never moves another group's word:
 *
 *   octet 0 (0..7)    object.words.header.*   the object's own: the map (caps), the
 *                                       question (magic), the write set (lock),
 *                                       the two lengths (context, payload)
 *   octet 1 (8..15)   object.words.alloc.*    the allocator's words: weight, span, the anchors
 *   octet 2 (16..23)  object.words.identity.* the identity block: who (me), what
 *                                       (type), the circle (prev, next), the name
 *   octet 3 (24..31)  object.words.ring.*     the ring: this object's place among siblings
 *   octet 4 (32..39)  object.words.hold.*     the held children: head and count
 *   octet 5 (40..47)  object.words.version.*  current, back, prev, next: the reader's
 *                                       foothold and the two ways
 *   octet 6 (48..55)  object.words.acl.*      who may touch this object
 *   octet 7 (56..63)  free                   the world's reserve
 *
 * The names carry the module path, so the bit, its group and its place belong together -
 * one folder per group under words/, one octet per group in the map. */
#ifndef PYMERGETIC_RXF_OBJECT_WORDS_HEADER_CAPS_H
#define PYMERGETIC_RXF_OBJECT_WORDS_HEADER_CAPS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    /* object.words.header.caps: the caps THEMSELVES - always set, the first word of every object. An
     * object's size is the set bits times 8, this bit included: the caps describe
     * themselves, no +1. A word without this bit set is not an object. */
    pymergetic_rxf_object_words_header_caps         = 1ull << 0, /* the caps, always set */

    /* object.words.header.magic: the question - worth reading only after the reader knows this is an
     * RXF object */
    pymergetic_rxf_object_words_header_magic        = 1ull << 1, /* the magic word (words/header/magic.h): is this one of ours? */

    /* object.words.header.lock: coordination between carriers - the word an action takes over its
     * write set (docs/38 11). A HEADER word, beside the caps and the magic: it is the
     * object's own, not the band's and not the tree's. */
    pymergetic_rxf_object_words_header_lock         = 1ull << 2, /* the lock word */

    /* object.words.header.context: THE OBJECT'S CONTEXT. The word this bit
     * names IS THE LENGTH, in words: how many words of the object's OWN header
     * follow the model's words, before the payload. What only ONE kind of
     * object carries - the root's world (where the band begins, how big it
     * is), a firmware's boot words, a platform's registers - rides as the
     * object's own header, and this length word says it. 0 is allowed: the
     * bit set, the caps present and the context empty. The length word is the LAST
     * word of the object: its place is its content's place. */
    pymergetic_rxf_object_words_header_context         = 1ull << 3, /* the context's word count (0: empty) */

    /* object.words.header.payload: the object's own bytes. The word this bit
     * names IS THE LENGTH: how many payload bytes follow the words - and 0 is
     * allowed (a payload that is present and empty). The payload bytes begin
     * where the last word ends: the length word is the last word. */
    pymergetic_rxf_object_words_header_payload         = 1ull << 4, /* the payload's byte count (0: empty) */

    /* object.words.alloc.*: THE ALLOCATOR'S WORDS (words/alloc/alloc.h) - one capability per
     * word, and every ABSENCE has a law, so no object pays for a word the band does
     * not ask of it:
     *   weight absent .. low: the packer resolves the class over the container
     *   span absent   .. the occupied words are the object's own - the caps and the
     *                    payload word say them, no slack rides at the object
     *   prev absent   .. packed dense: the predecessor ends where this object begins
     *   next absent   .. packed dense: the successor begins where this object ends
     * The words speak WORD OFFSETS, the memory layer's only language - never ids:
     * the identity resolves THROUGH the allocator, never inside it. */
    pymergetic_rxf_object_words_alloc_weight = 1ull << 8, /* the packer's weight: the higher, the further forward it belongs */
    pymergetic_rxf_object_words_alloc_span   = 1ull << 9, /* the words this object occupies, growth slack included */
    pymergetic_rxf_object_words_alloc_prev   = 1ull << 10, /* the predecessor's word offset - an anchor over a gap */
    pymergetic_rxf_object_words_alloc_next   = 1ull << 11, /* the successor's word offset - an anchor over a gap */

    /* object.words.identity.*: THE IDENTITY BLOCK - who, what, where - A NODE'S OWN. The
     * chain (me, prev, next) is the band of the NODES: a module, a class, the
     * root - the things a naked handle must reach. THE RING MEMBER CARRIES NO
     * BLOCK: its existence is its place in the parent's ring (object.words.ring.*),
     * and its type rides alone (the type word is in every object, words/identity/identity.h).
     * The me word (who lives here) is the EXISTENCE CHECK: the chain walk and
     * every stale probe read it first - only a living me is worth a type. The
     * NAME word (how I am called in my parent) belongs here too: it answers
     * "who am I in the tree" like me and type do - the hold says children,
     * never names. The chain threads THE NODES: the root's me is 0, its next
     * word is the mint (the next id to hand out). FREED UNLINKS: a released
     * node is cut from the chain and its head smashed - a stale id is never
     * found, loudly. The words have NAMES: */
    pymergetic_rxf_object_words_identity_me          = 1ull << 16, /* who lives here: my own id (the existence check) - nodes only */
    pymergetic_rxf_object_words_identity_type        = 1ull << 17, /* the type object that says what this is - in every object */
    pymergetic_rxf_object_words_identity_prev        = 1ull << 18, /* the predecessor on the node chain - nodes only */
    pymergetic_rxf_object_words_identity_next        = 1ull << 19, /* the successor on the node chain - nodes only */
    pymergetic_rxf_object_words_identity_name        = 1ull << 20, /* the name object this is known by in its parent - the tree's own word for it */

    /* object.words.ring.*: the ring - this object's place in its parent's children */
    pymergetic_rxf_object_words_ring_parent = 1ull << 24, /* the containing object */
    pymergetic_rxf_object_words_ring_prev   = 1ull << 25, /* the previous sibling */
    pymergetic_rxf_object_words_ring_next   = 1ull << 26, /* the next sibling */

    /* object.words.hold.*: the children this object holds - the parent's view
     * of its ring (the child's ring words are the same ring seen from the
     * child). The count is a CACHE: the ring is the truth, whoever links or
     * unhooks keeps it current. The NAME lives with the identity (bit 20):
     * the hold says children, never names. */
    pymergetic_rxf_object_words_hold_head    = 1ull << 32, /* this object's first child */
    pymergetic_rxf_object_words_hold_count   = 1ull << 33, /* cached: how many children the ring holds */

    /* object.version: current, back, prev, next - the reader's foothold. A
     * reader holds CURRENT first (the version it read at), reads, and
     * repeats when the word moved; a writer writes the change, then moves
     * current. BACK answers the undo, PREV the version before the change
     * (the history), NEXT the redo (the way forward): the directions in
     * chronological order, back to next. The words have NAMES, not numbers: */
    pymergetic_rxf_object_words_version_current = 1ull << 40, /* the version the reader holds - asked first */
    pymergetic_rxf_object_words_version_back    = 1ull << 41, /* the version to fall back to (the undo's answer) */
    pymergetic_rxf_object_words_version_next    = 1ull << 42, /* the version to move forward to (the redo's answer) */
    pymergetic_rxf_object_words_version_prev    = 1ull << 43, /* the version before the change */

    /* object.acl: who may touch this object. The words have NAMES: */
    pymergetic_rxf_object_words_acl_allow       = 1ull << 48, /* who may read or write */
    pymergetic_rxf_object_words_acl_deny        = 1ull << 49, /* who is refused, and why */

    /* octets 1..7: every group fills its byte from the bottom; the groups' reserves and the world's (56..63) stay free */
} pymergetic_rxf_object_words_header_cap_t;

/* The cap word's width: the values are u64; a plain enum carries them, and the word is
 * this typedef - fixed at 64 bits wherever the caps go. */
typedef uint64_t pymergetic_rxf_object_words_header_cap_word_t;

/* The bit work, as doors - one per law the words follow. A macro is not a door, and
 * neither is an operator: these are the C answers the .hpp forwards to. */

static inline pymergetic_rxf_object_words_header_cap_word_t pymergetic_rxf_object_words_header_caps_or(
    pymergetic_rxf_object_words_header_cap_word_t a, pymergetic_rxf_object_words_header_cap_word_t b) {
    return a | b;
}

static inline pymergetic_rxf_object_words_header_cap_word_t pymergetic_rxf_object_words_header_caps_and(
    pymergetic_rxf_object_words_header_cap_word_t a, pymergetic_rxf_object_words_header_cap_word_t b) {
    return a & b;
}

static inline int pymergetic_rxf_object_words_header_caps_has(
    pymergetic_rxf_object_words_header_cap_word_t word, pymergetic_rxf_object_words_header_cap_word_t bit) {
    return (word & bit) != 0;
}

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_OBJECT_WORDS_HEADER_CAPS_H */
