/* The snippet primitives of the floor.
 *
 * The five operations every intrinsic is built from (docs/specs/
 * architecture/intrinsics.md — The canonical accessors). They are
 * static helpers in a header, compiled into every unit that touches
 * bytes — the header law of Intrinsic and function. No libc, no
 * builtins: a byte is read and written through a uint8_t lvalue,
 * everything else is arithmetic.
 *
 * This is the C face of the package pymergetic.rxf.intrinsic.core
 * (docs/specs/architecture/module-layout.md — a module's C face is
 * __init__.h). These are the shared snippet primitives of the object
 * doors: measure, word_get, word_set, len_get, bytes_get, bytes_set
 * (docs/specs/architecture/intrinsics.md — The canonical accessors).
 * Every core door includes them, no door is compiled from them.
 *
 * Naming: the file is the path. The C face of
 * pymergetic.rxf.intrinsic.core.<name> is
 * pymergetic_rxf_intrinsic_core_<name>; the C++ face is
 * pymergetic::rxf::intrinsic::core::<name>. Same path in the image
 * and on the host.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_CORE_INIT_H
#define PYMERGETIC_RXF_INTRINSIC_CORE_INIT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* one byte, read or written — always allowed through a uint8_t lvalue */
static inline uint8_t pymergetic_rxf_intrinsic_core_byte_get(const uint8_t *p) {
    return *p;
}

static inline void pymergetic_rxf_intrinsic_core_byte_set(uint8_t *p, uint8_t v) {
    *p = v;
}

/* a little-endian value of width w (1, 2, 4, 8) */
static inline uint64_t pymergetic_rxf_intrinsic_core_word_read(const uint8_t *p, unsigned w) {
    uint64_t v = 0;
    for (unsigned i = 0; i < w; ++i) {
        v |= (uint64_t)p[i] << (8 * i);
    }
    return v;
}

static inline void pymergetic_rxf_intrinsic_core_word_write(uint8_t *p, unsigned w, uint64_t v) {
    for (unsigned i = 0; i < w; ++i) {
        p[i] = (uint8_t)(v >> (8 * i));
    }
}

/* the number of set bits of a byte — the place of a word follows
 * from the bits before it; by plain arithmetic, no builtin */
static inline unsigned pymergetic_rxf_intrinsic_core_bit_count(uint8_t byte) {
    unsigned n = 0;
    while (byte) {
        byte &= (uint8_t)(byte - 1);
        ++n;
    }
    return n;
}

/* round a length up to a multiple of 8 — the words stay aligned */
static inline size_t pymergetic_rxf_intrinsic_core_align_up(size_t n) {
    return (n + 7) & ~(size_t)7;
}

/* pointer plus offset — the only address arithmetic in the floor */
static inline const uint8_t *pymergetic_rxf_intrinsic_core_ptr_add(const uint8_t *p, size_t off) {
    return p + off;
}

static inline uint8_t *pymergetic_rxf_intrinsic_core_ptr_add_mut(uint8_t *p, size_t off) {
    return p + off;
}

#ifdef __cplusplus
} /* extern "C" */

/* The C++ face: the same functions in the namespace of the path
 * (docs/specs/architecture/module-layout.md — the C++ spelling of
 * pymergetic.rxf is pymergetic::rxf). One inline wrapper per C
 * function; both faces live in the same header.
 */
namespace pymergetic::rxf::intrinsic::core {

static inline uint8_t byte_get(const uint8_t *p) {
    return pymergetic_rxf_intrinsic_core_byte_get(p);
}

static inline void byte_set(uint8_t *p, uint8_t v) {
    pymergetic_rxf_intrinsic_core_byte_set(p, v);
}

static inline uint64_t word_read(const uint8_t *p, unsigned w) {
    return pymergetic_rxf_intrinsic_core_word_read(p, w);
}

static inline void word_write(uint8_t *p, unsigned w, uint64_t v) {
    pymergetic_rxf_intrinsic_core_word_write(p, w, v);
}

static inline unsigned bit_count(uint8_t byte) {
    return pymergetic_rxf_intrinsic_core_bit_count(byte);
}

static inline size_t align_up(size_t n) {
    return pymergetic_rxf_intrinsic_core_align_up(n);
}

static inline const uint8_t *ptr_add(const uint8_t *p, size_t off) {
    return pymergetic_rxf_intrinsic_core_ptr_add(p, off);
}

static inline uint8_t *ptr_add_mut(uint8_t *p, size_t off) {
    return pymergetic_rxf_intrinsic_core_ptr_add_mut(p, off);
}

} /* namespace pymergetic::rxf::intrinsic::core */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_CORE_INIT_H */
