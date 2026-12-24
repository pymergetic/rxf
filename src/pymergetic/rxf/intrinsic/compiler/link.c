/* pymergetic.rxf.intrinsic.compiler.link — the unit.
 *
 * The header is the ABI (link.h); this unit includes it and the
 * doors it calls — parse + emit (the stages), make/write (the
 * objects land), mint (the ids), the core doors for the index
 * pairs (the same law as edition.make).
 */
#include "pymergetic/rxf/intrinsic/compiler/link.h"

#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/compiler/__init__.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/core/word_set.h"
#include "pymergetic/rxf/intrinsic/compiler/emit.h"
#include "pymergetic/rxf/intrinsic/compiler/parse.h"
#include "pymergetic/rxf/intrinsic/index/next.h"
#include "pymergetic/rxf/types/object.h"

#include <stddef.h>
#include <stdint.h>

/* the index pair append (the root's table — the law of
 * edition.make: what lands must resolve) */
static int append_pair(uint8_t *band, uint64_t id, size_t off) {
    pymergetic_rxf_intrinsic_core_layout_t root;
    if (pymergetic_rxf_intrinsic_core_layout_read(band, &root) != 0) {
        return -1;
    }
    uint8_t c2 = pymergetic_rxf_intrinsic_core_caps_get(&root.header, 2u);
    if ((c2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT) == 0u
        || (c2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE) == 0u) {
        return -1;
    }
    uint64_t count = 0u;
    if (pymergetic_rxf_intrinsic_core_word_get(
            band, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT, &count
        )
        != 0) {
        return -1;
    }
    uint64_t size = 0u;
    if (pymergetic_rxf_intrinsic_core_word_get(
            band, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE, &size
        )
        != 0) {
        return -1;
    }
    if (count >= size) {
        return -1; /* the table is full: a second table is a later round */
    }
    size_t pair = root.payload_off + 16u * (size_t)count;
    if (pair + 16u > root.total_len) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_word_write(band + pair, 8u, id);
    pymergetic_rxf_intrinsic_core_word_write(band + pair + 8u, 8u, (uint64_t)off);
    return pymergetic_rxf_intrinsic_core_word_set(
        band, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT, count + 1u
    );
}

/* lay an object on fresh space + append its index pair */
static int lay(uint8_t *band, size_t band_len, size_t *frontier, const uint8_t *obj, size_t obj_len,
               uint64_t *out_id, size_t *out_off) {
    uint64_t id = 0u;
    if (pymergetic_rxf_intrinsic_index_mint(band, band_len, &id) != 0) {
        return -1;
    }
    size_t off = 0u;
    if (pymergetic_rxf_intrinsic_band_write(band, band_len, frontier, obj, obj_len, &off) != 0) {
        return -1;
    }
    if (append_pair(band, id, off) != 0) {
        return -1;
    }
    *out_id = id;
    *out_off = off;
    return 0;
}

