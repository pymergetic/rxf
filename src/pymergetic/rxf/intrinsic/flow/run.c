/* pymergetic.rxf.intrinsic.flow.run — the unit.
 *
 * The header is the ABI (run.h); this unit includes it and the
 * step door it loops over (the same law as the reader cluster:
 * band_walk loops band_open's step arithmetic — the door is the
 * loop's body). The live bind (run.h — the bind law) resolves
 * a composed callee through the band: lookup the Face,
 * version.face.current names the live Impl, the Impl's payload
 * IS the callee's stream, the SAME loop runs it.
 *
 * ROUND 15 — THE OPERATOR DOORS (run.h — the slot path): a
 * target the CURRENT Impl's alias table carries as a slot binds
 * the door's Impl (live: the pair pins an Impl id, the door's
 * Face re-resolves current — a re-point changes the answer with
 * the bytes unchanged), picks the binary for the arch, pins,
 * calls, unpins. The argument resolution is the runner's half
 * of the op cluster's body split: word doors take words (value
 * objects resolved through the index pairs), the field doors
 * take the resolved PLACE (the base object's payload word names
 * the instance — the reference law; the field object's
 * layout.offset and the ref's width place the field inside the
 * instance payload).
 *
 * THE EXECUTABLE PAGE (the honest host half of the jump): the
 * Binary's payload is PIC bytes with an entry offset
 * (code.binary.entry); a host cannot execute bytes in place, so
 * the runner copies the payload to a fresh executable page and
 * enters at the entry — the firmware seat jumps from the band
 * bytes directly (code.md — Run; the page is the host's answer
 * of the same law, the bytes never change).
 *
 * ROUND P1 — THE ALIAS CACHE: an operator call resolves its slot
 * through the CURRENT Impl's alias pairs EVERY call, and the
 * pair location walk (the pairs_at arithmetic: inherit pairs,
 * layout.field pairs, include ids, binary pairs, then the alias
 * pairs) is a per-call cost the fold loops pay per step. THE
 * PREMISE the cache stands on: an Impl's alias table is IMMUTABLE
 * for the duration of a run — editions are live-bound at the
 * FACE level (version.face.current moves, the alias pair keeps
 * naming the door's Impl id), a re-point changes which Impl the
 * runner picks up on its NEXT resolution, never the pairs of an
 * Impl already standing; the runner's own writes (pin/unpin of
 * code.use.count, the argv payload words, the field stores)
 * touch words and payload bytes, never an Impl's caps or its
 * pairs. So the run context remembers the last N Impls' alias
 * pair locations (the Impl's band offset -> where its alias
 * pairs stand + how many), N = 8 — the tour runs few Impls; a
 * plain array, no hash, INVALIDATED BY NOTHING (the premise),
 * consulted before the walk. The walk itself keeps its shape:
 * the alias pairs ride in the table's own order, the scan stays
 * linear over the cached span.
 */
#include "pymergetic/rxf/intrinsic/flow/run.h"

#include "pymergetic/rxf/intrinsic/flow/__init__.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/bytes_get.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/flow/step.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>
#include <sys/mman.h>

/* one continuation frame of the chain (run.h — the continuation
 * law): the caller's stream, the pc after the call, the result
 * object the callee's answer lands in. The frame also parks the
 * caller's Impl LAYOUT (by value): the alias table the caller's
 * own slot calls resolve through — the pop restores it without
 * a second band walk. */
typedef struct {
    const uint64_t *steps;    /* the caller's stream */
    size_t steps_words;       /* its length in words */
    size_t pc;                /* where the caller resumes */
    uint64_t result_id;       /* where the answer lands */
    pymergetic_rxf_intrinsic_core_layout_t impl; /* the caller's Impl */
    size_t impl_off;          /* the caller's Impl's band offset */
} pymergetic_rxf_intrinsic_flow_frame_t;

/* the door call's machine signature (emit.h — the emitted entry
 * takes its arguments in the SysV registers, answers in rax) */
typedef uint64_t (*pymergetic_rxf_intrinsic_flow_door_t)(uint64_t, uint64_t, uint64_t);

/* ROUND P1 — THE ALIAS CACHE: one remembered Impl. The key is the
 * Impl's BAND OFFSET (the layout the runner already holds pins
 * the same object; an offset is exact, an id would cost a
 * lookup). The value is where the Impl's alias pairs stand and
 * how many — the pairs_at arithmetic's answer. PREMISE: an
 * Impl's alias table is immutable for the duration of a run
 * (the header comment above spells the law); the cache is never
 * invalidated — a caller that re-points a Face between TWO runs
 * changes the NEXT run's Impl pick, never a cached span inside
 * one. The entries ride the run context (run_loop's frame, the
 * same law the continuation chain keeps: STACK, never static —
 * the seats run their tests in parallel threads). */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_ALIAS_CACHE 8u

typedef struct {
    size_t impl_off;  /* the Impl's band offset (the key; 0 unused) */
    size_t pairs_at;  /* where its alias pairs stand (a band offset) */
    uint64_t count;   /* how many alias pairs the table holds */
} pymergetic_rxf_intrinsic_flow_alias_entry_t;

/* THE LIVE BIND (run.h): resolve a call target through the band.
 * The target is a Face id; version.face.current names the live
 * Impl; the Impl's payload is the callee's step stream. Answers
 * the stream and its length; -1 when any hop refuses (the id
 * does not resolve, the Face carries no current, the Impl holds
 * no payload — an intrinsic callee answers a binary, not a
 * stream: refused by THIS door, the slot path runs it). */
