/* The seat's bind view, the C++ way: what every folder's __bind__.cpp shares.
 *
 * The arena is plain space, so its holder is only memory and its size. The
 * memory starts zeroed and 8-byte aligned (the allocation is aligned to at
 * least 16), which the words of the objects need. A door that answers a
 * status other than ok becomes an ObjectError whose text is the status name.
 * The .hpp is the C++ side of the seat; the .h law holds everywhere else. */
#ifndef PYMERGETIC_RXF_BIND_HPP
#define PYMERGETIC_RXF_BIND_HPP

#include "pymergetic/rxf/object/head.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>

struct pymergetic_rxf_band_t {
    explicit pymergetic_rxf_band_t(size_t n)
        : bytes(std::make_unique<uint8_t[]>(n)), size(n) {}
    std::unique_ptr<uint8_t[]> bytes;
    size_t size;
};

/* what went wrong, as the python side raises it */
struct pymergetic_rxf_object_error : std::runtime_error {
    using std::runtime_error::runtime_error;
};

inline const char *pymergetic_rxf_bind_status_name(int32_t status) {
    switch (status) {
    case pymergetic_rxf_object_status_ok: return "ok";
    case pymergetic_rxf_object_status_anchor: return "anchor";
    case pymergetic_rxf_object_status_truncated: return "truncated";
    case pymergetic_rxf_object_status_reserved: return "reserved";
    case pymergetic_rxf_object_status_type: return "type";
    case pymergetic_rxf_object_status_payload_width: return "payload_width";
    case pymergetic_rxf_object_status_length_unknown: return "length_unknown";
    case pymergetic_rxf_object_status_invalid: return "invalid";
    case pymergetic_rxf_object_status_no_space: return "no_space";
    case pymergetic_rxf_object_status_missing: return "missing";
    case pymergetic_rxf_object_status_padding: return "padding";
    default: return "unknown";
    }
}

/* raise when a door did not answer ok */
inline void pymergetic_rxf_bind_check(int32_t status) {
    if (status != pymergetic_rxf_object_status_ok) {
        throw pymergetic_rxf_object_error(pymergetic_rxf_bind_status_name(status));
    }
}

#endif /* PYMERGETIC_RXF_BIND_HPP */
