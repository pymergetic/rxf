/* pymergetic.rxf.intrinsic.core.make — write an object: gate,
 * caps, prefix, words, section placement.
 *
 * The job (docs/specs/architecture/intrinsics.md — Object
 * doors): the writer side of measure. A spec says what the object
 * carries; make writes the bytes: the header (gate, extension,
 * caps in number order), the small fields in prefix walk order,
 * the words in bit order, then payload, name, trash — everything
 * at the place a reader derives (docs/specs/architecture/object/
 * index.md). Section placement is alloc.make's job (Stage 6);
 * make answers the bytes.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_CORE_MAKE_H
#define PYMERGETIC_RXF_INTRINSIC_CORE_MAKE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* What one word of the object says: the caps bit that switches it
 * on (caps byte k, bit mask) and its value. Up to
 * MAKE_MAX_WORDS entries, in bit order. */
#define PYMERGETIC_RXF_INTRINSIC_CORE_MAKE_MAX_WORDS 32

/* The length fields: exactly one of short/long, or off. */
typedef struct {
    uint64_t type_face;  /* the id, when face_is_set */
    uint64_t type_impl;  /* the id, when impl_is_set */
    unsigned face_is_set : 1; /* type.face rides the prefix */
    unsigned impl_is_set : 1; /* type.impl rides the prefix */
    unsigned size_short : 1;   /* size.short: 1 byte in the prefix */
    unsigned size_long : 1;    /* size.long: 8 bytes in the prefix */
    unsigned payload_short : 1; /* payload.short: 1-byte count */
    unsigned payload_long : 1;  /* payload.long: 8-byte count */
    unsigned trash_short : 1;  /* trash.short: 1-byte count */
    unsigned trash_long : 1;    /* trash.long: 8-byte count */
    unsigned name_len_is_set : 1; /* name_len: 1 byte in the prefix */
    const uint8_t *payload;      /* payload bytes, when a payload field is set */
    size_t payload_bytes;        /* how many payload bytes */
    const uint8_t *name;         /* name bytes, when name_len_is_set */
    size_t name_bytes;           /* how many name bytes */
    size_t trash_bytes;          /* trash is zero bytes make writes */
} pymergetic_rxf_intrinsic_core_make_len_t;

/* The words: caps byte k (1..7), bit mask, value. */
typedef struct {
    unsigned caps_k; /* the caps byte's number, 1..7 */
    uint8_t bit;     /* the bit mask inside that byte */
    uint64_t value;  /* the word's value */
} pymergetic_rxf_intrinsic_core_make_word_t;

/* The object spec. */
typedef struct {
    pymergetic_rxf_intrinsic_core_make_len_t len; /* the length fields */
    pymergetic_rxf_intrinsic_core_make_word_t words[PYMERGETIC_RXF_INTRINSIC_CORE_MAKE_MAX_WORDS]; /* the caps words, bit order */
    size_t nwords; /* how many words the spec carries */
    /* the pair lists the counts produce (bit-map.md): inherit
     * Face+Impl pairs, include ids, binary pairs, alias pairs.
     * The caller fills the count words in words[] and hands the
     * raw list bytes here; make lays them after the last word. */
    const uint8_t *pairs;      /* the raw pair-list bytes, laid after the last word */
    size_t pairs_bytes;        /* how many pair-list bytes */
} pymergetic_rxf_intrinsic_core_make_t;

/* Measure the bytes make will write: the whole object, padded to
 * a multiple of 8. Returns 0 on success; -1 when the spec is
 * invalid (both bits of a length pair, too many words). */
int pymergetic_rxf_intrinsic_core_make_measure(
    const pymergetic_rxf_intrinsic_core_make_t *spec, size_t *out_len
);

/* Write the object into dst (room for make_measure bytes).
 * Returns 0 on success; -1 when the spec is invalid. The gate is
 * written unlocked; the caller takes the lock when the object is
 * in a living band. */
int pymergetic_rxf_intrinsic_core_make_write(
    const pymergetic_rxf_intrinsic_core_make_t *spec, uint8_t *dst, size_t dst_len
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::core {
using make_len_t = pymergetic_rxf_intrinsic_core_make_len_t;
using make_word_t = pymergetic_rxf_intrinsic_core_make_word_t;
using make_t = pymergetic_rxf_intrinsic_core_make_t;

static inline int make_measure(const make_t &spec, size_t &out_len) {
    return pymergetic_rxf_intrinsic_core_make_measure(&spec, &out_len);
}
static inline int make_write(const make_t &spec, uint8_t *dst, size_t dst_len) {
    return pymergetic_rxf_intrinsic_core_make_write(&spec, dst, dst_len);
}
} /* namespace pymergetic::rxf::intrinsic::core */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_CORE_MAKE_H */
