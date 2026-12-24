/* pymergetic.rxf.intrinsic.band.write — the unit.
 *
 * The header is the ABI (write.h); this unit includes it and the
 * package faces it needs: the shared header walk of core.
 *
 * ROUND LX — THE DOOR LAW (the operator-doors precedent, op/
 * word_add.c's own): the unit text stays inside the floor
 * compiler's subset — parse + emit produce this door's x86_64
 * binary, and the seed carries the emitted bytes as the door's
 * real Binary (code.md: "the real bytes come from the floor's
 * own compiler"). The body spells its C semantics in the
 * subset's constructs: the alignment test rides % (the subset's
 * MOD node) instead of the bitwise AND, the copy loop rides
 * while with an explicit step, and the byte stores are the
 * subset's own STORE law (one byte at a time — this door's C
 * semantics too: the band and the object are uint8_t). The
 * answers are byte for byte the door's before the rewrite.
 */
#include "pymergetic/rxf/intrinsic/band/write.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_band_write(
    uint8_t *band, size_t band_len, size_t *io_frontier, const uint8_t *obj, size_t obj_len,
    size_t *out_off
) {
    if (obj_len % 8u != 0u) {
        return -1; /* an object is padded to 8 (object/index.md) */
    }
    if (*io_frontier > band_len) {
        return -1;
    }
    if (obj_len > band_len - *io_frontier) {
        return -1; /* the room is missing */
    }
    size_t at = *io_frontier;
    size_t i = 0;
    while (i < obj_len) {
        band[at + i] = obj[i];
        i = i + 1u;
    }
    *out_off = at;
    *io_frontier = at + obj_len;
    return 0;
}
