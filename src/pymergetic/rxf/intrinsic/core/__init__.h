/* The snippet primitives and the shared header walk of the core doors.
 *
 * The five operations every intrinsic is built from (docs/specs/
 * architecture/intrinsics.md — The canonical accessors) are static
 * helpers in this header, compiled into every unit that touches
 * bytes — the header law of Intrinsic and function. No libc, no
 * builtins: a byte is read and written through a uint8_t lvalue,
 * everything else is arithmetic.
 *
 * This is the C face of the package pymergetic.rxf.intrinsic.core
 * (docs/specs/architecture/module-layout.md — a module's C face is
 * __init__.h). Besides the snippet primitives it holds the **header
 * walk** every core door shares: gate, extension and caps of an
 * object, the prefix places of the small fields, the words start
 * (docs/specs/architecture/object/index.md). It is a helper in a
 * header — no Face, no slot, compiled into every door that needs
 * it; no door is compiled from it.
 *
 * Naming: the file is the path. The C face of
 * pymergetic.rxf.intrinsic.core.<name> is
 * pymergetic_rxf_intrinsic_core_<name>; the C++ face is
 * pymergetic::rxf::intrinsic::core::<name>. Same path in the image
 * and on the host.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_CORE_PACKAGE_H
#define PYMERGETIC_RXF_INTRINSIC_CORE_PACKAGE_H

#include "pymergetic/rxf/types/object.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ------------------------------------------------------------------ */
/* The snippet primitives (docs/specs/architecture/intrinsics.md)     */
/* ------------------------------------------------------------------ */

/* one byte, read or written — always through a uint8_t lvalue */
static inline uint8_t pymergetic_rxf_intrinsic_core_byte_get(const uint8_t *p) {
    return *p;
}

/* write one byte — the mirror of byte_get (the place arithmetic
 * of intrinsics.md's five primitives: a byte through a uint8_t
 * lvalue, nothing else) */
static inline void pymergetic_rxf_intrinsic_core_byte_set(uint8_t *p, uint8_t v) {
    *p = v;
}

/* a little-endian value of width w (1, 2, 4, 8) */
static inline uint64_t pymergetic_rxf_intrinsic_core_word_read(const uint8_t *p, unsigned w) {
    uint64_t v = 0;
    for (unsigned i = 0; i < w; ++i) {
        v |= (uint64_t)p[i] << (8 * i);
    }
    return v;
}

/* write a little-endian value of width w (1, 2, 4, 8) — the mirror
 * of word_read; the bytes go out least-significant first the same
 * way they came in (the border's word law, both directions) */
static inline void pymergetic_rxf_intrinsic_core_word_write(uint8_t *p, unsigned w, uint64_t v) {
    for (unsigned i = 0; i < w; ++i) {
        p[i] = (uint8_t)(v >> (8 * i));
    }
}

/* the number of set bits of a byte — the place of a word follows
 * from the bits before it; by plain arithmetic, no builtin */
static inline unsigned pymergetic_rxf_intrinsic_core_bit_count(uint8_t byte) {
    unsigned n = 0;
    while (byte) {
        byte &= (uint8_t)(byte - 1);
        ++n;
    }
    return n;
}

/* round a length up to a multiple of 8 — the words stay aligned */
static inline size_t pymergetic_rxf_intrinsic_core_align_up(size_t n) {
    return (n + 7) & ~(size_t)7;
}

/* pointer plus offset — the only address arithmetic in the floor */
static inline const uint8_t *pymergetic_rxf_intrinsic_core_ptr_add(const uint8_t *p, size_t off) {
    return p + off;
}

static inline uint8_t *pymergetic_rxf_intrinsic_core_ptr_add_mut(uint8_t *p, size_t off) {
    return p + off;
}

/* Is a caps bit a word bit? Every set bit of caps 2..8 switches a
 * word on — except `alloc.identity.name_len` (caps 2 bit 3), a
 * prefix field with name bytes at the end (docs/specs/architecture/
 * object/caps/bit-map.md: "prefix, end", not "words"). Caps 8's
 * named bits (index.range.low/high, tier.code.word,
 * placeholder.owner — round P2A) are words like every other
 * named bit; a set bit of caps 9 and up is refused by the named
 * mask before this question is asked, and a later floor that
 * names them grows this. */
