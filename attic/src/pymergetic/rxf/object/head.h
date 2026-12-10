/* The head of an object: what its first bytes say, read once.
 *
 * Reading the prefix (byte 0, the caps bytes, the type, the lengths) gives
 * everything the rest follows from: which words there are, where the context,
 * the payload and the name stand, and how big the whole object is. The size
 * laws of docs/specs/proposed/architecture/arena-bytes.md live here and only here:
 *
 *   prefix   byte 0, the caps bytes the gate names, the type, the lengths
 *            (name, context, payload), padded to 8 when words follow
 *   words    8 bytes for every set word role, in the order of the roles
 *   context  as many words as the context length says
 *   payload  as many bytes as its length says
 *   name     as many bytes as the name length says
 *   the whole object is padded to a multiple of 8, with zero bytes */
#ifndef PYMERGETIC_RXF_OBJECT_HEAD_H
#define PYMERGETIC_RXF_OBJECT_HEAD_H

#include "words/header/caps.h"

#include <stdint.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* what a door answers: 0 is fine, the others say what is wrong */
typedef enum {
    pymergetic_rxf_object_status_ok = 0,
    pymergetic_rxf_object_status_anchor = 1,        /* no anchor bit: not an object */
    pymergetic_rxf_object_status_truncated = 2,     /* the bytes end inside the object */
    pymergetic_rxf_object_status_reserved = 3,      /* a caps bit that names nothing */
    pymergetic_rxf_object_status_type = 4,          /* more than one type width bit */
    pymergetic_rxf_object_status_payload_width = 5, /* a bad payload length width */
    pymergetic_rxf_object_status_length_unknown = 6, /* the type gives no length */
    pymergetic_rxf_object_status_invalid = 7,       /* the spec asks what the format cannot say */
    pymergetic_rxf_object_status_no_space = 8,      /* the arena is full */
    pymergetic_rxf_object_status_missing = 9,       /* no such object, no such word */
    pymergetic_rxf_object_status_padding = 10       /* a padding byte is not zero */
} pymergetic_rxf_object_status_t;

typedef struct pymergetic_rxf_object_head {
    uint8_t caps[PYMERGETIC_RXF_OBJECT_WORDS_HEADER_CAPS_BYTES]; /* by number, 0 where absent */
    uint8_t caps_count;     /* caps bytes stored, byte 0 included */
    uint8_t type_width;     /* 0 (no type), 1, 2, 4 or 8 bytes */
    uint8_t has_name;
    uint8_t name_len;
    uint8_t has_context;
    uint8_t context_len;    /* in words */
    uint8_t has_payload;
    uint8_t payload_width;  /* 0: the type gives the length, else 1, 2, 4 or 8 */
    uint8_t prefix_len;     /* the prefix, before the padding */
    uint8_t word_count;     /* how many word roles are set */
    uint64_t type;
    uint64_t payload_len;
    uint64_t word_mask;     /* bit r is set when role r is set */
    uint64_t words_at;      /* from the start of the object */
    uint64_t context_at;
    uint64_t payload_at;
    uint64_t name_at;
    uint64_t size;          /* the whole object, a multiple of 8 */
} pymergetic_rxf_object_head_t;

/* read the head of the object at `at`, `avail` bytes may be read */
int32_t pymergetic_rxf_object_head_read(
    const uint8_t *at, uint64_t avail, pymergetic_rxf_object_head_t *head);

/* work out the positions and the size from the caps, the type and the lengths
 * the head already carries (the reader and the spec both call it) */
void pymergetic_rxf_object_head_layout(pymergetic_rxf_object_head_t *head);

/* the padding bytes of an object are all zero: 0, or the padding status */
int32_t pymergetic_rxf_object_head_padding_clean(
    const uint8_t *at, const pymergetic_rxf_object_head_t *head);

/* where a word role stands, from the start of the object; 0 when it is not set */
uint64_t pymergetic_rxf_object_head_word_at(
    const pymergetic_rxf_object_head_t *head,
    pymergetic_rxf_object_words_header_word_t role);

/* read a word role of the object at `object` */
static inline int32_t pymergetic_rxf_object_word_get(
    const uint8_t *object, const pymergetic_rxf_object_head_t *head,
    pymergetic_rxf_object_words_header_word_t role, uint64_t *value) {
    uint64_t at = pymergetic_rxf_object_head_word_at(head, role);
    if (at == 0) {
        return pymergetic_rxf_object_status_missing;
    }
    memcpy(value, object + at, sizeof(*value));
    return pymergetic_rxf_object_status_ok;
}

/* write a word role of the object at `object` */
static inline int32_t pymergetic_rxf_object_word_set(
    uint8_t *object, const pymergetic_rxf_object_head_t *head,
    pymergetic_rxf_object_words_header_word_t role, uint64_t value) {
    uint64_t at = pymergetic_rxf_object_head_word_at(head, role);
    if (at == 0) {
        return pymergetic_rxf_object_status_missing;
    }
    memcpy(object + at, &value, sizeof(value));
    return pymergetic_rxf_object_status_ok;
}

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_OBJECT_HEAD_H */
