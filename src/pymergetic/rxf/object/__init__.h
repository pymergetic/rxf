/* The RXF object: a pointer to its byte 0, and the doors that find what follows.
 *
 * An object is bytes in an arena and nothing more. It is a pointer to its
 * byte 0, the gate, and NULL means there is no object. Byte 0 says which caps
 * bytes follow (words/header/caps/__init__.h) and whether extension bytes follow them;
 * everything else is found from there. Two bits of the gate are not about
 * the layout: bit 6 is the lock, bit 7 says that an extension follows.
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
 * object/__impl__.c names, so that each of them is also machine code. That is
 * why there is no string.h here and no builtin: a byte is read and written
 * through a uint8_t lvalue (always allowed), and the bits are counted by
 * arithmetic, because a builtin can become a call into a runtime library. */
#ifndef PYMERGETIC_RXF_OBJECT_H
#define PYMERGETIC_RXF_OBJECT_H

#include "snippet.h"
#include "words/header/caps/__init__.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* an object is the pointer to its gate: NULL is no object */
typedef pymergetic_rxf_object_words_header_caps_0_t pymergetic_rxf_object_t;

/* the number of set bits of a byte, by plain arithmetic */
PYMERGETIC_RXF_OBJECT_SNIPPET unsigned pymergetic_rxf_object_popcount8(unsigned byte) {
    byte &= 0xFFu;
    byte = byte - ((byte >> 1) & 0x55u);
    byte = (byte & 0x33u) + ((byte >> 2) & 0x33u);
    return (byte + (byte >> 4)) & 0x0Fu;
}

/* the number of set bits of 32 */
PYMERGETIC_RXF_OBJECT_SNIPPET unsigned pymergetic_rxf_object_popcount32(uint32_t value) {
    return pymergetic_rxf_object_popcount8(value & 0xFFu)
        + pymergetic_rxf_object_popcount8((value >> 8) & 0xFFu)
        + pymergetic_rxf_object_popcount8((value >> 16) & 0xFFu)
        + pymergetic_rxf_object_popcount8((value >> 24) & 0xFFu);
}

/* the number of set bits of 64 */
PYMERGETIC_RXF_OBJECT_SNIPPET unsigned pymergetic_rxf_object_popcount64(uint64_t value) {
    return pymergetic_rxf_object_popcount32((uint32_t)(value & 0xFFFFFFFFu))
        + pymergetic_rxf_object_popcount32((uint32_t)(value >> 32));
}

/* The bits of the gate: bit 0 is the anchor, bits 1 to 5 name caps bytes 1 to 5, bit 6 is the lock
 * and bit 7 says that extension bytes follow the caps bytes. `names` is the part of the gate that
 * says which bytes there are: the anchor and the five caps bytes. */
enum {
    pymergetic_rxf_object_gate_names = 0x3Fu,
    pymergetic_rxf_object_gate_lock = 0x40u,
    pymergetic_rxf_object_gate_ext = 0x80u,
    /* how many extension bytes this build reads: they switch the roles 20 to 61 (six to a byte) */
    pymergetic_rxf_object_ext_max = 7,
    /* the first role that an extension byte switches, and the first role there is no room for */
    pymergetic_rxf_object_role_ext_first = 20,
    pymergetic_rxf_object_role_limit = 62
};

/* The gate read as a byte (the bits of the struct, as the popcount wants them). Bit 6 can be set and cleared
 * by another thread while this reads, so the read is an atomic one (relaxed: it orders nothing, and it is a
 * plain load of one byte on every machine the library runs on; no reader may use a plain read of byte 0). */
PYMERGETIC_RXF_OBJECT_SNIPPET uint8_t pymergetic_rxf_object_gate(const pymergetic_rxf_object_t *object) {
    return __atomic_load_n((const uint8_t *)object, __ATOMIC_RELAXED);
}

/* is there an object: a pointer, and the anchor in its byte 0. The anchor is
 * read as a bit of the byte, not through the struct: bytes may have been
 * written as bytes. */
PYMERGETIC_RXF_OBJECT_SNIPPET int pymergetic_rxf_object_exists(const pymergetic_rxf_object_t *object) {
    return object != NULL && (pymergetic_rxf_object_gate(object) & 1u);
}

/* how many bytes byte 0 and the caps bytes 1 to 5 take: byte 0 and every caps byte the gate names (the
 * lock and the extension bit name nothing) */
PYMERGETIC_RXF_OBJECT_SNIPPET unsigned pymergetic_rxf_object_main_bytes(const pymergetic_rxf_object_t *object) {
    return pymergetic_rxf_object_popcount8(
        pymergetic_rxf_object_gate(object) & pymergetic_rxf_object_gate_names);
}