static inline int pymergetic_rxf_intrinsic_core_is_word_bit(unsigned caps_k, uint8_t bit) {
    if (caps_k < 2u || caps_k > 8u) {
        return 0;
    }
    if (caps_k == 2u && bit == PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NAME_LEN) {
        return 0; /* name_len: a prefix field, not a word */
    }
    return 1;
}

/* ------------------------------------------------------------------ */
/* The header walk (docs/specs/architecture/object/header.md)         */
/* ------------------------------------------------------------------ */

/* The chain is open (header.md — Extension): five more caps bits
 * per extension byte, "the first takes caps bytes 6–10, the next
 * 11–15, and so on", the demonstrated reach ends at caps 25 (four
 * bytes: `84 80 80 40`). The walk holds that whole chain; what it
 * does with each caps byte is the grammar's business, not the
 * structure's. MAX follows the demonstrated reach of the docs. */
#define PYMERGETIC_RXF_INTRINSIC_CORE_MAX_EXT 4   /* the extension chain's demonstrated reach: four extension bytes */
#define PYMERGETIC_RXF_INTRINSIC_CORE_MAX_CAPS 25 /* the highest caps byte the walk holds (the reach of `84 80 80 40`) */

/* The header of an object as the walk sees it: the caps bytes at
 * their number — caps[k-1] is caps byte k, 0 when the header does
 * not name it. ncaps counts how many are present; the named bytes
 * stand on the band in number order. */
typedef struct {
    uint8_t gate;   /* byte 0 as loaded */
    uint8_t ncaps;  /* how many caps bytes the object has, 0..25 */
    uint8_t nexts;  /* how many extension bytes the chain has, 0..MAX_EXT */
    uint8_t caps[PYMERGETIC_RXF_INTRINSIC_CORE_MAX_CAPS]; /* caps 1..25, by number */
} pymergetic_rxf_intrinsic_core_header_t;

/* How many header bytes the object has: the gate, the extension
 * bytes, the caps bytes. Small fields follow at this offset. */
static inline size_t pymergetic_rxf_intrinsic_core_header_len(
    const pymergetic_rxf_intrinsic_core_header_t *h
) {
    size_t n = 1u + (size_t)h->ncaps;
    if ((h->gate & PYMERGETIC_RXF_TYPES_OBJECT_GATE_EXT) != 0u) {
        n += (size_t)h->nexts; /* every extension byte of the chain */
    }
    return n;
}

/* Read the header of an object: the gate, the extension chain, the
 * caps bytes, in number order. Returns 0 on success. Fails (-1)
 * when the anchor bit is clear, an extension byte has bit 0 or 1
 * set, or the chain runs past the demonstrated reach (MAX_EXT). */
