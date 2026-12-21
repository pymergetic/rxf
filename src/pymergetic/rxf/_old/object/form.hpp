/* The form of an object, the C++ way: the .h's struct with its builders as methods. */
#ifndef PYMERGETIC_RXF_OBJECT_FORM_HPP
#define PYMERGETIC_RXF_OBJECT_FORM_HPP

#include "form.h"

#include <cstdint>

#ifdef __cplusplus

namespace pymergetic::rxf::object::form {

struct form_t : pymergetic_rxf_object_form_t {
    form_t() { pymergetic_rxf_object_form_init(this); }

    /* pymergetic_rxf_object_form_word, _type, _payload, _name, _context: each answers the form
     * itself, so they chain; set the type before the payload */
    form_t &word(unsigned role) {
        pymergetic_rxf_object_form_word(this, role);
        return *this;
    }
    form_t &type(uint64_t id) {
        pymergetic_rxf_object_form_type(this, id);
        return *this;
    }
    /* `given` is the length the type gives, -1 when it gives none */
    form_t &payload(uint64_t length, int64_t given = -1) {
        pymergetic_rxf_object_form_payload(this, length, given);
        return *this;
    }
    form_t &name(uint8_t length) {
        pymergetic_rxf_object_form_name(this, length);
        return *this;
    }
    form_t &context(uint8_t words) {
        pymergetic_rxf_object_form_context(this, words);
        return *this;
    }

    bool has_word(unsigned role) const { return pymergetic_rxf_object_form_has_word(this, role) != 0; }

    /* pymergetic_rxf_object_form_size: the exact size, or the status that refused the form */
    int32_t size(uint64_t &out) const { return pymergetic_rxf_object_form_size(this, &out); }

    /* pymergetic_rxf_object_form_make: the object of the form at `at` */
    int32_t make(uint8_t *at, uint64_t avail, uint64_t &size_out) const {
        return pymergetic_rxf_object_form_make(at, avail, this, &size_out);
    }
};

} // namespace pymergetic::rxf::object::form

#endif /* __cplusplus */
#endif /* PYMERGETIC_RXF_OBJECT_FORM_HPP */
