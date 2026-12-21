/* The snippet primitives of the floor.
 *
 * The five operations every intrinsic is built from (docs/specs/
 * architecture/intrinsics.md — The canonical accessors). They are
 * static helpers in a header, compiled into every unit that touches
 * bytes — the header law of Intrinsic and function. No libc, no
 * builtins: a byte is read and written through a uint8_t lvalue,
 * everything else is arithmetic.
 *
 * This is NOT a module: it has no band object, no C name, no binding.
 * Include it, do not link it.
 */
#ifndef PYMERGETIC_RXF_ACCESS_H
#define PYMERGETIC_RXF_ACCESS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* one byte, read or written — always allowed through a uint8_t lvalue */
static inline uint8_t pymergetic_rxf_byte_get(const uint8_t *p) {
    return *p;
}

static inline void pymergetic_rxf_byte_set(uint8_t *p, uint8_t v) {
    *p = v;
}

/* a little-endian value of width w (1, 2, 4, 8) */
static inline uint64_t pymergetic_rxf_word_read(const uint8_t *p, unsigned w) {
    uint64_t v = 0;
    for (unsigned i = 0; i < w; ++i) {
        v |= (uint64_t)p[i] << (8 * i);
    }
    return v;
}

static inline void pymergetic_rxf_word_write(uint8_t *p, unsigned w, uint64_t v) {
    for (unsigned i = 0; i < w; ++i) {
        p[i] = (uint8_t)(v >> (8 * i));
    }
}

/* the number of set bits of a byte — the place of a word follows
 * from the bits before it; by plain arithmetic, no builtin */
static inline unsigned pymergetic_rxf_bit_count(uint8_t byte) {
    unsigned n = 0;
    while (byte) {
        byte &= (uint8_t)(byte - 1);
        ++n;
    }
    return n;
}

/* round a length up to a multiple of 8 — the words stay aligned */
static inline size_t pymergetic_rxf_align_up(size_t n) {
    return (n + 7) & ~(size_t)7;
}

/* pointer plus offset — the only address arithmetic in the floor */
static inline const uint8_t *pymergetic_rxf_ptr_add(const uint8_t *p, size_t off) {
    return p + off;
}

static inline uint8_t *pymergetic_rxf_ptr_add_mut(uint8_t *p, size_t off) {
    return p + off;
}

#ifdef __cplusplus
}
#endif

#endif /* PYMERGETIC_RXF_ACCESS_H */