static inline int pymergetic_rxf_intrinsic_core_header_read(
    const uint8_t *obj, pymergetic_rxf_intrinsic_core_header_t *out
) {
    uint8_t gate = pymergetic_rxf_intrinsic_core_byte_get(obj);
    if ((gate & PYMERGETIC_RXF_TYPES_OBJECT_GATE_ANCHOR) == 0u) {
        return -1; /* no object starts here */
    }
    out->gate = gate;
    out->ncaps = 0;
    out->nexts = 0;
    for (unsigned k = 0; k < PYMERGETIC_RXF_INTRINSIC_CORE_MAX_CAPS; ++k) {
        out->caps[k] = 0u;
    }

    /* which caps bytes exist: gate bits 2..6 name caps 1..5, the
     * extension chain names the rest. present[k]: caps byte k
     * exists, k = 1..MAX_CAPS. */
    uint8_t present[PYMERGETIC_RXF_INTRINSIC_CORE_MAX_CAPS + 1u] = {0};
    for (unsigned bit = 2; bit <= 6; ++bit) {
        if ((gate & (uint8_t)(1u << bit)) != 0u) {
            present[bit - 1u] = 1u; /* caps byte bit-1 */
        }
    }

    /* the extension chain stands right after the gate, before every
     * caps byte (header.md — Extension). Bits 0/1 are always 0;
     * bits 2–6 of the k-th byte name caps bytes 5k+1 … 5k+5; bit 7
     * continues the chain. The k-th byte counts from 0: 5*k+6 …
     * 5*k+10. */
    size_t off = 1u;
    unsigned next = ((gate & PYMERGETIC_RXF_TYPES_OBJECT_GATE_EXT) != 0u) ? 1u : 0u;
    while (next != 0u) {
        if (out->nexts >= PYMERGETIC_RXF_INTRINSIC_CORE_MAX_EXT) {
            return -1; /* the chain runs past the walk's reach */
        }
        uint8_t ext = pymergetic_rxf_intrinsic_core_byte_get(
            pymergetic_rxf_intrinsic_core_ptr_add(obj, off)
        );
        if ((ext & 3u) != 0u) {
            return -1; /* bits 0/1 are always 0 */
        }
        next = ((ext & 0x80u) != 0u) ? 1u : 0u;
        for (unsigned bit = 2; bit <= 6; ++bit) {
            if ((ext & (uint8_t)(1u << bit)) != 0u) {
                /* the k-th extension byte (k from 0) names caps
                 * bytes 5k+6 … 5k+10: bit 2 is the lowest. The
                 * first byte takes caps 6–10 (header.md). */
                unsigned k = 5u * out->nexts + bit + 4u;
                if (k > PYMERGETIC_RXF_INTRINSIC_CORE_MAX_CAPS) {
                    return -1; /* a caps byte past the walk's reach */
                }
                present[k] = 1u;
            }
        }
        ++out->nexts;
        ++off;
    }

    /* the caps bytes stand after the gate and its extension, one
     * for every set caps bit, in number order (header.md — Caps).
     * They land in the array at their number: caps byte k at
     * caps[k-1], so caps_get answers by number directly. */
    size_t seen = 0u;
    for (unsigned k = 1; k <= PYMERGETIC_RXF_INTRINSIC_CORE_MAX_CAPS; ++k) {
        if (present[k] != 0u) {
            out->caps[k - 1u] = pymergetic_rxf_intrinsic_core_byte_get(
                pymergetic_rxf_intrinsic_core_ptr_add(obj, off + seen)
            );
            ++out->ncaps;
            ++seen;
        }
    }
    return 0;
}

/* Which caps byte k (1..MAX_CAPS) the header holds, or 0 when it
 * does not. */
static inline uint8_t pymergetic_rxf_intrinsic_core_caps_get(
    const pymergetic_rxf_intrinsic_core_header_t *h, unsigned k
) {
    if (k == 0u || k > PYMERGETIC_RXF_INTRINSIC_CORE_MAX_CAPS) {
        return 0u;
    }
    return h->caps[k - 1u];
}

/* The grammar check: a set bit the grammar does not name is
 * refused (bit-map.md — Known grammar, unknown bits; a free bit
 * must be 0). The named mask of each caps byte lives in the bit
 * map (types/object.h); a later floor grows it by naming new
 * bytes. Returns 0 when every present caps byte holds only named
 * bits, -1 otherwise. */
