/* The head of an object, the C++ way: the .h's head as an inherited type and the
 * .h's doors as static methods - nothing more. The namespace is the file's path. */
#ifndef PYMERGETIC_RXF_OBJECT_HEAD_HPP
#define PYMERGETIC_RXF_OBJECT_HEAD_HPP

#include "head.h"
#include "words/header/caps.hpp"

#include <cstdint>

#ifdef __cplusplus

namespace pymergetic::rxf::object::head {

using word_t = words::header::caps::word_t;

/* what a door answers, one enumerator per status of the .h */
enum class status_t : int32_t {
    ok = pymergetic_rxf_object_status_ok,
    anchor = pymergetic_rxf_object_status_anchor,
    truncated = pymergetic_rxf_object_status_truncated,
    reserved = pymergetic_rxf_object_status_reserved,
    type = pymergetic_rxf_object_status_type,
    payload_width = pymergetic_rxf_object_status_payload_width,
    length_unknown = pymergetic_rxf_object_status_length_unknown,
    invalid = pymergetic_rxf_object_status_invalid,
    no_space = pymergetic_rxf_object_status_no_space,
    missing = pymergetic_rxf_object_status_missing,
    padding = pymergetic_rxf_object_status_padding,
};

struct head_t : pymergetic_rxf_object_head_t {
    /* pymergetic_rxf_object_head_read: read the head of the object at `at` */
    static status_t read(const uint8_t *at, uint64_t avail, head_t *head) {
        return static_cast<status_t>(pymergetic_rxf_object_head_read(at, avail, head));
    }

    /* pymergetic_rxf_object_head_padding_clean: all padding bytes are zero */
    status_t padding_clean(const uint8_t *at) const {
        return static_cast<status_t>(pymergetic_rxf_object_head_padding_clean(at, this));
    }

    /* pymergetic_rxf_object_head_word_at: where a role stands, 0 when it is not set */
    uint64_t word_at(word_t role) const {
        return pymergetic_rxf_object_head_word_at(
            this, static_cast<pymergetic_rxf_object_words_header_word_t>(role));
    }
};

} // namespace pymergetic::rxf::object::head

#endif /* __cplusplus */
#endif /* PYMERGETIC_RXF_OBJECT_HEAD_HPP */