int pymergetic_rxf_intrinsic_compiler_link(
    uint8_t *band, size_t band_len, size_t *io_frontier, uint64_t arch_id,
    const uint8_t *text, size_t text_len, const uint64_t *alias_impls, unsigned nalias,
    pymergetic_rxf_intrinsic_compiler_bridge_t bridge, pymergetic_rxf_intrinsic_compiler_linked_t *out
) {
    /* the stages: parse the unit, emit the PIC bytes (the bridge
     * carries the calls) */
    pymergetic_rxf_intrinsic_compiler_function_t fn;
    if (pymergetic_rxf_intrinsic_compiler_parse(text, text_len, &fn) != 0) {
        return -1;
    }
    if (fn.ncalls != nalias) {
        return -1; /* every slot needs exactly one Impl (code.md) */
    }
    /* ROUND S6 — THE EMIT READS THE NAME: the arch id resolves to
     * its object's identity.name, the name decides the branch
     * (emit.c — emit_target_of_arch). The seed's 40/41/42 are
     * mint answers; the Binary and the pair keep the caller's
     * id — the band word stays the id, the emit branch is the
     * name. */
    uint8_t arch_name[64];
    size_t arch_name_len = 0u;
    int emit_target = pymergetic_rxf_intrinsic_compiler_emit_target_of_arch(
        band, band_len, arch_id, arch_name, sizeof(arch_name), &arch_name_len
    );
    if (emit_target < 0) {
        return -1; /* the arch is not known: <name> — the resolver named it */
    }
    pymergetic_rxf_intrinsic_compiler_emitted_t emitted;
    if (pymergetic_rxf_intrinsic_compiler_emit(
            (uint64_t)emit_target, &fn, bridge, 0, 0, 0, 0, &emitted
        )
        != 0) {
        return -1;
    }

    /* the Source object: the unit text as payload
     * (code.md — source: "The payload is the text") */
    uint64_t source_id = 0u;
    size_t source_off = 0u;
    {
        pymergetic_rxf_intrinsic_core_make_t spec;
        pymergetic_rxf_intrinsic_core_make_len_t empty;
        empty.type_face = 10u; /* the source Face of the seed */
        empty.type_impl = 0u;
        empty.face_is_set = 1u;
        empty.impl_is_set = 0u;
        empty.size_short = 0u;
        empty.size_long = 0u;
        empty.payload_short = 0u;
        empty.payload_long = 1u; /* sources are long in practice */
        empty.trash_short = 0u;
        empty.trash_long = 0u;
        empty.name_len_is_set = 0u;
        empty.payload = text;
        empty.payload_bytes = text_len;
        empty.name = 0;
        empty.name_bytes = 0u;
        empty.trash_bytes = 0u;
        spec.len = empty;
        spec.nwords = 0u;
        spec.pairs = 0;
        spec.pairs_bytes = 0u;
        uint8_t obj[1024];
        size_t obj_len = 0u;
        if (pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) != 0) {
            return -1;
        }
        if (obj_len > sizeof(obj)) {
            return -1;
        }
        if (pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj)) != 0) {
            return -1;
        }
        if (lay(band, band_len, io_frontier, obj, obj_len, &source_id, &source_off) != 0) {
            return -1;
        }
    }

    /* the Impl: identity, both inherit counters (every Impl always
     * carries them), version.impl.prev/next/bind self-closed (the
     * edition ring hangs it later; the bind names the Face the
     * CALLER resolves — round 4 self-binds 0, the Face insert is
     * the next round), code.source.text → the Source, the alias
     * pairs (bit-map.md: after the last word, in bit order —
     * include ids, then binary pairs, then alias pairs), the
     * binary pair (arch id, binary id).
     *
     * The ids follow the doc's word order: source < impl < binary
     * (the Impl names the Source and the Binary; the Binary mint
     * comes after the Impl mint). */
    uint64_t binary_id = 0u;

    /* the alias pair bytes: N pairs of (slot, impl id) —
     * bit-map.md: code.alias.count produces its pairs after the
     * binary pairs */
    uint8_t alias_bytes[16u * PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_CALLS];
    size_t alias_len = 0u;
    for (unsigned i = 0; i < nalias; ++i) {
        pymergetic_rxf_intrinsic_core_word_write(alias_bytes + alias_len, 8u, (uint64_t)i);
        alias_len += 8u;
        pymergetic_rxf_intrinsic_core_word_write(alias_bytes + alias_len, 8u, alias_impls[i]);
        alias_len += 8u;
    }
    uint64_t impl_id = 0u;
    size_t impl_off = 0u;
    {
        pymergetic_rxf_intrinsic_core_make_t spec;
        pymergetic_rxf_intrinsic_core_make_len_t empty;
        empty.type_face = 0u;
        empty.type_impl = 0u;
        empty.face_is_set = 0u;
        empty.impl_is_set = 0u;
        empty.size_short = 0u;
        empty.size_long = 0u;
        empty.payload_short = 0u;
        empty.payload_long = 0u;
        empty.trash_short = 0u;
        empty.trash_long = 0u;
        empty.name_len_is_set = 0u;
        empty.payload = 0;
        empty.payload_bytes = 0u;
        empty.name = 0;
        empty.name_bytes = 0u;
        empty.trash_bytes = 0u;
        spec.len = empty;
        unsigned w = 0u;
        spec.words[w].caps_k = 2u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
        spec.words[w].value = 0u; /* filled below: the mint */
        ++w;
        /* both inherit counters: every Impl always carries them */
        spec.words[w].caps_k = 3u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT;
        spec.words[w].value = 0u;
        ++w;
        spec.words[w].caps_k = 3u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_REVERSE_COUNT;
        spec.words[w].value = 0u;
        ++w;
        /* version.impl.prev/next/bind: self-closed until the ring */
        spec.words[w].caps_k = 4u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV;
        spec.words[w].value = 0u; /* self (filled below) */
        ++w;
        spec.words[w].caps_k = 4u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_NEXT;
        spec.words[w].value = 0u;
        ++w;
        spec.words[w].caps_k = 4u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND;
        spec.words[w].value = 0u; /* the Face (a later round) */
        ++w;
        /* code.source.text → the Source */
        spec.words[w].caps_k = 7u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_SOURCE_TEXT;
        spec.words[w].value = source_id;
        ++w;
        /* code.alias.count → N (the pairs ride the pair list) */
        if (nalias != 0u) {
            spec.words[w].caps_k = 7u;
            spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_ALIAS_COUNT;
            spec.words[w].value = (uint64_t)nalias;
            ++w;
        }
        /* code.binary.count → 1 (the pair rides the pair list) */
        spec.words[w].caps_k = 7u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT;
        spec.words[w].value = 1u;
        ++w;
        /* the Impl's id and the Binary's id: mint both before the
         * pair bytes (the pair names the binary) — the doc's word
         * order holds: source < impl < binary */
        uint64_t id = 0u;
        if (pymergetic_rxf_intrinsic_index_mint(band, band_len, &id) != 0) {
            return -1;
        }
        if (pymergetic_rxf_intrinsic_index_mint(band, band_len, &binary_id) != 0) {
            return -1;
        }
        spec.words[0].value = id;
        spec.words[3].value = id; /* prev: self */
        spec.words[4].value = id; /* next: self */

        /* the binary pair bytes: (arch id, binary id) */
        uint8_t binary_pairs[16u];
        pymergetic_rxf_intrinsic_core_word_write(binary_pairs, 8u, arch_id);
        pymergetic_rxf_intrinsic_core_word_write(binary_pairs + 8u, 8u, binary_id);
        /* the pairs after the last word: binary pairs, then alias
         * pairs (bit order; no include list this round) */
        uint8_t pairs[16u + 16u * PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_CALLS];
        size_t pairs_len = 0u;
        for (size_t i = 0; i < 16u; ++i) {
            pairs[pairs_len++] = binary_pairs[i];
        }
        for (size_t i = 0; i < alias_len; ++i) {
            pairs[pairs_len++] = alias_bytes[i];
        }

        spec.nwords = w;
        spec.pairs = pairs;
        spec.pairs_bytes = pairs_len;

        uint8_t obj[1024];
        size_t obj_len = 0u;
        if (pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) != 0) {
            return -1;
        }
        if (obj_len > sizeof(obj)) {
            return -1;
        }
        if (pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj)) != 0) {
            return -1;
        }
        /* the pre-minted id: lay would mint again — the Impl
         * places with the id it already named in its words */
        size_t off = 0u;
        if (pymergetic_rxf_intrinsic_band_write(band, band_len, io_frontier, obj, obj_len, &off)
            != 0) {
            return -1;
        }
        if (append_pair(band, id, off) != 0) {
            return -1;
        }
        impl_id = id;
        impl_off = off;
    }

    /* the Binary: identity, code.binary.arch/entry, use.count 0,
     * code.edition.bind → the Impl (the way back — code.md), the
     * PIC payload */
    size_t binary_off = 0u;
    {
        pymergetic_rxf_intrinsic_core_make_t spec;
        pymergetic_rxf_intrinsic_core_make_len_t empty;
        empty.type_face = 0u;
        empty.type_impl = 0u;
        empty.face_is_set = 0u;
        empty.impl_is_set = 0u;
        empty.size_short = 0u;
        empty.size_long = 0u;
        empty.payload_short = 0u;
        empty.payload_long = 1u;
        empty.trash_short = 0u;
        empty.trash_long = 0u;
        empty.name_len_is_set = 0u;
        empty.payload = emitted.code;
        empty.payload_bytes = emitted.code_len;
        empty.name = 0;
        empty.name_bytes = 0u;
        empty.trash_bytes = 0u;
        spec.len = empty;
        unsigned w = 0u;
        spec.words[w].caps_k = 2u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
        spec.words[w].value = binary_id; /* the pre-minted id */
        ++w;
        spec.words[w].caps_k = 7u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ARCH;
        spec.words[w].value = arch_id;
        ++w;
        spec.words[w].caps_k = 7u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ENTRY;
        spec.words[w].value = (uint64_t)emitted.entry;
        ++w;
        spec.words[w].caps_k = 7u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT;
        spec.words[w].value = 0u;
        ++w;
        spec.words[w].caps_k = 7u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_EDITION_BIND;
        spec.words[w].value = impl_id; /* the way back to the Impl */
        ++w;
        spec.nwords = w;
        spec.pairs = 0;
        spec.pairs_bytes = 0u;
        uint8_t obj[1024];
        size_t obj_len = 0u;
        if (pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) != 0) {
            return -1;
        }
        if (obj_len > sizeof(obj)) {
            return -1;
        }
        if (pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj)) != 0) {
            return -1;
        }
        /* lay with the PRE-MINTED id: the band.write places it,
         * the pair append needs the id — write it by hand (the
         * mint already happened; lay() would mint again) */
        size_t off = 0u;
        if (pymergetic_rxf_intrinsic_band_write(band, band_len, io_frontier, obj, obj_len, &off)
            != 0) {
            return -1;
        }
        if (append_pair(band, binary_id, off) != 0) {
            return -1;
        }
        binary_off = off;
    }

    out->impl_id = impl_id;
    out->impl_off = impl_off;
    out->source_id = source_id;
    out->source_off = source_off;
    out->binary_id = binary_id;
    out->binary_off = binary_off;
    out->entry = emitted.entry;
    out->code_len = emitted.code_len;
    out->nslots = nalias;
    return 0;
}
