/* pymergetic.rxf.intrinsic.core.init — the unit.
 *
 * The header is the ABI (init.h); this unit includes it and the
 * package faces it needs: the call door (the bind) — init is the
 * hand-off that ends in the first call.
 */
#include "pymergetic/rxf/intrinsic/core/init.h"

#include "pymergetic/rxf/intrinsic/core/call.h"
#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_core_init(
    uint8_t *band, size_t band_len, uint64_t arch_id,
    pymergetic_rxf_intrinsic_core_call_t *out_bind, uint64_t *out_pin
) {
    /* the bind of the floor's own entry: pymergetic.rxf.intrinsic.
     * init, live (the Face -> current -> Impl -> the binary for
     * the arch) — seed.md: the live Impl of init names the binary
     * for that architecture */
    static const uint8_t path[] = {'p', 'y', 'm', 'e', 'r', 'g', 'e', 't', 'i', 'c', '.',
                                   'r', 'x', 'f', '.', 'i', 'n', 't', 'r', 'i', 'n', 's', 'i', 'c',
                                   '.', 'i', 'n', 'i', 't'};
    if (pymergetic_rxf_intrinsic_core_call_live(
            band, band_len, path, sizeof(path), arch_id, out_bind
        )
        != 0) {
        return -1;
    }
    /* pin once, never unpin (use.md: the seat pins init once and
     * never unpins — the first Binary stays alive for the life
     * of the band) */
    return pymergetic_rxf_intrinsic_core_call_pin(band, band_len, out_bind->binary_id, out_pin);
}
