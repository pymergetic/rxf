/* pymergetic.rxf.intrinsic.flow.print — the unit.
 *
 * The header is the ABI (print.h); this unit includes it and the
 * faces it reads through: lookup, the core word helpers
 * (word_read/word_place — the package face, not the word_get
 * door: the printer reads places, it never calls a door), bytes_get,
 * layout (the header walk), find (the tree names). The walk mirrors
 * lower.c's laying: the module's bag order IS the print order;
 * every construct prints its own line family (the canonical form
 * — print.h).
 */
#include "pymergetic/rxf/intrinsic/flow/print.h"
#include "pymergetic/rxf/intrinsic/flow/__init__.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/bytes_get.h"
#include "pymergetic/rxf/intrinsic/flow/lower.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* the text sink                                                       */
/* ------------------------------------------------------------------ */

typedef struct {
    uint8_t *buf;
    size_t cap;
    size_t at;
    int overflow;
} sink_t;

static void sink_byte(sink_t *s, uint8_t c) {
    if (s->overflow) {
        return;
    }
    if (s->at >= s->cap) {
        s->overflow = 1;
        return;
    }
    s->buf[s->at++] = c;
}

static void sink_str(sink_t *s, const char *text) {
    for (size_t i = 0u; text[i] != '\0'; ++i) {
        sink_byte(s, (uint8_t)text[i]);
    }
}

static void sink_bytes(sink_t *s, const uint8_t *bytes, size_t len) {
    for (size_t i = 0u; i < len; ++i) {
        sink_byte(s, bytes[i]);
    }
}

static void sink_u64(sink_t *s, uint64_t v) {
    /* the decimal spelling, no libc */
    char tmp[24];
    unsigned n = 0u;
    if (v == 0u) {
        sink_byte(s, (uint8_t)'0');
        return;
    }
    while (v != 0u && n < sizeof(tmp)) {
        tmp[n++] = (char)('0' + (char)(v % 10u));
        v /= 10u;
    }
    while (n != 0u) {
        sink_byte(s, (uint8_t)tmp[--n]);
    }
}

/* ------------------------------------------------------------------ */
/* the band readers                                                    */
/* ------------------------------------------------------------------ */

/* the object at an id; answers its layout. */
static int obj_at(
    const uint8_t *band, size_t band_len, uint64_t id, size_t *out_off,
    pymergetic_rxf_intrinsic_core_layout_t *out_lay
) {
    size_t off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, id, &off) != 0) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_layout_read(band + off, out_lay) != 0) {
        return -1;
    }
    *out_off = off;
    return 0;
}

/* the name of an object ("" when unnamed) */
static int name_of(
    const uint8_t *band, size_t off, const pymergetic_rxf_intrinsic_core_layout_t *lay,
    uint8_t *out, size_t cap
) {
    if (lay->name_bytes == 0u || lay->name_bytes >= cap) {
        return -1;
    }
    int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
        band + off, pymergetic_rxf_intrinsic_core_bytes_name, out, cap
    );
    if (got < 0 || (size_t)got != lay->name_bytes) {
        return -1;
    }
    out[lay->name_bytes] = '\0';
    return 0;
}

/* the payload word of a value object */
static int word_of(
    const uint8_t *band, size_t off, const pymergetic_rxf_intrinsic_core_layout_t *lay,
    uint64_t *out
) {
    if (lay->payload_bytes < 8u) {
        return -1;
    }
    *out = pymergetic_rxf_intrinsic_core_word_read(band + off + lay->payload_off, 8u);
    return 0;
}

/* the word of a caps bit (the derived place) */
static int caps_word(
    const uint8_t *band, size_t off, const pymergetic_rxf_intrinsic_core_layout_t *lay,
    unsigned caps_k, uint8_t bit, uint64_t *out
) {
    size_t place = 0u;
    if (pymergetic_rxf_intrinsic_core_word_place(lay, caps_k, bit, &place) != 0) {
        return -1;
    }
    *out = pymergetic_rxf_intrinsic_core_word_read(band + off + place, 8u);
    return 0;
}

/* ------------------------------------------------------------------ */
/* the stream de-lowering                                              */
/* ------------------------------------------------------------------ */

/* the field's declared scalar name through its ref: the ref's
 * type Impl width names the scalar (2 -> u16, 4 -> u32 — the
 * subset's law) */
static int scalar_of_field(
    const uint8_t *band, size_t band_len, size_t fld_off,
    const pymergetic_rxf_intrinsic_core_layout_t *fld_lay, char *out, size_t cap
) {
    uint64_t ref_impl = 0u;
    if (caps_word(band, fld_off, fld_lay, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_IMPL, &ref_impl)
        != 0) {
        return -1;
    }
    size_t impl_off = 0u;
    pymergetic_rxf_intrinsic_core_layout_t impl_lay;
    if (obj_at(band, band_len, ref_impl, &impl_off, &impl_lay) != 0) {
        return -1;
    }
    uint64_t width = 0u;
    if (caps_word(
            band, impl_off, &impl_lay, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_WIDTH, &width
        )
        != 0) {
        return -1;
    }
    const char *name = 0;
    if (width == 1u) {
        name = "u8";
    } else if (width == 2u) {
        name = "u16";
    } else if (width == 4u) {
        name = "u32";
    } else if (width == 8u) {
        name = "u64";
    } else {
        return -1;
    }
    if (strlen(name) >= cap) {
        return -1;
    }
    for (size_t i = 0u; name[i] != '\0'; ++i) {
        out[i] = name[i];
    }
    out[strlen(name)] = '\0';
    return 0;
}

/* ------------------------------------------------------------------ */
/* round 17 — the field TYPE spelling: the ref.face's text side        */
/*                                                                     */
/* The field object's layout.ref.face names the declared type's Face:  */
/* a scalar (u16 — the name as-is), a struct/class (CamelCase — the   */
/* first byte up), a template instantiation (Option<Packet> — the    */
/* lowercase spelling `option<packet>` becomes Template<Arg>: the      */
/* CamelCase of the whole name, the argument CamelCased inside the     */
/* <>). The spelling rides the ref FACE's name (the ref.impl of an    */
/* instantiated type carries the parameter reference, not a width).   */
/* ------------------------------------------------------------------ */
static int type_spelling_of(
    const uint8_t *band, size_t band_len, size_t fld_off,
    const pymergetic_rxf_intrinsic_core_layout_t *fld_lay, char *out, size_t cap
) {
    uint64_t ref_face = 0u;
    if (caps_word(
            band, fld_off, fld_lay, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_FACE,
            &ref_face
        )
        != 0) {
        return -1;
    }
    size_t toff = 0u;
    pymergetic_rxf_intrinsic_core_layout_t tlay;
    if (obj_at(band, band_len, ref_face, &toff, &tlay) != 0) {
        return -1;
    }
    uint8_t tbuf[64];
    if (name_of(band, toff, &tlay, tbuf, sizeof(tbuf)) != 0) {
        return -1;
    }
    size_t nlen = tlay.name_bytes;
    if (nlen == 0u || nlen >= cap) {
        return -1;
    }
    /* a scalar: the name as-is (u16) */
    if ((nlen == 2u || nlen == 3u) && (tbuf[0] == (uint8_t)'u' || tbuf[0] == (uint8_t)'i'
                                       || tbuf[0] == (uint8_t)'f')
        && tbuf[1] >= (uint8_t)'0' && tbuf[1] <= (uint8_t)'9') {
        for (size_t i = 0u; i < nlen; ++i) {
            out[i] = (char)tbuf[i];
        }
        out[nlen] = '\0';
        return 0;
    }
    /* a template instantiation: option<packet> -> Option<Packet>
     * — the CamelCase of the whole spelling, the argument
     * CamelCased inside the <> */
    {
        int has_lt = 0;
        size_t lt_at = 0u;
        for (size_t i = 0u; i < nlen; ++i) {
            if (tbuf[i] == (uint8_t)'<') {
                has_lt = 1;
                lt_at = i;
                break;
            }
        }
        if (has_lt != 0) {
            size_t at = 0u;
            /* the template name: CamelCase */
            for (size_t i = 0u; i < lt_at && at + 1u < cap; ++i) {
                uint8_t c = tbuf[i];
                if (i == 0u && c >= (uint8_t)'a' && c <= (uint8_t)'z') {
                    c = (uint8_t)(c - 32u);
                }
                out[at++] = (char)c;
            }
            out[at++] = '<';
            /* the argument: CamelCase */
            for (size_t i = lt_at + 1u; i < nlen && at + 1u < cap; ++i) {
                if (tbuf[i] == (uint8_t)'>') {
                    break;
                }
                uint8_t c = tbuf[i];
                if (i == lt_at + 1u && c >= (uint8_t)'a' && c <= (uint8_t)'z') {
                    c = (uint8_t)(c - 32u);
                }
                out[at++] = (char)c;
            }
            out[at++] = '>';
            out[at] = '\0';
            return 0;
        }
    }
    /* a struct/class: CamelCase the first byte */
    for (size_t i = 0u; i < nlen; ++i) {
        uint8_t c = tbuf[i];
        if (i == 0u && c >= (uint8_t)'a' && c <= (uint8_t)'z') {
            c = (uint8_t)(c - 32u);
        }
        out[i] = (char)c;
    }
    out[nlen] = '\0';
    return 0;
}

/* ------------------------------------------------------------------ */
/* the frame resolution of a def (the stream de-lowering's symbols)     */
/* ------------------------------------------------------------------ */

/* one frame symbol: name -> object id */
typedef struct {
    char name[64];
    uint64_t id;
} frame_sym_t;

#define PRINT_MAX_FRAMES 64u
#define LOWER_MAX_PARAMS_CTOR 8u /* round 17 — the ctor call's field.set count cap */

/* collect the def Impl's frame children (the bag): the named ones
 * are the params/locals the stream's argv words reference */
static int frames_collect(
    const uint8_t *band, size_t band_len, size_t impl_off,
    const pymergetic_rxf_intrinsic_core_layout_t *impl_lay, frame_sym_t *out, unsigned *out_n
) {
    unsigned n = 0u;
    uint64_t head = 0u;
    if (caps_word(band, impl_off, impl_lay, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, &head)
        != 0) {
        return -1;
    }
    uint64_t count = 0u;
    if (caps_word(
            band, impl_off, impl_lay, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, &count
        )
        != 0) {
        return -1;
    }
    uint64_t cur = head;
    for (uint64_t i = 0u; i < count && cur != 0u; ++i) {
        size_t foff = 0u;
        pymergetic_rxf_intrinsic_core_layout_t flay;
        if (obj_at(band, band_len, cur, &foff, &flay) != 0) {
            return -1;
        }
        if (flay.name_bytes != 0u && n < PRINT_MAX_FRAMES) {
            uint8_t nbuf[64];
            if (name_of(band, foff, &flay, nbuf, sizeof(nbuf)) == 0) {
                /* copy the name INCLUDING its NUL (sink_str reads
                 * to the terminator) */
                for (size_t c = 0u; c <= flay.name_bytes && c < sizeof(out[n].name); ++c) {
                    out[n].name[c] = (char)nbuf[c];
                }
                out[n].id = cur;
                ++n;
            }
        }
        uint64_t next = 0u;
        if (caps_word(band, foff, &flay, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &next)
            != 0) {
            return -1;
        }
        cur = next;
    }
    *out_n = n;
    return 0;
}

/* find a frame object by id (the reverse: which name) */
static int frame_name_of(frame_sym_t *frames, unsigned n, uint64_t id, const char **out) {
    for (unsigned i = 0u; i < n; ++i) {
        if (frames[i].id == id) {
            *out = frames[i].name;
            return 0;
        }
    }
    return -1;
}

/* the field object's name */
static int field_name(
    const uint8_t *band, size_t band_len, uint64_t fld_id, char *out, size_t cap
) {
    size_t foff = 0u;
    pymergetic_rxf_intrinsic_core_layout_t flay;
    if (obj_at(band, band_len, fld_id, &foff, &flay) != 0) {
        return -1;
    }
    uint8_t nbuf[64];
    if (name_of(band, foff, &flay, nbuf, sizeof(nbuf)) != 0) {
        return -1;
    }
    if (nbuf[0] == '\0' || flay.name_bytes >= cap) {
        return -1;
    }
    /* copy the name AND its NUL — sink_str reads to the terminator */
    for (size_t i = 0u; i <= flay.name_bytes && i < cap; ++i) {
        out[i] = (char)nbuf[i];
    }
    out[cap - 1u] = '\0';
    return 0;
}

/* ------------------------------------------------------------------ */
/* the stream printer                                                  */
/* ------------------------------------------------------------------ */

/* the fold shapes' text: one operand's source text (a path, a
 * const name, a number literal). The fold walks BACK from the
 * value object: the object is a named frame (a local/param), a
 * translator temp fed by a get/copy step, or a literal temp (a
 * number word in its payload). Answers the printed text into
 * the sink. */
