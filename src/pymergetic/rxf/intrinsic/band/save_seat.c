/* pymergetic.rxf.intrinsic.band.save_seat — the seat's
 * trampoline for the save door (ROUND DS).
 *
 * THE HONEST CUT (take_seat.c's own law, mirrored): save.c's
 * body speaks constructs the subset does not carry (the static
 * helpers save_word_read/save_count/save_ring_walk, the table
 * ring walk, the doubling growth plan), so its Binary keeps the
 * SIGNATURE placeholder. This unit is the SEAT'S SERVICE spelled
 * in the subset: one function, one CALL, three arguments — the
 * door's own C ABI forwarded through the one baked bridge word.
 *
 * The writer's bare save() (argc 0, the door shape argv 0) lands
 * here; the bridge dispatches to the host C door. The semantics
 * live in the host door (the freeze, the tables, world.size) —
 * the trampoline carries none.
 */
#include "pymergetic/rxf/intrinsic/band/save.h"

#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_band_save_seat(uint8_t *band, size_t band_len, size_t frontier) {
    return pymergetic_rxf_intrinsic_band_save(band, band_len, frontier);
}
