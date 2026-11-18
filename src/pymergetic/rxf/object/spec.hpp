/* The spec of an object, the C++ way: the .h's spec as an inherited type and the
 * .h's doors as methods - nothing more. The namespace is the file's path. */
#ifndef PYMERGETIC_RXF_OBJECT_SPEC_HPP
#define PYMERGETIC_RXF_OBJECT_SPEC_HPP

#include "spec.h"
#include "head.hpp"

#include <cstdint>

#ifdef __cplusplus

namespace pymergetic::rxf::object::spec {

using head_t = head::head_t;
using status_t = head::status_t;
using word_t = words::header::caps::word_t;

struct spec_t : pymergetic_rxf_object_spec_t {
    /* pymergetic_rxf_object_spec_init: an empty spec */
    spec_t() : pymergetic_rxf_object_spec_t() {
        pymergetic_rxf_object_spec_init(this);
    }

    /* pymergetic_rxf_object_spec_word: set a word role */
    status_t word(word_t role, uint64_t value) {
        return static_cast<status_t>(pymergetic_rxf_object_spec_word(
            this, static_cast<pymergetic_rxf_object_words_header_word_t>(role), value));
    }

    /* pymergetic_rxf_object_spec_plan: the head of what the spec says */
    status_t plan(head_t *head) const {
        return static_cast<status_t>(pymergetic_rxf_object_spec_plan(this, head));
    }

    /* pymergetic_rxf_object_spec_write: write the spec, the size or a negative status */
    int64_t write(uint8_t *at, uint64_t avail, head_t *head) const {
        return pymergetic_rxf_object_spec_write(at, avail, this, head);
    }
};

} // namespace pymergetic::rxf::object::spec

#endif /* __cplusplus */
#endif /* PYMERGETIC_RXF_OBJECT_SPEC_HPP */