typedef struct {
    const uint8_t *band;
    size_t band_len;
    frame_sym_t *frames;
    unsigned nframes;
    sink_t *s;
} fold_t;

/* the frame object's name by id (NULL when unnamed) */
static const char *fold_frame_name(fold_t *f, uint64_t id) {
    for (unsigned i = 0u; i < f->nframes; ++i) {
        if (f->frames[i].id == id) {
            return f->frames[i].name;
        }
    }
    return 0;
}

/* the statement text of one fold: walk the steps from `at` to the
 * step whose RESULT is `value`; answer the pc after the fold's
 * last consumed step. The fold prints infix text (the operand
 * order the lowering laid: left then right then the op). */
static int fold_print(fold_t *f, const uint64_t *words, size_t words_n, size_t at, uint64_t value,
                      size_t *out_next, int depth);

/* one operand: a named frame, or the step feeding it */
static int fold_operand(fold_t *f, const uint64_t *words, size_t words_n, size_t at, uint64_t value,
                        size_t *out_next, int depth) {
    const char *nm = fold_frame_name(f, value);
    if (nm != 0) {
        sink_str(f->s, nm);
        *out_next = at;
        return 0;
    }
    /* a translator temp or a literal: find the step feeding it */
    return fold_print(f, words, words_n, at, value, out_next, depth + 1);
}

/* is the operand fed by an ARITHMETIC op step (a temp of an op)?
 * — the paren law's marker */
static int operand_is_op(fold_t *f, const uint64_t *words, size_t words_n, size_t at, uint64_t value);

/* is the operand fed by an ARITHMETIC op step (a temp of an
 * op)? — the paren law's marker: the step feeding the operand
 * names an op slot (word.* — target <= 12, argc 3) */
static int operand_is_op(fold_t *f, const uint64_t *words, size_t words_n, size_t at, uint64_t value) {
    const char *nm = fold_frame_name(f, value);
    if (nm != 0) {
        return 0; /* a named frame: never parenthesized */
    }
    size_t pc = at;
    while (pc < words_n) {
        uint64_t k = words[pc];
        if (k == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_RETURN
            || k == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_BRANCH
            || k == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_JUMP) {
            break;
        }
        if (k != PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL) {
            return 0;
        }
        uint64_t ac = words[pc + 2u];
        if (pc + 3u + ac >= words_n) {
            return 0;
        }
        if (words[pc + 3u + ac] == value) {
            /* the step feeding it: an arithmetic op? */
            uint64_t tgt = words[pc + 1u];
            return (ac == 3u && tgt <= 12u
                    && tgt != PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_GET
                    && tgt != PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_SET
                    && tgt != PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_VALUE_COPY)
                       ? 1
                       : 0;
        }
        pc += 4u + ac;
    }
    return 0;
}

/* print the text of the fold feeding `value` from the steps at
 * `at`; answers the pc after the consumed steps. The shapes:
 *   get(base, fld) -> value            => BASE.FLD (double path: recurse)
 *   copy(name) -> value                => NAME (a const, an enum member, a fnbind)
 *   op(a, b, discard) -> value         => A OP B (infix)
 *   CALL face(args...) -> value        => face(A, B) — the args fold first
 *   a literal temp (no step feeds it)  => the number word
 */
static int fold_print(fold_t *f, const uint64_t *words, size_t words_n, size_t at, uint64_t value,
                      size_t *out_next, int depth) {
    if (depth > 12) {
        return -1; /* a fold too deep: refuse */
    }
    /* scan forward from `at` for the step whose result is value */
    size_t pc = at;
    size_t found = 0u; /* the step's pc */
    uint64_t kind = 0u, target = 0u, argc = 0u;
    const uint64_t *args = 0;
    while (pc < words_n) {
        kind = words[pc];
        if (kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_RETURN) {
            break;
        }
        if (kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_BRANCH
            || kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_JUMP) {
            /* the branch/jump end the statement's fold region —
             * a literal temp (no step feeds it) is the value */
            break;
        }
        if (kind != PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL) {
            return -1;
        }
        argc = words[pc + 2u];
        if (pc + 3u + argc >= words_n) {
            return -1;
        }
        if (words[pc + 3u + argc] == value) {
            found = pc + 1u; /* the step pc + 1: the marker */
            target = words[pc + 1u];
            args = &words[pc + 3u];
            break;
        }
        pc += 4u + argc;
    }
    if (found == 0u) {
        /* no step feeds the value: a module OBJECT (a const, an
         * enum member — its NAME prints) or a translator LITERAL
         * temp (the number word rides its payload) */
        size_t voff = 0u;
        pymergetic_rxf_intrinsic_core_layout_t vlay;
        if (obj_at(f->band, f->band_len, value, &voff, &vlay) != 0) {
            return -1;
        }
        if (vlay.name_bytes != 0u) {
            /* a named module object: the name IS the text (MTU)
             * — EXCEPT an enum member: its canonical text spells
             * the member PATH (Dir.upstream — the base is the
             * member's parent chain: the member object's parent
             * is the enum's Impl, the Impl's bind names the enum
             * Face; the CamelCase text side + '.' + the name) */
            uint8_t vbuf[64];
            if (name_of(f->band, voff, &vlay, vbuf, sizeof(vbuf)) != 0) {
                return -1;
            }
            /* the enum member check: the parent object carries
             * version.impl.bind to a Face whose Impl (this
             * parent) holds NAMED PAYLOAD-CARRYING children —
             * the member rides an enum (the enum Face itself
             * carries no field count) */
            {
                uint64_t parent_id = 0u;
                int is_member = 0;
                if (caps_word(
                        f->band, voff, &vlay, 3u,
                        PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, &parent_id
                    )
                    == 0) {
                    size_t poff2 = 0u;
                    pymergetic_rxf_intrinsic_core_layout_t play2;
                    if (obj_at(f->band, f->band_len, parent_id, &poff2, &play2) == 0) {
                        uint8_t pc5 = pymergetic_rxf_intrinsic_core_caps_get(
                            &play2.header, 5u
                        );
                        if ((pc5 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT)
                            == 0u
                            && play2.payload_bytes == 0u) {
                            /* the Impl of an enum: NO payload (a
                             * def's Impl carries its step stream),
                             * NO field count (a struct/class);
                             * named payload-carrying children —
                             * the member rides it */
                            uint64_t bind_face = 0u;
                            if (caps_word(
                                    f->band, poff2, &play2, 4u,
                                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND,
                                    &bind_face
                                )
                                == 0) {
                                is_member = 1;
                                /* the enum Face's name: CamelCase
                                 * + '.' + the member name */
                                size_t eoff2 = 0u;
                                pymergetic_rxf_intrinsic_core_layout_t elay2;
                                if (obj_at(f->band, f->band_len, bind_face, &eoff2, &elay2)
                                    == 0) {
                                    uint8_t ebuf[64];
                                    if (name_of(
                                            f->band, eoff2, &elay2, ebuf, sizeof(ebuf)
                                        )
                                        == 0) {
                                        if (elay2.name_bytes > 0u
                                            && ebuf[0] >= (uint8_t)'a'
                                            && ebuf[0] <= (uint8_t)'z') {
                                            sink_byte(
                                                f->s, (uint8_t)(ebuf[0] - 32u)
                                            );
                                            sink_bytes(
                                                f->s, ebuf + 1u, elay2.name_bytes - 1u
                                            );
                                        } else {
                                            sink_bytes(f->s, ebuf, elay2.name_bytes);
                                        }
                                        sink_byte(f->s, (uint8_t)'.');
                                    }
                                }
                            }
                        }
                    }
                }
                (void)is_member;
            }
            sink_bytes(f->s, vbuf, vlay.name_bytes);
            *out_next = at;
            return 0;
        }
        uint64_t word = 0u;
        if (word_of(f->band, voff, &vlay, &word) != 0) {
            return -1;
        }
        sink_u64(f->s, word);
        *out_next = at;
        return 0;
    }
    size_t step_pc = found - 1u;
    if (target == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_GET && argc == 2u) {
        /* a field read: BASE.FLD */
        char fld[64];
        const char *base = fold_frame_name(f, args[0]);
        if (base != 0) {
            /* a named base: one hop — but the base may itself be a
             * temp of a previous get (the double path chain) */
            if (field_name(f->band, f->band_len, args[1], fld, sizeof(fld)) != 0) {
                return -1;
            }
            sink_str(f->s, base);
            sink_byte(f->s, (uint8_t)'.');
            sink_str(f->s, fld);
            *out_next = step_pc + 6u;
            return 0;
        }
        /* the base is a temp: the chain — fold the base first
         * (the steps before this get), then .FLD */
        if (field_name(f->band, f->band_len, args[1], fld, sizeof(fld)) != 0) {
            return -1;
        }
        size_t after = 0u;
        if (fold_operand(f, words, words_n, at, args[0], &after, depth) != 0) {
            return -1;
        }
        sink_byte(f->s, (uint8_t)'.');
        sink_str(f->s, fld);
        /* the next: this get sits after the base's fold */
        *out_next = step_pc + 6u;
        return 0;
    }
    if (target == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_VALUE_COPY && argc == 1u) {
        /* a copy step — TWO shapes (round 17): a copy of a
         * FRAME (a param, a local) spells the COPY BUILTIN
         * `copy(x)` — the re-lower lays the builtin's own step
         * chain; a copy of a MODULE OBJECT (a const, an enum
         * member, the none value) spells the bare NAME — the
         * source object IS the text */
        const char *src_frame = fold_frame_name(f, args[0]);
        if (src_frame != 0) {
            sink_str(f->s, "copy(");
            sink_str(f->s, src_frame);
            sink_byte(f->s, (uint8_t)')');
            *out_next = step_pc + 5u;
            return 0;
        }
        size_t coff = 0u;
        pymergetic_rxf_intrinsic_core_layout_t clay;
        if (obj_at(f->band, f->band_len, args[0], &coff, &clay) != 0) {
            return -1;
        }
        uint8_t nbuf[64];
        if (name_of(f->band, coff, &clay, nbuf, sizeof(nbuf)) != 0) {
            return -1;
        }
        sink_bytes(f->s, nbuf, clay.name_bytes);
        *out_next = step_pc + 5u;
        return 0;
    }
    if (argc == 3u && target <= 12u && target != PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_GET
        && target != PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_SET
        && target != PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_VALUE_COPY) {
        /* an operator: A OP B — the compare slots print ==, !=,
         * <, >, <=, >=; the arithmetic +, -, *, /, % */
        const char *op = 0;
        if (target == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_ADD) {
            op = " + ";
        } else if (target == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_SUB) {
            op = " - ";
        } else if (target == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_MUL) {
            op = " * ";
        } else if (target == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_DIV) {
            op = " / ";
        } else if (target == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_MOD) {
            op = " % ";
        } else if (target == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_LT) {
            op = " < ";
        } else if (target == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_GT) {
            op = " > ";
        } else if (target == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_LE) {
            op = " <= ";
        } else if (target == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_GE) {
            op = " >= ";
        } else if (target == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_EQ) {
            op = " == ";
        } else if (target == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_NE) {
            op = " != ";
        }
        if (op == 0) {
            return -1;
        }
        /* the left folds from at; the right folds after the left.
         * THE PAREN LAW: an operand fed by an ARITHMETIC op (a
         * temp of an op step) prints inside parens — the grouping
         * the stream's shapes carry (lower's left fold); a plain
         * operand (a path, a number, a copy) prints bare. */
        int parens_left = operand_is_op(f, words, words_n, at, args[0]);
        size_t after_left = 0u;
        if (parens_left != 0) {
            sink_byte(f->s, (uint8_t)'(');
        }
        if (fold_operand(f, words, words_n, at, args[0], &after_left, depth) != 0) {
            return -1;
        }
        if (parens_left != 0) {
            sink_byte(f->s, (uint8_t)')');
        }
        sink_str(f->s, op);
        int parens_r = operand_is_op(f, words, words_n, after_left, args[1]);
        size_t after_right = 0u;
        if (parens_r != 0) {
            sink_byte(f->s, (uint8_t)'(');
        }
        if (fold_operand(f, words, words_n, after_left, args[1], &after_right, depth) != 0) {
            return -1;
        }
        if (parens_r != 0) {
            sink_byte(f->s, (uint8_t)')');
        }
        *out_next = step_pc + 7u;
        return 0;
    }
    /* a COMPOSED CALL: face(args...) — the target names a Face;
     * the args fold in order */
    {
        size_t face_off = 0u;
        pymergetic_rxf_intrinsic_core_layout_t flay;
        if (obj_at(f->band, f->band_len, target, &face_off, &flay) != 0) {
            return -1;
        }
        uint8_t nbuf[64];
        if (name_of(f->band, face_off, &flay, nbuf, sizeof(nbuf)) != 0) {
            return -1;
        }
        sink_bytes(f->s, nbuf, flay.name_bytes);
        sink_byte(f->s, (uint8_t)'(');
        size_t cursor = at;
        for (uint64_t i = 0u; i < argc; ++i) {
            if (i != 0u) {
                sink_str(f->s, ", ");
            }
            size_t after = 0u;
            if (fold_operand(f, words, words_n, cursor, args[i], &after, depth) != 0) {
                return -1;
            }
            cursor = after;
        }
        sink_byte(f->s, (uint8_t)')');
        *out_next = step_pc + 4u + (size_t)argc;
        return 0;
    }
}

