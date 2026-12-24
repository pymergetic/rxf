/* pymergetic.rxf.intrinsic.bootstrap.pack — the unit.
 *
 * The header is the ABI (pack.h); this unit includes it and the
 * package faces it needs: the snippet primitives of core, the
 * parse and emit doors of the compiler (round 9: pack_seated
 * cross-emits the seat through the floor's own compiler).
 *
 * Round 9 (intrinsics.md — The loader is a band citizen: "The
 * right stub for the target"): pack builds an image FOR another
 * platform by emitting the target's seat in front — the emitted
 * bytes are the loader the hardware runs first, the band behind
 * them is what the seat finds.
 */
#include "pymergetic/rxf/intrinsic/bootstrap/pack.h"

#include "pymergetic/rxf/intrinsic/compiler/emit.h"
#include "pymergetic/rxf/intrinsic/compiler/parse.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_bootstrap_pack(
    uint8_t *image, size_t image_len, size_t seat_len,
    const uint8_t *band, size_t band_len, size_t *out_band_off
) {
    if (seat_len > image_len || band_len > image_len - seat_len) {
        return -1; /* the room is missing */
    }
    /* the band lands behind the seat bytes (intrinsics.md:
     * [seat][band] — the loader space the world words name) */
    uint8_t *at = pymergetic_rxf_intrinsic_core_ptr_add_mut(image, seat_len);
    for (size_t i = 0; i < band_len; ++i) {
        pymergetic_rxf_intrinsic_core_byte_set(at + i, band[i]);
    }
    *out_band_off = seat_len;
    return 0;
}

int pymergetic_rxf_intrinsic_bootstrap_pack_seated(
    uint8_t *image, size_t image_len, const uint8_t *band, size_t band_len,
    const uint8_t *seat_text, size_t seat_text_len, uint64_t arch_id, size_t *out_band_off
) {
    /* the seat unit: parse + cross-emit for the TARGET arch — the
     * same two stages every Impl's compile runs (intrinsics.md —
     * The compiler), no bridge (the seat resolves nothing before
     * the band is open, it calls nothing).
     *
     * ROUND S6 — THE EMIT READS THE NAME: the target's arch id
     * resolves to its object's identity.name (emit.c —
     * emit_target_of_arch, the flat identity walk over the band
     * the image ships); the name decides the emit branch. The
     * seed's 40/41 are mint answers — a band whose arch objects
     * carry shifted ids cross-emits the same target; a nameless
     * arch object or a name nobody knows refuses (the refusal
     * names the word). */
    pymergetic_rxf_intrinsic_compiler_function_t fn;
    if (pymergetic_rxf_intrinsic_compiler_parse(seat_text, seat_text_len, &fn) != 0) {
        return -1; /* the seat's source does not parse */
    }
    uint8_t arch_name[64];
    size_t arch_name_len = 0u;
    int target = pymergetic_rxf_intrinsic_compiler_emit_target_of_arch(
        band, band_len, arch_id, arch_name, sizeof(arch_name), &arch_name_len
    );
    if (target < 0) {
        return -1; /* the arch is not known: <name> — the resolver named it */
    }
    pymergetic_rxf_intrinsic_compiler_emitted_t emitted;
    if (pymergetic_rxf_intrinsic_compiler_emit(
            (uint64_t)target, &fn, 0, 0, 0, 0, 0, &emitted
        )
        != 0) {
        return -1; /* the arch is not one the emitter knows */
    }

    /* the seat lands at the image start, padded to the word
     * boundary: the band behind it starts 8-aligned (the scan's
     * law, object/index.md — an object starts on an 8-byte
     * boundary; an unpadded seat would push the root's gate off
     * the grid the walk steps). The pad bytes stay the image's
     * own: the caller zeroed the buffer or filled it with the
     * loader's junk — nothing may leak in from pack. */
    size_t seat_len = emitted.code_len;
    size_t padded = pymergetic_rxf_intrinsic_core_align_up(seat_len);
    if (padded > image_len || band_len > image_len - padded) {
        return -1; /* the room is missing */
    }
    for (size_t i = 0; i < seat_len; ++i) {
        pymergetic_rxf_intrinsic_core_byte_set(
            pymergetic_rxf_intrinsic_core_ptr_add_mut(image, i), emitted.code[i]
        );
    }

    /* the band lands behind the padded seat — the writer's
     * primitive, unchanged: the image is [seat of the target]
     * [band] and the seat's own scan names padded back. */
    return pymergetic_rxf_intrinsic_bootstrap_pack(
        image, image_len, padded, band, band_len, out_band_off
    );
}
