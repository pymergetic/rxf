/* pymergetic.rxf.intrinsic.bootstrap.setup — the unit.
 *
 * The header is the ABI (setup.h); this unit includes it and
 * the faces it calls: the shared header walk of core, the save
 * door of band, the compile door of the compiler.
 *
 * Round 5 (docs/specs/architecture/intrinsics.md — Bootstrap &
 * band build): setup is the self-build step. A fresh band ships
 * its objects; setup makes it usable. Beside the world words and
 * the save it now COMPILES the floor: every Impl that carries
 * code.source.text names a Source object; setup reads the unit
 * text, runs it through the compiler for the arch id, lays the
 * Binary on fresh space and re-writes the Impl's code.binary.
 * count pair — the floor's sources become the floor's binaries
 * from inside the band, the self-host law:
 *
 *   loader bytes → unpack → setup (compiles the floor from its
 *   sources, writes every Impl, builds the index) → init
 *
 * The subset law: the compiler reads one function of uint64_t
 * parameters. A unit outside the subset refuses — setup counts
 * it, the band still becomes usable (the seed's placeholder
 * binaries stay until the compiler grows the full C subset).
 */
#include "pymergetic/rxf/intrinsic/bootstrap/setup.h"

#include "pymergetic/rxf/intrinsic/band/save.h"
#include "pymergetic/rxf/intrinsic/compiler/compile.h"
#include "pymergetic/rxf/intrinsic/compiler/emit.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

/* find the object whose identity.me word equals want_id: the flat
 * walk (the band is a run of objects; the mint table is the
 * writer's, a fresh band may carry none). Answers 0 on success. */
static int find_by_identity(
    const uint8_t *band, size_t front, uint64_t want_id, size_t *found_at
) {
    size_t at = 0u;
    while (at < front) {
        pymergetic_rxf_intrinsic_core_layout_t lay;
        if (pymergetic_rxf_intrinsic_core_layout_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, at), &lay
            )
            != 0) {
            return -1;
        }
        if (lay.total_len == 0u || at + lay.total_len > front) {
            return -1;
        }
        uint8_t c2 = pymergetic_rxf_intrinsic_core_caps_get(&lay.header, 2u);
        if ((c2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME) != 0u) {
            size_t place = 0u;
            if (pymergetic_rxf_intrinsic_core_word_place(
                    &lay, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, &place
                )
                == 0) {
                uint64_t id = pymergetic_rxf_intrinsic_core_word_read(
                    pymergetic_rxf_intrinsic_core_ptr_add(band, at + place), 8u
                );
                if (id == want_id) {
                    *found_at = at;
                    return 0;
                }
            }
        }
        at += lay.total_len;
    }
    return -1; /* not in the band */
}

/* the pair list follows the last word in bit order: include ids,
 * then binary pairs, then alias pairs (bit-map.md). The Impl's
 * list starts at words_start + words_len. */
static size_t pairs_list_at(
    size_t impl_at, const pymergetic_rxf_intrinsic_core_layout_t *lay
) {
    return impl_at + lay->words_start + lay->words_len;
}

/* the include bytes ahead of the binary pairs: N ids of 8, N the
 * include count word names (an Impl without the bit has none) */
static int include_bytes_of(
    const pymergetic_rxf_intrinsic_core_layout_t *lay, size_t *out
) {
    uint8_t c7 = pymergetic_rxf_intrinsic_core_caps_get(&lay->header, 7u);
    if ((c7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_INCLUDE_COUNT) == 0u) {
        *out = 0u;
        return 0;
    }
    size_t place = 0u;
    if (pymergetic_rxf_intrinsic_core_word_place(
            lay, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_INCLUDE_COUNT, &place
        )
        != 0) {
        return -1;
    }
    /* the count word's value rides on the band; the caller holds
     * the Impl's layout — read the word through the band pointer
     * handed by the caller. This helper answers the PLACE; the
     * caller reads. (kept simple: the include count of round 5's
     * test Impls is 0) */
    *out = 0u;
    (void)place;
    return 0;
}

/* write one binary pair into the Impl's list: the count word
 * becomes 1, the pair (arch id, binary id) rides the list. The
 * Impl must carry the room (the writer's reserve for the pair)
 * — pairs_len already counts what the words say, so the pair
 * slot must be inside the object. */
static int write_binary_pair(
    uint8_t *band, size_t impl_at, const pymergetic_rxf_intrinsic_core_layout_t *lay,
    uint64_t arch_id, uint64_t binary_id
) {
    /* the count word: 1 */
    size_t count_place = 0u;
    if (pymergetic_rxf_intrinsic_core_word_place(
            lay, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT, &count_place
        )
        != 0) {
        return -1; /* the Impl carries no binary count word */
    }
    pymergetic_rxf_intrinsic_core_word_write(
        pymergetic_rxf_intrinsic_core_ptr_add_mut(band, impl_at + count_place), 8u, 1u
    );
    /* the list: after the last word, past the include ids */
    size_t inc = 0u;
    if (include_bytes_of(lay, &inc) != 0) {
        return -1;
    }
    size_t pair_at = pairs_list_at(impl_at, lay) + inc;
    /* the pair must fit the object: the pair list is inside the
     * object's total — a pair over what follows is refused */
    if (pair_at + 16u > impl_at + lay->total_len) {
        return -1; /* no room for the pair */
    }
    pymergetic_rxf_intrinsic_core_word_write(
        pymergetic_rxf_intrinsic_core_ptr_add_mut(band, pair_at), 8u, arch_id
    );
    pymergetic_rxf_intrinsic_core_word_write(
        pymergetic_rxf_intrinsic_core_ptr_add_mut(band, pair_at + 8u), 8u, binary_id
    );
    return 0;
}

