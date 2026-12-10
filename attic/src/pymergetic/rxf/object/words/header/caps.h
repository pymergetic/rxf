/* The caps map of the byte band: which caps byte, which bit, what it switches.
 * (docs/specs/proposed/architecture/arena-bytes.md is the design, this file is its one
 * source in code.)
 *
 * An object starts with its caps. Byte 0 is the gate: bit 0 is the anchor
 * (byte 0 exists, so the object exists), bit n says that caps byte n exists.
 * The caps bytes that exist follow byte 0 in the order of their numbers. The
 * other bits switch fields:
 *
 *   byte 1   type width (4 bits, at most one), payload, ring.parent/prev/next
 *   byte 2   identity.me/prev/next, name_len, hold.head/count
 *   byte 3   alloc.weight/span/prev/next, magic, context, lock, alloc.reserve
 *   byte 4   version.current/back/prev/next, acl.allow/deny
 *   byte 5   payload length width (4 bits, at most one)
 *
 * Most fields are one word of 8 bytes: they are the word roles below, and the
 * words follow the prefix in the order of the roles. The exceptions are the
 * type (1, 2, 4 or 8 bytes in the prefix), the name length and the context
 * length (1 byte each, in the prefix), the payload length (stepwise, in the
 * prefix) and the payload and name bytes (at the end of the object). */
#ifndef PYMERGETIC_RXF_OBJECT_WORDS_HEADER_CAPS_H
#define PYMERGETIC_RXF_OBJECT_WORDS_HEADER_CAPS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* the caps bytes are numbered 0 to 7 */
#define PYMERGETIC_RXF_OBJECT_WORDS_HEADER_CAPS_BYTES 8

enum {
    /* byte 0: the gate */
    pymergetic_rxf_object_words_header_caps_0_anchor = 0x01,

    /* byte 1: the type width, the payload, the ring */
    pymergetic_rxf_object_words_header_caps_1_type_1 = 0x01,
    pymergetic_rxf_object_words_header_caps_1_type_2 = 0x02,
    pymergetic_rxf_object_words_header_caps_1_type_4 = 0x04,
    pymergetic_rxf_object_words_header_caps_1_type_8 = 0x08,
    pymergetic_rxf_object_words_header_caps_1_type_mask = 0x0F,
    pymergetic_rxf_object_words_header_caps_1_payload = 0x10,
    pymergetic_rxf_object_words_header_caps_1_ring_parent = 0x20,
    pymergetic_rxf_object_words_header_caps_1_ring_prev = 0x40,
    pymergetic_rxf_object_words_header_caps_1_ring_next = 0x80,

    /* byte 2: the identity, the name length, the hold */
    pymergetic_rxf_object_words_header_caps_2_identity_me = 0x01,
    pymergetic_rxf_object_words_header_caps_2_identity_prev = 0x02,
    pymergetic_rxf_object_words_header_caps_2_identity_next = 0x04,
    pymergetic_rxf_object_words_header_caps_2_name_len = 0x08,
    pymergetic_rxf_object_words_header_caps_2_hold_head = 0x10,
    pymergetic_rxf_object_words_header_caps_2_hold_count = 0x20,

    /* byte 3: the alloc words, the magic, the context, the lock, the reserve */
    pymergetic_rxf_object_words_header_caps_3_alloc_weight = 0x01,
    pymergetic_rxf_object_words_header_caps_3_alloc_span = 0x02,
    pymergetic_rxf_object_words_header_caps_3_alloc_prev = 0x04,
    pymergetic_rxf_object_words_header_caps_3_alloc_next = 0x08,
    pymergetic_rxf_object_words_header_caps_3_magic = 0x10,
    pymergetic_rxf_object_words_header_caps_3_context = 0x20,
    pymergetic_rxf_object_words_header_caps_3_lock = 0x40,
    pymergetic_rxf_object_words_header_caps_3_alloc_reserve = 0x80,

    /* byte 4: the version words and the acl words */
    pymergetic_rxf_object_words_header_caps_4_version_current = 0x01,
    pymergetic_rxf_object_words_header_caps_4_version_back = 0x02,
    pymergetic_rxf_object_words_header_caps_4_version_prev = 0x04,
    pymergetic_rxf_object_words_header_caps_4_version_next = 0x08,
    pymergetic_rxf_object_words_header_caps_4_acl_allow = 0x10,
    pymergetic_rxf_object_words_header_caps_4_acl_deny = 0x20,

    /* byte 5: the width of the payload length, none set: the type gives it */
    pymergetic_rxf_object_words_header_caps_5_payload_len_1 = 0x01,
    pymergetic_rxf_object_words_header_caps_5_payload_len_2 = 0x02,
    pymergetic_rxf_object_words_header_caps_5_payload_len_4 = 0x04,
    pymergetic_rxf_object_words_header_caps_5_payload_len_8 = 0x08,
    pymergetic_rxf_object_words_header_caps_5_payload_len_mask = 0x0F
};

/* the word roles: one per field that is one word of 8 bytes, in the order the
 * words follow the prefix (the caps byte first, the lowest bit first) */
typedef enum {
    pymergetic_rxf_object_words_header_word_ring_parent = 0,
    pymergetic_rxf_object_words_header_word_ring_prev,
    pymergetic_rxf_object_words_header_word_ring_next,
    pymergetic_rxf_object_words_header_word_identity_me,
    pymergetic_rxf_object_words_header_word_identity_prev,
    pymergetic_rxf_object_words_header_word_identity_next,
    pymergetic_rxf_object_words_header_word_hold_head,
    pymergetic_rxf_object_words_header_word_hold_count,
    pymergetic_rxf_object_words_header_word_alloc_weight,
    pymergetic_rxf_object_words_header_word_alloc_span,
    pymergetic_rxf_object_words_header_word_alloc_prev,
    pymergetic_rxf_object_words_header_word_alloc_next,
    pymergetic_rxf_object_words_header_word_magic,
    pymergetic_rxf_object_words_header_word_lock,
    pymergetic_rxf_object_words_header_word_alloc_reserve,
    pymergetic_rxf_object_words_header_word_version_current,
    pymergetic_rxf_object_words_header_word_version_back,
    pymergetic_rxf_object_words_header_word_version_prev,
    pymergetic_rxf_object_words_header_word_version_next,
    pymergetic_rxf_object_words_header_word_acl_allow,
    pymergetic_rxf_object_words_header_word_acl_deny,
    pymergetic_rxf_object_words_header_word_count /* not a role: how many there are */
} pymergetic_rxf_object_words_header_word_t;

/* the caps byte a role lives in (0 for a role that does not exist) */
uint8_t pymergetic_rxf_object_words_header_caps_word_byte(
    pymergetic_rxf_object_words_header_word_t role);

/* the bit of a role inside its caps byte (0 for a role that does not exist) */
uint8_t pymergetic_rxf_object_words_header_caps_word_bit(
    pymergetic_rxf_object_words_header_word_t role);

/* the name of a role, NULL for a role that does not exist */
const char *pymergetic_rxf_object_words_header_caps_word_name(
    pymergetic_rxf_object_words_header_word_t role);

/* the role of a name: 0 and the role in *role, or -1 when there is no such name */
int32_t pymergetic_rxf_object_words_header_caps_word_from_name(
    const char *name, pymergetic_rxf_object_words_header_word_t *role);

/* the bits of a caps byte that mean something (the others are reserved) */
uint8_t pymergetic_rxf_object_words_header_caps_known_bits(uint8_t byte);

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_OBJECT_WORDS_HEADER_CAPS_H */
