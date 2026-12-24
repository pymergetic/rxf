/* pymergetic.rxf.intrinsic.index.fill — the unit.
 *
 * The header is the ABI (fill.h); this unit includes it and the
 * doors it calls — lookup, mint (the wrap-safe id source), the
 * mint's circle cursor (round CH), make/write (the placeholder
 * objects land), word_set (the register's rebind), the root's
 * pair append (the same law edition.make and run.make follow).
 *
 * THE BATCH (id-index.md — *The placeholder mint*): n placeholder
 * objects in ONE pass — the ids mint first (world.mint, M1's
 * wrap-safe walk), then the objects lay at the frontier gate to
 * gate (the no-gap law: a reserved id without an object would
 * break the walk), each carrying identity.me and the
 * placeholder.owner word naming the register. The placeholders
 * carry NO tree words and NO ring words of a wider ring: the
 * owner word alone identifies a series member (the diet round
 * CH retired the write-only ring.inst self-words — take refuses
 * anything without caps 8 bit 3, the register's words name the
 * series, nothing ever read the self-words).
 *
 * ROUND CH — THE CIRCLE THREADS (identity.md — *The circle*):
 * every minted object is a band citizen; the circle closes
 * through the placeholders too. The batch threads the words the
 * honest way: the FIRST member's prev is the mint cursor's last
 * id (the newest minted object before the batch — the root when
 * none), each member's next names the next, the LAST member's
 * next names the root (the circle closes root -> ... -> members
 * -> root). The root's identity.next opens the circle when the
 * cursor was the root itself (a band whose only member is the
 * root: the root's next names the OLDEST, its prev the NEWEST —
 * the words the picture spells). ONE root edit per batch (the
 * same law the world.mint move rides): the fill touches the root
 * once, through the mint's own cursor word and the root's next.
 */
#include "pymergetic/rxf/intrinsic/index/fill.h"

#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/core/word_set.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/intrinsic/index/next.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

/* the fill's id room: one series holds at most this many
 * placeholders — the batch lays them in one pass, and the door's
 * caller (a CPU register for one run start) never needs more
 * than a run's worst case. A fill past the bound refuses and
 * names itself, never half-lays. */
#define PYMERGETIC_RXF_INTRINSIC_INDEX_FILL_MAX 1024u

/* The root's identity.next place, when the root carries the
 * word (the circle's open end — the oldest member). Returns 0 on
 * success; -1 when the word is absent (the pre-chain root). */
static int fill_root_next_place(const uint8_t *band, size_t *out_place) {
    pymergetic_rxf_intrinsic_core_layout_t root;
    if (pymergetic_rxf_intrinsic_core_layout_read(band, &root) != 0) {
        return -1;
    }
    uint8_t c2 = pymergetic_rxf_intrinsic_core_caps_get(&root.header, 2u);
    if ((c2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NEXT) == 0u) {
        return -1;
    }
    return pymergetic_rxf_intrinsic_core_word_place(
        &root, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NEXT, out_place
    );
}

