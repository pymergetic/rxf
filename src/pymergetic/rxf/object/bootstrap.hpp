/* The objects that exist from the start, the C++ way: the .h's ids as a strong enum
 * and the .h's door as a static method. The namespace is the file's path. */
#ifndef PYMERGETIC_RXF_OBJECT_BOOTSTRAP_HPP
#define PYMERGETIC_RXF_OBJECT_BOOTSTRAP_HPP

#include "bootstrap.h"

#include <cstdint>

#ifdef __cplusplus

namespace pymergetic::rxf::object::bootstrap {

/* the ids, one enumerator per id of the .h */
enum class id_t : uint64_t {
    root = pymergetic_rxf_object_bootstrap_id_root,
    pymergetic = pymergetic_rxf_object_bootstrap_id_pymergetic,
    rxf = pymergetic_rxf_object_bootstrap_id_rxf,
    types = pymergetic_rxf_object_bootstrap_id_types,
    type = pymergetic_rxf_object_bootstrap_id_type,
    module = pymergetic_rxf_object_bootstrap_id_module,
    root_type = pymergetic_rxf_object_bootstrap_id_root_type,
    border = pymergetic_rxf_object_bootstrap_id_border,
    uint = pymergetic_rxf_object_bootstrap_id_uint,
    u8 = pymergetic_rxf_object_bootstrap_id_u8,
    u16 = pymergetic_rxf_object_bootstrap_id_u16,
    u32 = pymergetic_rxf_object_bootstrap_id_u32,
    u64 = pymergetic_rxf_object_bootstrap_id_u64,
    int_ = pymergetic_rxf_object_bootstrap_id_int,
    i8 = pymergetic_rxf_object_bootstrap_id_i8,
    i16 = pymergetic_rxf_object_bootstrap_id_i16,
    i32 = pymergetic_rxf_object_bootstrap_id_i32,
    i64 = pymergetic_rxf_object_bootstrap_id_i64,
    float_ = pymergetic_rxf_object_bootstrap_id_float,
    f32 = pymergetic_rxf_object_bootstrap_id_f32,
    f64 = pymergetic_rxf_object_bootstrap_id_f64,
    bool_ = pymergetic_rxf_object_bootstrap_id_bool,
    bytes = pymergetic_rxf_object_bootstrap_id_bytes,
    string = pymergetic_rxf_object_bootstrap_id_string,
    list = pymergetic_rxf_object_bootstrap_id_list,
    map = pymergetic_rxf_object_bootstrap_id_map,
    class_ = pymergetic_rxf_object_bootstrap_id_class,
    function = pymergetic_rxf_object_bootstrap_id_function,
    none = pymergetic_rxf_object_bootstrap_id_none,
    ref = pymergetic_rxf_object_bootstrap_id_ref,
    struct_ = pymergetic_rxf_object_bootstrap_id_struct,
    method = pymergetic_rxf_object_bootstrap_id_method,
    intrinsic = pymergetic_rxf_object_bootstrap_id_intrinsic,
    image = pymergetic_rxf_object_bootstrap_id_image,
    original = pymergetic_rxf_object_bootstrap_id_original,
    changed = pymergetic_rxf_object_bootstrap_id_changed,
    state = pymergetic_rxf_object_bootstrap_id_state,
    temp = pymergetic_rxf_object_bootstrap_id_temp,
};

struct bootstrap_t {
    /* pymergetic_rxf_object_bootstrap_fixed_length: the payload length a type gives, -1 for none */
    static int64_t fixed_length(uint64_t type) {
        return pymergetic_rxf_object_bootstrap_fixed_length(type);
    }
};

} // namespace pymergetic::rxf::object::bootstrap

#endif /* __cplusplus */
#endif /* PYMERGETIC_RXF_OBJECT_BOOTSTRAP_HPP */