static inline int pymergetic_rxf_intrinsic_core_header_grammar(
    const pymergetic_rxf_intrinsic_core_header_t *h
) {
    for (unsigned k = 1; k <= PYMERGETIC_RXF_INTRINSIC_CORE_MAX_CAPS; ++k) {
        uint8_t byte = pymergetic_rxf_intrinsic_core_caps_get(h, k);
        if (byte == 0u) {
            continue; /* not present: nothing to check */
        }
        uint8_t named = pymergetic_rxf_types_object_named_mask(k);
        if ((byte & (uint8_t)~named) != 0u) {
            return -1; /* a bit the grammar does not name */
        }
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* The prefix walk (docs/specs/architecture/object/index.md)          */
/* ------------------------------------------------------------------ */

/* The layout of an object as the doors see it: the places a reader
 * derives from the caps bits alone. Field offsets are never
 * promised (size.md — What size guarantees): every reader derives
 * them anew, every time.
 *
 *   prefix   = header + small fields (type ids, size, payload and
 *              trash lengths, name_len) + the pad to 8, when words
 *              follow (object/index.md)
 *   words    = 8 bytes per set word bit, in bit order: caps byte 2
 *              first, lowest bit first (name_len is not a word)
 *   pairs    = the count-produced lists after the last word:
 *              inherit Face+Impl pairs, then include ids, then
 *              binary pairs, then alias pairs — in bit order
 *   payload, name, trash follow, each from its length field */
typedef struct {
    pymergetic_rxf_intrinsic_core_header_t header; /* gate, extension, caps */

    /* the small fields (prefix, in walk order) */
    unsigned type_face;   /* 1 when type.face is set: an 8-byte id */
    unsigned type_impl;   /* 1 when type.impl is set: an 8-byte id */
    unsigned size_short;  /* 1 when size.short is set: a 1-byte length */
    unsigned size_long;   /* 1 when size.long is set: an 8-byte length */
    unsigned payload_short; /* 1 when payload.short is set */
    unsigned payload_long;  /* 1 when payload.long is set */
    unsigned trash_short;   /* 1 when trash.short is set */
    unsigned trash_long;    /* 1 when trash.long is set */
    unsigned name_len;      /* 1 when identity.name_len is set: a 1-byte length (caps 2 bit 3) */

    size_t header_len;  /* gate + extension + caps */
    size_t prefix_len;  /* header + small fields, unpadded */
    size_t size_off;    /* the size field, when set */
    size_t payload_len_off; /* the payload length field, when set */
    size_t trash_len_off;   /* the trash length field, when set */
    size_t name_len_off;     /* the name length field, when set */
    size_t words_start; /* prefix padded to 8 — the first word; == prefix_len when no words follow */
    size_t nwords;      /* how many set word bits (caps 2..7) */
    size_t words_len;   /* nwords * 8 */
    size_t pairs_len;   /* the count-produced lists after the last word */

    size_t payload_off; /* gate-to-payload: the payload start */
    size_t payload_bytes; /* the payload length */
    size_t name_off;    /* the name start */
    size_t name_bytes;  /* the name length */
    size_t trash_off;   /* the trash start */
    size_t trash_bytes; /* the trash length */

    size_t total_len;   /* the whole object, padded to 8 */
} pymergetic_rxf_intrinsic_core_layout_t;

/* The length of the pair lists the counts produce (bit-map.md):
 * inherit N Face+Impl pairs of 16, include N ids of 8, binary N
 * arch+binary pairs of 16, alias N slot+Impl pairs of 16 — in bit
 * order after the last word. The counts themselves ride as words;
 * their places come from the same word arithmetic. Returns 0 on
 * success, -1 on a malformed header. */
static inline int pymergetic_rxf_intrinsic_core_pairs_len(
    const uint8_t *obj, const pymergetic_rxf_intrinsic_core_layout_t *lay, size_t *out_len
) {
    static const struct {
        unsigned caps_k;   /* which caps byte */
        uint8_t bit;       /* which bit of it */
        size_t per_entry;  /* bytes one count entry produces */
    } spec[5] = {
        {3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT, 16u},
        {5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT, 16u},
        {7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_INCLUDE_COUNT, 8u},
        {7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT, 16u},
        {7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_ALIAS_COUNT, 16u},
    };
    size_t total = 0u;
    for (unsigned i = 0; i < 5u; ++i) {
        uint8_t byte = pymergetic_rxf_intrinsic_core_caps_get(&lay->header, spec[i].caps_k);
        if ((byte & spec[i].bit) == 0u) {
            continue;
        }
        /* the count word sits at its own word place */
        size_t before = 0u;
        for (unsigned k = 2; k <= spec[i].caps_k; ++k) {
            uint8_t cb = pymergetic_rxf_intrinsic_core_caps_get(&lay->header, k);
            for (unsigned b = 0; b < 8u; ++b) {
                if (k == spec[i].caps_k && (uint8_t)(1u << b) == spec[i].bit) {
                    break; /* the count bit itself is not before itself */
                }
                if ((cb & (uint8_t)(1u << b)) != 0u
                    && pymergetic_rxf_intrinsic_core_is_word_bit(k, (uint8_t)(1u << b))) {
                    ++before;
                }
            }
        }
        size_t place = lay->words_start + 8u * before;
        uint64_t count = pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(obj, place), 8u
        );
        total += (size_t)count * spec[i].per_entry;
    }
    *out_len = total;
    return 0;
}

/* Walk the whole layout of an object: header, small fields, words,
 * pairs, payload, name, trash. Returns 0 on success; -1 on a
 * malformed header, a refused length pair (both bits set), or a
 * size field that names a payload start before the walk end (the
 * writer wrote a length that no longer fits — refused; size.md). */
static inline int pymergetic_rxf_intrinsic_core_layout_read(
    const uint8_t *obj, pymergetic_rxf_intrinsic_core_layout_t *out
) {
    if (pymergetic_rxf_intrinsic_core_header_read(obj, &out->header) != 0) {
        return -1;
    }
    /* the grammar: a set bit the named mask does not hold is
     * refused (bit-map.md — a reader refuses what it does not
     * know; a free bit must be 0) */
    if (pymergetic_rxf_intrinsic_core_header_grammar(&out->header) != 0) {
        return -1;
    }
    uint8_t c1 = pymergetic_rxf_intrinsic_core_caps_get(&out->header, 1u);
    uint8_t c2 = pymergetic_rxf_intrinsic_core_caps_get(&out->header, 2u);

    out->type_face = (c1 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_TYPE_FACE) != 0u ? 1u : 0u;
    out->type_impl = (c1 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_TYPE_IMPL) != 0u ? 1u : 0u;
    out->size_short = (c1 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_SIZE_SHORT) != 0u ? 1u : 0u;
    out->size_long = (c1 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_SIZE_LONG) != 0u ? 1u : 0u;
    out->payload_short = (c1 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_PAYLOAD_SHORT) != 0u ? 1u : 0u;
    out->payload_long = (c1 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_PAYLOAD_LONG) != 0u ? 1u : 0u;
    out->trash_short = (c1 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_TRASH_SHORT) != 0u ? 1u : 0u;
    out->trash_long = (c1 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_TRASH_LONG) != 0u ? 1u : 0u;
    out->name_len = (c2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NAME_LEN) != 0u ? 1u : 0u;

    /* both bits of a length pair set is refused (bit-map.md) */
    if ((out->size_short != 0u && out->size_long != 0u)
        || (out->payload_short != 0u && out->payload_long != 0u)
        || (out->trash_short != 0u && out->trash_long != 0u)) {
        return -1;
    }

    out->header_len = pymergetic_rxf_intrinsic_core_header_len(&out->header);

    /* the small fields in prefix walk order: type.face, type.impl,
     * size, payload, trash (caps 1 bits 0..7), then name_len
     * (caps 2 bit 3) — object/index.md: header, small fields,
     * reserve, words, payload, name, trash */
    size_t p = out->header_len;
    p += (size_t)(out->type_face * 8u);
    p += (size_t)(out->type_impl * 8u);
    /* the size field itself */
    out->size_off = p;
    p += (size_t)out->size_short + (size_t)out->size_long * 8u;
    /* payload and trash lengths */
    out->payload_len_off = p;
    p += (size_t)out->payload_short + (size_t)out->payload_long * 8u;
    out->trash_len_off = p;
    p += (size_t)out->trash_short + (size_t)out->trash_long * 8u;
    /* the name length (caps 2 bit 3) */
    out->name_len_off = p;
    p += (size_t)out->name_len;
    out->prefix_len = p;

    /* the words: 8 bytes per set word bit of caps 2..8, in bit
     * order — name_len (caps 2 bit 3) is a prefix field, not a
     * word (bit-map.md). Caps 8 needs the extension byte: its
     * named bits (index.range.low/high, tier.code.word,
     * placeholder.owner) ride after caps 7's words. */
    out->nwords = 0u;
    for (unsigned k = 2; k <= 8u; ++k) {
        uint8_t cb = pymergetic_rxf_intrinsic_core_caps_get(&out->header, k);
        for (unsigned b = 0; b < 8u; ++b) {
            if ((cb & (uint8_t)(1u << b)) != 0u
                && pymergetic_rxf_intrinsic_core_is_word_bit(k, (uint8_t)(1u << b))) {
                ++out->nwords;
            }
        }
    }
    out->words_len = out->nwords * 8u;

    /* when words follow, the prefix is padded to a multiple of 8 so
     * the words lie on 8-byte boundaries (object/index.md) */
    if (out->nwords != 0u) {
        out->words_start = pymergetic_rxf_intrinsic_core_align_up(out->prefix_len);
    } else {
        out->words_start = out->prefix_len;
    }

    /* the pairs after the last word */
    if (pymergetic_rxf_intrinsic_core_pairs_len(obj, out, &out->pairs_len) != 0) {
        return -1;
    }

    /* the payload start: the size field when it is set and holds;
     * otherwise the walk (prefix + words + pairs) */
    size_t walk_end = out->words_start + out->words_len + out->pairs_len;
    out->payload_off = walk_end;
    if (out->size_short != 0u) {
        size_t told = pymergetic_rxf_intrinsic_core_byte_get(
            pymergetic_rxf_intrinsic_core_ptr_add(obj, out->size_off)
        );
        /* the size names the payload start; the reader holds it
         * while the reserve holds — a size before the walk end is
         * a writer's mark that no longer fits: refused */
        if (told < walk_end) {
            return -1;
        }
        out->payload_off = told;
    } else if (out->size_long != 0u) {
        uint64_t told = pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(obj, out->size_off), 8u
        );
        if ((size_t)told < walk_end) {
            return -1;
        }
        out->payload_off = (size_t)told;
    }

    /* the payload length */
    out->payload_bytes = 0u;
    if (out->payload_short != 0u) {
        out->payload_bytes = pymergetic_rxf_intrinsic_core_byte_get(
            pymergetic_rxf_intrinsic_core_ptr_add(obj, out->payload_len_off)
        );
    } else if (out->payload_long != 0u) {
        out->payload_bytes = (size_t)pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(obj, out->payload_len_off), 8u
        );
    }

    /* the name: after the payload */
    out->name_off = out->payload_off + out->payload_bytes;
    out->name_bytes = 0u;
    if (out->name_len != 0u) {
        out->name_bytes = pymergetic_rxf_intrinsic_core_byte_get(
            pymergetic_rxf_intrinsic_core_ptr_add(obj, out->name_len_off)
        );
    }

    /* the trash: after the name */
    out->trash_off = out->name_off + out->name_bytes;
    out->trash_bytes = 0u;
    if (out->trash_short != 0u) {
        out->trash_bytes = pymergetic_rxf_intrinsic_core_byte_get(
            pymergetic_rxf_intrinsic_core_ptr_add(obj, out->trash_len_off)
        );
    } else if (out->trash_long != 0u) {
        out->trash_bytes = (size_t)pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(obj, out->trash_len_off), 8u
        );
    }

    out->total_len = pymergetic_rxf_intrinsic_core_align_up(out->trash_off + out->trash_bytes);
    return 0;
}

