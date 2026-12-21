/* The RXF object, the C++ way: the .h's gate as an inherited type and the .h's doors
 * as methods - nothing more. The namespace is the file's path. */
#ifndef PYMERGETIC_RXF_OBJECT_HPP
#define PYMERGETIC_RXF_OBJECT_HPP

#include "__init__.h"
#include "layout.h"
#include "words/header/caps/__init__.hpp"

#include <cstdint>
#include <optional>

#ifdef __cplusplus

namespace pymergetic::rxf::object {

namespace caps = words::header::caps;

using layout_t = pymergetic_rxf_object_layout_t;

struct object_t : pymergetic_rxf_object_t {
    /* pymergetic_rxf_object_place: an empty object at `at` */
    static object_t *place(uint8_t *at) {
        return static_cast<object_t *>(pymergetic_rxf_object_place(at));
    }

    /* pymergetic_rxf_object_exists: a pointer, and the anchor in its byte 0 */
    static bool exists(const object_t *object) {
        return pymergetic_rxf_object_exists(object) != 0;
    }

    /* pymergetic_rxf_object_gate: byte 0 as a number */
    uint8_t gate() const { return pymergetic_rxf_object_gate(this); }

    /* pymergetic_rxf_object_caps_bytes: how many bytes the caps take */
    unsigned caps_bytes() const {
        return pymergetic_rxf_object_caps_bytes(this);
    }

    /* pymergetic_rxf_object_caps_1 .. _5: caps byte n as its struct, nullptr when absent */
    const caps::caps_1_t *caps_1() const { return pymergetic_rxf_object_caps_1(this); }
    const caps::caps_2_t *caps_2() const { return pymergetic_rxf_object_caps_2(this); }
    const caps::caps_3_t *caps_3() const { return pymergetic_rxf_object_caps_3(this); }
    const caps::caps_4_t *caps_4() const { return pymergetic_rxf_object_caps_4(this); }
    const caps::caps_5_t *caps_5() const { return pymergetic_rxf_object_caps_5(this); }

    /* pymergetic_rxf_object_caps_add_1 .. _5: append caps byte n, nullptr when it cannot be */
    caps::caps_1_t *caps_add_1() { return pymergetic_rxf_object_caps_add_1(this); }
    caps::caps_2_t *caps_add_2() { return pymergetic_rxf_object_caps_add_2(this); }
    caps::caps_3_t *caps_add_3() { return pymergetic_rxf_object_caps_add_3(this); }
    caps::caps_4_t *caps_add_4() { return pymergetic_rxf_object_caps_add_4(this); }
    caps::caps_5_t *caps_add_5() { return pymergetic_rxf_object_caps_add_5(this); }

    /* the lock, bit 6 of the gate: reading it, taking it in one atomic step, giving it back */
    bool locked() const { return pymergetic_rxf_object_locked(this) != 0; }
    bool try_lock() { return pymergetic_rxf_object_try_lock(this) != 0; }
    void unlock() { pymergetic_rxf_object_unlock(this); }

    /* pymergetic_rxf_object_layout: the places of everything, from the caps. `fixed` is the payload
     * length the type of the object gives, -1 when it gives none; a status other than ok
     * (pymergetic_rxf_object_status_*) means nothing was learned */
    int32_t layout(uint64_t avail, int64_t fixed, layout_t &out) const {
        return pymergetic_rxf_object_layout(this, avail, fixed, &out);
    }

    /* pymergetic_rxf_object_word_at: the word of a role, nullopt when it is not switched on. The weight is a role
     * like the others to the caller (`alloc_weight`), though it is one byte of the prefix and no word of 8 bytes. */
    std::optional<uint64_t> word(const layout_t &where, unsigned role) const {
        if (role == pymergetic_rxf_object_word_alloc_weight) {
            return where.has_weight ? std::optional<uint64_t>(where.weight) : std::nullopt;
        }
        const uint8_t *at = pymergetic_rxf_object_word_at(this, &where, role);
        if (at == nullptr) {
            return std::nullopt;
        }
        return pymergetic_rxf_object_load(at, 8);
    }

    /* pymergetic_rxf_object_word_set: missing when the role is not switched on */
    int32_t word_set(const layout_t &where, unsigned role, uint64_t value) {
        if (role == pymergetic_rxf_object_word_alloc_weight) {
            return pymergetic_rxf_object_weight_set(this, &where, value);
        }
        return pymergetic_rxf_object_word_set(this, &where, role, value);
    }

    /* pymergetic_rxf_object_type_set: the value has to fit the width of the type */
    int32_t type_set(const layout_t &where, uint64_t value) {
        return pymergetic_rxf_object_type_set(this, &where, value);
    }
};

} // namespace pymergetic::rxf::object

#endif /* __cplusplus */
#endif /* PYMERGETIC_RXF_OBJECT_HPP */
