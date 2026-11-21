/* The spec of an object: what to build, in the terms of the format.
 *
 * A spec says which fields an object has and what they hold. Planning it
 * turns it into a head (the caps, the widths, the size), writing it turns the
 * head into bytes. Nothing here knows an arena: the doors that place an
 * object in an arena are in make.h. */
#ifndef PYMERGETIC_RXF_OBJECT_SPEC_H
#define PYMERGETIC_RXF_OBJECT_SPEC_H

#include "head.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct pymergetic_rxf_object_spec {
    uint64_t word_mask;  /* bit r: role r is set, its value stands in word[r] */
    uint64_t word[pymergetic_rxf_object_words_header_word_count];
    uint8_t has_type;
    uint64_t type;
    uint8_t has_name;
    const uint8_t *name;
    uint64_t name_len;
    uint8_t has_payload;
    const uint8_t *payload;
    uint64_t payload_len;
    uint8_t payload_by_type; /* the type gives the length: no length is stored */
    uint8_t has_context;
    const uint64_t *context;
    uint64_t context_words;
} pymergetic_rxf_object_spec_t;

/* an empty spec: no type, no name, no payload, no context, no words */
void pymergetic_rxf_object_spec_init(pymergetic_rxf_object_spec_t *spec);

/* set a word role of the spec */
int32_t pymergetic_rxf_object_spec_word(
    pymergetic_rxf_object_spec_t *spec,
    pymergetic_rxf_object_words_header_word_t role, uint64_t value);

/* turn a spec into a head: the caps bytes, the widths, the size */
int32_t pymergetic_rxf_object_spec_plan(
    const pymergetic_rxf_object_spec_t *spec, pymergetic_rxf_object_head_t *head);

/* write a spec at `at` (`avail` bytes may be written): the size, or a
 * negative status; the head of what was written is answered in `head` */
int64_t pymergetic_rxf_object_spec_write(
    uint8_t *at, uint64_t avail, const pymergetic_rxf_object_spec_t *spec,
    pymergetic_rxf_object_head_t *head);

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_OBJECT_SPEC_H */
