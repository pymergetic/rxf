/* The caps bytes of an object, one mini struct per byte, named bit by bit.
 *
 * An object is bytes in an arena and nothing more: a pointer to its byte 0,
 * or NULL when there is no object. Byte 0 is the gate: its bit 0 is the anchor
 * (byte 0 exists, so the object exists), and bit n (1 to 5) says that caps byte n
 * exists. The caps bytes that exist follow byte 0 in the order of their
 * numbers; a byte whose gate bit is not set is not there, not even as a zero.
 * Bit 6 of the gate is the lock: a flag that is set and cleared while the object
 * is in use, which names no byte and changes nothing of the layout. Bit 7 says
 * that extension bytes follow the caps bytes: each of them has its own anchor in
 * bit 0, six more roles of words in bits 1 to 6, and in bit 7 whether another
 * one follows (the "extension" struct below).
 * Every struct below is exactly one byte, the first field is the lowest bit.
 *
 * The width fields are numbers: read as a number, the nibble is the width in
 * bytes (1, 2, 4 or 8), and 0 means "none" (no type; the type gives the
 * length). Any other value is not an object.
 *
 * C leaves the order of the bits of a bit-field to the compiler. GCC and
 * Clang on a little-endian seat fill from the lowest bit, which is the order
 * the format needs; the test of the bits in tests/ holds every field to its
 * place. Bit-fields of uint8_t are an extension of the compiler, and the
 * reason the structs stay one byte. */
#ifndef PYMERGETIC_RXF_OBJECT_WORDS_HEADER_CAPS_H
#define PYMERGETIC_RXF_OBJECT_WORDS_HEADER_CAPS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* byte 0: the gate */
typedef struct {
    uint8_t anchor : 1; /* always 1: byte 0 exists, the object exists */
    uint8_t has_1 : 1;
    uint8_t has_2 : 1;
    uint8_t has_3 : 1;
    uint8_t has_4 : 1;
    uint8_t has_5 : 1;
    uint8_t lock : 1; /* set while somebody holds the object; no layout depends on it */
    uint8_t ext : 1;  /* an extension byte follows the caps bytes */
} pymergetic_rxf_object_words_header_caps_0_t;

/* byte 1: the type, the payload, the ring */
typedef struct {
    uint8_t type_width : 4; /* 0: no type, else 1, 2, 4 or 8 bytes */
    uint8_t payload : 1;
    uint8_t ring_parent : 1;
    uint8_t ring_prev : 1;
    uint8_t ring_next : 1;
} pymergetic_rxf_object_words_header_caps_1_t;

/* byte 2: the identity, the name, the hold */
typedef struct {
    uint8_t identity_me : 1;
    uint8_t identity_prev : 1;
    uint8_t identity_next : 1;
    uint8_t name_len : 1; /* a name is there: 1 byte of length, the bytes at the end */
    uint8_t hold_head : 1;
    uint8_t hold_count : 1;
    uint8_t : 2; /* free */
} pymergetic_rxf_object_words_header_caps_2_t;

/* byte 3: the alloc words, the magic, the context, the reserve */
typedef struct {
    uint8_t alloc_weight : 1;
    uint8_t alloc_span : 1;
    uint8_t alloc_prev : 1;
    uint8_t alloc_next : 1;
    uint8_t magic : 1;
    uint8_t context : 1; /* 1 byte of length in words, that many words behind the words */
    uint8_t : 1;         /* free: the lock is bit 6 of the gate, an object needs no word for it */
    uint8_t alloc_reserve : 1;
} pymergetic_rxf_object_words_header_caps_3_t;

/* byte 4: the version words and the acl words */
typedef struct {
    uint8_t version_current : 1;
    uint8_t version_back : 1;
    uint8_t version_prev : 1;
    uint8_t version_next : 1;
    uint8_t acl_allow : 1;
    uint8_t acl_deny : 1;
    uint8_t : 2; /* free */
} pymergetic_rxf_object_words_header_caps_4_t;

/* byte 5: the width of the payload length */
typedef struct {
    uint8_t payload_len_width : 4; /* 0: the type gives the length, else 1, 2, 4 or 8 bytes */
    uint8_t : 4;                   /* free */
} pymergetic_rxf_object_words_header_caps_5_t;

/* an extension byte: it follows the caps bytes (and the extension byte before it) when the gate
 * says so. Its bit 0 is its own anchor, as in the gate; each of its bits 1 to 6 switches one word
 * on (the roles from 21 up, six to a byte, in the order of the bytes); bit 7 says that another
 * extension byte follows. Only words are switched here, never a length or a flag, so that the
 * size of an object is the number of set bits whatever a reader knows of the roles. */
typedef struct {
    uint8_t anchor : 1; /* always 1: this byte exists */
    uint8_t role_1 : 1;
    uint8_t role_2 : 1;
    uint8_t role_3 : 1;
    uint8_t role_4 : 1;
    uint8_t role_5 : 1;
    uint8_t role_6 : 1;
    uint8_t more : 1; /* another extension byte follows */
} pymergetic_rxf_object_words_header_caps_ext_t;

/* every caps byte is one byte: a build that packs the bits wider fails here */
typedef char pymergetic_rxf_object_words_header_caps_0_is_one_byte[
    sizeof(pymergetic_rxf_object_words_header_caps_0_t) == 1 ? 1 : -1];
typedef char pymergetic_rxf_object_words_header_caps_1_is_one_byte[
    sizeof(pymergetic_rxf_object_words_header_caps_1_t) == 1 ? 1 : -1];
typedef char pymergetic_rxf_object_words_header_caps_2_is_one_byte[
    sizeof(pymergetic_rxf_object_words_header_caps_2_t) == 1 ? 1 : -1];
typedef char pymergetic_rxf_object_words_header_caps_3_is_one_byte[
    sizeof(pymergetic_rxf_object_words_header_caps_3_t) == 1 ? 1 : -1];
typedef char pymergetic_rxf_object_words_header_caps_4_is_one_byte[
    sizeof(pymergetic_rxf_object_words_header_caps_4_t) == 1 ? 1 : -1];
typedef char pymergetic_rxf_object_words_header_caps_5_is_one_byte[
    sizeof(pymergetic_rxf_object_words_header_caps_5_t) == 1 ? 1 : -1];
typedef char pymergetic_rxf_object_words_header_caps_ext_is_one_byte[
    sizeof(pymergetic_rxf_object_words_header_caps_ext_t) == 1 ? 1 : -1];

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_OBJECT_WORDS_HEADER_CAPS_H */