/* extension byte k (1 to 7): it lies behind the caps bytes and behind the extension bytes before it.
 * NULL when the gate has no extension or the chain ends before k. The chain is followed from the gate:
 * only for an object whose layout was read (`layout` checks the chain against the bytes it may look at). */
PYMERGETIC_RXF_OBJECT_SNIPPET const uint8_t *pymergetic_rxf_object_ext_at(
    const pymergetic_rxf_object_t *object, unsigned k) {
    if (!pymergetic_rxf_object_exists(object) || k < 1 || k > pymergetic_rxf_object_ext_max
        || !(pymergetic_rxf_object_gate(object) & pymergetic_rxf_object_gate_ext)) {
        return NULL;
    }
    const uint8_t *bytes = (const uint8_t *)object + pymergetic_rxf_object_main_bytes(object);
    for (unsigned i = 1; i < k; i++) {
        if (!(bytes[i - 1] & 0x80u)) {
            return NULL; /* the chain ended before k */
        }
    }
    return bytes + (k - 1);
}

/* how many extension bytes there are (0 to 7): the chain, counted */
PYMERGETIC_RXF_OBJECT_SNIPPET unsigned pymergetic_rxf_object_ext_bytes(const pymergetic_rxf_object_t *object) {
    unsigned count = 0;
    while (count < pymergetic_rxf_object_ext_max && pymergetic_rxf_object_ext_at(object, count + 1) != NULL) {
        count++;
    }
    return count;
}

/* how many bytes the caps take: byte 0, every caps byte the gate names, and the extension bytes */
PYMERGETIC_RXF_OBJECT_SNIPPET unsigned pymergetic_rxf_object_caps_bytes(const pymergetic_rxf_object_t *object) {
    return pymergetic_rxf_object_main_bytes(object) + pymergetic_rxf_object_ext_bytes(object);
}

/* place an empty object at `at`: the gate with the anchor, no caps byte */
PYMERGETIC_RXF_OBJECT_SNIPPET pymergetic_rxf_object_t *pymergetic_rxf_object_place(uint8_t *at) {
    *at = 0x01;
    return (pymergetic_rxf_object_t *)at;
}

/* caps byte n (1 to 5) of an object: it lies behind byte 0 and behind every
 * caps byte of a smaller number that the gate names. NULL when the gate does
 * not name it. */