static int live_bind(
    uint8_t *band, size_t band_len, uint64_t face_id,
    const uint64_t **out_steps, size_t *out_words
) {
    /* the Face by id */
    size_t face_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, face_id, &face_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t face;
    if (pymergetic_rxf_intrinsic_core_layout_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, face_off), &face
        )
        != 0) {
        return -1;
    }

    /* version.face.current names the live Impl (code.md — Run) */
    uint8_t c4 = pymergetic_rxf_intrinsic_core_caps_get(&face.header, 4u);
    if ((c4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT) == 0u) {
        return -1; /* the Face carries no current word */
    }
    size_t place;
    if (pymergetic_rxf_intrinsic_core_word_place(
            &face, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, &place
        )
        != 0) {
        return -1;
    }
    uint64_t impl_id = pymergetic_rxf_intrinsic_core_word_read(
        pymergetic_rxf_intrinsic_core_ptr_add(band, face_off + place), 8u
    );

    /* the Impl by id */
    size_t impl_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, impl_id, &impl_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t impl;
    if (pymergetic_rxf_intrinsic_core_layout_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off), &impl
        )
        != 0) {
        return -1;
    }

    /* an intrinsic callee carries a binary — this door runs
     * streams (flow.md: "a composed target has no binary: it has
     * steps"); the binary pair names the slot path, not this one */
    uint8_t c7 = pymergetic_rxf_intrinsic_core_caps_get(&impl.header, 7u);
    if ((c7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT) != 0u) {
        return -1; /* an intrinsic Impl: the live bind of THIS door
                    * refuses — the slot path runs it */
    }
    /* an intrinsic carrying code.source.text is likewise not a
     * stream; the honest check is the payload: a composed Impl's
     * payload is its whole body */
    if (impl.payload_bytes < 8u || (impl.payload_bytes & 7u) != 0u) {
        return -1; /* no stream (or not word-aligned): refused */
    }
    *out_steps = (const uint64_t *)pymergetic_rxf_intrinsic_core_ptr_add(
        band, impl_off + impl.payload_off
    );
    *out_words = impl.payload_bytes / 8u;
    return 0;
}

/* WHERE an Impl's alias pairs stand and how many it holds: the
 * pairs_at arithmetic (the pairs ride AFTER the last word,
 * behind the inherit pairs, the layout.field pairs, the include
 * ids and the binary pairs — bit order, bit-map.md), the same
 * walk alias_pair_of spelled inline before round P1. Answers 0
 * and the span; -1 when the Impl carries no alias table or a
 * count word refuses. The COUNT reads from the band every call
 * (the table's own word, never a cached copy): the span cache
 * below parks the answer of THIS walk, the count rides the same
 * entry — the premise (the header comment) makes both honest. */
static int alias_span_of(
    uint8_t *band, const pymergetic_rxf_intrinsic_core_layout_t *impl, size_t impl_off,
    size_t *out_pairs_at, uint64_t *out_count
) {
    uint8_t c7 = pymergetic_rxf_intrinsic_core_caps_get(&impl->header, 7u);
    if ((c7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_ALIAS_COUNT) == 0u) {
        return -1; /* no alias table: not a slot target */
    }
    size_t place = 0u;
    if (pymergetic_rxf_intrinsic_core_word_place(
            impl, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_ALIAS_COUNT, &place
        )
        != 0) {
        return -1;
    }
    uint64_t count = pymergetic_rxf_intrinsic_core_word_read(
        pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + place), 8u
    );
    /* the alias pairs ride AFTER the last word, behind the
     * include ids and the binary pairs (bit order — bit-map.md):
     * the pairs start walks the same arithmetic layout_read did */
    size_t pairs_at = impl_off + impl->words_start + impl->words_len;
    /* inherit.bases.count pairs (caps 3 bit 6, 16 bytes each) */
    {
        uint8_t c3 = pymergetic_rxf_intrinsic_core_caps_get(&impl->header, 3u);
        if ((c3 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT) != 0u
            && pymergetic_rxf_intrinsic_core_word_place(
                   impl, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT, &place
               )
                == 0) {
            uint64_t n = pymergetic_rxf_intrinsic_core_word_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + place), 8u
            );
            pairs_at += 16u * (size_t)n;
        }
    }
    /* layout.field.count pairs (caps 5 bit 3, 16 bytes each) */
    {
        uint8_t c5 = pymergetic_rxf_intrinsic_core_caps_get(&impl->header, 5u);
        if ((c5 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT) != 0u
            && pymergetic_rxf_intrinsic_core_word_place(
                   impl, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT, &place
               )
                == 0) {
            uint64_t n = pymergetic_rxf_intrinsic_core_word_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + place), 8u
            );
            pairs_at += 16u * (size_t)n;
        }
    }
    /* include ids (caps 7 bit 1, 8 bytes each) */
    if ((c7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_INCLUDE_COUNT) != 0u
        && pymergetic_rxf_intrinsic_core_word_place(
               impl, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_INCLUDE_COUNT, &place
           )
            == 0) {
        uint64_t n = pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + place), 8u
        );
        pairs_at += 8u * (size_t)n;
    }
    /* binary pairs (caps 7 bit 2, 16 bytes each) */
    if ((c7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT) != 0u
        && pymergetic_rxf_intrinsic_core_word_place(
               impl, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT, &place
           )
            == 0) {
        uint64_t n = pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + place), 8u
        );
        pairs_at += 16u * (size_t)n;
    }
    *out_pairs_at = pairs_at;
    *out_count = count;
    return 0;
}

/* ROUND P1 — THE CACHE CONSULT: the entry of an Impl in the run
 * context's cache, or NULL when it is not in (the caller walks
 * the span and fills it). The premise (the header comment): an
 * Impl's alias table is immutable for the duration of a run, so
 * a remembered span stays honest — nothing invalidates it. */
static pymergetic_rxf_intrinsic_flow_alias_entry_t *alias_cache_find(
    pymergetic_rxf_intrinsic_flow_alias_entry_t *cache, size_t impl_off
) {
    for (size_t i = 0u; i < PYMERGETIC_RXF_INTRINSIC_FLOW_ALIAS_CACHE; ++i) {
        if (cache[i].impl_off == impl_off) {
            return &cache[i];
        }
    }
    return 0;
}

/* the cache's next slot: the plain round-robin hand (the tour
 * runs few Impls — the oldest entry parts first, no LRU book) */
static pymergetic_rxf_intrinsic_flow_alias_entry_t *alias_cache_pick(
    pymergetic_rxf_intrinsic_flow_alias_entry_t *cache, size_t *cursor
) {
    pymergetic_rxf_intrinsic_flow_alias_entry_t *slot = &cache[*cursor];
    *cursor = (*cursor + 1u) % PYMERGETIC_RXF_INTRINSIC_FLOW_ALIAS_CACHE;
    return slot;
}