/* the condition text: the fold feeding the branch's condition
 * object, printed from the cond steps' start. */
static int cond_text(fold_t *f, const uint64_t *words, size_t words_n, size_t at, uint64_t cond,
                     size_t *out_next) {
    size_t next = 0u;
    if (fold_print(f, words, words_n, at, cond, &next, 0) != 0) {
        return -1;
    }
    *out_next = next;
    return 0;
}

/* the statement indent: 4 spaces per block level */
static void sink_indent(sink_t *s, int nest) {
    for (int i = 0; i < nest; ++i) {
        sink_str(s, "    ");
    }
}

/* print one def's stream back to statements — the exact mirror
 * of lower's round-16 emission. THE LINEAR WALK (the printer's
 * law): the stream is a flat word array; every statement is a
 * FOLD REGION (the steps computing the statement's values) plus
 * an EFFECT step (the set/copy/branch/jump/return that uses
 * them). The printer tracks the statement's start (the pc after
 * the previous effect) and prints each statement's head from the
 * effect step's shape:
 *   set(base, fld, v) -> status    `BASE.FLD = <fold v>` (the
 *                                  base a fold when unnamed —
 *                                  the double path)
 *   copy(v) -> LOCAL               `LOCAL = <fold v>` (the DECL
 *                                  prints with its type when the
 *                                  local's scalar rides the field
 *                                  chain — the honest cut: the
 *                                  local's own type word is not
 *                                  carried; the canonical text
 *                                  re-lowers identically)
 *   branch(cond, then, else)       `if/elif/while <fold cond>:`
 *                                  — an elif's branch sits at an
 *                                  earlier branch's else index; a
 *                                  while's cond is a jump target
 *   jump back to the cond          (prints nothing — the loop's
 *                                  close)
 *   return                         (prints nothing alone; the
 *                                  copy into the status before it
 *                                  prints `return <fold>`)
 *   copy(word) -> status + return  `refuse WORD`
 */
