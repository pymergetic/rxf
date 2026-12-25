/* pymergetic.rxf.intrinsic.index.take_seat — the seat's
 * trampoline for the take door (ROUND DS).
 *
 * THE HONEST CUT (seed.md's LX law — "fill and take keep the
 * signature until their bodies join the subset"): take.c's body
 * speaks constructs the subset does not carry (the static
 * helper pair_rebind, the layout walk through inline statics),
 * so its Binary keeps the SIGNATURE placeholder — executing it
 * would refuse. This unit is the SEAT'S SERVICE spelled in the
 * subset: one function, one CALL, six arguments — the door's
 * own C ABI forwarded through the ONE external bridge word the
 * door-body emit bakes (code.md — Binary: "the bytes hold no
 * absolute address... the bridge address is the one external
 * word the seat patches").
 *
 * The seat installs this trampoline's bytes as the Binary the
 * runner reaches through take's door shape: the CALL the writer
 * spells (argv 4, the door's own ABI) lands here, this unit
 * hands the words to the bridge, the bridge dispatches to the
 * host C door (the python seat's ctypes table — seed.py's
 * real_bridge_of shape). The semantics live in the host door;
 * the trampoline is a thin invocation forwarder, the same law
 * the LX stand-in's write arm rode.
 */
#include "pymergetic/rxf/intrinsic/index/take.h"

#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_index_take_seat(uint8_t *band, size_t band_len,
                                             uint64_t placeholder_id, size_t dst_off,
                                             const uint8_t *obj, size_t obj_len) {
    return pymergetic_rxf_intrinsic_index_take(band, band_len, placeholder_id, dst_off, obj,
                                               obj_len);
}
