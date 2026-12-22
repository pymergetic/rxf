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
/* the frame resolution of a def (the stream de-lowering's symbols)     */
/* ------------------------------------------------------------------ */

/* one frame symbol: name -> object id */
typedef struct {
    char name[64];
    uint64_t id;
} frame_sym_t;

#define PRINT_MAX_FRAMES 64u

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

/* print one def's stream back to statements — the exact mirror
 * of lower's emission (every shape lower lays, print names; the
 * round-trip law lower(print(O)) == O holds because the shapes
 * re-lower to the same objects). The shapes (lower.c's emission):
 *
 *   DECL:    get(base, fld) -> LOCAL          6 words
 *   ASSIGN:  get(base, fld) -> TEMP,          6 words
 *            set(base, fld, TEMP) -> status   7 words
 *   ASSIGN:  set(base, fld, LOCAL) -> status  7 words
 *   IF:      get(base, fld) -> L,             6 words
 *            get(base, fld2) -> R | copy(CONST) -> R,  6/5 words
 *            op(L, R) -> status -> COND       7 words
 *            branch(COND, then, else)          4 words
 *   REFUSE:  copy(WORD) -> status, return     5+1 words
 *   RETURN:  get(base, fld) -> status, return 6+1 words
 *   RETURN:  (nothing), return                1 word
 */