/* the alias pair a slot names on the CURRENT Impl: answers the
 * Impl id the slot pins; -1 when the Impl carries no alias
 * table or the slot is not in it (run.h — the disambiguation
 * law: a target is a slot exactly when the table carries it).
 * ROUND P1: the span (where the pairs stand, how many) comes
 * from the run context's CACHE first — the per-call pairs_at
 * walk is the cost the cache takes off the fold loops' hot
 * path. The cache rides the caller's frame (run_loop's own,
 * STACK — never static: the seats run their tests in parallel
 * threads), so it is handed down, never held in a unit state.
 * The scan over the pairs keeps its old shape: the alias pairs
 * ride in the table's own order (never sorted — the pairs hold
 * SLOTS, the lowering lays them in use order), the walk stays
 * linear over the cached span. */
static int alias_pair_of(
    uint8_t *band, const pymergetic_rxf_intrinsic_core_layout_t *impl, size_t impl_off,
    uint64_t slot, pymergetic_rxf_intrinsic_flow_alias_entry_t *cache, size_t *cache_cursor,
    uint64_t *out_impl_id
) {
    pymergetic_rxf_intrinsic_flow_alias_entry_t *entry = alias_cache_find(cache, impl_off);
    size_t pairs_at = 0u;
    uint64_t count = 0u;
    if (entry != 0) {
        pairs_at = entry->pairs_at;
        count = entry->count;
    } else if (alias_span_of(band, impl, impl_off, &pairs_at, &count) == 0) {
        entry = alias_cache_pick(cache, cache_cursor);
        entry->impl_off = impl_off;
        entry->pairs_at = pairs_at;
        entry->count = count;
    } else {
        return -1; /* no alias table: not a slot target */
    }
    if (count == 0u) {
        return -1; /* the table holds no pair: not a slot target */
    }
    /* the alias pairs: (slot, Impl id) in the table's order */
    for (uint64_t i = 0u; i < count; ++i) {
        uint64_t s = pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(
                band, pairs_at + 16u * (size_t)i
            ),
            8u
        );
        if (s == slot) {
            *out_impl_id = pymergetic_rxf_intrinsic_core_word_read(
                pymergetic_rxf_intrinsic_core_ptr_add(
                    band, pairs_at + 16u * (size_t)i + 8u
                ),
                8u
            );
            return 0;
        }
    }
    return -1; /* the slot is not in the table */
}

/* the width door resolution: the argument value object's word */
static int arg_word(
    uint8_t *band, size_t band_len, uint64_t id, uint64_t *out_word
) {
    return pymergetic_rxf_intrinsic_flow_value_word(band, band_len, id, out_word);
}

/* THE PLACE RESOLUTION (the field doors' runner half): the base
 * object's payload word names the INSTANCE (the reference law);
 * the field object's layout.offset places the field; the width
 * follows the ref (language.md: a width lives once — the field
 * object's ref.face names the scalar Face, the scalar Impl's
 * layout.width is the width). Answers the place inside the band
 * and the width; -1 on any refused hop. */
