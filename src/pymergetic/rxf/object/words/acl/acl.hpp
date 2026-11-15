/* The acl, the C++ way: the .h's words as an object and the .h's doors as static
 * methods - nothing more (the pairing rule). The namespace is the file's path. */
#ifndef PYMERGETIC_RXF_OBJECT_WORDS_ACL_HPP
#define PYMERGETIC_RXF_OBJECT_WORDS_ACL_HPP

#include "acl.h"
#include "../../../id/__init__.h"
#include "../../../id/__init__.hpp"
#include <cstdint> /* the doors' numbers, named here and not by transit */

#ifdef __cplusplus

namespace pymergetic::rxf::object::words::acl {

using id_t = pymergetic::rxf::id::id_t; /* the strong id, by its path */

/* THE ACL'S WORDS, as an object: the POD inherited, its fields public, and the .h's
 * doors as static methods. The reading of the words is the carrier's to define. */
struct acl_t : pymergetic_rxf_object_words_acl_t {
    /* pymergetic_rxf_object_words_acl_allows: 1 when who may, 0 when refused */
    static int allows(id_t object, id_t who) {
        return pymergetic_rxf_object_words_acl_allows(static_cast<pymergetic_rxf_id_t>(object),
                                         static_cast<pymergetic_rxf_id_t>(who));
    }

    /* pymergetic_rxf_object_words_acl_reason: the deny word - why, as the carrier defines it */
    static uint64_t reason(id_t object) {
        return pymergetic_rxf_object_words_acl_reason(static_cast<pymergetic_rxf_id_t>(object));
    }
};

} // namespace pymergetic::rxf::object::words::acl

#endif /* __cplusplus */
#endif /* PYMERGETIC_RXF_OBJECT_WORDS_ACL_HPP */