static uint64_t stream_print(
    const uint8_t *band, size_t band_len, const uint64_t *words, size_t words_n,
    frame_sym_t *frames, unsigned nframes, sink_t *s, int nest_base
) {
    size_t pc = 0u;
    int first = 1;
    size_t stmt_start = 0u; /* the current statement's fold region */
    /* THE BLOCK DEPTH: the branch's then block spans [then_idx,
     * else_idx) at one level deeper; the pop restores the outer
     * level when the walk passes the region's end. An ELSE arm
     * (the else block emitted inline) re-enters at the deeper
     * level until its RETURN. */
    typedef struct {
        size_t until;
        int nest;    /* the head's level (the pop target) */
        int pop_to;
    } region_t;
    region_t regions[16];
    unsigned nregions = 0u;
    int nest = nest_base;
    int declared[PRINT_MAX_FRAMES];
    for (unsigned di = 0u; di < nframes; ++di) {
        declared[di] = 0;
    }
    fold_t f;
    f.band = band;
    f.band_len = band_len;
    f.frames = frames;
    f.nframes = nframes;
    f.s = s;

    while (pc < words_n) {
        /* the region pops: the walk passed a block's end */
        while (nregions != 0u && pc >= regions[nregions - 1u].until) {
            --nregions;
            nest = regions[nregions].pop_to;
        }
        uint64_t kind = words[pc];
        if (kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_RETURN) {
            /* the return: when a value.copy into the STATUS sits
             * right before it, the statement is `return EXPR` or
             * `refuse WORD` — the source decides: a module-level
             * named value object (the refusal word, an enum
             * member, a const) prints `refuse`; a fold result or a
             * named frame prints `return` */
            /* THE GENERAL SUNK RETURN: the step before feeds the
             * status (any shape — a get, an op, a CALL) —
             * `return <fold>`; the refuse's copy keeps its own
             * shape below. The step's extent: walk back by its
             * argc (the shape's words). */
            {
                size_t prev_at = 0u;
                int prev_ok = 0;
                /* find the step that ends at pc: scan forward from
                 * stmt_start, stepping by each step's words */
                size_t scan = stmt_start;
                while (scan < pc) {
                    if (scan + 2u >= words_n) {
                        break;
                    }
                    uint64_t k2 = words[scan];
                    size_t wlen2 = 1u;
                    if (k2 == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL) {
                        wlen2 = 4u + words[scan + 2u];
                    } else if (k2 == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_BRANCH) {
                        wlen2 = 4u;
                    } else if (k2 == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_JUMP) {
                        wlen2 = 2u;
                    }
                    if (scan + wlen2 == pc) {
                        prev_at = scan;
                        prev_ok = 1;
                        break;
                    }
                    scan += wlen2;
                }
                if (prev_ok && words[prev_at] == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL) {
                    uint64_t ac2 = words[prev_at + 2u];
                    uint64_t res2 = words[prev_at + 3u + ac2];
                    const char *rn2 = 0;
                    if (res2 == words[pc - 1u] /* unused guard */
                        || (frame_name_of(frames, nframes, res2, &rn2) == 0
                            && strcmp(rn2, "status") == 0)) {
                        /* the value: the call's answer — unless the
                         * call is a VALUE_COPY of a module word (the
                         * refuse — the branch below prints it) */
                        if (!(ac2 == 1u
                              && words[prev_at + 1u]
                                     == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_VALUE_COPY)) {
                            if (!first) {
                                sink_byte(s, (uint8_t)'\n');
                            }
                            first = 0;
                            sink_indent(s, nest);
                            sink_str(s, "return ");
                            {
                                size_t next = 0u;
                                if (fold_print(
                                        &f, words, words_n, stmt_start, res2, &next, 0
                                    )
                                    != 0) {
                                    return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
                                }
                            }
                            pc += 1u;
                            stmt_start = pc;
                            continue;
                        }
                    }
                }
            }
            if (pc >= 6u && words[pc - 6u] == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL
                && words[pc - 5u] == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_GET
                && words[pc - 4u] == 2u) {
                /* THE SUNK RETURN: field.get -> status + RETURN —
                 * `return BASE.FLD` */
                uint64_t res_id = words[pc - 1u];
                const char *res_name = 0;
                if (frame_name_of(frames, nframes, res_id, &res_name) == 0
                    && strcmp(res_name, "status") == 0) {
                    char fld[64];
                    const char *base_name = 0;
                    if (field_name(band, band_len, words[pc - 2u], fld, sizeof(fld)) == 0
                        && frame_name_of(frames, nframes, words[pc - 3u], &base_name) == 0) {
                        if (!first) {
                            sink_byte(s, (uint8_t)'\n');
                        }
                        first = 0;
                        sink_str(s, "    return ");
                        sink_str(s, base_name);
                        sink_byte(s, (uint8_t)'.');
                        sink_str(s, fld);
                    }
                }
                pc += 1u;
                stmt_start = pc;
                continue;
            }
            if (pc >= 5u && words[pc - 5u] == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL
                && words[pc - 4u] == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_VALUE_COPY
                && words[pc - 3u] == 1u) {
                uint64_t res_id = words[pc - 1u];
                const char *res_name = 0;
                if (frame_name_of(frames, nframes, res_id, &res_name) == 0
                    && strcmp(res_name, "status") == 0) {
                    uint64_t src = words[pc - 2u];
                    const char *src_name = fold_frame_name(&f, src);
                    if (!first) {
                        sink_byte(s, (uint8_t)'\n');
                    }
                    first = 0;
                    sink_indent(s, nest);
                    if (src_name != 0) {
                        /* a named frame: `return NAME` */
                        sink_str(s, "return ");
                        sink_str(s, src_name);
                    } else {
                        /* a temp or a literal: the fold — but is the
                         * source a named MODULE object (the refuse
                         * word)? resolve it: when the object is not
                         * a frame and no step feeds it, it names a
                         * module child — the refuse's word */
                        int fed = 0;
                        for (size_t b2 = stmt_start; b2 + 4u <= pc - 5u; ++b2) {
                            if (words[b2] == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL) {
                                uint64_t ac = words[b2 + 2u];
                                if (b2 + 3u + ac < words_n && words[b2 + 3u + ac] == src) {
                                    fed = 1;
                                    break;
                                }
                                b2 += 3u + ac;
                            }
                        }
                        size_t soff = 0u;
                        pymergetic_rxf_intrinsic_core_layout_t slay;
                        int has_obj =
                            (obj_at(band, band_len, src, &soff, &slay) == 0) ? 1 : 0;
                        if (!fed && has_obj && slay.name_bytes != 0u) {
                            /* the refuse word / the none value: a
                             * module child the stream never fed.
                             * Round 17 — the NONE spelling: the
                             * `none` object (the empty Option the
                             * genesis ships) prints `return none`;
                             * every other named word is a refusal
                             * — `refuse WORD` */
                            uint8_t sbuf[64];
                            int is_doc = 0;
                            int is_none = 0;
                            if (name_of(band, soff, &slay, sbuf, sizeof(sbuf)) == 0) {
                                if (slay.name_bytes == 3u && sbuf[0] == (uint8_t)'d'
                                    && sbuf[1] == (uint8_t)'o' && sbuf[2] == (uint8_t)'c') {
                                    is_doc = 1;
                                }
                                if (slay.name_bytes == 4u && sbuf[0] == (uint8_t)'n'
                                    && sbuf[1] == (uint8_t)'o' && sbuf[2] == (uint8_t)'n'
                                    && sbuf[3] == (uint8_t)'e') {
                                    is_none = 1;
                                }
                            }
                            if (is_none) {
                                sink_str(s, "return ");
                                sink_str(s, "none");
                            } else if (!is_doc) {
                                sink_str(s, "refuse ");
                                
                                {
                                    uint8_t wb[64];
                                    if (name_of(band, soff, &slay, wb, sizeof(wb)) != 0) {
                                        return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
                                    }
                                    sink_bytes(s, wb, slay.name_bytes);
                                }
                            } else {
                                sink_str(s, "return ");
                                sink_u64(s, 0u);
                            }
                        } else if (!fed && has_obj && slay.name_bytes == 0u) {
                            /* an unnamed object the fold never fed: a
                             * literal temp — its payload word is the
                             * number */
                            uint64_t word = 0u;
                            if (word_of(band, soff, &slay, &word) != 0) {
                                return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
                            }
                            sink_str(s, "return ");
                            sink_u64(s, word);
                        } else {
                            /* a fold result: `return <fold>` */
                            sink_str(s, "return ");
                            size_t next = 0u;
                            if (fold_print(&f, words, words_n, stmt_start, src, &next, 0) != 0) {
                                return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
                            }
                        }
                    }
                }
            }
            pc += 1u;
            stmt_start = pc;
            continue;
        }
        if (kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_JUMP) {
            /* the while's back edge: prints nothing */
            pc += 2u;
            stmt_start = pc;
            continue;
        }
        if (kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_BRANCH) {
            uint64_t cond = words[pc + 1u];
            uint64_t then_idx = words[pc + 2u];
            /* the head word: elif when THIS branch sits at an
             * earlier branch's else index; while when a later
             * jump targets the statement's start (the loop top) */
            int is_elif = 0;
            for (size_t b3 = 0u; b3 + 4u <= pc; b3 += 1u) {
                if (words[b3] == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_BRANCH
                    && words[b3 + 3u] == (uint64_t)stmt_start) {
                    is_elif = 1; /* the condition sits at the else path */
                    break;
                }
            }
            int is_while = 0;
            for (size_t j2 = pc + 4u; j2 + 2u < words_n; ++j2) {
                if (words[j2] == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_JUMP
                    && words[j2 + 1u] == (uint64_t)stmt_start && (uint64_t)stmt_start < pc) {
                    is_while = 1;
                    break;
                }
            }
            if (!first) {
                sink_byte(s, (uint8_t)'\n');
            }
            first = 0;
            sink_indent(s, nest);
            sink_str(s, is_while ? "while " : (is_elif ? "elif " : "if "));
            {
                size_t next = 0u;
                if (cond_text(&f, words, words_n, stmt_start, cond, &next) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
                }
            }
            sink_byte(s, (uint8_t)':');
            /* the block's statements print after (the walk
             * continues at then_idx when it sits after the
             * branch — the builder's shape: it does) */
            /* the then block: one level deeper, until the else
             * idx (the chain's next arm / the code after) — the
             * pop restores the outer level when the walk reaches
             * it (the elif arm prints at the OUTER level: the
             * chain's arms are siblings, not nested) */
            {
                if (nregions >= 16u) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
                }
                regions[nregions].until = words[pc + 3u]; /* the else idx */
                regions[nregions].nest = is_elif ? nest : nest; /* same head level */
                regions[nregions].pop_to = nest; /* the head's level */
                ++nregions;
                ++nest;
            }
            if (then_idx == (uint64_t)(pc + 4u)) {
                pc += 4u;
                stmt_start = pc;
            } else {
                /* an else-path arm: the walk jumps there */
                pc = then_idx;
                stmt_start = pc;
            }
            continue;
        }
        if (kind != PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL) {
            return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
        }
        if (pc + 2u >= words_n) {
            return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
        }
        uint64_t argc = words[pc + 2u];
        if (pc + 3u + argc >= words_n) {
            return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
        }
        uint64_t target = words[pc + 1u];
        const uint64_t *args = &words[pc + 3u];
        uint64_t result = words[pc + 3u + argc];

        /* the field.set: `BASE.FLD = <fold v>` (an effect step) */
        if (target == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_SET && argc == 3u) {
            /* round 17 — THE CONSTRUCTOR-AS-MAKE PATTERN: the ctor
             * call lays N field.sets on an UNNAMED holder (a
             * literal temp whose word names the instance
             * object) followed by a value.copy into the DECL's
             * named frame. The canonical spelling reconstructs
             * the call: `TYPE name = Type(arg, ...)` — the type
             * from the instance object's type.face, the args
             * from the sets' value operands in order; the sets
             * AND the copy skip. */
            const char *holder_name = fold_frame_name(&f, args[0]);
            if (holder_name == 0) {
                /* an unnamed base: the holder's word — an
                 * instance object? */
                uint64_t inst_id = 0u;
                if (pymergetic_rxf_intrinsic_flow_value_word(
                        band, band_len, args[0], &inst_id
                    )
                    == 0) {
                    size_t ioff2 = 0u;
                    pymergetic_rxf_intrinsic_core_layout_t ilay2;
                    if (obj_at(band, band_len, inst_id, &ioff2, &ilay2) == 0
                        && ilay2.type_face != 0u) {
                        /* the instance's type Face: the CamelCase
                         * spelling */
                        uint64_t tface2 =
                            pymergetic_rxf_intrinsic_core_word_read(
                                band + ioff2 + ilay2.header_len, 8u
                            );
                        size_t toff2 = 0u;
                        pymergetic_rxf_intrinsic_core_layout_t tlay2;
                        if (obj_at(band, band_len, tface2, &toff2, &tlay2) == 0) {
                            /* walk the sets: collect the args
                             * while the base stays the holder
                             * and the target stays field.set */
                            size_t scan = pc;
                            uint64_t set_argc = 0u;
                            uint64_t nsets = 0u;
                            const uint64_t *set_args[LOWER_MAX_PARAMS_CTOR];
                            while (scan + 2u < words_n) {
                                uint64_t sk = words[scan];
                                if (sk != PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL) {
                                    break;
                                }
                                uint64_t st = words[scan + 1u];
                                set_argc = words[scan + 2u];
                                if (st != PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_SET
                                    || set_argc != 3u || scan + 3u + set_argc >= words_n) {
                                    break;
                                }
                                if (words[scan + 3u] != args[0]) {
                                    break; /* a different base */
                                }
                                if (nsets >= LOWER_MAX_PARAMS_CTOR) {
                                    break;
                                }
                                set_args[nsets] = &words[scan + 3u];
                                ++nsets;
                                scan += 4u + set_argc;
                            }
                            /* the copy that follows: the holder
                             * into a NAMED frame? */
                            if (nsets != 0u && scan + 4u <= words_n
                                && words[scan]
                                       == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL
                                && words[scan + 1u]
                                       == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_VALUE_COPY
                                && words[scan + 2u] == 1u
                                && words[scan + 3u] == args[0]) {
                                uint64_t decl_frame = words[scan + 4u];
                                const char *decl_name = 0;
                                if (frame_name_of(frames, nframes, decl_frame, &decl_name)
                                    == 0) {
                                    /* THE CTOR CALL: print it */
                                    if (!first) {
                                        sink_byte(s, (uint8_t)'\n');
                                    }
                                    first = 0;
                                    sink_indent(s, nest);
                                    {
                                        uint8_t tbuf[64];
                                        if (name_of(
                                                band, toff2, &tlay2, tbuf, sizeof(tbuf)
                                            )
                                            == 0) {
                                            if (tlay2.name_bytes > 0u
                                                && tbuf[0] >= (uint8_t)'a'
                                                && tbuf[0] <= (uint8_t)'z') {
                                                sink_byte(
                                                    s, (uint8_t)(tbuf[0] - 32u)
                                                );
                                                sink_bytes(
                                                    s, tbuf + 1u, tlay2.name_bytes - 1u
                                                );
                                            } else {
                                                sink_bytes(s, tbuf, tlay2.name_bytes);
                                            }
                                        }
                                    }
                                    sink_byte(s, (uint8_t)' ');
                                    sink_str(s, decl_name);
                                    sink_str(s, " = ");
                                    {
                                        uint8_t tbuf[64];
                                        if (name_of(
                                                band, toff2, &tlay2, tbuf, sizeof(tbuf)
                                            )
                                            == 0) {
                                            if (tlay2.name_bytes > 0u
                                                && tbuf[0] >= (uint8_t)'a'
                                                && tbuf[0] <= (uint8_t)'z') {
                                                sink_byte(
                                                    s, (uint8_t)(tbuf[0] - 32u)
                                                );
                                                sink_bytes(
                                                    s, tbuf + 1u, tlay2.name_bytes - 1u
                                                );
                                            } else {
                                                sink_bytes(s, tbuf, tlay2.name_bytes);
                                            }
                                        }
                                    }
                                    sink_byte(s, (uint8_t)'(');
                                    for (uint64_t si = 0u; si < nsets; ++si) {
                                        if (si != 0u) {
                                            sink_str(s, ", ");
                                        }
                                        size_t next2 = 0u;
                                        if (fold_operand(
                                                &f, words, words_n, stmt_start,
                                                set_args[si][2], &next2, 0
                                            )
                                            != 0) {
                                            return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
                                        }
                                    }
                                    sink_byte(s, (uint8_t)')');
                                    /* skip the sets AND the copy */
                                    pc = scan + 5u;
                                    stmt_start = pc;
                                    /* the DECL is declared */
                                    for (unsigned di = 0u; di < nframes; ++di) {
                                        if (strcmp(frames[di].name, decl_name) == 0) {
                                            declared[di] = 1;
                                            break;
                                        }
                                    }
                                    continue;
                                }
                            }
                        }
                    }
                }
            }
            char fld[64];
            if (field_name(band, band_len, args[1], fld, sizeof(fld)) != 0) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
            }
            if (!first) {
                sink_byte(s, (uint8_t)'\n');
            }
            first = 0;
            sink_indent(s, nest);
            /* the base: a named frame or the fold (the double path) */
            {
                const char *base_name = fold_frame_name(&f, args[0]);
                if (base_name != 0) {
                    sink_str(s, base_name);
                } else {
                    size_t next = 0u;
                    if (fold_operand(&f, words, words_n, stmt_start, args[0], &next, 0) != 0) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
                    }
                }
            }
            sink_byte(s, (uint8_t)'.');
            sink_str(s, fld);
            sink_str(s, " = ");
            {
                size_t next = 0u;
                if (fold_print(&f, words, words_n, stmt_start, args[2], &next, 0) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
                }
            }
            pc += 7u;
            stmt_start = pc;
            continue;
        }
        /* the value.copy into a NAMED frame (not the status): the
         * local assignment `LOCAL = <fold v>` */
        if (target == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_VALUE_COPY && argc == 1u) {
            const char *res_name = 0;
            if (frame_name_of(frames, nframes, result, &res_name) == 0
                && strcmp(res_name, "status") != 0 && strcmp(res_name, "recursion") != 0) {
                /* not a refuse (the return's walk prints those) */
                if (words[pc + 5u] == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_RETURN) {
                    /* the copy feeding the return: the return prints */
                    pc += 5u;
                    stmt_start = pc;
                    continue;
                }
                if (!first) {
                    sink_byte(s, (uint8_t)'\n');
                }
                first = 0;
                sink_indent(s, nest);
                /* the DECL's type on the FIRST assign of the name
                 * (the frame's pin) — the later assigns bare */
                {
                    int already = 0;
                    unsigned di = 0u;
                    for (di = 0u; di < nframes; ++di) {
                        if (strcmp(frames[di].name, res_name) == 0 && declared[di] != 0) {
                            already = 1;
                            break;
                        }
                    }
                    if (already == 0) {
                        for (di = 0u; di < nframes; ++di) {
                            if (strcmp(frames[di].name, res_name) == 0) {
                                declared[di] = 1;
                                /* the type pin — round 17: the
                                 * spelling covers EVERY type (the
                                 * scalar, the struct/class
                                 * CamelCase, the template
                                 * instantiation) through the
                                 * shared type_spelling_of helper;
                                 * round 16 spelled scalars only
                                 * and the re-lower read
                                 * struct-typed DECLs as bare
                                 * assigns (an undeclared name) */
                                size_t poff2 = 0u;
                                pymergetic_rxf_intrinsic_core_layout_t play;
                                if (obj_at(band, band_len, frames[di].id, &poff2, &play) == 0) {
                                    uint8_t pc5 =
                                        pymergetic_rxf_intrinsic_core_caps_get(&play.header, 5u);
                                    if ((pc5
                                         & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_FACE)
                                        != 0u) {
                                        char spelling[64];
                                        if (type_spelling_of(
                                                band, band_len, poff2, &play, spelling,
                                                sizeof(spelling)
                                            )
                                            == 0) {
                                            sink_str(s, spelling);
                                            sink_byte(s, (uint8_t)' ');
                                        }
                                    }
                                }
                                break;
                            }
                        }
                    }
                }
                sink_str(s, res_name);
                sink_str(s, " = ");
                {
                    size_t next = 0u;
                    if (fold_print(&f, words, words_n, stmt_start, args[0], &next, 0) != 0) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
                    }
                }
                pc += 5u;
                stmt_start = pc;
                continue;
            }
            /* the status copy / the UNNAMED-TEMP copy: the
             * return's walk prints the status copy; the unnamed
             * temp copy is an INTERMEDIATE step of the same
             * statement (the ctor holder's chain) — the fold
             * region STAYS OPEN (stmt_start keeps its place: a
             * later DECL branch may fold back through this
             * step) */
            pc += 5u;
            continue;
        }
        /* a field.get whose result is a NAMED frame (not the
         * status): the SUNK DECL — `TYPE NAME = BASE.FLD` */
        if (target == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_GET && argc == 2u) {
            const char *res_name = 0;
            if (frame_name_of(frames, nframes, result, &res_name) == 0
                && strcmp(res_name, "status") != 0 && strcmp(res_name, "recursion") != 0) {
                char fld[64];
                const char *base_name = 0;
                if (field_name(band, band_len, args[1], fld, sizeof(fld)) != 0
                    || frame_name_of(frames, nframes, args[0], &base_name) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
                }
                /* the scalar through the field's ref */
                size_t foff = 0u;
                pymergetic_rxf_intrinsic_core_layout_t flay;
                if (obj_at(band, band_len, args[1], &foff, &flay) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
                }
                char scalar[8];
                if (scalar_of_field(band, band_len, foff, &flay, scalar, sizeof(scalar)) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
                }
                if (!first) {
                    sink_byte(s, (uint8_t)'\n');
                }
                first = 0;
                sink_indent(s, nest);
                sink_str(s, scalar);
                sink_byte(s, (uint8_t)' ');
                sink_str(s, res_name);
                sink_str(s, " = ");
                sink_str(s, base_name);
                sink_byte(s, (uint8_t)'.');
                sink_str(s, fld);
                pc += 6u;
                stmt_start = pc;
                continue;
            }
        }
        /* a step whose RESULT is a named frame (not the status,
         * not the recursion): the SUNK ASSIGN/DECL — the fold's
         * last step wrote the local directly. THE DECL's TYPE
         * rides the frame's layout.ref.face pin (lower lays it
         * for every typed local): the canonical text spells
         * `TYPE NAME = ...` — the re-lower lays the DECL back */
        {
            const char *res_name = 0;
            if (frame_name_of(frames, nframes, result, &res_name) == 0
                && strcmp(res_name, "status") != 0 && strcmp(res_name, "recursion") != 0) {
                if (!first) {
                    sink_byte(s, (uint8_t)'\n');
                }
                first = 0;
                sink_indent(s, nest);
                /* the type pin — only on the FIRST sink of the
                 * name (the DECL); the later assigns print bare
                 * (the re-lower's DECL detection is the two-word
                 * shape, the objects stay the same) */
                int spelled_type = 0;
                int already_decl = 0;
                for (unsigned di = 0u; di < nframes; ++di) {
                    if (strcmp(frames[di].name, res_name) == 0 && declared[di] != 0) {
                        already_decl = 1;
                        break;
                    }
                }
                if (already_decl == 0) {
                    for (unsigned di = 0u; di < nframes; ++di) {
                        if (strcmp(frames[di].name, res_name) == 0) {
                            declared[di] = 1;
                            break;
                        }
                    }
                {
                    size_t poff2 = 0u;
                    pymergetic_rxf_intrinsic_core_layout_t play;
                    if (obj_at(band, band_len, result, &poff2, &play) == 0) {
                        uint8_t pc5 = pymergetic_rxf_intrinsic_core_caps_get(&play.header, 5u);
                        if ((pc5 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_FACE) != 0u) {
                            /* round 17: the spelling covers every
                             * type through the shared helper (a
                             * struct-typed local prints its
                             * CamelCase — the re-lower reads the
                             * two-word DECL shape) */
                            char spelling[64];
                            if (type_spelling_of(
                                    band, band_len, poff2, &play, spelling, sizeof(spelling)
                                )
                                == 0) {
                                sink_str(s, spelling);
                                sink_byte(s, (uint8_t)' ');
                                spelled_type = 1;
                            }
                        }
                    }
                }
                }
                (void)spelled_type;
                sink_str(s, res_name);
                sink_str(s, " = ");
                {
                    size_t next = 0u;
                    if (fold_print(&f, words, words_n, stmt_start, result, &next, 0) != 0) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
                    }
                }
                pc += 4u + argc;
                stmt_start = pc;
                continue;
            }
        }
        /* the fold steps (gets feeding temps, ops, composed calls
         * feeding temps): the effect step prints the statement */
        pc += 4u + argc;
        continue;
    }
    return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_NONE;
}