int pymergetic_rxf_intrinsic_index_fill(
    uint8_t *band, size_t band_len, size_t *io_frontier, uint64_t register_id, uint64_t n
) {
    if (n == 0u || n > PYMERGETIC_RXF_INTRINSIC_INDEX_FILL_MAX) {
        return -1; /* an empty or oversized series: refused, never half-laid */
    }

    /* the register's offset and its words (the rebind needs the
     * same three words the draw reads) */
    size_t reg_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, register_id, &reg_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t reg;
    if (pymergetic_rxf_intrinsic_core_layout_read(band + reg_off, &reg) != 0) {
        return -1;
    }
    uint8_t c4 = pymergetic_rxf_intrinsic_core_caps_get(&reg.header, 4u);
    uint8_t c5 = pymergetic_rxf_intrinsic_core_caps_get(&reg.header, 5u);
    if ((c4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_HOLD_INST_HEAD) == 0u
        || (c4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_HOLD_INST_COUNT) == 0u
        || (c5 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_RING_INST_NEXT) == 0u) {
        return -1; /* not a register: the series words are missing */
    }

    /* the circle's cursor: the mint's last answer (the newest
     * minted object's id — the member's prev), and the root's
     * open end. A pre-circle root (no identity words on it)
     * keeps the old shape: the members close on themselves (the
     * honest downgrade, documented — the circle is the root's
     * own upgrade, never the fill's refusal). */
    uint64_t cursor = 0u; /* the prev of the first member */
    int has_circle =
        (pymergetic_rxf_intrinsic_index_mint_last(band, band_len, &cursor) == 0) ? 1 : 0;
    size_t root_next_place = 0u;
    int root_carries_next = (fill_root_next_place(band, &root_next_place) == 0) ? 1 : 0;

    /* the ids: n fresh answers from the mint (M1's wrap-safe walk
     * — the caller holds the root's gate lock; the mint is a
     * root edit). STACK room, never static: two fills from two
     * threads never share state (the reentrant law). */
    uint64_t ids[PYMERGETIC_RXF_INTRINSIC_INDEX_FILL_MAX];
    for (uint64_t i = 0u; i < n; ++i) {
        if (pymergetic_rxf_intrinsic_index_mint(band, band_len, &ids[i]) != 0) {
            return -1;
        }
    }
    /* the mint's cursor now names the LAST id of the batch (the
     * mint moved it per answer) — the batch's own newest. The
     * words below close the circle through the root: the last
     * member's next names the root, the root's prev (the cursor)
     * already names the last member. */

    /* the batch: n placeholder objects at the frontier, gate to
     * gate. Each carries identity.me, the circle words
     * (identity.prev/next — round CH: the member's prev names
     * the mint-order predecessor, the next the successor, the
     * last one's next names the root), and the placeholder.owner
     * word naming the register — the ownership (the owner word
     * is what makes the placeholder legible to every seat: a
     * reader that meets it knows what it is and who owns it). */
    size_t frontier = *io_frontier;
    for (uint64_t i = 0u; i < n; ++i) {
        pymergetic_rxf_intrinsic_core_make_t spec;
        {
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
        }
        /* the circle words: the honest thread (round CH) */
        uint64_t prev_id = (has_circle != 0) ? ((i == 0u) ? cursor : ids[i - 1u]) : ids[i];
        uint64_t next_id;
        if (has_circle != 0) {
            next_id = (i + 1u == n) ? 0u : ids[i + 1u]; /* the last one closes on the root */
        } else {
            next_id = ids[i]; /* the pre-circle shape: self-closed */
        }
        unsigned w = 0u;
        spec.words[w].caps_k = 2u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
        spec.words[w].value = ids[i];
        ++w;
        spec.words[w].caps_k = 2u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_PREV;
        spec.words[w].value = prev_id;
        ++w;
        spec.words[w].caps_k = 2u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NEXT;
        spec.words[w].value = next_id;
        ++w;
        spec.words[w].caps_k = 8u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_PLACEHOLDER_OWNER;
        spec.words[w].value = register_id; /* the ownership */
        ++w;
        spec.nwords = w;
        spec.pairs = 0;
        spec.pairs_bytes = 0u;

        uint8_t obj[256];
        size_t obj_len = 0u;
        if (pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) != 0) {
            return -1;
        }
        if (pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj)) != 0) {
            return -1;
        }
        size_t ph_off = 0u;
        if (pymergetic_rxf_intrinsic_band_write(band, band_len, &frontier, obj, obj_len, &ph_off)
            != 0) {
            return -1;
        }

        /* the pair: the placeholder must resolve immediately (the
         * consume path walks through lookup) — the root's table
         * gains it, the same law edition.make and run.make follow
         * (a fresh id is larger than every other, its pair lands
         * at the end). */
        {
            pymergetic_rxf_intrinsic_core_layout_t root;
            if (pymergetic_rxf_intrinsic_core_layout_read(band, &root) != 0) {
                return -1;
            }
            uint8_t rc2 = pymergetic_rxf_intrinsic_core_caps_get(&root.header, 2u);
            if ((rc2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT) == 0u
                || (rc2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE) == 0u) {
                return -1;
            }
            uint64_t table_count = 0u;
            if (pymergetic_rxf_intrinsic_core_word_get(
                    band, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT, &table_count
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
            if (table_count >= size) {
                return -1; /* the table is full: a second table is the save's law */
            }
            size_t pair = root.payload_off + 16u * (size_t)table_count;
            if (pair + 16u > root.total_len) {
                return -1;
            }
            pymergetic_rxf_intrinsic_core_word_write(band + pair, 8u, ids[i]);
            pymergetic_rxf_intrinsic_core_word_write(band + pair + 8u, 8u, (uint64_t)ph_off);
            if (pymergetic_rxf_intrinsic_core_word_set(
                    band, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT, table_count + 1u
                )
                != 0) {
                return -1;
            }
        }
    }

    /* the circle's open end moves once, the batch's whole root
     * edit: when the root carries the next word and the cursor
     * sat at the root (the band's oldest member IS the root — no
     * member minted before this batch), the root's next opens
     * the circle at the batch's first member. The root's prev
     * (the cursor) already names the last member — the mint moved
     * it with every answer. */
    if (has_circle != 0 && root_carries_next != 0 && cursor == 0u) {
        pymergetic_rxf_intrinsic_core_word_write(
            pymergetic_rxf_intrinsic_core_ptr_add_mut(band, root_next_place), 8u, ids[0]
        );
    }

    /* the register's rebind: hold.inst.head the first id,
     * hold.inst.count n, ring.inst.next the cursor at the head
     * (the series is fresh — every id undrawn). The caller holds
     * the register's lock (the rebind is a register edit) beside
     * the root's. */
    if (pymergetic_rxf_intrinsic_core_word_set(
            band + reg_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_HOLD_INST_HEAD, ids[0]
        )
        != 0) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_word_set(
            band + reg_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_HOLD_INST_COUNT, n
        )
        != 0) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_word_set(
            band + reg_off, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_RING_INST_NEXT, ids[0]
        )
        != 0) {
        return -1;
    }

    *io_frontier = frontier;
    return 0;
}