static int field_place(
    uint8_t *band, size_t band_len, uint64_t base_id, uint64_t field_id, size_t *out_at,
    uint64_t *out_width
) {
    /* the base object's word: the instance's id */
    uint64_t inst_id = 0u;
    if (pymergetic_rxf_intrinsic_flow_value_word(band, band_len, base_id, &inst_id) != 0) {
        return -1;
    }
    size_t inst_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, inst_id, &inst_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t inst;
    if (pymergetic_rxf_intrinsic_core_layout_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, inst_off), &inst
        )
        != 0) {
        return -1;
    }
    /* the field object: layout.offset */
    size_t fld_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, field_id, &fld_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t fld;
    if (pymergetic_rxf_intrinsic_core_layout_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, fld_off), &fld
        )
        != 0) {
        return -1;
    }
    uint8_t fc5 = pymergetic_rxf_intrinsic_core_caps_get(&fld.header, 5u);
    if ((fc5 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_OFFSET) == 0u) {
        return -1; /* the field carries no offset word */
    }
    size_t place = 0u;
    if (pymergetic_rxf_intrinsic_core_word_place(
            &fld, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_OFFSET, &place
        )
        != 0) {
        return -1;
    }
    uint64_t offset = pymergetic_rxf_intrinsic_core_word_read(
        pymergetic_rxf_intrinsic_core_ptr_add(band, fld_off + place), 8u
    );
    /* the width: the ref.face names the scalar Face; the scalar
     * Impl's layout.width answers the width. When the ref rides
     * unresolved (a test tree without the scalar width), the
     * width falls to the instance's whole word — the honest
     * stand-in the caller's tree decides.
     *
     * ROUND 17 — THE REFERENCE CAP: a field typed to a class or
     * a struct holds the INSTANCE ID (the reference law:
     * language.md — a typed slot holds the instance's id), an
     * id word of 8 bytes — the type Impl's layout.width names
     * the INSTANCE's width, never the reference's. The reader
     * caps the width at 8: a scalar's width rides through
     * (1/2/4/8), a reference reads its id word; a field wider
     * than a word (an inline instance value) is not this
     * round's law. */
    uint64_t width = 8u;
    if ((fc5 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_FACE) != 0u
        && pymergetic_rxf_intrinsic_core_word_place(
               &fld, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_FACE, &place
           )
            == 0) {
        uint64_t face_id = pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, fld_off + place), 8u
        );
        size_t sface_off = 0u;
        if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, face_id, &sface_off) == 0) {
            pymergetic_rxf_intrinsic_core_layout_t sface;
            if (pymergetic_rxf_intrinsic_core_layout_read(
                    pymergetic_rxf_intrinsic_core_ptr_add(band, sface_off), &sface
                )
                == 0) {
                uint8_t sc4 = pymergetic_rxf_intrinsic_core_caps_get(&sface.header, 4u);
                if ((sc4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT) != 0u
                    && pymergetic_rxf_intrinsic_core_word_place(
                           &sface, 4u,
                           PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, &place
                       )
                        == 0) {
                    uint64_t simpl_id = pymergetic_rxf_intrinsic_core_word_read(
                        pymergetic_rxf_intrinsic_core_ptr_add(band, sface_off + place), 8u
                    );
                    size_t simpl_off = 0u;
                    if (pymergetic_rxf_intrinsic_index_lookup(
                            band, band_len, simpl_id, &simpl_off
                        )
                        == 0) {
                        pymergetic_rxf_intrinsic_core_layout_t simpl;
                        if (pymergetic_rxf_intrinsic_core_layout_read(
                                pymergetic_rxf_intrinsic_core_ptr_add(band, simpl_off), &simpl
                            )
                            == 0) {
                            uint8_t sc5 = pymergetic_rxf_intrinsic_core_caps_get(
                                &simpl.header, 5u
                            );
                            if ((sc5 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_WIDTH) != 0u
                                && pymergetic_rxf_intrinsic_core_word_place(
                                       &simpl, 5u,
                                       PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_WIDTH, &place
                                   )
                                    == 0) {
                                width = pymergetic_rxf_intrinsic_core_word_read(
                                    pymergetic_rxf_intrinsic_core_ptr_add(
                                        band, simpl_off + place
                                    ),
                                    8u
                                );
                                /* THE REFERENCE CAP: an id word is
                                 * the widest field read (the law
                                 * above — a reference holds the
                                 * instance id, an inline value
                                 * wider than a word is not this
                                 * round's law) */
                                if (width > 8u) {
                                    width = 8u;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    /* the place: the instance payload start + the field offset */
    if (inst.payload_bytes < (size_t)offset + (size_t)width) {
        return -1; /* the field does not fit the instance */
    }
    *out_at = inst_off + inst.payload_off + (size_t)offset;
    *out_width = width;
    return 0;
}

/* THE DOOR BIND (code.md — Run, the four steps): the alias pair
 * pins an Impl id; the Impl's version.impl.bind names the door's
 * Face; the Face's current re-resolves (the re-point law: the
 * pair stays, the current moves, the answer follows); the
 * binary pair of the arch names the Binary; the Binary's payload
 * and entry answer the bytes. Returns 0 on success. */
static int door_bind(
    uint8_t *band, size_t band_len, uint64_t impl_id, uint64_t arch_id, size_t *out_binary_off,
    uint64_t *out_entry
) {
    size_t impl_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, impl_id, &impl_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t impl;
    if (pymergetic_rxf_intrinsic_core_layout_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off), &impl
        )
        != 0) {
        return -1;
    }
    /* the door's Face: version.impl.bind */
    uint8_t c4 = pymergetic_rxf_intrinsic_core_caps_get(&impl.header, 4u);
    if ((c4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND) == 0u) {
        return -1;
    }
    size_t place = 0u;
    if (pymergetic_rxf_intrinsic_core_word_place(
            &impl, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND, &place
        )
        != 0) {
        return -1;
    }
    uint64_t face_id = pymergetic_rxf_intrinsic_core_word_read(
        pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + place), 8u
    );
    /* the live follow: the Face's current (a re-point changes
     * what the next call reaches — the bytes unchanged) */
    size_t face_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, face_id, &face_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t face;
    if (pymergetic_rxf_intrinsic_core_layout_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, face_off), &face
        )
        != 0) {
        return -1;
    }
    uint8_t fc4 = pymergetic_rxf_intrinsic_core_caps_get(&face.header, 4u);
    if ((fc4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT) == 0u) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_word_place(
            &face, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, &place
        )
        != 0) {
        return -1;
    }
    uint64_t live_id = pymergetic_rxf_intrinsic_core_word_read(
        pymergetic_rxf_intrinsic_core_ptr_add(band, face_off + place), 8u
    );
    size_t live_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, live_id, &live_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t live;
    if (pymergetic_rxf_intrinsic_core_layout_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, live_off), &live
        )
        != 0) {
        return -1;
    }
    /* the binary pair of the arch (code.binary.count after the
     * last word, behind include): walk the pairs the same way
     * alias_pair_of does, then match the arch */
    uint8_t c7 = pymergetic_rxf_intrinsic_core_caps_get(&live.header, 7u);
    if ((c7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT) == 0u) {
        return -1; /* the door Impl carries no binary */
    }
    if (pymergetic_rxf_intrinsic_core_word_place(
            &live, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT, &place
        )
        != 0) {
        return -1;
    }
    uint64_t bcount = pymergetic_rxf_intrinsic_core_word_read(
        pymergetic_rxf_intrinsic_core_ptr_add(band, live_off + place), 8u
    );
    size_t pairs_at = live_off + live.words_start + live.words_len;
    {
        uint8_t c3 = pymergetic_rxf_intrinsic_core_caps_get(&live.header, 3u);
        if ((c3 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT) != 0u
            && pymergetic_rxf_intrinsic_core_word_place(
                   &live, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT, &place
               )
                == 0) {
            uint64_t n = pymergetic_rxf_intrinsic_core_word_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, live_off + place), 8u
            );
            pairs_at += 16u * (size_t)n;
        }
    }
    {
        uint8_t c5 = pymergetic_rxf_intrinsic_core_caps_get(&live.header, 5u);
        if ((c5 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT) != 0u
            && pymergetic_rxf_intrinsic_core_word_place(
                   &live, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT, &place
               )
                == 0) {
            uint64_t n = pymergetic_rxf_intrinsic_core_word_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, live_off + place), 8u
            );
            pairs_at += 16u * (size_t)n;
        }
    }
    if ((c7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_INCLUDE_COUNT) != 0u
        && pymergetic_rxf_intrinsic_core_word_place(
               &live, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_INCLUDE_COUNT, &place
           )
            == 0) {
        uint64_t n = pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, live_off + place), 8u
        );
        pairs_at += 8u * (size_t)n;
    }
    for (uint64_t i = 0u; i < bcount; ++i) {
        uint64_t arch = pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, pairs_at + 16u * (size_t)i), 8u
        );
        uint64_t bid = pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, pairs_at + 16u * (size_t)i + 8u), 8u
        );
        if (arch != arch_id) {
            continue;
        }
        /* the Binary: the entry word + the payload bytes */
        size_t bin_off = 0u;
        if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, bid, &bin_off) != 0) {
            return -1;
        }
        pymergetic_rxf_intrinsic_core_layout_t bin;
        if (pymergetic_rxf_intrinsic_core_layout_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, bin_off), &bin
            )
            != 0) {
            return -1;
        }
        uint8_t bc7 = pymergetic_rxf_intrinsic_core_caps_get(&bin.header, 7u);
        if ((bc7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ENTRY) == 0u) {
            return -1;
        }
        if (pymergetic_rxf_intrinsic_core_word_place(
                &bin, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ENTRY, &place
            )
            != 0) {
            return -1;
        }
        *out_binary_off = bin_off;
        *out_entry = pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, bin_off + place), 8u
        );
        return 0;
    }
    return -1; /* no binary for the arch */
}