/* The word place of a caps bit: gate + words_start + 8 bytes for
 * every set word bit before it, in bit order (object/index.md).
 * Returns 0 on success; -1 when the bit is clear or not a word bit
 * of caps 2..7. The place is derived, never cached (size.md — What
 * size guarantees). */
static inline int pymergetic_rxf_intrinsic_core_word_place(
    const pymergetic_rxf_intrinsic_core_layout_t *lay, unsigned caps_k, uint8_t bit, size_t *out_place
) {
    if (!pymergetic_rxf_intrinsic_core_is_word_bit(caps_k, bit)) {
        return -1;
    }
    /* the bit index: the mask to its position */
    unsigned idx = 0u;
    while ((bit >> idx) != 1u) {
        ++idx;
    }
    size_t before = 0u;
    for (unsigned k = 2; k <= caps_k; ++k) {
        uint8_t cb = pymergetic_rxf_intrinsic_core_caps_get(&lay->header, k);
        unsigned last = (k == caps_k) ? idx : 8u;
        for (unsigned b = 0; b < last; ++b) {
            if ((cb & (uint8_t)(1u << b)) != 0u
                && pymergetic_rxf_intrinsic_core_is_word_bit(k, (uint8_t)(1u << b))) {
                ++before;
            }
        }
    }
    uint8_t cb = pymergetic_rxf_intrinsic_core_caps_get(&lay->header, caps_k);
    if ((cb & bit) == 0u) {
        return -1; /* the bit is clear: no word here */
    }
    *out_place = lay->words_start + 8u * before;
    return 0;
}