static uint64_t stream_print(
    const uint8_t *band, size_t band_len, const uint64_t *words, size_t words_n,
    frame_sym_t *frames, unsigned nframes, sink_t *s
) {
    size_t pc = 0u;
    int first = 1;
    int in_block = 0;

    while (pc < words_n) {
        uint64_t kind = words[pc];
        if (kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_RETURN) {
            /* the tail return: when the step before was a
             * field.get into the STATUS frame, print `return
             * BASE.FIELD` (lower re-lays the get + the return).
             * The get's words: [kind, target, argc, a0, a1,
             * result] — 6 words before the return */
            if (pc >= 6u && words[pc - 6u] == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL
                && words[pc - 5u] == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_GET
                && words[pc - 4u] == 2u) {
                uint64_t res_id = words[pc - 1u];
                const char *status_name = 0;
                if (frame_name_of(frames, nframes, res_id, &status_name) == 0
                    && strcmp(status_name, "status") == 0) {
                    char fld[64];
                    const char *base_name = 0;
                    if (field_name(band, band_len, words[pc - 2u], fld, sizeof(fld)) == 0
                        && frame_name_of(frames, nframes, words[pc - 3u], &base_name) == 0) {
                        if (!first) {
                            sink_byte(s, (uint8_t)'\n');
                        }
                        first = 0;
                        sink_str(s, in_block ? "        " : "    ");
                        sink_str(s, "return ");
                        sink_str(s, base_name);
                        sink_byte(s, (uint8_t)'.');
                        sink_str(s, fld);
                    }
                }
            }
            pc += 1u;
            /* a return closes the block (the subset: the refuse
             * and the return end their paths) */
            in_block = 0;
            continue;
        }
        if (kind != PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL) {
            if (kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_BRANCH) {
                /* the branch: its pieces printed below via the
                 * walk-back; skip the 4 words */
                pc += 4u;
                continue;
            }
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

        if (target == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_GET && argc == 2u) {
            /* a field read. The shape: the result names either a
             * LOCAL (DECL) or a TEMP (the ASSIGN's first half) */
            const char *res_name = 0;
            int named = frame_name_of(frames, nframes, result, &res_name);
            if (named == 0 && strcmp(res_name, "status") != 0 && strcmp(res_name, "recursion") != 0) {
                /* DECL: u32 tmp = self.src — the scalar through the
                 * field's ref */
                size_t foff = 0u;
                pymergetic_rxf_intrinsic_core_layout_t flay;
                if (obj_at(band, band_len, args[1], &foff, &flay) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
                }
                char scalar[8];
                if (scalar_of_field(band, band_len, foff, &flay, scalar, sizeof(scalar)) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
                }
                char fld[64];
                const char *base_name = 0;
                if (field_name(band, band_len, args[1], fld, sizeof(fld)) != 0
                    || frame_name_of(frames, nframes, args[0], &base_name) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
                }
                if (!first) {
                    sink_byte(s, (uint8_t)'\n');
                }
                first = 0;
                sink_str(s, in_block ? "        " : "    ");
                sink_str(s, scalar);
                sink_byte(s, (uint8_t)' ');
                sink_str(s, res_name);
                sink_str(s, " = ");
                sink_str(s, base_name);
                sink_byte(s, (uint8_t)'.');
                sink_str(s, fld);
                pc += 6u;
                continue;
            }
            /* a TEMP (unnamed result): the ASSIGN's first half —
             * the next step is the field.set whose VALUE (a2,
             * words[pc+6+3+2]) is this temp */
            if (pc + 6u + 7u > words_n
                || words[pc + 6u] != PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL
                || words[pc + 7u] != PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_SET
                || words[pc + 8u] != 3u
                || words[pc + 6u + 3u + 2u] != result) {
                /* not the set's value: could be the IF's left/right
                 * temps — the branch walk handles them; skip */
                pc += 6u;
                continue;
            }
            {
                const uint64_t *set_args = &words[pc + 9u];
                char fld[64];
                char fld_rhs[64];
                const char *base_name = 0;
                const char *rhs_base = 0;
                if (field_name(band, band_len, set_args[1], fld, sizeof(fld)) != 0
                    || field_name(band, band_len, args[1], fld_rhs, sizeof(fld_rhs)) != 0
                    || frame_name_of(frames, nframes, set_args[0], &base_name) != 0
                    || frame_name_of(frames, nframes, args[0], &rhs_base) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
                }
                if (!first) {
                    sink_byte(s, (uint8_t)'\n');
                }
                first = 0;
                sink_str(s, in_block ? "        " : "    ");
                sink_str(s, base_name);
                sink_byte(s, (uint8_t)'.');
                sink_str(s, fld);
                sink_str(s, " = ");
                sink_str(s, rhs_base);
                sink_byte(s, (uint8_t)'.');
                sink_str(s, fld_rhs);
                pc += 6u + 7u;
                continue;
            }
        }
        if (target == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_SET && argc == 3u) {
            /* the bare-local set: self.dst = tmp */
            char fld[64];
            const char *base_name = 0;
            const char *val_name = 0;
            if (field_name(band, band_len, args[1], fld, sizeof(fld)) != 0
                || frame_name_of(frames, nframes, args[0], &base_name) != 0
                || frame_name_of(frames, nframes, args[2], &val_name) != 0) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
            }
            if (!first) {
                sink_byte(s, (uint8_t)'\n');
            }
            first = 0;
            sink_str(s, in_block ? "        " : "    ");
            sink_str(s, base_name);
            sink_byte(s, (uint8_t)'.');
            sink_str(s, fld);
            sink_str(s, " = ");
            sink_str(s, val_name);
            pc += 7u;
            continue;
        }
        if (target == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_VALUE_COPY && argc == 1u) {
            /* the refuse word (the status copy) or an IF's right
             * const — the next step decides */
            size_t next_pc = pc + 5u;
            if (next_pc < words_n
                && words[next_pc] == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_RETURN) {
                /* refuse WORD */
                size_t woff = 0u;
                pymergetic_rxf_intrinsic_core_layout_t wlay;
                if (obj_at(band, band_len, args[0], &woff, &wlay) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
                }
                uint8_t nbuf2[64];
                if (name_of(band, woff, &wlay, nbuf2, sizeof(nbuf2)) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
                }
                if (!first) {
                    sink_byte(s, (uint8_t)'\n');
                }
                first = 0;
                sink_str(s, in_block ? "        " : "    ");
                sink_str(s, "refuse ");
                sink_bytes(s, nbuf2, wlay.name_bytes);
                pc = next_pc + 1u;
                in_block = 0;
                continue;
            }
            /* the IF's right const: the branch pieces follow — the
             * branch walk below prints the head; skip the copy */
            pc += 5u;
            continue;
        }
        /* the word operators of the IF (word.gt ...): their result
         * is the condition temp; the branch follows. The branch's
         * head prints from the temps' sources — lower's shape:
         * get(base,fld)->L, [get(base2,fld2)->R | copy(CONST)->R],
         * op(L,R,status)->COND, branch(COND,then,else). Walk back
         * from the branch. */
        if (argc == 3u
            && (target == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_GT
                || target == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_LT
                || target == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_GE
                || target == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_LE
                || target == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_EQ
                || target == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_NE)) {
            /* the branch follows at pc+7 */
            if (pc + 7u + 4u > words_n
                || words[pc + 7u] != PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_BRANCH) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
            }
            uint64_t cond_id = words[pc + 7u + 1u];
            if (cond_id != result) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
            }
            /* the condition's sources sit before the op (lower's
             * shape): [get(base,fld)->L: 6w][right: copy(const)->R
             * 5w | get(base2,fld2)->R 6w] then the op. The right
             * hugs the op; the left sits before the right. */
            int right_is_copy = (pc >= 5u && words[pc - 5u] == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL
                                 && words[pc - 4u]
                                        == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_VALUE_COPY
                                 && words[pc - 3u] == 1u);
            int right_is_get = (pc >= 6u && words[pc - 6u] == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL
                                && words[pc - 5u]
                                       == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_GET
                                && words[pc - 4u] == 2u);
            if (!right_is_copy && !right_is_get) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
            }
            /* the left get: 6 words before the right */
            size_t lg = right_is_copy ? (pc - 5u - 6u) : (pc - 6u - 6u);
            if (lg >= words_n || words[lg] != PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL
                || words[lg + 1u] != PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_GET
                || words[lg + 2u] != 2u) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
            }
            uint64_t left_id = words[lg + 5u];
            if (left_id != words[pc + 3u]) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
            }
            char fld[64];
            const char *base_name = 0;
            if (field_name(band, band_len, words[lg + 4u], fld, sizeof(fld)) != 0
                || frame_name_of(frames, nframes, words[lg + 3u], &base_name) != 0) {
                return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
            }
            const char *op_text = (target == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_GT)
                                      ? ">"
                                      : (target == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_LT)
                                            ? "<"
                                            : (target == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_GE)
                                                  ? ">="
                                                  : (target == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_LE)
                                                        ? "<="
                                                        : (target == PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_EQ)
                                                              ? "=="
                                                              : "!=";
            if (!first) {
                sink_byte(s, (uint8_t)'\n');
            }
            first = 0;
            sink_str(s, in_block ? "        " : "    ");
            sink_str(s, "if ");
            sink_str(s, base_name);
            sink_byte(s, (uint8_t)'.');
            sink_str(s, fld);
            sink_str(s, " ");
            sink_str(s, op_text);
            sink_str(s, " ");
            /* the right: the copy's const name or the get's field.
             * The copy's words: [pc-5]=kind, [pc-4]=target,
             * [pc-3]=argc, [pc-2]=a0 (the const id), [pc-1]=result */
            if (right_is_copy) {
                size_t coff2 = 0u;
                pymergetic_rxf_intrinsic_core_layout_t clay;
                if (obj_at(band, band_len, words[pc - 2u], &coff2, &clay) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
                }
                uint8_t cbuf[64];
                if (name_of(band, coff2, &clay, cbuf, sizeof(cbuf)) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
                }
                sink_bytes(s, cbuf, clay.name_bytes);
            } else {
                char fld2[64];
                const char *base2 = 0;
                if (field_name(band, band_len, words[pc - 2u], fld2, sizeof(fld2)) != 0
                    || frame_name_of(frames, nframes, words[pc - 3u], &base2) != 0) {
                    return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
                }
                sink_str(s, base2);
                sink_byte(s, (uint8_t)'.');
                sink_str(s, fld2);
            }
            sink_byte(s, (uint8_t)':');
            /* the block: from then_idx — the statements print at
             * the deeper indent until the branch's else path (the
             * implicit return) */
            uint64_t then_idx = words[pc + 7u + 2u];
            in_block = 1;
            /* continue at the block's statements: skip the op (7)
             * and the branch (4) */
            pc = pc + 7u + 4u;
            (void)then_idx;
            continue;
        }
        return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM;
    }
    return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_NONE;
}

