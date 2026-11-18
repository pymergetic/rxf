/* The objects that exist from the start, implemented: the fixed lengths. */

#include "bootstrap.h"

int64_t pymergetic_rxf_object_bootstrap_fixed_length(uint64_t type) {
    switch (type) {
    case pymergetic_rxf_object_bootstrap_id_none:
        return 0;
    case pymergetic_rxf_object_bootstrap_id_u8:
    case pymergetic_rxf_object_bootstrap_id_i8:
    case pymergetic_rxf_object_bootstrap_id_bool:
        return 1;
    case pymergetic_rxf_object_bootstrap_id_u16:
    case pymergetic_rxf_object_bootstrap_id_i16:
        return 2;
    case pymergetic_rxf_object_bootstrap_id_u32:
    case pymergetic_rxf_object_bootstrap_id_i32:
    case pymergetic_rxf_object_bootstrap_id_f32:
        return 4;
    case pymergetic_rxf_object_bootstrap_id_u64:
    case pymergetic_rxf_object_bootstrap_id_i64:
    case pymergetic_rxf_object_bootstrap_id_f64:
    case pymergetic_rxf_object_bootstrap_id_ref:
        return 8;
    default:
        return -1;
    }
}
