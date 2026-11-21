/* The RXF object: a pointer to its byte 0, and the doors that find what follows.
 *
 * An object is bytes in an arena and nothing more. It is a pointer to its
 * byte 0, the gate, and NULL means there is no object. Byte 0 says which caps
 * bytes follow (words/header/caps.h); everything else is found from there.
 *
 * Every door answers a pointer into the object, or NULL when what it asks for
 * is not there. C has no optional type, and NULL is one: a caps byte that the
 * gate does not name is NULL, not a zero.
 *
 * A getter and a setter come as a pair, so the model can be held to itself:
 * what the setter puts in the getter gives back. The setter of a caps byte
 * appends it: caps bytes are added in the order of their numbers, before
 * anything is written behind them.
 *
 * The doors are SNIPPETS: they are written in the subset of C that
 * object/snippets.c names, so that each of them is also machine code. That is
 * why there is no string.h here and no builtin: a byte is read and written
 * through a uint8_t lvalue (always allowed), and the bits are counted by
 * arithmetic, because a builtin can become a call into a runtime library. */
#ifndef PYMERGETIC_RXF_OBJECT_H
#define PYMERGETIC_RXF_OBJECT_H

#include "snippet.h"
#include "words/header/caps.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* an object is the pointer to its gate: NULL is no object */
typedef pymergetic_rxf_object_words_header_caps_0_t pymergetic_rxf_object_t;

/* the number of set bits of a byte, by plain arithmetic */
PYMERGETIC_RXF_SNIPPET unsigned pymergetic_rxf_object_popcount8(unsigned byte) {
    byte &= 0xFFu;
    byte = byte - ((byte >> 1) & 0x55u);
    byte = (byte & 0x33u) + ((byte >> 2) & 0x33u);
    return (byte + (byte >> 4)) & 0x0Fu;
}

/* the number of set bits of 32 */
PYMERGETIC_RXF_SNIPPET unsigned pymergetic_rxf_object_popcount32(uint32_t value) {
    return pymergetic_rxf_object_popcount8(value & 0xFFu)
        + pymergetic_rxf_object_popcount8((value >> 8) & 0xFFu)
        + pymergetic_rxf_object_popcount8((value >> 16) & 0xFFu)
        + pymergetic_rxf_object_popcount8((value >> 24) & 0xFFu);
}

/* the gate read as a byte (the bits of the struct, as the popcount wants them) */
PYMERGETIC_RXF_SNIPPET uint8_t pymergetic_rxf_object_gate(const pymergetic_rxf_object_t *object) {
    return *(const uint8_t *)object;
}

/* is there an object: a pointer, and the anchor in its byte 0. The anchor is
 * read as a bit of the byte, not through the struct: bytes may have been
 * written as bytes. */
PYMERGETIC_RXF_SNIPPET int pymergetic_rxf_object_exists(const pymergetic_rxf_object_t *object) {
    return object != NULL && (pymergetic_rxf_object_gate(object) & 1u);
}

/* how many bytes the caps take: byte 0 and every caps byte the gate names */
PYMERGETIC_RXF_SNIPPET unsigned pymergetic_rxf_object_caps_bytes(const pymergetic_rxf_object_t *object) {
    return pymergetic_rxf_object_popcount8(pymergetic_rxf_object_gate(object));
}

/* place an empty object at `at`: the gate with the anchor, no caps byte */
PYMERGETIC_RXF_SNIPPET pymergetic_rxf_object_t *pymergetic_rxf_object_place(uint8_t *at) {
    *at = 0x01;
    return (pymergetic_rxf_object_t *)at;
}

/* caps byte n (1 to 7) of an object: it lies behind byte 0 and behind every
 * caps byte of a smaller number that the gate names. NULL when the gate does
 * not name it. */
PYMERGETIC_RXF_SNIPPET const uint8_t *pymergetic_rxf_object_caps_at(
    const pymergetic_rxf_object_t *object, unsigned n) {
    if (!pymergetic_rxf_object_exists(object) || n < 1 || n > 7) {
        return NULL;
    }
    const unsigned gate = pymergetic_rxf_object_gate(object);
    if (!(gate & (1u << n))) {
        return NULL;
    }
    const unsigned before = pymergetic_rxf_object_popcount8(gate & ((1u << n) - 1u) & ~1u);
    return (const uint8_t *)object + 1 + before;
}

/* the value of caps byte n, 0 when the gate does not name it: what an absent
 * byte means for every bit it could have held */
PYMERGETIC_RXF_SNIPPET unsigned pymergetic_rxf_object_caps_value(
    const pymergetic_rxf_object_t *object, unsigned n) {
    const uint8_t *byte = pymergetic_rxf_object_caps_at(object, n);
    return byte != NULL ? *byte : 0u;
}

/* the setter of caps byte n: append it, zeroed, and answer where it lies. Only
 * possible while neither it nor a caps byte of a greater number is named:
 * NULL otherwise (the bytes would have to move). */
