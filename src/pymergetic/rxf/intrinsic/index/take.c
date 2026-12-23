/* pymergetic.rxf.intrinsic.index.take — the unit.
 *
 * The header is the ABI (take.h); this unit includes it and
 * the doors it calls — lookup (the placeholder's place), the
 * header walk (the owner word's presence names the placeholder),
 * the snippet primitives (the copy).
 *
 * THE RELOCATION (id-index.md — *The placeholder mint*): the
 * real object's bytes land at the destination with the
 * placeholder's id, the index pair flips to the destination, the
 * placeholder's old bytes become trash. The pair flip walks the
 * alloc ring (the same ring lookup walks): the pair may sit in
 * any table — the flip finds it the honest way, pair by pair,
 * and rewrites the offset word. The trash mark (alloc.free's
 * mark-then-compact law): the old bytes become the format's own
 * HOLE shape (groups.md — the hole: gate + caps 1 with
 * body.trash only) — the anchor STAYS (the walk's no-gap law: a
 * freed stretch is an object the walk steps over by its own
 * length, never a gap it refuses), the trash length covers the
 * rest of the old room. The bytes are the allocation's
 * business; compaction reclaims them.
 */
#include "pymergetic/rxf/intrinsic/index/take.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/index/__init__.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

/* Flip the pair of an id in the alloc ring: find the table and
 * the pair the honest way (the ring walk lookup walks), rewrite
 * the offset word. Returns 0 on success; -1 when no pair names
 * the id. */
static int pair_rebind(uint8_t *band, size_t band_len, uint64_t id, size_t new_off) {
    size_t table_off = 0u;
    size_t first = table_off;
    for (;;) {
        if (table_off >= band_len) {
            return -1;
        }
        pymergetic_rxf_intrinsic_core_layout_t table;
        if (pymergetic_rxf_intrinsic_core_layout_read(band + table_off, &table) != 0) {
            return -1;
        }
        if (table_off + table.total_len > band_len) {
            return -1;
        }
        uint8_t c2 = pymergetic_rxf_intrinsic_core_caps_get(&table.header, 2u);
        if ((c2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT) == 0u) {
            return -1; /* not an alloc object */
        }
        uint64_t count = 0u;
        if (pymergetic_rxf_intrinsic_core_word_get(
                band + table_off, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT, &count
            )
            != 0) {
            return -1;
        }
        for (uint64_t i = 0u; i < count; ++i) {
            size_t pair = table.payload_off + PYMERGETIC_RXF_INTRINSIC_INDEX_PAIR_BYTES * (size_t)i;
            if (pair + PYMERGETIC_RXF_INTRINSIC_INDEX_PAIR_BYTES > table.total_len) {
                return -1; /* a pair past the object */
            }
            uint64_t pid = pymergetic_rxf_intrinsic_core_word_read(band + table_off + pair, 8u);
            if (pid == id) {
                pymergetic_rxf_intrinsic_core_word_write(
                    band + table_off + pair + 8u, 8u, (uint64_t)new_off
                );
                return 0;
            }
        }
        uint64_t next = 0u;
        if (pymergetic_rxf_intrinsic_core_word_get(
                band + table_off, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT, &next
            )
            != 0) {
            return -1;
        }
        if ((size_t)next == first || (size_t)next == table_off) {
            return -1; /* the ring closed: no pair names the id */
        }
        table_off = (size_t)next;
    }
}

int pymergetic_rxf_intrinsic_index_take(
    uint8_t *band, size_t band_len, uint64_t placeholder_id, size_t dst_off, const uint8_t *obj,
    size_t obj_len
) {
    /* the placeholder's place */
    size_t ph_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, placeholder_id, &ph_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t ph;
    if (pymergetic_rxf_intrinsic_core_layout_read(band + ph_off, &ph) != 0) {
        return -1;
    }

    /* the owner word names the placeholder: only a placeholder
     * (caps 8 bit 3 set) may be consumed — a real object's id is
     * not a door. */
    uint8_t c8 = pymergetic_rxf_intrinsic_core_caps_get(&ph.header, 8u);
    if ((c8 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_PLACEHOLDER_OWNER) == 0u) {
        return -1; /* not a placeholder: refused */
    }

    /* the destination must lie inside the band and hold the
     * object whole */
    if (dst_off >= band_len || obj_len == 0u || (obj_len & 7u) != 0u
        || dst_off + obj_len > band_len) {
        return -1;
    }

    /* THE MOVE LAW (header.md): write the new bytes first, while
     * the old object still stands. The real object lands at the
     * destination — the caller made it without the owner word
     * (it is real now); its identity.me word carries the
     * placeholder's id (the caller wrote the id into the spec). */
    for (size_t i = 0u; i < obj_len; ++i) {
        pymergetic_rxf_intrinsic_core_byte_set(
            band + dst_off + i, pymergetic_rxf_intrinsic_core_byte_get(obj + i)
        );
    }

    /* the pair flips LAST (header.md: the rebind is the final
     * step — a reader that holds the old offset finds the
     * placeholder's bytes still whole, a reader that takes the
     * new pair finds the real object) */
    if (pair_rebind(band, band_len, placeholder_id, dst_off) != 0) {
        return -1;
    }

    /* the placeholder's old bytes become trash: the format's own
     * hole shape (groups.md — gate + caps 1 with body.trash
     * only), the anchor STAYS so the walk stays gate-to-gate (a
     * freed stretch is an object the walk steps over by its own
     * length, never a gap it refuses — the no-gap law) —
     * alloc.free's mark-then-compact law; the bytes are the
     * allocation's business (compaction reclaims them). The hole
     * covers the old object's WHOLE room: the trash length names
     * everything past the hole's own prefix, so the walk steps
     * from the old gate to the next object whatever the
     * placeholder's shape was. The hole's prefix is 3 bytes (gate,
     * caps 1, the trash length) — the old room must hold it. */
    if (ph.total_len < 16u || ph.total_len - 3u > 255u) {
        return -1; /* a placeholder too small or too large for the short trash mark */
    }
    pymergetic_rxf_intrinsic_core_byte_set(band + ph_off, 0x05u); /* gate: anchor + caps 1 */
    pymergetic_rxf_intrinsic_core_byte_set(band + ph_off + 1u, 0x40u); /* caps 1: trash.short */
    pymergetic_rxf_intrinsic_core_byte_set(band + ph_off + 2u, (uint8_t)(ph.total_len - 3u));
    return 0;
}
