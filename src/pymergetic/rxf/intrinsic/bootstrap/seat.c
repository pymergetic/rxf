/* pymergetic.rxf.intrinsic.bootstrap.seat — the unit.
 *
 * The header is the ABI (seat.h). The stub's own bytes are the
 * cross-emit round's business; this unit carries the Face so
 * the floor names its loader (the source of truth rides the
 * band, code.md — the loader is a band citizen).
 */
#include "pymergetic/rxf/intrinsic/bootstrap/seat.h"

#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_bootstrap_seat_entry(size_t *out_entry) {
    /* the entry: offset 0 of the stub's payload — the first
     * instruction the hardware runs (the loader bytes in front
     * of world.offset) */
    *out_entry = 0u;
    return 0;
}