#ifdef __cplusplus
} /* extern "C" */

/* The C++ face: the same functions in the namespace of the path
 * (docs/specs/architecture/module-layout.md — the C++ spelling of
 * pymergetic.rxf is pymergetic::rxf). One inline wrapper per C
 * function; both faces live in the same header.
 */
namespace pymergetic::rxf::intrinsic::core {

using header_t = pymergetic_rxf_intrinsic_core_header_t;
using layout_t = pymergetic_rxf_intrinsic_core_layout_t;

static inline uint8_t byte_get(const uint8_t *p) {
    return pymergetic_rxf_intrinsic_core_byte_get(p);
}

static inline void byte_set(uint8_t *p, uint8_t v) {
    pymergetic_rxf_intrinsic_core_byte_set(p, v);
}

static inline uint64_t word_read(const uint8_t *p, unsigned w) {
    return pymergetic_rxf_intrinsic_core_word_read(p, w);
}

static inline void word_write(uint8_t *p, unsigned w, uint64_t v) {
    pymergetic_rxf_intrinsic_core_word_write(p, w, v);
}

static inline unsigned bit_count(uint8_t byte) {
    return pymergetic_rxf_intrinsic_core_bit_count(byte);
}

static inline size_t align_up(size_t n) {
    return pymergetic_rxf_intrinsic_core_align_up(n);
}

static inline const uint8_t *ptr_add(const uint8_t *p, size_t off) {
    return pymergetic_rxf_intrinsic_core_ptr_add(p, off);
}

static inline uint8_t *ptr_add_mut(uint8_t *p, size_t off) {
    return pymergetic_rxf_intrinsic_core_ptr_add_mut(p, off);
}

static inline int is_word_bit(unsigned caps_k, uint8_t bit) {
    return pymergetic_rxf_intrinsic_core_is_word_bit(caps_k, bit);
}

static inline int header_read(const uint8_t *obj, header_t &out) {
    return pymergetic_rxf_intrinsic_core_header_read(obj, &out);
}

static inline size_t header_len(const header_t &h) {
    return pymergetic_rxf_intrinsic_core_header_len(&h);
}

static inline uint8_t caps_get(const header_t &h, unsigned k) {
    return pymergetic_rxf_intrinsic_core_caps_get(&h, k);
}

static inline int header_grammar(const header_t &h) {
    return pymergetic_rxf_intrinsic_core_header_grammar(&h);
}

static inline int layout_read(const uint8_t *obj, layout_t &out) {
    return pymergetic_rxf_intrinsic_core_layout_read(obj, &out);
}

static inline int word_place(const layout_t &lay, unsigned caps_k, uint8_t bit, size_t &out_place) {
    return pymergetic_rxf_intrinsic_core_word_place(&lay, caps_k, bit, &out_place);
}

} /* namespace pymergetic::rxf::intrinsic::core */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_CORE_PACKAGE_H */