/* THE OPERATOR CALL (run.h — the slot path): resolve the slot's
 * door, bind its binary, pin, copy the payload to an executable
 * page, call the entry with the resolved words, unpin. Answers
 * the door's word. Returns 0 on success; -1 on a refused hop.
 *
 * The slot families (lower.h — the operator slots):
 *   word.*: (a, b) — two value objects' words
 *   word.not/word.neg/value.copy: (a) — one value object's word
 *   field.get: (base, field) — the resolved place
 *   field.set: (base, field, value) — the resolved place + word
 * argc is checked per family; a wrong shape refuses. */
static int operator_call(
    uint8_t *band, size_t band_len, const pymergetic_rxf_intrinsic_core_layout_t *impl,
    size_t impl_off, uint64_t slot, uint64_t arch_id, const uint64_t *argv, uint64_t argc,
    pymergetic_rxf_intrinsic_flow_alias_entry_t *cache, size_t *cache_cursor,
    uint64_t *out_answer
) {
    /* the alias pair: the slot -> the door's Impl id (through the
     * run context's span cache — round P1) */
    uint64_t door_impl = 0u;
    if (alias_pair_of(band, impl, impl_off, slot, cache, cache_cursor, &door_impl) != 0) {
        return -1;
    }
    /* the door's binary */
    size_t bin_off = 0u;
    uint64_t entry = 0u;
    if (door_bind(band, band_len, door_impl, arch_id, &bin_off, &entry) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t bin;
    if (pymergetic_rxf_intrinsic_core_layout_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, bin_off), &bin
        )
        != 0) {
        return -1;
    }

    /* the argument resolution per family (the body split) */
    uint64_t a = 0u;
    uint64_t b = 0u;
    uint64_t c = 0u;
    if (slot <= 10u) {
        /* word.add .. word.ne: two words. The lowering's
         * comparison shape carries a THIRD argument — the
         * status discard partner (lower.c's st_call3) — the
         * door takes the two operand words, the stream may ride
         * the discard; both shapes bind. */
        if (argc != 2u && argc != 3u) {
            return -1;
        }
        if (arg_word(band, band_len, argv[0], &a) != 0
            || arg_word(band, band_len, argv[1], &b) != 0) {
            return -1;
        }
    } else if (slot == 11u || slot == 12u) {
        /* word.not, word.neg: one word (the same discard law) */
        if (argc != 1u && argc != 2u) {
            return -1;
        }
        if (arg_word(band, band_len, argv[0], &a) != 0) {
            return -1;
        }
    } else if (slot == 15u) {
        /* value.copy: one word */
        if (argc != 1u) {
            return -1;
        }
        if (arg_word(band, band_len, argv[0], &a) != 0) {
            return -1;
        }
    } else if (slot == 13u) {
        /* field.get: the resolved place */
        if (argc != 2u) {
            return -1;
        }
        size_t at = 0u;
        uint64_t width = 0u;
        if (field_place(band, band_len, argv[0], argv[1], &at, &width) != 0) {
            return -1;
        }
        a = (uint64_t)at; /* the place: a band byte offset */
        b = width;
    } else if (slot == 14u) {
        /* field.set: the resolved place + the value word */
        if (argc != 3u) {
            return -1;
        }
        size_t at = 0u;
        uint64_t width = 0u;
        if (field_place(band, band_len, argv[0], argv[1], &at, &width) != 0) {
            return -1;
        }
        if (arg_word(band, band_len, argv[2], &c) != 0) {
            return -1;
        }
        a = (uint64_t)at;
        b = width;
    } else {
        return -1; /* not an operator slot this runner knows */
    }

    /* pin: code.use.count +1 on the Binary (before the jump) */
    {
        uint8_t bc7 = pymergetic_rxf_intrinsic_core_caps_get(&bin.header, 7u);
        if ((bc7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT) != 0u) {
            size_t place = 0u;
            if (pymergetic_rxf_intrinsic_core_word_place(
                    &bin, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, &place
                )
                == 0) {
                uint64_t use = pymergetic_rxf_intrinsic_core_word_read(
                    pymergetic_rxf_intrinsic_core_ptr_add(band, bin_off + place), 8u
                );
                pymergetic_rxf_intrinsic_core_word_write(
                    pymergetic_rxf_intrinsic_core_ptr_add_mut(
                        band, bin_off + place
                    ),
                    8u,
                    use + 1u
                );
            }
        }
    }

    /* jump: copy the payload to an executable page, enter at the
     * entry (the host half — the firmware jumps from the band) */
    uint64_t answer = 0u;
    {
        void *page = mmap(0, bin.payload_bytes, PROT_READ | PROT_WRITE | PROT_EXEC,
                          MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (page == MAP_FAILED) {
            return -1;
        }
        uint8_t *dst = (uint8_t *)page;
        for (size_t i = 0u; i < bin.payload_bytes; ++i) {
            dst[i] = pymergetic_rxf_intrinsic_core_ptr_add(band, bin_off + bin.payload_off)[i];
        }
        /* the word arguments: the field doors take the PLACE as
         * a pointer into the band bytes — the page's entry gets
         * the pointer, the band keeps the words (write-back is
         * the door's own store, in place) */
        uint64_t a_arg = a;
        if (slot == 13u || slot == 14u) {
            a_arg = (uint64_t)(uintptr_t)pymergetic_rxf_intrinsic_core_ptr_add(band, (size_t)a);
        }
        union {
            void *data;
            pymergetic_rxf_intrinsic_flow_door_t fn;
        } cast;
        cast.data = (void *)(dst + (size_t)entry);
        answer = cast.fn(a_arg, b, c);
        munmap(page, bin.payload_bytes);
    }

    /* unpin: code.use.count -1 on the way back */
    {
        uint8_t bc7 = pymergetic_rxf_intrinsic_core_caps_get(&bin.header, 7u);
        if ((bc7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT) != 0u) {
            size_t place = 0u;
            if (pymergetic_rxf_intrinsic_core_word_place(
                    &bin, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, &place
                )
                == 0) {
                uint64_t use = pymergetic_rxf_intrinsic_core_word_read(
                    pymergetic_rxf_intrinsic_core_ptr_add(band, bin_off + place), 8u
                );
                pymergetic_rxf_intrinsic_core_word_write(
                    pymergetic_rxf_intrinsic_core_ptr_add_mut(
                        band, bin_off + place
                    ),
                    8u,
                    (use != 0u) ? use - 1u : 0u
                );
            }
        }
    }
    *out_answer = answer;
    return 0;
}

