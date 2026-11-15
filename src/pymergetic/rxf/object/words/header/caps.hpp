/* The caps, the C++ way: the .h's word as a strong type - the bits with names, usable
 * as bits (OR, AND, test) without ever being a bare number.
 *
 * THE NAMESPACE IS THE PATH: this file lives at pymergetic/rxf/object/words/header/caps.hpp,
 * so its type lives at pymergetic::rxf::object::words::header::caps - the C name's segments
 * spelled as a namespace, one per folder, the typedef's name with _t. */
#ifndef PYMERGETIC_RXF_OBJECT_WORDS_HEADER_CAPS_HPP
#define PYMERGETIC_RXF_OBJECT_WORDS_HEADER_CAPS_HPP

#include "caps.h"

#include <cstdint> /* uint64_t: the enum's width, named here and not by transit */

#ifdef __cplusplus

namespace pymergetic::rxf::object::words::header::caps {

/* THE CAP WORD as a strong enum: one enumerator per .h bit, none added, none missing
 * (the pairing rule). THE OCTETS ARE THE ORDER: header, alloc, identity, ring, hold,
 * version, acl - each group's names sit together, aligned, in bit order; each group's
 * octet holds its own reserve; octet 7 (56..63) is the world's. */
enum class cap_t : uint64_t {
    /* octet 0: the header's words */
    header_caps     = pymergetic_rxf_object_words_header_caps,     /* the caps, always set */
    header_magic    = pymergetic_rxf_object_words_header_magic,    /* is this one of ours? */
    header_lock     = pymergetic_rxf_object_words_header_lock,     /* the write set's word */
    header_context  = pymergetic_rxf_object_words_header_context,  /* the context's word count */
    header_payload  = pymergetic_rxf_object_words_header_payload,  /* the byte count word */

    /* octet 1: the allocator's words */
    alloc_weight    = pymergetic_rxf_object_words_alloc_weight,   /* the packer's weight */
    alloc_span      = pymergetic_rxf_object_words_alloc_span,     /* the occupied words, slack included */
    alloc_prev      = pymergetic_rxf_object_words_alloc_prev,     /* the predecessor's word offset */
    alloc_next      = pymergetic_rxf_object_words_alloc_next,     /* the successor's word offset */

    /* octet 2: the identity's words */
    identity_me     = pymergetic_rxf_object_words_identity_me,     /* who lives here - nodes only */
    identity_type   = pymergetic_rxf_object_words_identity_type,   /* what this is - in every object */
    identity_prev   = pymergetic_rxf_object_words_identity_prev,   /* the predecessor on the node chain - nodes only */
    identity_next   = pymergetic_rxf_object_words_identity_next,   /* the successor on the node chain - nodes only */
    identity_name   = pymergetic_rxf_object_words_identity_name,   /* the name it is known by in its parent */

    /* octet 3: the ring's words */
    ring_parent     = pymergetic_rxf_object_words_ring_parent,     /* the containing object */
    ring_prev       = pymergetic_rxf_object_words_ring_prev,       /* the previous sibling */
    ring_next       = pymergetic_rxf_object_words_ring_next,       /* the next sibling */

    /* octet 4: the hold's words */
    hold_head       = pymergetic_rxf_object_words_hold_head,       /* this object's first child */
    hold_count      = pymergetic_rxf_object_words_hold_count,      /* cached: children count */

    /* octet 5: the version's words - current leads; back (undo), prev (history), next (redo) */
    version_current = pymergetic_rxf_object_words_version_current, /* the version the reader holds - asked first */
    version_back    = pymergetic_rxf_object_words_version_back,    /* the undo's answer */
    version_prev    = pymergetic_rxf_object_words_version_prev,    /* the version before the change */
    version_next    = pymergetic_rxf_object_words_version_next,    /* the redo's answer */

    /* octet 6: the acl's words */
    acl_allow       = pymergetic_rxf_object_words_acl_allow,       /* who may read or write */
    acl_deny        = pymergetic_rxf_object_words_acl_deny,        /* who is refused, and why */
};

/* THE BIT GRAMMAR, forwarding to the .h's doors (the pairing rule): or and and are
 * the C answers, spelled as C++ operators; has has no operator, so it is a static
 * beside them. */
inline cap_t operator|(cap_t a, cap_t b) {
    return static_cast<cap_t>(pymergetic_rxf_object_words_header_caps_or(
        static_cast<pymergetic_rxf_object_words_header_cap_word_t>(a),
        static_cast<pymergetic_rxf_object_words_header_cap_word_t>(b)));
}

inline cap_t operator&(cap_t a, cap_t b) {
    return static_cast<cap_t>(pymergetic_rxf_object_words_header_caps_and(
        static_cast<pymergetic_rxf_object_words_header_cap_word_t>(a),
        static_cast<pymergetic_rxf_object_words_header_cap_word_t>(b)));
}

struct cap_bits_t {
    /* pymergetic_rxf_object_words_header_caps_has: 1 when the bit is set in the word */
    static bool has(cap_t word, cap_t bit) {
        return pymergetic_rxf_object_words_header_caps_has(static_cast<pymergetic_rxf_object_words_header_cap_word_t>(word),
                                            static_cast<pymergetic_rxf_object_words_header_cap_word_t>(bit)) != 0;
    }
};

} // namespace pymergetic::rxf::object::words::header::caps

#endif /* __cplusplus */
#endif /* PYMERGETIC_RXF_OBJECT_WORDS_HEADER_CAPS_HPP */
