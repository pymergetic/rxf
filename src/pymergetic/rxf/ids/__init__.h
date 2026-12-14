/* An object's identity.
 *
 * One flat 64-bit space, on every platform including the 32-bit ones: an id
 * is not an address, so its width never follows the seat. Ids are never
 * reused, so a stale id is simply dead. The root is 0; everything else is
 * counted by the world's mint (object/root.h). What may be asked of an id
 * (where it lives, what comes next in the circle) is the identity's business,
 * in object/words/identity/identity.h: an id alone knows nothing. */
#ifndef PYMERGETIC_RXF_IDS_H
#define PYMERGETIC_RXF_IDS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef uint64_t pymergetic_rxf_ids_id_t; /* an object's identity, one flat space, never reused */

/* the none id: no object at all (a field's "not set", a search's "not found").
 * It is also the id of the root, which is never anybody's child or sibling,
 * so in a ring or a hold word 0 reads as "none". */
#define PYMERGETIC_RXF_IDS_NONE ((pymergetic_rxf_ids_id_t)0)


/* The ids of the objects that exist from the start.
 *
 * Ids are counted in the order the objects are created, the root is 0. The
 * bootstrap is the base types and the modules that hold them (ids 0 to 33);
 * everything else is made behind it, by steps of its own, and takes the next
 * id that is free. There is no reserved range of ids: the start of the band
 * stays compact by the weight of its objects, not by the numbers of their ids.
 * See attic/docs/../attic/docs/specs/proposed/architecture/arena-bytes.md (OLD FORMAT),
 * "Bootstrap objects". Live target: docs/specs/architecture/object/.
 *
 * The payload lengths that types give are not here: they are data, held by the
 * root of the arena (arena/__init__.h). */
enum {
    pymergetic_rxf_ids_root = 0,
    pymergetic_rxf_ids_pymergetic = 1,
    pymergetic_rxf_ids_rxf = 2,
    pymergetic_rxf_ids_types = 3,
    pymergetic_rxf_ids_type = 4,
    pymergetic_rxf_ids_module = 5,
    pymergetic_rxf_ids_root_type = 6,
    pymergetic_rxf_ids_border = 7,
    pymergetic_rxf_ids_uint = 8,
    pymergetic_rxf_ids_u8 = 9,
    pymergetic_rxf_ids_u16 = 10,
    pymergetic_rxf_ids_u32 = 11,
    pymergetic_rxf_ids_u64 = 12,
    pymergetic_rxf_ids_int = 13,
    pymergetic_rxf_ids_i8 = 14,
    pymergetic_rxf_ids_i16 = 15,
    pymergetic_rxf_ids_i32 = 16,
    pymergetic_rxf_ids_i64 = 17,
    pymergetic_rxf_ids_float = 18,
    pymergetic_rxf_ids_f32 = 19,
    pymergetic_rxf_ids_f64 = 20,
    pymergetic_rxf_ids_bool = 21,
    pymergetic_rxf_ids_bytes = 22,
    pymergetic_rxf_ids_string = 23,
    pymergetic_rxf_ids_list = 24,
    pymergetic_rxf_ids_map = 25,
    pymergetic_rxf_ids_class = 26,
    pymergetic_rxf_ids_function = 27,
    pymergetic_rxf_ids_none = 28,
    pymergetic_rxf_ids_ref = 29,
    pymergetic_rxf_ids_struct = 30,
    pymergetic_rxf_ids_method = 31,
    pymergetic_rxf_ids_intrinsic = 32,
    pymergetic_rxf_ids_field = 33,

    /* the base types end at 33; the image and its borders are made behind them, and take the next ids */
    pymergetic_rxf_ids_image = 34,
    pymergetic_rxf_ids_core = 35,      /* ends the section of the type library: the objects of the bootstrap */
    pymergetic_rxf_ids_original = 36,
    pymergetic_rxf_ids_changed = 37,
    pymergetic_rxf_ids_state = 38,
    pymergetic_rxf_ids_registers = 39, /* the bookkeeping of the band that has to stay: the register of the free ids */
    pymergetic_rxf_ids_index = 40,     /* what can be built again from the band: the index of the ids */
    pymergetic_rxf_ids_temp = 41
};

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_IDS_H */
