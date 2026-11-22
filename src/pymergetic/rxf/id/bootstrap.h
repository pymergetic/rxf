/* The objects that exist from the start: their ids.
 *
 * Ids are counted in the order the objects are created, the root is 0. The
 * bootstrap is the base types and the modules that hold them (ids 0 to 33);
 * everything else is made behind it, by steps of its own, and takes the next
 * id that is free. There is no reserved range of ids: the start of the band
 * stays compact by the weight of its objects, not by the numbers of their ids.
 * See docs/specs/architecture/arena-bytes.md, "Bootstrap objects".
 *
 * The payload lengths that types give are not here: they are data, held by the
 * root of the arena (arena/__init__.h). */
#ifndef PYMERGETIC_RXF_ID_BOOTSTRAP_H
#define PYMERGETIC_RXF_ID_BOOTSTRAP_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    pymergetic_rxf_id_root = 0,
    pymergetic_rxf_id_pymergetic = 1,
    pymergetic_rxf_id_rxf = 2,
    pymergetic_rxf_id_types = 3,
    pymergetic_rxf_id_type = 4,
    pymergetic_rxf_id_module = 5,
    pymergetic_rxf_id_root_type = 6,
    pymergetic_rxf_id_border = 7,
    pymergetic_rxf_id_uint = 8,
    pymergetic_rxf_id_u8 = 9,
    pymergetic_rxf_id_u16 = 10,
    pymergetic_rxf_id_u32 = 11,
    pymergetic_rxf_id_u64 = 12,
    pymergetic_rxf_id_int = 13,
    pymergetic_rxf_id_i8 = 14,
    pymergetic_rxf_id_i16 = 15,
    pymergetic_rxf_id_i32 = 16,
    pymergetic_rxf_id_i64 = 17,
    pymergetic_rxf_id_float = 18,
    pymergetic_rxf_id_f32 = 19,
    pymergetic_rxf_id_f64 = 20,
    pymergetic_rxf_id_bool = 21,
    pymergetic_rxf_id_bytes = 22,
    pymergetic_rxf_id_string = 23,
    pymergetic_rxf_id_list = 24,
    pymergetic_rxf_id_map = 25,
    pymergetic_rxf_id_class = 26,
    pymergetic_rxf_id_function = 27,
    pymergetic_rxf_id_none = 28,
    pymergetic_rxf_id_ref = 29,
    pymergetic_rxf_id_struct = 30,
    pymergetic_rxf_id_method = 31,
    pymergetic_rxf_id_intrinsic = 32,
    pymergetic_rxf_id_field = 33,

    /* the base types end at 33; the image and its borders are made behind them, and take the next ids */
    pymergetic_rxf_id_image = 34,
    pymergetic_rxf_id_original = 35,
    pymergetic_rxf_id_changed = 36,
    pymergetic_rxf_id_state = 37,
    pymergetic_rxf_id_registers = 38, /* the bookkeeping of the band that has to stay: the register of the free ids */
    pymergetic_rxf_id_index = 39,     /* what can be built again from the band: the index of the ids */
    pymergetic_rxf_id_temp = 40
};

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_ID_BOOTSTRAP_H */