/* the runner loop shared by the doors (the arch names the
 * operator bind; impl/impl_off name the TOP-LEVEL stream's own
 * Impl — its alias table the stream's slot calls resolve
 * through; NULL when the caller named a bare stream); answer_for
 * the non-operator stand-in */
static int run_loop(
    uint8_t *band, size_t band_len, const uint64_t *steps, size_t steps_words,
    const pymergetic_rxf_intrinsic_core_layout_t *impl, size_t impl_off,
    uint64_t (*answer_for)(uint64_t target, const uint64_t *args, unsigned argc, void *ctx),
    void *ctx, size_t max_steps, uint64_t arch_id, pymergetic_rxf_intrinsic_flow_ran_t *out
) {
    /* the continuation chain (run.h): the frames park in this
     * runner's own array — the parkable band objects are a later
     * round's laying of the same chain */
    pymergetic_rxf_intrinsic_flow_frame_t frames[PYMERGETIC_RXF_INTRINSIC_FLOW_MAX_CONTINUATIONS];
    size_t depth = 0u;

    /* ROUND P1 — THE ALIAS SPAN CACHE: the run context's own
     * remember-where-the-alias-pairs-stand room (the header
     * comment spells the premise — an Impl's alias table is
     * immutable for the duration of a run, the cache is never
     * invalidated). STACK, this frame, the same law the frames
     * keep: parallel runners never share it. */
    pymergetic_rxf_intrinsic_flow_alias_entry_t alias_cache[PYMERGETIC_RXF_INTRINSIC_FLOW_ALIAS_CACHE];
    for (size_t i = 0u; i < PYMERGETIC_RXF_INTRINSIC_FLOW_ALIAS_CACHE; ++i) {
        alias_cache[i].impl_off = 0u;
        alias_cache[i].pairs_at = 0u;
        alias_cache[i].count = 0u;
    }
    size_t alias_cursor = 0u;

    /* the current stream — the loop never nests: a composed call
     * switches this pointer, return switches it back */
    const uint64_t *cur = steps;
    size_t cur_words = steps_words;
    size_t pc = 0u;
    /* the CURRENT Impl: the stream's own Impl — the alias table
     * rides it (the disambiguation law). The entry door resolved
     * the top-level Impl when the caller named one (run_of); a
     * bare stream starts unknown: its own slot calls fall to
     * answer_for until a composed call switches to a callee
     * whose Impl the walk resolves. */
    pymergetic_rxf_intrinsic_core_layout_t cur_impl_lay;
    const pymergetic_rxf_intrinsic_core_layout_t *cur_impl = 0;
    size_t cur_impl_off = 0u;
    if (impl != 0) {
        cur_impl_lay = *impl;
        cur_impl = &cur_impl_lay;
        cur_impl_off = impl_off;
    }

    size_t ran = 0u;
    uint64_t last = 0u;
    for (;;) {
        if (pc >= cur_words) {
            /* the stream ended without a return: an implicit
             * return — pop the chain or finish */
            if (depth == 0u) {
                out->steps_run = ran;
                out->ended = 0;
                out->last_word = last;
                return 0;
            }
            /* a caller's stream cannot end inside its callee's
             * run: the continuation names a pc inside it */
            return -1;
        }
        if (ran >= max_steps) {
            return -1; /* the cap: a malformed stream cannot spin */
        }
        uint64_t kind = cur[pc];
        uint64_t answer = 0u;
        if (kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL) {
            if (pc + 2u >= cur_words) {
                return -1;
            }
            uint64_t argc = cur[pc + 2u];
            if (pc + 3u + argc >= cur_words) {
                return -1;
            }
            uint64_t target = cur[pc + 1u];
            /* THE BIND ORDER (run.h — the bind law): the live bind
             * first — a target that resolves as a composed Face
             * runs THROUGH the band; then the CURRENT Impl's alias
             * table (the operator slots); then answer_for. No
             * stand-in and no resolution: refused. */
            const uint64_t *callee = 0;
            size_t callee_words = 0u;
            if (live_bind(band, band_len, target, &callee, &callee_words) == 0) {
                if (depth >= PYMERGETIC_RXF_INTRINSIC_FLOW_MAX_CONTINUATIONS) {
                    return -1; /* the continuation depth cap */
                }
                frames[depth].steps = cur;
                frames[depth].steps_words = cur_words;
                frames[depth].pc = pc + 4u + argc;
                frames[depth].result_id = cur[pc + 3u + argc];
                frames[depth].impl = cur_impl_lay;
                frames[depth].impl_off = cur_impl_off;
                ++depth;
                /* THE ARGV BIND (run.h — round 16): the callee's
                 * param frames take the caller's argument words.
                 * The callee's Impl walks the same hops the alias
                 * table resolution below walks — resolve it here
                 * once, read its frame bag, and write the words. */
                {
                    size_t cface_off = 0u;
                    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, target, &cface_off)
                        == 0) {
                        pymergetic_rxf_intrinsic_core_layout_t cface;
                        if (pymergetic_rxf_intrinsic_core_layout_read(
                                pymergetic_rxf_intrinsic_core_ptr_add(band, cface_off), &cface
                            )
                            == 0) {
                            uint8_t cc4 = pymergetic_rxf_intrinsic_core_caps_get(&cface.header, 4u);
                            if ((cc4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT)
                                != 0u) {
                                size_t cplace = 0u;
                                if (pymergetic_rxf_intrinsic_core_word_place(
                                        &cface, 4u,
                                        PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT,
                                        &cplace
                                    )
                                    == 0) {
                                    uint64_t cimpl_id =
                                        pymergetic_rxf_intrinsic_core_word_read(
                                            pymergetic_rxf_intrinsic_core_ptr_add(
                                                band, cface_off + cplace
                                            ),
                                            8u
                                        );
                                    size_t cimpl_off = 0u;
                                    if (pymergetic_rxf_intrinsic_index_lookup(
                                            band, band_len, cimpl_id, &cimpl_off
                                        )
                                        == 0) {
                                        pymergetic_rxf_intrinsic_core_layout_t cimpl;
                                        if (pymergetic_rxf_intrinsic_core_layout_read(
                                                pymergetic_rxf_intrinsic_core_ptr_add(
                                                    band, cimpl_off
                                                ),
                                                &cimpl
                                            )
                                            == 0) {
                                            /* the param frames: the callee
                                             * Impl's named children after
                                             * recursion/status, in bag order;
                                             * hold.inst.count names how many */
                                            uint64_t pcount = 0u;
                                            if (pymergetic_rxf_intrinsic_core_word_place(
                                                    &cimpl, 4u,
                                                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_HOLD_INST_COUNT,
                                                    &cplace
                                                )
                                                == 0) {
                                                pcount =
                                                    pymergetic_rxf_intrinsic_core_word_read(
                                                        pymergetic_rxf_intrinsic_core_ptr_add(
                                                            band, cimpl_off + cplace
                                                        ),
                                                        8u
                                                    );
                                            }
                                            if (pcount > argc) {
                                                pcount = argc; /* the honest shape: min */
                                            }
                                            if (pcount != 0u) {
                                                uint64_t fhead = 0u;
                                                uint64_t fcount = 0u;
                                                if (pymergetic_rxf_intrinsic_core_word_place(
                                                        &cimpl, 3u,
                                                        PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD,
                                                        &cplace
                                                    )
                                                    == 0) {
                                                    fhead =
                                                        pymergetic_rxf_intrinsic_core_word_read(
                                                            pymergetic_rxf_intrinsic_core_ptr_add(
                                                                band, cimpl_off + cplace
                                                            ),
                                                            8u
                                                        );
                                                }
                                                if (pymergetic_rxf_intrinsic_core_word_place(
                                                        &cimpl, 3u,
                                                        PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT,
                                                        &cplace
                                                    )
                                                    == 0) {
                                                    fcount =
                                                        pymergetic_rxf_intrinsic_core_word_read(
                                                            pymergetic_rxf_intrinsic_core_ptr_add(
                                                                band, cimpl_off + cplace
                                                            ),
                                                            8u
                                                        );
                                                }
                                                /* walk the bag: skip the reserved
                                                 * pair by name (recursion, status),
                                                 * bind the next pcount named frames */
                                                uint64_t fcur = fhead;
                                                uint64_t bound = 0u;
                                                uint64_t skip_named = 0u;
                                                for (uint64_t fi = 0u;
                                                     fi < fcount && fcur != 0u && bound < pcount;
                                                     ++fi) {
                                                    size_t foff = 0u;
                                                    if (pymergetic_rxf_intrinsic_index_lookup(
                                                            band, band_len, fcur, &foff
                                                        )
                                                        != 0) {
                                                        break;
                                                    }
                                                    pymergetic_rxf_intrinsic_core_layout_t
                                                        flay;
                                                    if (pymergetic_rxf_intrinsic_core_layout_read(
                                                            pymergetic_rxf_intrinsic_core_ptr_add(
                                                                band, foff
                                                            ),
                                                            &flay
                                                        )
                                                        != 0) {
                                                        break;
                                                    }
                                                    uint8_t nbuf[16];
                                                    int is_reserved = 0;
                                                    if (flay.name_bytes == 9u
                                                        || flay.name_bytes == 6u) {
                                                        int64_t got =
                                                            pymergetic_rxf_intrinsic_core_bytes_get(
                                                                pymergetic_rxf_intrinsic_core_ptr_add(
                                                                    band, foff
                                                                ),
                                                                pymergetic_rxf_intrinsic_core_bytes_name,
                                                                nbuf, sizeof(nbuf)
                                                            );
                                                        if (got == 9
                                                            && nbuf[0] == (uint8_t)'r'
                                                            && nbuf[1] == (uint8_t)'e'
                                                            && nbuf[2] == (uint8_t)'c'
                                                            && nbuf[3] == (uint8_t)'u'
                                                            && nbuf[4] == (uint8_t)'r'
                                                            && nbuf[5] == (uint8_t)'s'
                                                            && nbuf[6] == (uint8_t)'i'
                                                            && nbuf[7] == (uint8_t)'o'
                                                            && nbuf[8] == (uint8_t)'n') {
                                                            is_reserved = 1; /* the recursion frame */
                                                        }
                                                        if (got == 6 && nbuf[0] == (uint8_t)'s'
                                                            && nbuf[1] == (uint8_t)'t'
                                                            && nbuf[2] == (uint8_t)'a'
                                                            && nbuf[3] == (uint8_t)'t'
                                                            && nbuf[4] == (uint8_t)'u'
                                                            && nbuf[5] == (uint8_t)'s') {
                                                            is_reserved = 1; /* the status frame */
                                                        }
                                                    }
                                                    if (flay.name_bytes == 0u) {
                                                        is_reserved = 1; /* a translator temp: not a param */
                                                    }
                                                    if (is_reserved) {
                                                        ++skip_named;
                                                        uint64_t nx = 0u;
                                                        if (pymergetic_rxf_intrinsic_core_word_get(
                                                                pymergetic_rxf_intrinsic_core_ptr_add(
                                                                    band, foff
                                                                ),
                                                                3u,
                                                                PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT,
                                                                &nx
                                                            )
                                                            != 0) {
                                                            break;
                                                        }
                                                        fcur = nx;
                                                        continue;
                                                    }
                                                    /* a param frame: the argument's word
                                                     * crosses the call */
                                                    uint64_t word = 0u;
                                                    if (pymergetic_rxf_intrinsic_flow_value_word(
                                                            band, band_len,
                                                            cur[pc + 3u + bound], &word
                                                        )
                                                        != 0) {
                                                        return -1;
                                                    }
                                                    if (pymergetic_rxf_intrinsic_flow_value_word_write(
                                                            band, band_len, fcur, word
                                                        )
                                                        != 0) {
                                                        return -1;
                                                    }
                                                    ++bound;
                                                    uint64_t nx = 0u;
                                                    if (pymergetic_rxf_intrinsic_core_word_get(
                                                            pymergetic_rxf_intrinsic_core_ptr_add(
                                                                band, foff
                                                            ),
                                                            3u,
                                                            PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT,
                                                            &nx
                                                        )
                                                        != 0) {
                                                        break;
                                                    }
                                                    fcur = nx;
                                                }
                                                (void)skip_named;
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                cur = callee;
                cur_words = callee_words;
                pc = 0u;
                /* the callee's Impl: the live bind already walked
                 * the hops — walk them again for the alias table
                 * (the callee's slot calls resolve on ITS Impl) */
                cur_impl = 0;
                cur_impl_off = 0u;
                {
                    size_t face_off = 0u;
                    if (pymergetic_rxf_intrinsic_index_lookup(
                            band, band_len, target, &face_off
                        )
                        == 0) {
                        pymergetic_rxf_intrinsic_core_layout_t face;
                        if (pymergetic_rxf_intrinsic_core_layout_read(
                                pymergetic_rxf_intrinsic_core_ptr_add(band, face_off), &face
                            )
                            == 0) {
                            uint8_t c4 = pymergetic_rxf_intrinsic_core_caps_get(
                                &face.header, 4u
                            );
                            if ((c4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT)
                                != 0u) {
                                size_t place = 0u;
                                if (pymergetic_rxf_intrinsic_core_word_place(
                                        &face, 4u,
                                        PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT,
                                        &place
                                    )
                                    == 0) {
                                    uint64_t impl_id =
                                        pymergetic_rxf_intrinsic_core_word_read(
                                            pymergetic_rxf_intrinsic_core_ptr_add(
                                                band, face_off + place
                                            ),
                                            8u
                                        );
                                    size_t callee_impl_off = 0u;
                                    if (pymergetic_rxf_intrinsic_index_lookup(
                                            band, band_len, impl_id, &callee_impl_off
                                        )
                                        == 0) {
                                        if (pymergetic_rxf_intrinsic_core_layout_read(
                                                pymergetic_rxf_intrinsic_core_ptr_add(
                                                    band, callee_impl_off
                                                ),
                                                &cur_impl_lay
                                            )
                                            == 0) {
                                            cur_impl = &cur_impl_lay;
                                            cur_impl_off = callee_impl_off;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                ++ran; /* the call step executed: it became the switch */
                continue;
            }
            /* the operator slots: the CURRENT Impl's alias table */
            if (cur_impl != 0) {
                uint64_t slot_answer = 0u;
                if (operator_call(
                        band, band_len, cur_impl, cur_impl_off, target, arch_id,
                        &cur[pc + 3u], argc, alias_cache, &alias_cursor, &slot_answer
                    )
                    == 0) {
                    answer = slot_answer;
                } else if (answer_for != 0) {
                    answer = answer_for(target, &cur[pc + 3u], (unsigned)argc, ctx);
                } else {
                    return -1; /* the slot did not resolve on the band */
                }
            } else if (answer_for != 0) {
                answer = answer_for(target, &cur[pc + 3u], (unsigned)argc, ctx);
            } else {
                return -1; /* neither bind resolves the target */
            }
        }
        pymergetic_rxf_intrinsic_flow_stepped_t one;
        if (pymergetic_rxf_intrinsic_flow_step(
                band, band_len, cur, cur_words, pc, answer, &one
            )
            != 0) {
            return -1;
        }
        ++ran;
        /* THE ANSWER-WORD LAW: only a word-producing step updates
         * the answer — a CALL's answer (the stand-in word, the
         * door's word, or, behind a live call, the callee's
         * RETURN below). BRANCH and JUMP move the pc, RETURN
         * ends: none answers a word, none clobbers the computed
         * one (the callee's answer is the last word ITS stream
         * computed). */
        if (kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL) {
            last = one.result;
        }
        if (one.ended != 0) {
            if (depth != 0u) {
                /* RETURN: pop the continuation — the callee's
                 * answer word lands in the caller's result object
                 * and the caller's loop resumes at its pc */
                --depth;
                uint64_t result_id = frames[depth].result_id;
                if (pymergetic_rxf_intrinsic_flow_value_word_write(
                        band, band_len, result_id, last
                    )
                    != 0) {
                    return -1;
                }
                cur = frames[depth].steps;
                cur_words = frames[depth].steps_words;
                pc = frames[depth].pc;
                /* restore the caller's Impl (the parked layout) */
                cur_impl_lay = frames[depth].impl;
                cur_impl = &cur_impl_lay;
                cur_impl_off = frames[depth].impl_off;
                continue;
            }
            out->steps_run = ran;
            out->ended = 1;
            out->last_word = last;
            return 0;
        }
        pc = one.pc;
    }
}

int pymergetic_rxf_intrinsic_flow_run(
    uint8_t *band, size_t band_len, const uint64_t *steps, size_t steps_words,
    uint64_t (*answer_for)(uint64_t target, const uint64_t *args, unsigned argc, void *ctx),
    void *ctx, size_t max_steps, pymergetic_rxf_intrinsic_flow_ran_t *out
) {
    /* a bare stream: no top-level Impl, the x86_64 arch (the
     * seed's first arch; the band's arch objects are the later
     * wiring) */
    return run_loop(
        band, band_len, steps, steps_words, 0, 0u, answer_for, ctx, max_steps, 40u, out
    );
}

int pymergetic_rxf_intrinsic_flow_run_arch(
    uint8_t *band, size_t band_len, const uint64_t *steps, size_t steps_words,
    uint64_t (*answer_for)(uint64_t target, const uint64_t *args, unsigned argc, void *ctx),
    void *ctx, size_t max_steps, uint64_t arch_id, pymergetic_rxf_intrinsic_flow_ran_t *out
) {
    return run_loop(
        band, band_len, steps, steps_words, 0, 0u, answer_for, ctx, max_steps, arch_id, out
    );
}

int pymergetic_rxf_intrinsic_flow_run_of(
    uint8_t *band, size_t band_len, uint64_t impl_id,
    uint64_t (*answer_for)(uint64_t target, const uint64_t *args, unsigned argc, void *ctx),
    void *ctx, size_t max_steps, uint64_t arch_id, pymergetic_rxf_intrinsic_flow_ran_t *out
) {
    /* THE LOWERED-PROGRAM DOOR: the Impl's payload IS the stream,
     * its alias table IS the top-level table — a whole lowered
     * .rx function runs from the band through this one hop. */
    size_t impl_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, impl_id, &impl_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t impl;
    if (pymergetic_rxf_intrinsic_core_layout_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off), &impl
        )
        != 0) {
        return -1;
    }
    if (impl.payload_bytes < 8u || (impl.payload_bytes & 7u) != 0u) {
        return -1; /* no stream: refused */
    }
    const uint64_t *steps =
        (const uint64_t *)pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + impl.payload_off);
    return run_loop(
        band, band_len, steps, impl.payload_bytes / 8u, &impl, impl_off, answer_for, ctx,
        max_steps, arch_id, out
    );
}
