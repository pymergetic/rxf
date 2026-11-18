/* The objects that exist from the start: their ids, and the lengths the
 * intrinsic types give.
 *
 * Ids are counted in the order the objects are created, the root is 0. The
 * ids up to 255 fit a type of 1 byte, so they are kept for the types: first
 * the minimal start (the modules, the types), and only then the mint is set
 * to the first late id, from which on everything that makes no type is
 * created (the image and its borders). The ids 33 to 255 stay free for later
 * types. */
#ifndef PYMERGETIC_RXF_OBJECT_BOOTSTRAP_H
#define PYMERGETIC_RXF_OBJECT_BOOTSTRAP_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    pymergetic_rxf_object_bootstrap_id_root = 0,
    pymergetic_rxf_object_bootstrap_id_pymergetic = 1,
    pymergetic_rxf_object_bootstrap_id_rxf = 2,
    pymergetic_rxf_object_bootstrap_id_types = 3,
    pymergetic_rxf_object_bootstrap_id_type = 4,
    pymergetic_rxf_object_bootstrap_id_module = 5,
    pymergetic_rxf_object_bootstrap_id_root_type = 6,
    pymergetic_rxf_object_bootstrap_id_border = 7,
    pymergetic_rxf_object_bootstrap_id_uint = 8,
    pymergetic_rxf_object_bootstrap_id_u8 = 9,
    pymergetic_rxf_object_bootstrap_id_u16 = 10,
    pymergetic_rxf_object_bootstrap_id_u32 = 11,
    pymergetic_rxf_object_bootstrap_id_u64 = 12,
    pymergetic_rxf_object_bootstrap_id_int = 13,
    pymergetic_rxf_object_bootstrap_id_i8 = 14,
    pymergetic_rxf_object_bootstrap_id_i16 = 15,
    pymergetic_rxf_object_bootstrap_id_i32 = 16,
    pymergetic_rxf_object_bootstrap_id_i64 = 17,
    pymergetic_rxf_object_bootstrap_id_float = 18,
    pymergetic_rxf_object_bootstrap_id_f32 = 19,
    pymergetic_rxf_object_bootstrap_id_f64 = 20,
    pymergetic_rxf_object_bootstrap_id_bool = 21,
    pymergetic_rxf_object_bootstrap_id_bytes = 22,
    pymergetic_rxf_object_bootstrap_id_string = 23,
    pymergetic_rxf_object_bootstrap_id_list = 24,
    pymergetic_rxf_object_bootstrap_id_map = 25,
    pymergetic_rxf_object_bootstrap_id_class = 26,
    pymergetic_rxf_object_bootstrap_id_function = 27,
    pymergetic_rxf_object_bootstrap_id_none = 28,
    pymergetic_rxf_object_bootstrap_id_ref = 29,
    pymergetic_rxf_object_bootstrap_id_struct = 30,
    pymergetic_rxf_object_bootstrap_id_method = 31,
    pymergetic_rxf_object_bootstrap_id_intrinsic = 32,

    /* the minimal start ends at 32, the ids up to 255 stay for the types */
    pymergetic_rxf_object_bootstrap_id_last_early = 32,
    pymergetic_rxf_object_bootstrap_id_first_late = 256,

    pymergetic_rxf_object_bootstrap_id_image = 256,
    pymergetic_rxf_object_bootstrap_id_original = 257,
    pymergetic_rxf_object_bootstrap_id_changed = 258,
    pymergetic_rxf_object_bootstrap_id_state = 259,
    pymergetic_rxf_object_bootstrap_id_temp = 260
};

/* how many bytes the payload of an instance of this type has, when the type
 * says it (the numbers, bool, none, ref); -1 when the type does not */
int64_t pymergetic_rxf_object_bootstrap_fixed_length(uint64_t type);

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_OBJECT_BOOTSTRAP_H */