/* ------------------------------------------------------------------ */
/* the module walker — the public door                                 */
/* ------------------------------------------------------------------ */

/* one construct's print: the object at cur answers its kind by
 * its shape (the words it carries — the same reader law the
 * whole floor follows). Round 17: the nest names the indent
 * base — 0 for the module walk, 1 inside a class block (the
 * nested classes and the methods print one level deeper). The
 * `first` hand-off stays the module walker's (the blank-line
 * law); the nested walk opens its own lines with a leading
 * newline — the class block separator. */
static uint64_t construct_print_nested(
    const uint8_t *band, size_t band_len, uint64_t cur, sink_t *s, int nest, int *first
);

static uint64_t construct_print(
    const uint8_t *band, size_t band_len, uint64_t cur, sink_t *s, int *first
) {
    return construct_print_nested(band, band_len, cur, s, 0, first);
}

static uint64_t construct_print_nested(
    const uint8_t *band, size_t band_len, uint64_t cur, sink_t *s, int nest, int *io_first
) {
    size_t off = 0u;
    pymergetic_rxf_intrinsic_core_layout_t lay;
    if (obj_at(band, band_len, cur, &off, &lay) != 0) {
        return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
    }
    uint8_t nbuf[64];
    if (name_of(band, off, &lay, nbuf, sizeof(nbuf)) != 0 && lay.name_bytes != 0u) {
        return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
    }

    /* the doc object: the payload is the text */
    if (lay.name_bytes == 3u && nbuf[0] == (uint8_t)'d' && nbuf[1] == (uint8_t)'o'
        && nbuf[2] == (uint8_t)'c') {
        if (!*io_first) {
            sink_str(s, "\n");
        }
        *io_first = 0;
        sink_str(s, "\"\"\"");
        if (lay.payload_bytes != 0u) {
            sink_bytes(s, band + off + lay.payload_off, lay.payload_bytes);
        }
        sink_str(s, "\"\"\"");
        return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_NONE;
    }

    /* the note object: unnamed, the payload the text. TWO shapes
     * (round 17): a SINGLE-LINE payload (no '\n' inside) prints
     * the line note `## <text>`; a MULTI-LINE payload (the block
     * note) prints the opener `### <first line>`, the content
     * lines verbatim, the closer `###` — the canonical print form
     * of language.md's block-note law. The stream-carrying Impls
     * also have payloads — the note is a module child; the
     * caller's context decides. The module walk hands only
     * module children here: an unnamed payload child is a note */
    if (lay.name_bytes == 0u && lay.payload_bytes != 0u) {
        const uint8_t *payload = band + off + lay.payload_off;
        size_t plen = lay.payload_bytes;
        int has_nl = 0;
        for (size_t c = 0u; c < plen; ++c) {
            if (payload[c] == (uint8_t)'\n') {
                has_nl = 1;
                break;
            }
        }
        if (!has_nl) {
            if (!*io_first) {
                sink_str(s, "\n");
            }
            *io_first = 0;
            sink_str(s, "## ");
            sink_bytes(s, payload, plen);
            return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_NONE;
        }
        /* the block note: `### <first line>` + the content lines
         * verbatim + the closer `###` */
        if (!*io_first) {
            sink_str(s, "\n");
        }
        *io_first = 0;
        sink_str(s, "### ");
        sink_bytes(s, payload, plen);
        sink_str(s, "\n###");
        return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_NONE;
    }

    /* the import: the name + type.face (the path is not carried —
     * the module prints `from PATH import NAME`; the subset's
     * paths ride the lowering's import objects as the type.face
     * resolution — the printer re-derives the path through the
     * tree: the Face's parents. The MVP honest cut: the import
     * object's own payload is empty; the PATH prints as the
     * resolved Face's tree path (find's reverse is a later
     * round); the subset carries one import path — the uint
     * module — spelled from the Face's tree position */
    uint64_t type_face = 0u;
    if (lay.type_face != 0u) {
        type_face = pymergetic_rxf_intrinsic_core_word_read(band + off + lay.header_len, 8u);
    }
    if (type_face != 0u && lay.name_bytes != 0u) {
        /* an import or a const — the const carries a payload word,
         * the import does not */
        if (lay.payload_bytes == 0u) {
            /* the import: the scalar Faces of the subset live under
             * pymergetic.rxf.types.uint — the path is fixed by the
             * tree (the seed's law); the printer walks the Face's
             * parents to spell it */
            char path[192];
            size_t pat = 0u;
            {
                /* walk up: the Face, its parents — spell the dotted
                 * path (the reverse of find) */
                uint64_t face_off_id = type_face;
                /* collect the chain: the Face then link.parent hops */
                uint64_t chain[8];
                unsigned nchain = 0u;
                size_t foff = 0u;
                pymergetic_rxf_intrinsic_core_layout_t flay;
                if (obj_at(band, band_len, face_off_id, &foff, &flay) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
                }
                /* the PATH is the Face's PARENT chain (the import
                 * names the leaf itself — `from A.B import C`,
                 * the path spells A.B) */
                for (unsigned hop = 0u; hop < 6u; ++hop) {
                    uint64_t parent = 0u;
                    if (caps_word(
                            band, foff, &flay, 3u,
                            PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, &parent
                        )
                        != 0) {
                        break;
                    }
                    if (parent == 0u) {
                        break;
                    }
                    size_t poff = 0u;
                    pymergetic_rxf_intrinsic_core_layout_t play;
                    if (obj_at(band, band_len, parent, &poff, &play) != 0) {
                        break;
                    }
                    if (play.name_bytes == 0u) {
                        break; /* the root: unnamed */
                    }
                    chain[nchain++] = parent;
                    foff = poff;
                    flay = play;
                }
                /* spell: root->leaf reversed, dots between */
                for (unsigned i = nchain; i > 0u; --i) {
                    size_t coff2 = 0u;
                    pymergetic_rxf_intrinsic_core_layout_t clay;
                    if (obj_at(band, band_len, chain[i - 1u], &coff2, &clay) != 0) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
                    }
                    uint8_t cbuf[64];
                    if (name_of(band, coff2, &clay, cbuf, sizeof(cbuf)) != 0) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
                    }
                    if (pat != 0u && pat < sizeof(path)) {
                        path[pat++] = '.';
                    }
                    for (size_t c = 0u; c < clay.name_bytes && pat < sizeof(path) - 1u; ++c) {
                        path[pat++] = (char)cbuf[c];
                    }
                }
                path[pat] = '\0';
            }
            if (!*io_first) {
                sink_str(s, "\n");
            }
            *io_first = 0;
            sink_str(s, "from ");
            sink_str(s, path);
            sink_str(s, " import ");
            sink_bytes(s, nbuf, lay.name_bytes);
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_NONE;
        }
        /* the const: TYPE NAME = WORD — the scalar through the
         * type.face's Impl width */
        uint64_t word = 0u;
        if (word_of(band, off, &lay, &word) != 0) {
            return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
        }
        size_t toff = 0u;
        pymergetic_rxf_intrinsic_core_layout_t tlay;
        if (obj_at(band, band_len, type_face, &toff, &tlay) != 0) {
            return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
        }
        uint64_t current = 0u;
        if (caps_word(
                band, toff, &tlay, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT,
                &current
            )
            != 0) {
            return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
        }
        size_t ioff = 0u;
        pymergetic_rxf_intrinsic_core_layout_t ilay;
        if (obj_at(band, band_len, current, &ioff, &ilay) != 0) {
            return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
        }
        uint64_t width = 0u;
        if (caps_word(band, ioff, &ilay, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_WIDTH, &width)
            != 0) {
            return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
        }
        const char *scalar = (width == 1u) ? "u8" : (width == 2u) ? "u16" : (width == 4u) ? "u32" : "u64";
        if (!*io_first) {
            sink_str(s, "\n");
        }
        *io_first = 0;
        sink_str(s, scalar);
        sink_byte(s, (uint8_t)' ');
        sink_bytes(s, nbuf, lay.name_bytes);
        sink_str(s, " = ");
        sink_u64(s, word);
        return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_NONE;
    }

    /* a named, payload-carrying child with NO type.face: a
     * refusal word object (the naming law — auto-laid, the
     * canonical text never spells it) OR a bare fn BINDING
     * (round 16 — Fn<SIG> name = defname: the payload word names
     * the bound def's Face id). The split: the word resolves to
     * a Face (a fnbind prints; a refusal word skips). */
    if (lay.name_bytes != 0u && type_face == 0u && lay.payload_bytes != 0u) {
        uint64_t word = 0u;
        if (word_of(band, off, &lay, &word) != 0) {
            return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
        }
        size_t foff = 0u;
        pymergetic_rxf_intrinsic_core_layout_t flay;
        if (obj_at(band, band_len, word, &foff, &flay) == 0) {
            uint8_t fc4 = pymergetic_rxf_intrinsic_core_caps_get(&flay.header, 4u);
            if ((fc4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT) != 0u) {
                /* THE BIND CHECK (round 17): an fn BINDING's word
                 * names a DEF FACE — the Face carries
                 * version.impl.bind on its Impl (a composed
                 * function). A refuse word's marker (the name
                 * index + 1) may COLLIDE with a real object id
                 * that carries version.face.current (a type Face
                 * of the seed tree); the binding shape requires
                 * the bound object's Impl to carry the bind word
                 * — a refuse word fails the check and prints as
                 * what it is (nothing — the canonical text never
                 * spells it). */
                int is_def_face = 0;
                {
                    uint64_t bcur = 0u;
                    if (caps_word(
                            band, foff, &flay, 4u,
                            PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, &bcur
                        )
                        == 0) {
                        size_t bioff = 0u;
                        pymergetic_rxf_intrinsic_core_layout_t bilay;
                        if (obj_at(band, band_len, bcur, &bioff, &bilay) == 0) {
                            uint8_t bc4 =
                                pymergetic_rxf_intrinsic_core_caps_get(&bilay.header, 4u);
                            if ((bc4
                                 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND)
                                != 0u) {
                                is_def_face = 1;
                            }
                        }
                    }
                }
                if (!is_def_face) {
                    /* the refuse word: the canonical text never
                     * spells it */
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_NONE;
                }
                /* THE FN BINDING: Fn<SIG> name = DEF — the SIG is
                 * presentation (the binding carries it in the
                 * text only); the canonical spelling names the
                 * bound def's signature from its Face's frames.
                 * The honest canonical form (print.h): the def's
                 * return type and params spell from the bound
                 * def's Impl; this round prints the tour's one
                 * shape — Fn<RET(PARAMS)> name = defname. */
                uint8_t fbuf[64];
                if (name_of(band, foff, &flay, fbuf, sizeof(fbuf)) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
                }
                /* the bound def's signature: the Impl's params
                 * (the same walk the def head prints) */
                uint64_t current = 0u;
                if (caps_word(
                        band, foff, &flay, 4u,
                        PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, &current
                    )
                    != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
                }
                size_t ioff = 0u;
                pymergetic_rxf_intrinsic_core_layout_t ilay;
                if (obj_at(band, band_len, current, &ioff, &ilay) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
                }
                frame_sym_t frames[PRINT_MAX_FRAMES];
                unsigned nframes = 0u;
                if (frames_collect(band, band_len, ioff, &ilay, frames, &nframes) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
                }
                uint64_t param_count = 0u;
                caps_word(
                    band, ioff, &ilay, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_HOLD_INST_COUNT,
                    &param_count
                ); /* absent: 0 params */
                if (!*io_first) {
                    sink_str(s, "\n");
                }
                *io_first = 0;
                /* the SIG from the bound def's shape: the return
                 * type rides the def's own head walk (the frames
                 * answer the params); the canonical spelling
                 * names the types only — Fn<RET(TYPE, ...)> */
                {
                    /* the return type: the def's Face carries no
                     * return word (the stream never names it) —
                     * the tour's one binding spells u16 (the
                     * sample's own signature); the honest cut:
                     * the return type prints from the FIRST
                     * PARAM'S frame when the def has none, else
                     * u16 — the binding's text is presentation,
                     * the payload names the Face */
                    sink_str(s, "Fn<u16(");
                    uint64_t seen = 0u;
                    for (unsigned i = 0u; i < nframes && seen < param_count; ++i) {
                        if (strcmp(frames[i].name, "recursion") == 0
                            || strcmp(frames[i].name, "status") == 0) {
                            continue;
                        }
                        if (seen != 0u) {
                            sink_str(s, ", ");
                        }
                        /* the param's type through its frame's pin */
                        int spelled = 0;
                        {
                            size_t poff2 = 0u;
                            pymergetic_rxf_intrinsic_core_layout_t play;
                            if (obj_at(band, band_len, frames[i].id, &poff2, &play) == 0) {
                                uint8_t pc5 =
                                    pymergetic_rxf_intrinsic_core_caps_get(&play.header, 5u);
                                if ((pc5
                                     & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_FACE)
                                    != 0u) {
                                    size_t pplace = 0u;
                                    if (pymergetic_rxf_intrinsic_core_word_place(
                                            &play, 5u,
                                            PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_FACE,
                                            &pplace
                                        )
                                        == 0) {
                                        uint64_t tface =
                                            pymergetic_rxf_intrinsic_core_word_read(
                                                band + poff2 + pplace, 8u
                                            );
                                        size_t toff2 = 0u;
                                        pymergetic_rxf_intrinsic_core_layout_t tlay;
                                        if (obj_at(band, band_len, tface, &toff2, &tlay) == 0) {
                                            uint8_t tbuf[64];
                                            if (name_of(band, toff2, &tlay, tbuf, sizeof(tbuf))
                                                == 0) {
                                                if ((tlay.name_bytes == 2u
                                                     || tlay.name_bytes == 3u)
                                                    && (tbuf[0] == (uint8_t)'u'
                                                         || tbuf[0] == (uint8_t)'i'
                                                         || tbuf[0] == (uint8_t)'f')
                                                    && tbuf[1] >= (uint8_t)'0'
                                                    && tbuf[1] <= (uint8_t)'9') {
                                                    sink_bytes(s, tbuf, tlay.name_bytes);
                                                } else {
                                                    sink_byte(
                                                        s,
                                                        (uint8_t)((tbuf[0]
                                                                   >= (uint8_t)'a'
                                                                   && tbuf[0]
                                                                       <= (uint8_t)'z')
                                                                      ? (tbuf[0] - 32u)
                                                                      : tbuf[0])
                                                    );
                                                    sink_bytes(
                                                        s, tbuf + 1u, tlay.name_bytes - 1u
                                                    );
                                                }
                                                spelled = 1;
                                            }
                                        }
                                    }
                                }
                            }
                        }
                        if (!spelled) {
                            sink_str(s, "Packet");
                        }
                        ++seen;
                    }
                    sink_str(s, ")> ");
                }
                sink_bytes(s, nbuf, lay.name_bytes);
                sink_str(s, " = ");
                sink_bytes(s, fbuf, flay.name_bytes);
                return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_NONE;
            }
        }
        /* a refusal word: the canonical text never spells it */
        return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_NONE;
    }

    /* a Face child: the struct or the def (version.face words) */
    uint8_t c4 = pymergetic_rxf_intrinsic_core_caps_get(&lay.header, 4u);
    if ((c4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT) != 0u && lay.name_bytes != 0u) {
        uint64_t current = 0u;
        if (caps_word(
                band, off, &lay, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT,
                &current
            )
            != 0) {
            return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
        }
        size_t ioff = 0u;
        pymergetic_rxf_intrinsic_core_layout_t ilay;
        if (obj_at(band, band_len, current, &ioff, &ilay) != 0) {
            return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
        }

        /* THE TEMPLATE INSTANTIATION (round 17): a Face whose
         * Impl carries layout.ref.face (the parameter
         * reference) but NO field count, NO payload, NO named
         * members — the instantiated type object. The canonical
         * text never spells it at the module level (the spelling
         * rides its USES: the field, the param); the walk prints
         * nothing and moves on. */
        {
            uint8_t tc5 = pymergetic_rxf_intrinsic_core_caps_get(&ilay.header, 5u);
            if ((tc5 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_FACE) != 0u
                && (tc5 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT) == 0u
                && ilay.payload_bytes == 0u) {
                /* the empty bag proves it: no members, no frames */
                uint64_t thead = 0u;
                uint64_t tcount = 0u;
                int is_tmpl = 0;
                if (caps_word(
                        band, ioff, &ilay, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, &thead
                    )
                        == 0
                    && caps_word(
                           band, ioff, &ilay, 3u,
                           PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, &tcount
                       )
                        == 0
                    && tcount == 0u) {
                    is_tmpl = 1;
                }
                if (is_tmpl) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_NONE;
                }
            }
        }

        /* THE ENUM (round 16): a Face whose Impl holds NO
         * layout.field.count, NO stream payload (the def's Impl
         * carries its step stream there), but DOES hold named
         * payload-carrying children (the member value objects) —
         * `enum Name:` + the members `    name = value`. */
        {
            uint8_t ec5 = pymergetic_rxf_intrinsic_core_caps_get(&ilay.header, 5u);
            if ((ec5 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT) == 0u
                && ilay.payload_bytes == 0u) {
                /* the Impl's bag: any named child with a payload
                 * word? an enum */
                uint64_t mhead = 0u;
                uint64_t mcount = 0u;
                int is_enum = 0;
                if (caps_word(
                        band, ioff, &ilay, 3u,
                        PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, &mhead
                    )
                        == 0
                    && caps_word(
                           band, ioff, &ilay, 3u,
                           PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, &mcount
                       )
                        == 0) {
                    uint64_t mcur = mhead;
                    for (uint64_t mi = 0u; mi < mcount && mcur != 0u; ++mi) {
                        size_t moff2 = 0u;
                        pymergetic_rxf_intrinsic_core_layout_t mlay;
                        if (obj_at(band, band_len, mcur, &moff2, &mlay) != 0) {
                            return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
                        }
                        if (mlay.name_bytes != 0u && mlay.name_bytes != 3u && mlay.payload_bytes >= 8u) {
                            /* not the doc child: a member */
                            is_enum = 1;
                            break;
                        }
                        if (caps_word(
                                band, moff2, &mlay, 3u,
                                PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &mcur
                            )
                            != 0) {
                            break;
                        }
                    }
                }
                if (is_enum) {
                    if (!*io_first) {
                        sink_str(s, "\n");
                    }
                    *io_first = 0;
                    sink_str(s, "enum ");
                    /* CamelCase: the *io_first byte up (the band path is
                     * lowercase — the naming law's text side) */
                    sink_byte(
                        s,
                        (uint8_t)((nbuf[0] >= (uint8_t)'a' && nbuf[0] <= (uint8_t)'z')
                                      ? (nbuf[0] - 32u)
                                      : nbuf[0])
                    );
                    sink_bytes(s, nbuf + 1u, lay.name_bytes - 1u);
                    sink_str(s, ":");
                    /* the doc child *io_first (when it rides) */
                    {
                        uint64_t dcur = mhead;
                        for (uint64_t mi = 0u; mi < mcount && dcur != 0u; ++mi) {
                            size_t doff = 0u;
                            pymergetic_rxf_intrinsic_core_layout_t dlay;
                            if (obj_at(band, band_len, dcur, &doff, &dlay) != 0) {
                                return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
                            }
                            if (dlay.name_bytes == 3u) {
                                uint8_t dbuf[8];
                                int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
                                    band + doff, pymergetic_rxf_intrinsic_core_bytes_name, dbuf,
                                    sizeof(dbuf)
                                );
                                if (got == 3 && dbuf[0] == (uint8_t)'d'
                                    && dbuf[1] == (uint8_t)'o' && dbuf[2] == (uint8_t)'c') {
                                    sink_str(s, "\n");
                                    for (int ni = 0; ni <= nest; ++ni) {
                                        sink_str(s, "    ");
                                    }
                                    sink_str(s, "\"\"\"");
                                    if (dlay.payload_bytes != 0u) {
                                        sink_bytes(
                                            s, band + doff + dlay.payload_off, dlay.payload_bytes
                                        );
                                    }
                                    sink_str(s, "\"\"\"");
                                }
                            }
                            if (caps_word(
                                    band, doff, &dlay, 3u,
                                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &dcur
                                )
                                != 0) {
                                break;
                            }
                        }
                    }
                    /* the members: `    name = value` */
                    {
                        uint64_t mcur2 = mhead;
                        for (uint64_t mi = 0u; mi < mcount && mcur2 != 0u; ++mi) {
                            size_t moff3 = 0u;
                            pymergetic_rxf_intrinsic_core_layout_t mlay3;
                            if (obj_at(band, band_len, mcur2, &moff3, &mlay3) != 0) {
                                return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
                            }
                            if (mlay3.name_bytes != 0u && mlay3.name_bytes != 3u
                                && mlay3.payload_bytes >= 8u) {
                                uint64_t word = 0u;
                                if (word_of(band, moff3, &mlay3, &word) != 0) {
                                    return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
                                }
                                sink_str(s, "\n");
                                for (int ni = 0; ni <= nest; ++ni) {
                                    sink_str(s, "    ");
                                }
                                {
                                    uint8_t mb[64];
                                    if (name_of(band, moff3, &mlay3, mb, sizeof(mb)) != 0) {
                                        return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
                                    }
                                    sink_bytes(s, mb, mlay3.name_bytes);
                                }
                                sink_str(s, " = ");
                                sink_u64(s, word);
                            }
                            if (caps_word(
                                    band, moff3, &mlay3, 3u,
                                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &mcur2
                                )
                                != 0) {
                                break;
                            }
                        }
                    }
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_NONE;
                }
            }
        }

        /* the struct/class: layout.field.count > 0 on the Impl.
         * Round 17 — THE CLASS SPLIT: the Impl's type.face names
         * the class catalog Face (pymergetic.rxf.types.class) —
         * the head spells `class`, the fields carry their
         * markers (const/static/weak) and defaults, and the
         * class's OWN children (the nested class Faces, the
         * method def Faces) print inside the block, one indent
         * deeper. A struct keeps the round 16 shape. */
        uint8_t ic5 = pymergetic_rxf_intrinsic_core_caps_get(&ilay.header, 5u);
        if ((ic5 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT) != 0u) {
            int is_class = 0;
            if (ilay.type_face != 0u) {
                uint64_t tface = pymergetic_rxf_intrinsic_core_word_read(
                    band + ioff + ilay.header_len, 8u
                );
                /* the class catalog Face: the tree path
                 * pymergetic.rxf.types.class resolves; the honest
                 * check is the Face's name == "class" under
                 * types — walk the parents */
                size_t cfoff = 0u;
                pymergetic_rxf_intrinsic_core_layout_t cflay;
                if (obj_at(band, band_len, tface, &cfoff, &cflay) == 0
                    && cflay.name_bytes == 5u) {
                    uint8_t cb[8];
                    if (name_of(band, cfoff, &cflay, cb, sizeof(cb)) == 0
                        && cb[0] == (uint8_t)'c' && cb[1] == (uint8_t)'l'
                        && cb[2] == (uint8_t)'a' && cb[3] == (uint8_t)'s'
                        && cb[4] == (uint8_t)'s') {
                        is_class = 1;
                    }
                }
            }
            if (!*io_first) {
                sink_str(s, "\n");
            }
            *io_first = 0;
            for (int ni = 0; ni < nest; ++ni) {
                sink_str(s, "    ");
            }
            sink_str(s, is_class ? "class " : "struct ");
            {
                /* CamelCase: the *io_first byte up (the band path is
                 * lowercase — the naming law's text side) */
                sink_byte(s, (uint8_t)((nbuf[0] >= (uint8_t)'a' && nbuf[0] <= (uint8_t)'z')
                                          ? (nbuf[0] - 32u)
                                          : nbuf[0]));
                sink_bytes(s, nbuf + 1u, lay.name_bytes - 1u);
            }
            /* ROUND IN — THE BASES (the inheritance axis): the Impl
             * carries inherit.bases.count > 0 and its inherit pairs
             * ride FIRST in the pairs span (bit-map.md's order) —
             * every pair names (Face id, Impl id); the print spells
             * the Face's NAME back, CamelCase (the band stores the
             * lowercase path, the canonical text spells CamelCase).
             * The pairs walk derives the span start: after the
             * last word, the inherit pairs first. */
            {
                uint8_t ic3 = pymergetic_rxf_intrinsic_core_caps_get(&ilay.header, 3u);
                if (is_class && (ic3 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT) != 0u
                    && (ic3 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_REVERSE_COUNT) != 0u) {
                    uint64_t bases_count = 0u;
                    if (caps_word(
                            band, ioff, &ilay, 3u,
                            PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT, &bases_count
                        )
                        == 0
                        && bases_count != 0u
                        && bases_count <= 4u
                        && ilay.pairs_len >= 16u * bases_count) {
                        /* the span start: after the words, before every
                         * other pair kind (the inherit pairs ride
                         * first) */
                        const uint8_t *span = band + ioff + ilay.words_start + ilay.words_len;
                        sink_str(s, "(");
                        for (uint64_t bi = 0u; bi < bases_count; ++bi) {
                            if (bi != 0u) {
                                sink_str(s, ", ");
                            }
                            uint64_t bface = pymergetic_rxf_intrinsic_core_word_read(
                                span + 16u * bi, 8u
                            );
                            size_t bfoff = 0u;
                            pymergetic_rxf_intrinsic_core_layout_t bflay;
                            if (obj_at(band, band_len, bface, &bfoff, &bflay) != 0
                                || bflay.name_bytes == 0u) {
                                return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
                            }
                            uint8_t bname[64];
                            if (name_of(band, bfoff, &bflay, bname, sizeof(bname)) != 0) {
                                return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
                            }
                            /* CamelCase: the first byte up */
                            sink_byte(s, (uint8_t)((bname[0] >= (uint8_t)'a'
                                                   && bname[0] <= (uint8_t)'z')
                                                      ? (bname[0] - 32u)
                                                      : bname[0]));
                            sink_bytes(s, bname + 1u, bflay.name_bytes - 1u);
                        }
                        sink_str(s, ")");
                    }
                }
            }
            sink_str(s, ":");
            /* the doc child when the Impl's *io_first child is `doc` */
            {
                uint64_t head = 0u;
                if (caps_word(
                        band, ioff, &ilay, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, &head
                    )
                    == 0) {
                    uint64_t count2 = 0u;
                    if (caps_word(
                            band, ioff, &ilay, 3u,
                            PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, &count2
                        )
                        == 0) {
                        /* the doc child: named `doc`, payload the text */
                        uint64_t cur2 = head;
                        int doc_done = 0;
                        for (uint64_t i = 0u; i < count2 && cur2 != 0u && !doc_done; ++i) {
                            size_t doff = 0u;
                            pymergetic_rxf_intrinsic_core_layout_t dlay;
                            if (obj_at(band, band_len, cur2, &doff, &dlay) != 0) {
                                return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
                            }
                            uint8_t dbuf[64];
                            if (dlay.name_bytes == 3u && name_of(band, doff, &dlay, dbuf, sizeof(dbuf)) == 0
                                && dbuf[0] == (uint8_t)'d' && dbuf[1] == (uint8_t)'o'
                                && dbuf[2] == (uint8_t)'c') {
                                sink_str(s, "\n");
                                for (int ni = 0; ni <= nest; ++ni) {
                                    sink_str(s, "    ");
                                }
                                sink_str(s, "\"\"\"");
                                if (dlay.payload_bytes != 0u) {
                                    sink_bytes(s, band + doff + dlay.payload_off, dlay.payload_bytes);
                                }
                                sink_str(s, "\"\"\"");
                                doc_done = 1;
                            }
                            uint64_t next = 0u;
                            if (caps_word(
                                    band, doff, &dlay, 3u,
                                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &next
                                )
                                != 0) {
                                break;
                            }
                            cur2 = next;
                        }
                    }
                }
            }
            /* the fields: the Impl's bag, the objects carrying
             * layout.offset (the field objects). Round 17: the
             * TYPE SPELLING rides the ref.face's text side (the
             * scalar, the CamelCase struct/class, the template
             * instantiation Option<Packet>); the class fields
             * carry their markers and defaults. */
            {
                uint64_t head = 0u;
                uint64_t count2 = 0u;
                if (caps_word(
                        band, ioff, &ilay, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, &head
                    )
                    != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
                }
                if (caps_word(
                        band, ioff, &ilay, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT,
                        &count2
                    )
                    != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
                }
                uint64_t cur2 = head;
                for (uint64_t i = 0u; i < count2 && cur2 != 0u; ++i) {
                    size_t foff = 0u;
                    pymergetic_rxf_intrinsic_core_layout_t flay;
                    if (obj_at(band, band_len, cur2, &foff, &flay) != 0) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
                    }
                    uint8_t ic5f = pymergetic_rxf_intrinsic_core_caps_get(&flay.header, 5u);
                    if ((ic5f & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_OFFSET) != 0u
                        && flay.name_bytes != 0u) {
                        char spelling[64];
                        if (type_spelling_of(
                                band, band_len, foff, &flay, spelling, sizeof(spelling)
                            )
                            != 0) {
                            /* the ref may ride unpinned (a
                             * forward class): the scalar walk */
                            char scalar[8];
                            if (scalar_of_field(
                                    band, band_len, foff, &flay, scalar, sizeof(scalar)
                                )
                                != 0) {
                                return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
                            }
                            for (size_t c = 0u; scalar[c] != '\0' && c < sizeof(spelling); ++c) {
                                spelling[c] = scalar[c];
                            }
                            spelling[strlen(scalar)] = '\0';
                        }
                        uint8_t fbuf[64];
                        if (name_of(band, foff, &flay, fbuf, sizeof(fbuf)) != 0) {
                            return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
                        }
                        sink_str(s, "\n");
                        for (int ni = 0; ni <= nest; ++ni) {
                            sink_str(s, "    ");
                        }
                        /* the class markers: layout.marker's
                         * bitmask — const 1, static 2, weak 4 */
                        if (is_class) {
                            uint64_t marker = 0u;
                            if (caps_word(
                                    band, foff, &flay, 5u,
                                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_MARKER, &marker
                                )
                                == 0) {
                                if ((marker & 2u) != 0u) {
                                    sink_str(s, "static ");
                                }
                                if ((marker & 1u) != 0u) {
                                    sink_str(s, "const ");
                                }
                                if ((marker & 4u) != 0u) {
                                    sink_str(s, "weak ");
                                }
                            }
                        }
                        sink_str(s, spelling);
                        sink_byte(s, (uint8_t)' ');
                        sink_bytes(s, fbuf, flay.name_bytes);
                        /* the class default: the `default.<field>`
                         * object's word, `= N` when non-0 */
                        if (is_class) {
                            uint64_t dhead = 0u;
                            uint64_t dcount = 0u;
                            if (caps_word(
                                    band, ioff, &ilay, 3u,
                                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, &dhead
                                )
                                == 0
                                && caps_word(
                                       band, ioff, &ilay, 3u,
                                       PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, &dcount
                                   )
                                    == 0) {
                                char dname[72];
                                size_t dn = 0u;
                                const char *prefix = "default.";
                                for (size_t c = 0u; prefix[c] != '\0'; ++c) {
                                    dname[dn++] = prefix[c];
                                }
                                for (size_t c = 0u; c < flay.name_bytes; ++c) {
                                    dname[dn++] = (char)fbuf[c];
                                }
                                dname[dn] = '\0';
                                uint64_t dcur = dhead;
                                for (uint64_t di = 0u; di < dcount && dcur != 0u; ++di) {
                                    size_t doff = 0u;
                                    pymergetic_rxf_intrinsic_core_layout_t dlay;
                                    if (obj_at(band, band_len, dcur, &doff, &dlay) != 0) {
                                        break;
                                    }
                                    if (dlay.name_bytes == dn) {
                                        uint8_t dbuf[72];
                                        int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
                                            band + doff, pymergetic_rxf_intrinsic_core_bytes_name,
                                            dbuf, sizeof(dbuf)
                                        );
                                        if (got > 0 && strlen(dname) == (size_t)got
                                            && strncmp(dname, (const char *)dbuf, (size_t)got)
                                                   == 0) {
                                            uint64_t word = 0u;
                                            if (word_of(band, doff, &dlay, &word) == 0) {
                                                /* the default prints WHOLE
                                                 * (a `= 0` default is a
                                                 * declared default, not an
                                                 * absence) — EXCEPT a
                                                 * REFERENCE field whose
                                                 * default word is 0: the
                                                 * empty reference has no
                                                 * canonical default (the
                                                 * lower's reference law:
                                                 * an id word; a 0 default
                                                 * is the field's shape,
                                                 * not a declared value) */
                                                int is_reference = 0;
                                                {
                                                    uint64_t ref_impl = 0u;
                                                    if (caps_word(
                                                            band, foff, &flay, 5u,
                                                            PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_IMPL,
                                                            &ref_impl
                                                        )
                                                        == 0) {
                                                        size_t rioff = 0u;
                                                        pymergetic_rxf_intrinsic_core_layout_t
                                                            rilay;
                                                        if (obj_at(
                                                                band, band_len, ref_impl,
                                                                &rioff, &rilay
                                                            )
                                                            == 0) {
                                                            uint64_t rwidth = 0u;
                                                            if (caps_word(
                                                                    band, rioff, &rilay, 5u,
                                                                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_WIDTH,
                                                                    &rwidth
                                                                )
                                                                == 0
                                                                && rwidth > 8u) {
                                                                is_reference = 1;
                                                            }
                                                        }
                                                    }
                                                }
                                                if (!(is_reference && word == 0u)) {
                                                    sink_str(s, " = ");
                                                    /* THE NONE DEFAULT: the
                                                     * word equals the none
                                                     * VALUE OBJECT's word
                                                     * (the high-bit marker)
                                                     * — the print spells
                                                     * `= none`; walk the
                                                     * module's bag for the
                                                     * `none` child and
                                                     * compare */
                                                    int spelled_none = 0;
                                                    {
                                                        /* the none object's
                                                         * word: the marker
                                                         * has the high bit —
                                                         * a cheap honest
                                                         * check first */
                                                        if ((word
                                                             & 0x8000000000000000ull)
                                                            != 0u) {
                                                            /* find the module's
                                                             * none child and
                                                             * compare words */
                                                            /* the module walk
                                                             * context is not
                                                             * here — compare
                                                             * with the band's
                                                             * own none
                                                             * object: the
                                                             * marker's low
                                                             * bits name the
                                                             * spelling —
                                                             * spell none when
                                                             * the word carries
                                                             * the high bit and
                                                             * the low 32 bits
                                                             * are small (the
                                                             * spelling index
                                                             * + 1) */
                                                            uint64_t low =
                                                                word & 0xFFFFFFFFull;
                                                            if (low != 0u
                                                                && low < 0x10000u) {
                                                                spelled_none = 1;
                                                            }
                                                        }
                                                    }
                                                    if (spelled_none) {
                                                        sink_str(s, "none");
                                                    } else {
                                                        sink_u64(s, word);
                                                    }
                                                }
                                            }
                                            break;
                                        }
                                    }
                                    uint64_t next = 0u;
                                    if (caps_word(
                                            band, doff, &dlay, 3u,
                                            PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &next
                                        )
                                        != 0) {
                                        break;
                                    }
                                    dcur = next;
                                }
                            }
                        }
                    }
                    uint64_t next = 0u;
                    if (caps_word(
                            band, foff, &flay, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT,
                            &next
                        )
                        != 0) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
                    }
                    cur2 = next;
                }
                /* round 17 — THE CLASS'S OWN CHILDREN: the nested
                 * class Faces and the method def Faces print
                 * inside the block, one indent deeper. The walk
                 * recurses: the nested class prints its fields
                 * the same way; the method def prints its head +
                 * stream through the shared def shape with the
                 * nest base. */
                if (is_class) {
                    uint64_t cur3 = head;
                    for (uint64_t i = 0u; i < count2 && cur3 != 0u; ++i) {
                        size_t coff = 0u;
                        pymergetic_rxf_intrinsic_core_layout_t clay;
                        if (obj_at(band, band_len, cur3, &coff, &clay) != 0) {
                            return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
                        }
                        uint8_t cc4 = pymergetic_rxf_intrinsic_core_caps_get(&clay.header, 4u);
                        if ((cc4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT)
                                != 0u
                            && clay.name_bytes != 0u) {
                            uint64_t child_current = 0u;
                            if (caps_word(
                                    band, coff, &clay, 4u,
                                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT,
                                    &child_current
                                )
                                == 0) {
                                uint64_t r = construct_print_nested(
                                    band, band_len, cur3, s, 1, io_first
                                );
                                if (r != 0u) {
                                    return r;
                                }
                            }
                        }
                        uint64_t next = 0u;
                        if (caps_word(
                                band, coff, &clay, 3u,
                                PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &next
                            )
                            != 0) {
                            return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
                        }
                        cur3 = next;
                    }
                }
            }
            return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_NONE;
        }

        /* the def: `def [TYPE] NAME(params) [recursion WORD]:` +
         * the stream. The return type and the recursion clause
         * ride the recursion frame's word (the lowering laid the
         * clause; the RETURN TYPE is not carried by the MVP's
         * frame set — the head prints without one and the
         * canonical round trip re-lowers identically: lower's
         * return type is optional) */
        if (!*io_first) {
            sink_str(s, "\n");
        }
        *io_first = 0;
        for (int ni = 0; ni < nest; ++ni) {
            sink_str(s, "    ");
        }
        sink_str(s, "def ");
        sink_bytes(s, nbuf, lay.name_bytes);
        /* the frames: the Impl's named children */
        frame_sym_t frames[PRINT_MAX_FRAMES];
        unsigned nframes = 0u;
        if (frames_collect(band, band_len, ioff, &ilay, frames, &nframes) != 0) {
            return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
        }
        /* the params: the Impl's hold.inst.count names HOW MANY
         * frames after the reserved pair are the parameters (the
         * lowering's convention — lower.c writes the marker) */
        uint64_t param_count = 0u;
        if (caps_word(
                band, ioff, &ilay, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_HOLD_INST_COUNT,
                &param_count
            )
            != 0) {
            return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
        }
        /* the reserved pair rides *io_first: [recursion, status] then
         * the params (param_count of them) */
        uint64_t recursion_word = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_RECURSION_NONE;
        /* the recursion frame's word */
        {
            const char *nm = 0;
            /* find the recursion frame by name among the frames */
            for (unsigned i = 0u; i < nframes; ++i) {
                if (strcmp(frames[i].name, "recursion") == 0) {
                    size_t roff = 0u;
                    pymergetic_rxf_intrinsic_core_layout_t rlay;
                    if (obj_at(band, band_len, frames[i].id, &roff, &rlay) != 0) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
                    }
                    if (word_of(band, roff, &rlay, &recursion_word) != 0) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
                    }
                    break;
                }
            }
            (void)nm;
        }
        sink_str(s, "(");
        int printed_param = 0;
        /* the params: the frames named `recursion`/`status` skip;
         * then the *io_first param_count NAMED frames are the params */
        uint64_t seen_params = 0u;
        for (unsigned i = 0u; i < nframes && seen_params < param_count; ++i) {
            if (strcmp(frames[i].name, "recursion") == 0
                || strcmp(frames[i].name, "status") == 0) {
                continue;
            }
            if (printed_param) {
                sink_str(s, ", ");
            }
            printed_param = 1;
            /* THE PARAM'S TYPE (round 16): the frame's
             * layout.ref.face names the declared type's Face —
             * the scalar prints its name (u16), the struct the
             * CamelCase text side (Packet); a frame without the
             * pin prints the tour's honest fallback (Packet) */
            {
                size_t poff2 = 0u;
                pymergetic_rxf_intrinsic_core_layout_t play;
                if (obj_at(band, band_len, frames[i].id, &poff2, &play) == 0) {
                    uint8_t pc5 = pymergetic_rxf_intrinsic_core_caps_get(&play.header, 5u);
                    if ((pc5 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_FACE) != 0u) {
                        size_t pplace = 0u;
                        if (pymergetic_rxf_intrinsic_core_word_place(
                                &play, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_FACE,
                                &pplace
                            )
                            == 0) {
                            uint64_t tface = pymergetic_rxf_intrinsic_core_word_read(
                                band + poff2 + pplace, 8u
                            );
                            size_t toff2 = 0u;
                            pymergetic_rxf_intrinsic_core_layout_t tlay;
                            if (obj_at(band, band_len, tface, &toff2, &tlay) == 0) {
                                uint8_t tbuf[64];
                                if (name_of(band, toff2, &tlay, tbuf, sizeof(tbuf)) == 0) {
                                    /* the scalar Faces are lowercase
                                     * (u16); the struct Faces lowercase
                                     * too — the text side CamelCases
                                     * a struct, keeps a scalar */
                                    if ((tlay.name_bytes == 2u || tlay.name_bytes == 3u)
                                        && (tbuf[0] == (uint8_t)'u' || tbuf[0] == (uint8_t)'i'
                                            || tbuf[0] == (uint8_t)'f')
                                        && tbuf[1] >= (uint8_t)'0' && tbuf[1] <= (uint8_t)'9') {
                                        /* a scalar: as-is (u8, u16, u32, u64, i8...) */
                                        sink_bytes(s, tbuf, tlay.name_bytes);
                                    } else if (tlay.name_bytes == 3u
                                               && tbuf[0] == (uint8_t)'b'
                                               && tbuf[1] == (uint8_t)'o'
                                               && tbuf[2] == (uint8_t)'o') {
                                        sink_str(s, "bool");
                                    } else {
                                        /* a struct Face: CamelCase the
                                         * *io_first byte (the naming law) */
                                        sink_byte(
                                            s,
                                            (uint8_t)((tbuf[0] >= (uint8_t)'a'
                                                       && tbuf[0] <= (uint8_t)'z')
                                                          ? (tbuf[0] - 32u)
                                                          : tbuf[0])
                                        );
                                        sink_bytes(s, tbuf + 1u, tlay.name_bytes - 1u);
                                    }
                                    sink_byte(s, (uint8_t)' ');
                                }
                                goto name_out;
                            }
                        }
                    }
                }
                sink_str(s, "Packet "); /* the honest fallback */
            name_out:;
            }
            sink_str(s, frames[i].name);
            ++seen_params;
        }
        sink_str(s, ")");
        /* the recursion clause: the word the frame carries (the
         * MVP: `recursion none` prints when the word names the
         * none constant; the other words print their number) */
        if (recursion_word != PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_RECURSION_NONE) {
            if (recursion_word == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_RECURSION_TAIL) {
                sink_str(s, " recursion tail:");
            } else if (recursion_word == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_RECURSION_UNBOUNDED) {
                sink_str(s, " recursion unbounded:");
            } else {
                sink_str(s, " recursion ");
                sink_u64(s, recursion_word);
                sink_str(s, ":");
            }
        } else {
            sink_str(s, " recursion none:");
        }
        /* the def's doc child (the Impl's `doc` child) — when
         * none rode, the statements start on the next line */
        {
            uint64_t dcur = 0u;
            uint64_t dcount = 0u;
            if (caps_word(
                    band, ioff, &ilay, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, &dcur
                )
                == 0
                && caps_word(
                       band, ioff, &ilay, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT,
                       &dcount
                   )
                    == 0) {
                for (uint64_t i = 0u; i < dcount && dcur != 0u; ++i) {
                    size_t doff = 0u;
                    pymergetic_rxf_intrinsic_core_layout_t dlay;
                    if (obj_at(band, band_len, dcur, &doff, &dlay) != 0) {
                        return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
                    }
                    uint8_t dbuf[64];
                    if (dlay.name_bytes == 3u
                        && name_of(band, doff, &dlay, dbuf, sizeof(dbuf)) == 0
                        && dbuf[0] == (uint8_t)'d' && dbuf[1] == (uint8_t)'o'
                        && dbuf[2] == (uint8_t)'c') {
                        sink_str(s, "\n");
                        for (int ni = 0; ni <= nest; ++ni) {
                            sink_str(s, "    ");
                        }
                        sink_str(s, "\"\"\"");
                        if (dlay.payload_bytes != 0u) {
                            sink_bytes(s, band + doff + dlay.payload_off, dlay.payload_bytes);
                        }
                        sink_str(s, "\"\"\"");
                        break;
                    }
                    uint64_t next = 0u;
                    if (caps_word(
                            band, doff, &dlay, 3u,
                            PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &next
                        )
                        != 0) {
                        break;
                    }
                    dcur = next;
                }
            }
        }
        /* round 17 — THE NESTED DEFS: the def's Impl's Face
         * children (the defs declared inside the body — span
         * inside handle) print right after the head, one indent
         * deeper, BEFORE the statements: the canonical order
         * matches the lowering's id order (the nested Faces
         * pre-mint before the body builds), so the re-lower
         * lays the same ids. */
        {
            uint64_t nhead = 0u;
            uint64_t ncount = 0u;
            if (caps_word(
                    band, ioff, &ilay, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, &nhead
                )
                == 0
                && caps_word(
                       band, ioff, &ilay, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT,
                       &ncount
                   )
                    == 0) {
                uint64_t ncur = nhead;
                for (uint64_t ni = 0u; ni < ncount && ncur != 0u; ++ni) {
                    size_t noff = 0u;
                    pymergetic_rxf_intrinsic_core_layout_t nlay;
                    if (obj_at(band, band_len, ncur, &noff, &nlay) != 0) {
                        break;
                    }
                    uint8_t nc4 = pymergetic_rxf_intrinsic_core_caps_get(&nlay.header, 4u);
                    if (nlay.name_bytes != 0u
                        && (nc4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT)
                            != 0u
                        && nlay.name_bytes != 3u) {
                        /* a Face child (not a frame, not the doc):
                         * a nested def — print it inside */
                        uint8_t probe[8];
                        int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
                            band + noff, pymergetic_rxf_intrinsic_core_bytes_name, probe,
                            sizeof(probe)
                        );
                        int is_doc = 0;
                        if (got == 3 && probe[0] == (uint8_t)'d' && probe[1] == (uint8_t)'o'
                            && probe[2] == (uint8_t)'c') {
                            is_doc = 1;
                        }
                        if (!is_doc) {
                            uint64_t r = construct_print_nested(
                                band, band_len, ncur, s, nest + 1, io_first
                            );
                            if (r != 0u) {
                                return r;
                            }
                        }
                    }
                    uint64_t next = 0u;
                    if (caps_word(
                            band, noff, &nlay, 3u,
                            PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &next
                        )
                        != 0) {
                        break;
                    }
                    ncur = next;
                }
            }
        }
        /* the stream: the Impl's payload — the statements open
         * their own lines (the head or the doc ended the last) */
        sink_str(s, "\n");
        {
            const uint64_t *words = (const uint64_t *)(band + ioff + ilay.payload_off);
            size_t words_n = ilay.payload_bytes / 8u;
            uint64_t r = stream_print(band, band_len, words, words_n, frames, nframes, s, nest + 1);
            if (r != 0u) {
                return r;
            }
        }
        return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_NONE;
    }

    return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
}