/* ------------------------------------------------------------------ */
/* the module walker — the public door                                 */
/* ------------------------------------------------------------------ */

/* one construct's print: the object at cur answers its kind by
 * its shape (the words it carries — the same reader law the
 * whole floor follows) */
static uint64_t construct_print(
    const uint8_t *band, size_t band_len, uint64_t cur, sink_t *s, int *first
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
        if (!*first) {
            sink_str(s, "\n");
        }
        *first = 0;
        sink_str(s, "\"\"\"");
        if (lay.payload_bytes != 0u) {
            sink_bytes(s, band + off + lay.payload_off, lay.payload_bytes);
        }
        sink_str(s, "\"\"\"");
        return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_NONE;
    }

    /* the note object: unnamed, the payload the text */
    if (lay.name_bytes == 0u && lay.payload_bytes != 0u) {
        /* the stream-carrying Impls also have payloads — the note
         * is a module child; the caller's context decides. The
         * module walk hands only module children here: an
         * unnamed payload child is a note */
        if (!*first) {
            sink_str(s, "\n");
        }
        *first = 0;
        sink_str(s, "## ");
        sink_bytes(s, band + off + lay.payload_off, lay.payload_bytes);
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
            if (!*first) {
                sink_str(s, "\n");
            }
            *first = 0;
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
        if (!*first) {
            sink_str(s, "\n");
        }
        *first = 0;
        sink_str(s, scalar);
        sink_byte(s, (uint8_t)' ');
        sink_bytes(s, nbuf, lay.name_bytes);
        sink_str(s, " = ");
        sink_u64(s, word);
        return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_NONE;
    }

    /* a refusal word object (language.md: the naming law — a
     * named value object under the module, auto-laid by the
     * first refuse that names it): the canonical text does not
     * spell it — the refuse re-lays it on the round trip. A
     * named, payload-carrying child with NO type.face: skip. */
    if (lay.name_bytes != 0u && type_face == 0u && lay.payload_bytes != 0u) {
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

        /* the struct: layout.field.count > 0 on the Impl */
        uint8_t ic5 = pymergetic_rxf_intrinsic_core_caps_get(&ilay.header, 5u);
        if ((ic5 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT) != 0u) {
            /* the struct: `struct Name:` (CamelCase — the name's
             * first letter up) + the fields */
            if (!*first) {
                sink_str(s, "\n");
            }
            *first = 0;
            sink_str(s, "struct ");
            {
                /* CamelCase: the first byte up (the band path is
                 * lowercase — the naming law's text side) */
                sink_byte(s, (uint8_t)((nbuf[0] >= (uint8_t)'a' && nbuf[0] <= (uint8_t)'z')
                                          ? (nbuf[0] - 32u)
                                          : nbuf[0]));
                sink_bytes(s, nbuf + 1u, lay.name_bytes - 1u);
            }
            sink_str(s, ":");
            /* the doc child when the Impl's first child is `doc` */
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
                                sink_str(s, "\n    \"\"\"");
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
             * layout.offset (the field objects) */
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
                        char scalar[8];
                        if (scalar_of_field(band, band_len, foff, &flay, scalar, sizeof(scalar))
                            != 0) {
                            return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
                        }
                        uint8_t fbuf[64];
                        if (name_of(band, foff, &flay, fbuf, sizeof(fbuf)) != 0) {
                            return PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE;
                        }
                        sink_str(s, "\n    ");
                        sink_str(s, scalar);
                        sink_byte(s, (uint8_t)' ');
                        sink_bytes(s, fbuf, flay.name_bytes);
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
        if (!*first) {
            sink_str(s, "\n");
        }
        *first = 0;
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
        /* the reserved pair rides first: [recursion, status] then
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
         * then the first param_count NAMED frames are the params */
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
            sink_str(s, "Packet ");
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
                        sink_str(s, "\n    \"\"\"");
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
        /* the stream: the Impl's payload — the statements open
         * their own lines (the head or the doc ended the last) */
        sink_str(s, "\n");
        {
            const uint64_t *words = (const uint64_t *)(band + ioff + ilay.payload_off);
            size_t words_n = ilay.payload_bytes / 8u;
            uint64_t r = stream_print(band, band_len, words, words_n, frames, nframes, s);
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