PYMERGETIC_RXF_OBJECT_SNIPPET const uint8_t *pymergetic_rxf_object_caps_at(
    const pymergetic_rxf_object_t *object, unsigned n) {
    if (!pymergetic_rxf_object_exists(object) || n < 1 || n > 5) {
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
PYMERGETIC_RXF_OBJECT_SNIPPET unsigned pymergetic_rxf_object_caps_value(
    const pymergetic_rxf_object_t *object, unsigned n) {
    const uint8_t *byte = pymergetic_rxf_object_caps_at(object, n);
    return byte != NULL ? *byte : 0u;
}

/* the setter of caps byte n (1 to 5): append it, zeroed, and answer where it lies. Only
 * possible while neither it nor a caps byte of a greater number is named, and while there
 * is no extension (it would have to move): NULL otherwise. */
PYMERGETIC_RXF_OBJECT_SNIPPET uint8_t *pymergetic_rxf_object_caps_add_at(
    pymergetic_rxf_object_t *object, unsigned n) {
    if (!pymergetic_rxf_object_exists(object) || n < 1 || n > 5) {
        return NULL;
    }
    const unsigned gate = pymergetic_rxf_object_gate(object);
    if (((gate & pymergetic_rxf_object_gate_names) >> n) != 0 || (gate & pymergetic_rxf_object_gate_ext)) {
        return NULL;
    }
    uint8_t *byte = (uint8_t *)object + pymergetic_rxf_object_caps_bytes(object);
    *(uint8_t *)object = (uint8_t)(gate | (1u << n));
    *byte = 0;
    return byte;
}

/* the getters: a pointer to caps byte n as its struct, or NULL */
PYMERGETIC_RXF_OBJECT_SNIPPET const pymergetic_rxf_object_words_header_caps_1_t *pymergetic_rxf_object_caps_1(
    const pymergetic_rxf_object_t *object) {
    return (const pymergetic_rxf_object_words_header_caps_1_t *)pymergetic_rxf_object_caps_at(object, 1);
}

PYMERGETIC_RXF_OBJECT_SNIPPET const pymergetic_rxf_object_words_header_caps_2_t *pymergetic_rxf_object_caps_2(
    const pymergetic_rxf_object_t *object) {
    return (const pymergetic_rxf_object_words_header_caps_2_t *)pymergetic_rxf_object_caps_at(object, 2);
}

PYMERGETIC_RXF_OBJECT_SNIPPET const pymergetic_rxf_object_words_header_caps_3_t *pymergetic_rxf_object_caps_3(
    const pymergetic_rxf_object_t *object) {
    return (const pymergetic_rxf_object_words_header_caps_3_t *)pymergetic_rxf_object_caps_at(object, 3);
}

PYMERGETIC_RXF_OBJECT_SNIPPET const pymergetic_rxf_object_words_header_caps_4_t *pymergetic_rxf_object_caps_4(
    const pymergetic_rxf_object_t *object) {
    return (const pymergetic_rxf_object_words_header_caps_4_t *)pymergetic_rxf_object_caps_at(object, 4);
}

PYMERGETIC_RXF_OBJECT_SNIPPET const pymergetic_rxf_object_words_header_caps_5_t *pymergetic_rxf_object_caps_5(
    const pymergetic_rxf_object_t *object) {
    return (const pymergetic_rxf_object_words_header_caps_5_t *)pymergetic_rxf_object_caps_at(object, 5);
}

/* the setters: append caps byte n and answer its struct, or NULL (see above) */
PYMERGETIC_RXF_OBJECT_SNIPPET pymergetic_rxf_object_words_header_caps_1_t *pymergetic_rxf_object_caps_add_1(
    pymergetic_rxf_object_t *object) {
    return (pymergetic_rxf_object_words_header_caps_1_t *)pymergetic_rxf_object_caps_add_at(object, 1);
}

PYMERGETIC_RXF_OBJECT_SNIPPET pymergetic_rxf_object_words_header_caps_2_t *pymergetic_rxf_object_caps_add_2(
    pymergetic_rxf_object_t *object) {
    return (pymergetic_rxf_object_words_header_caps_2_t *)pymergetic_rxf_object_caps_add_at(object, 2);
}

PYMERGETIC_RXF_OBJECT_SNIPPET pymergetic_rxf_object_words_header_caps_3_t *pymergetic_rxf_object_caps_add_3(
    pymergetic_rxf_object_t *object) {
    return (pymergetic_rxf_object_words_header_caps_3_t *)pymergetic_rxf_object_caps_add_at(object, 3);
}

PYMERGETIC_RXF_OBJECT_SNIPPET pymergetic_rxf_object_words_header_caps_4_t *pymergetic_rxf_object_caps_add_4(
    pymergetic_rxf_object_t *object) {
    return (pymergetic_rxf_object_words_header_caps_4_t *)pymergetic_rxf_object_caps_add_at(object, 4);
}

PYMERGETIC_RXF_OBJECT_SNIPPET pymergetic_rxf_object_words_header_caps_5_t *pymergetic_rxf_object_caps_add_5(
    pymergetic_rxf_object_t *object) {
    return (pymergetic_rxf_object_words_header_caps_5_t *)pymergetic_rxf_object_caps_add_at(object, 5);
}

/* ---- the lock ----------------------------------------------------------------------------- */

/* Is the object locked: bit 6 of its gate. A reading, no more: it can change the next moment. */
PYMERGETIC_RXF_OBJECT_SNIPPET int pymergetic_rxf_object_locked(const pymergetic_rxf_object_t *object) {
    return pymergetic_rxf_object_exists(object)
        && (__atomic_load_n((const uint8_t *)object, __ATOMIC_ACQUIRE) & pymergetic_rxf_object_gate_lock) != 0;
}

/* Try to take the lock: one atomic step on byte 0. 1 when this caller holds it now, 0 when somebody else
 * did already (nothing was changed then). Nothing waits here: whoever gets 0 does what it wants to do about
 * it, and the lock of an object that is never released is the business of whoever finds it. */
PYMERGETIC_RXF_OBJECT_SNIPPET int pymergetic_rxf_object_try_lock(pymergetic_rxf_object_t *object) {
    if (!pymergetic_rxf_object_exists(object)) {
        return 0;
    }
    const uint8_t before = __atomic_fetch_or((uint8_t *)object, (uint8_t)pymergetic_rxf_object_gate_lock, __ATOMIC_ACQUIRE);
    return (before & pymergetic_rxf_object_gate_lock) == 0;
}

/* Give the lock back: one atomic step on byte 0. Whoever calls it holds the lock, nobody else may. */
PYMERGETIC_RXF_OBJECT_SNIPPET void pymergetic_rxf_object_unlock(pymergetic_rxf_object_t *object) {
    if (pymergetic_rxf_object_exists(object)) {
        (void)__atomic_fetch_and((uint8_t *)object, (uint8_t)~pymergetic_rxf_object_gate_lock, __ATOMIC_RELEASE);
    }
}

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_OBJECT_H */