PYMERGETIC_RXF_SNIPPET uint8_t *pymergetic_rxf_object_caps_add_at(
    pymergetic_rxf_object_t *object, unsigned n) {
    if (!pymergetic_rxf_object_exists(object) || n < 1 || n > 7) {
        return NULL;
    }
    const unsigned gate = pymergetic_rxf_object_gate(object);
    if ((gate >> n) != 0) {
        return NULL;
    }
    uint8_t *byte = (uint8_t *)object + pymergetic_rxf_object_caps_bytes(object);
    *(uint8_t *)object = (uint8_t)(gate | (1u << n));
    *byte = 0;
    return byte;
}

/* the getters: a pointer to caps byte n as its struct, or NULL */
PYMERGETIC_RXF_SNIPPET const pymergetic_rxf_object_words_header_caps_1_t *pymergetic_rxf_object_caps_1(
    const pymergetic_rxf_object_t *object) {
    return (const pymergetic_rxf_object_words_header_caps_1_t *)pymergetic_rxf_object_caps_at(object, 1);
}

PYMERGETIC_RXF_SNIPPET const pymergetic_rxf_object_words_header_caps_2_t *pymergetic_rxf_object_caps_2(
    const pymergetic_rxf_object_t *object) {
    return (const pymergetic_rxf_object_words_header_caps_2_t *)pymergetic_rxf_object_caps_at(object, 2);
}

PYMERGETIC_RXF_SNIPPET const pymergetic_rxf_object_words_header_caps_3_t *pymergetic_rxf_object_caps_3(
    const pymergetic_rxf_object_t *object) {
    return (const pymergetic_rxf_object_words_header_caps_3_t *)pymergetic_rxf_object_caps_at(object, 3);
}

PYMERGETIC_RXF_SNIPPET const pymergetic_rxf_object_words_header_caps_4_t *pymergetic_rxf_object_caps_4(
    const pymergetic_rxf_object_t *object) {
    return (const pymergetic_rxf_object_words_header_caps_4_t *)pymergetic_rxf_object_caps_at(object, 4);
}

PYMERGETIC_RXF_SNIPPET const pymergetic_rxf_object_words_header_caps_5_t *pymergetic_rxf_object_caps_5(
    const pymergetic_rxf_object_t *object) {
    return (const pymergetic_rxf_object_words_header_caps_5_t *)pymergetic_rxf_object_caps_at(object, 5);
}

PYMERGETIC_RXF_SNIPPET const pymergetic_rxf_object_words_header_caps_6_t *pymergetic_rxf_object_caps_6(
    const pymergetic_rxf_object_t *object) {
    return (const pymergetic_rxf_object_words_header_caps_6_t *)pymergetic_rxf_object_caps_at(object, 6);
}

PYMERGETIC_RXF_SNIPPET const pymergetic_rxf_object_words_header_caps_7_t *pymergetic_rxf_object_caps_7(
    const pymergetic_rxf_object_t *object) {
    return (const pymergetic_rxf_object_words_header_caps_7_t *)pymergetic_rxf_object_caps_at(object, 7);
}

/* the setters: append caps byte n and answer its struct, or NULL (see above) */
PYMERGETIC_RXF_SNIPPET pymergetic_rxf_object_words_header_caps_1_t *pymergetic_rxf_object_caps_add_1(
    pymergetic_rxf_object_t *object) {
    return (pymergetic_rxf_object_words_header_caps_1_t *)pymergetic_rxf_object_caps_add_at(object, 1);
}

PYMERGETIC_RXF_SNIPPET pymergetic_rxf_object_words_header_caps_2_t *pymergetic_rxf_object_caps_add_2(
    pymergetic_rxf_object_t *object) {
    return (pymergetic_rxf_object_words_header_caps_2_t *)pymergetic_rxf_object_caps_add_at(object, 2);
}

PYMERGETIC_RXF_SNIPPET pymergetic_rxf_object_words_header_caps_3_t *pymergetic_rxf_object_caps_add_3(
    pymergetic_rxf_object_t *object) {
    return (pymergetic_rxf_object_words_header_caps_3_t *)pymergetic_rxf_object_caps_add_at(object, 3);
}

PYMERGETIC_RXF_SNIPPET pymergetic_rxf_object_words_header_caps_4_t *pymergetic_rxf_object_caps_add_4(
    pymergetic_rxf_object_t *object) {
    return (pymergetic_rxf_object_words_header_caps_4_t *)pymergetic_rxf_object_caps_add_at(object, 4);
}

PYMERGETIC_RXF_SNIPPET pymergetic_rxf_object_words_header_caps_5_t *pymergetic_rxf_object_caps_add_5(
    pymergetic_rxf_object_t *object) {
    return (pymergetic_rxf_object_words_header_caps_5_t *)pymergetic_rxf_object_caps_add_at(object, 5);
}

PYMERGETIC_RXF_SNIPPET pymergetic_rxf_object_words_header_caps_6_t *pymergetic_rxf_object_caps_add_6(
    pymergetic_rxf_object_t *object) {
    return (pymergetic_rxf_object_words_header_caps_6_t *)pymergetic_rxf_object_caps_add_at(object, 6);
}

PYMERGETIC_RXF_SNIPPET pymergetic_rxf_object_words_header_caps_7_t *pymergetic_rxf_object_caps_add_7(
    pymergetic_rxf_object_t *object) {
    return (pymergetic_rxf_object_words_header_caps_7_t *)pymergetic_rxf_object_caps_add_at(object, 7);
}

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_OBJECT_H */