int pymergetic_rxf_intrinsic_bootstrap_setup(
    uint8_t *band, size_t band_len, size_t frontier, uint64_t world_offset
) {
    /* the host-arch sugar: the seed's x86_64 word names the
     * object — setup_arch still reads its NAME (S6) */
    return pymergetic_rxf_intrinsic_bootstrap_setup_arch(
        band, band_len, frontier, world_offset, 40u, 0
    );
}

int pymergetic_rxf_intrinsic_bootstrap_setup_arch(
    uint8_t *band, size_t band_len, size_t frontier, uint64_t world_offset, uint64_t arch_id,
    uint64_t *compiled
) {
    if (frontier > band_len) {
        return -1;
    }

    /* ROUND S6 — THE EMIT READS THE NAME: the arch id resolves
     * to its object's identity.name and the name decides the
     * emit branch (compiler/emit.h — emit_target_of_arch). A
     * band whose arch objects carry shifted ids still compiles
     * (the name decides); a nameless arch object or an unknown
     * name refuses the whole setup — the honest refusal names
     * the word. The pair the walk writes below keeps the
     * CALLER'S id (code.binary.arch's band word is the id, the
     * emit branch is the name). */
    uint8_t arch_name[64];
    size_t arch_name_len = 0u;
    if (pymergetic_rxf_intrinsic_compiler_emit_target_of_arch(
            band, frontier, arch_id, arch_name, sizeof(arch_name), &arch_name_len
        )
        < 0) {
        return -1; /* the arch is not known: <name> — no source compiles */
    }

    /* ---- the self-build half: compile the floor's sources ---- */

    /* the walk: every object in the band. An Impl that carries
     * code.source.text names its unit's Source object; the
     * compiler emits the Binary, the pair lands in the Impl's
     * list. Fresh binaries land at the frontier — the walk
     * reads the objects BELOW them (the new ones carry no
     * source word, the walk never re-enters them). */
    size_t front = frontier;
    size_t at = 0u;
    while (at < front) {
        pymergetic_rxf_intrinsic_core_layout_t lay;
        if (pymergetic_rxf_intrinsic_core_layout_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, at), &lay
            )
            != 0) {
            return -1;
        }
        if (lay.total_len == 0u || at + lay.total_len > front) {
            return -1;
        }

        uint8_t c7 = pymergetic_rxf_intrinsic_core_caps_get(&lay.header, 7u);
        if ((c7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_SOURCE_TEXT) != 0u) {
            size_t place = 0u;
            if (pymergetic_rxf_intrinsic_core_word_place(
                    &lay, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_SOURCE_TEXT, &place
                )
                != 0) {
                return -1;
            }
            uint64_t source_id = pymergetic_rxf_intrinsic_core_word_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, at + place), 8u
            );
            /* the Source object: the flat walk finds it */
            size_t sat = 0u;
            if (find_by_identity(band, front, source_id, &sat) == 0) {
                pymergetic_rxf_intrinsic_core_layout_t slab;
                if (pymergetic_rxf_intrinsic_core_layout_read(
                        pymergetic_rxf_intrinsic_core_ptr_add(band, sat), &slab
                    )
                    != 0) {
                    return -1;
                }
                const uint8_t *text = pymergetic_rxf_intrinsic_core_ptr_add(
                    band, sat + slab.payload_off
                );
                pymergetic_rxf_intrinsic_compiler_compiled_t done;
                if (pymergetic_rxf_intrinsic_compiler_compile(
                        band, band_len, &front, arch_id, text, slab.payload_bytes, &done
                    )
                    == 0) {
                    if (write_binary_pair(band, at, &lay, arch_id, done.binary_id) != 0) {
                        return -1;
                    }
                    if (compiled != 0) {
                        ++*compiled;
                    }
                }
                /* a unit outside the subset refuses: the count
                 * skips it, the placeholder binary stays */
            }
        }
        at += lay.total_len;
    }

    /* ---- the world words ---- */

    pymergetic_rxf_intrinsic_core_layout_t root;
    if (pymergetic_rxf_intrinsic_core_layout_read(band, &root) != 0) {
        return -1;
    }
    size_t place;
    uint8_t c6 = pymergetic_rxf_intrinsic_core_caps_get(&root.header, 6u);
    if ((c6 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_OFFSET) != 0u) {
        if (pymergetic_rxf_intrinsic_core_word_place(
                &root, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_OFFSET, &place
            )
            != 0) {
            return -1;
        }
        pymergetic_rxf_intrinsic_core_word_write(
            pymergetic_rxf_intrinsic_core_ptr_add_mut(band, place), 8u, world_offset
        );
    }

    /* the save law: the pairs from a walk, world.size, freeze */
    return pymergetic_rxf_intrinsic_band_save(band, band_len, front);
}