int pymergetic_rxf_intrinsic_flow_print(
    const uint8_t *band, size_t band_len, uint64_t module_id, uint8_t *out_text, size_t out_len,
    pymergetic_rxf_intrinsic_flow_printed_t *out
) {
    if (band == 0 || out_text == 0 || out == 0) {
        return -1;
    }
    out->refuse = 0u;
    out->text_len = 0u;

    /* the module's bag */
    size_t moff = 0u;
    pymergetic_rxf_intrinsic_core_layout_t mlay;
    if (obj_at(band, band_len, module_id, &moff, &mlay) != 0) {
        return -1;
    }
    uint64_t head = 0u;
    uint64_t count = 0u;
    if (caps_word(band, moff, &mlay, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, &head) != 0
        || caps_word(
               band, moff, &mlay, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, &count
           )
            != 0) {
        out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
        return 0;
    }

    sink_t sink = {out_text, out_len, 0u, 0};
    int first = 1;
    uint64_t cur = head;
    for (uint64_t i = 0u; i < count && cur != 0u; ++i) {
        uint64_t r = construct_print(band, band_len, cur, &sink, &first);
        if (r != 0u) {
            out->refuse = r;
            out->text_len = 0u;
            return 0;
        }
        size_t coff = 0u;
        pymergetic_rxf_intrinsic_core_layout_t clay;
        if (obj_at(band, band_len, cur, &coff, &clay) != 0) {
            out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
            out->text_len = 0u;
            return 0;
        }
        if (caps_word(band, coff, &clay, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &cur)
            != 0) {
            out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
            out->text_len = 0u;
            return 0;
        }
    }
    if (sink.overflow) {
        out->refuse = PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_ROOM;
        out->text_len = 0u;
        return 0;
    }
    out->text_len = sink.at;
    return 0;
}
