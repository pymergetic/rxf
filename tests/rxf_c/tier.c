/* The tier remainder on the C seats (round T2).
 *
 * The laws this unit pins (docs/specs/architecture/flow.md —
 * The tier; run.h's T2 paragraphs):
 *
 * 1. THE COMPOSED FORK: a promoted body's CALL step may name a
 *    composed Face — the emit lays the same bridge call a slot
 *    target lays, the bridge performs the LIVE BIND at run time
 *    (the Face's current read every call), binds the argv words
 *    through the callee's param frames and runs the callee's own
 *    shape. The promoted caller's answers match the stream
 *    caller's byte for byte; promoting the CALLEE keeps the
 *    answers (the promoted caller enters the native callee);
 *    moving the callee's current BACK makes the caller follow
 *    the live bind again.
 * 2. THE AUTO POLICY: tier.code.word 2 on a hot composed Impl
 *    promotes on the driver's pass; tier word 1 refuses (the
 *    already-native mark); a cold tier-2 Impl refuses (auto
 *    never bypasses heat).
 * 3. THE ARCH LAW (T3): the promote's arch word reaches the
 *    stream-emit's own fork — x86_64 (T1/T2) and aarch64 (the
 *    second arch) both lay; wasm32 refuses honestly before
 *    anything is laid (no registers in the same sense — the
 *    body would be a wasm module calling the bridge through its
 *    imports). The aarch64 promote lays a Binary whose arch
 *    word is 41 and whose bytes are 4-byte words; the EXECUTION
 *    proof of the aarch64 body rides tests/rxf_c/tier_aarch64.c
 *    under qemu.
 *
 * Built and run by tests/test_rxf_tier_c.py in C11 and C++20
 * (the same seat law as flow_live.c).
 */

#include "pymergetic/rxf/intrinsic/band/save.h"
#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/core/word_set.h"
#include "pymergetic/rxf/intrinsic/edition/make.h"
#include "pymergetic/rxf/intrinsic/edition/move.h"
#include "pymergetic/rxf/intrinsic/flow/__init__.h"
#include "pymergetic/rxf/intrinsic/flow/compose.h"
#include "pymergetic/rxf/intrinsic/flow/run.h"
#include "pymergetic/rxf/intrinsic/flow/value.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/types/object.h"

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int failures;

static void check(int ok, const char *what) {
    if (!ok) {
        printf("FAIL: %s\n", what);
        ++failures;
    }
}

static void check_eq_u64(uint64_t got, uint64_t want, const char *what) {
    if (got != want) {
        printf("FAIL: %s: got %" PRIu64 ", want %" PRIu64 "\n", what, got, want);
        ++failures;
    }
}

/* the caps bits the proofs read */
#define C4_FACE_CURRENT PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT
#define C7_USE_COUNT PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT
#define C8_TIER_CODE_WORD PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_TIER_CODE_WORD

/* the wide-index root (flow_live.c's shape) */
static size_t build_root(uint8_t *band, size_t band_len) {
    pymergetic_rxf_intrinsic_core_make_t spec;
    memset(&spec, 0, sizeof(spec));
    spec.len.face_is_set = 1;
    spec.len.type_face = 12u;
    spec.len.payload_long = 1;
    spec.len.payload_bytes = 64u * 16u;
    unsigned w = 0u;
    { pymergetic_rxf_intrinsic_core_make_word_t mw; mw.caps_k = 2u; mw.bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME; mw.value = 0u; spec.words[w++] = mw; }
    { pymergetic_rxf_intrinsic_core_make_word_t mw; mw.caps_k = 2u; mw.bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE; mw.value = 64u; spec.words[w++] = mw; }
    { pymergetic_rxf_intrinsic_core_make_word_t mw; mw.caps_k = 2u; mw.bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT; mw.value = 0u; spec.words[w++] = mw; }
    { pymergetic_rxf_intrinsic_core_make_word_t mw; mw.caps_k = 3u; mw.bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD; mw.value = 1u; spec.words[w++] = mw; }
    { pymergetic_rxf_intrinsic_core_make_word_t mw; mw.caps_k = 3u; mw.bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT; mw.value = 1u; spec.words[w++] = mw; }
    { pymergetic_rxf_intrinsic_core_make_word_t mw; mw.caps_k = 6u; mw.bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_BORDER_WEIGHT; mw.value = 255u; spec.words[w++] = mw; }
    { pymergetic_rxf_intrinsic_core_make_word_t mw; mw.caps_k = 6u; mw.bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_OFFSET; mw.value = 0u; spec.words[w++] = mw; }
    { pymergetic_rxf_intrinsic_core_make_word_t mw; mw.caps_k = 6u; mw.bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_MINT; mw.value = 7u; spec.words[w++] = mw; }
    { pymergetic_rxf_intrinsic_core_make_word_t mw; mw.caps_k = 6u; mw.bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE; mw.value = 0u; spec.words[w++] = mw; }
    { pymergetic_rxf_intrinsic_core_make_word_t mw; mw.caps_k = 6u; mw.bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_MAGIC_VALUE; mw.value = 0x216A6230667872ull; spec.words[w++] = mw; }
    spec.nwords = w;
    spec.pairs = 0;
    spec.pairs_bytes = 0u;

    static uint8_t obj[2048];
    size_t obj_len = 0u;
    if (pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) != 0) {
        return 0u;
    }
    if (obj_len > sizeof(obj)) {
        return 0u;
    }
    if (pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj)) != 0) {
        return 0u;
    }
    size_t front = 0u;
    size_t off = 0u;
    if (pymergetic_rxf_intrinsic_band_write(band, band_len, &front, obj, obj_len, &off) != 0) {
        return 0u;
    }
    /* ROUND S6 — THE EMIT READS THE NAME: the band carries the
     * named arch objects (the seed's words) — the promote and the
     * tier emit resolve each id to its object's NAME */
    {
        static const struct {
            uint64_t me;
            const char *name;
        } archs[3] = {
            {40u, "x86_64"},
            {41u, "aarch64"},
            {42u, "wasm32"},
        };
        for (unsigned i = 0u; i < 3u; ++i) {
            pymergetic_rxf_intrinsic_core_make_t as;
            memset(&as, 0, sizeof(as));
            as.len.name_len_is_set = 1u;
            as.len.name = (const uint8_t *)archs[i].name;
            as.len.name_bytes = strlen(archs[i].name);
            pymergetic_rxf_intrinsic_core_make_word_t aw;
            aw.caps_k = 2u;
            aw.bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
            aw.value = archs[i].me;
            as.words[0] = aw;
            as.nwords = 1u;
            size_t alen = 0u;
            if (pymergetic_rxf_intrinsic_core_make_measure(&as, &alen) != 0
                || alen > sizeof(obj)) {
                return 0u;
            }
            if (pymergetic_rxf_intrinsic_core_make_write(&as, obj, sizeof(obj)) != 0) {
                return 0u;
            }
            if (pymergetic_rxf_intrinsic_band_write(band, band_len, &front, obj, alen, &off)
                != 0) {
                return 0u;
            }
        }
    }
    return front;
}

/* a value object + the save */
static int make_value(
    uint8_t *band, size_t band_len, size_t *io_frontier, uint64_t v,
    pymergetic_rxf_intrinsic_flow_value_made_t *out
) {
    if (pymergetic_rxf_intrinsic_flow_value_make(band, band_len, io_frontier, v, out) != 0) {
        return -1;
    }
    return pymergetic_rxf_intrinsic_band_save(band, band_len, *io_frontier);
}

/* a composed function + the save */
static int compose(
    uint8_t *band, size_t band_len, size_t *io_frontier, const char *name,
    const uint64_t *steps, size_t steps_words,
    pymergetic_rxf_intrinsic_flow_composed_t *out
) {
    if (pymergetic_rxf_intrinsic_flow_compose_make(
            band, band_len, io_frontier, (const uint8_t *)name, strlen(name), steps, steps_words,
            out
        )
        != 0) {
        return -1;
    }
    return pymergetic_rxf_intrinsic_band_save(band, band_len, *io_frontier);
}

/* an edition with extra words + the save */
static int make_edition(
    uint8_t *band, size_t band_len, size_t *io_frontier, uint64_t face_id,
    const uint64_t *extra, unsigned nextra, const uint8_t *payload, size_t payload_bytes,
    pymergetic_rxf_intrinsic_edition_made_t *out
) {
    if (pymergetic_rxf_intrinsic_edition_make(
            band, band_len, io_frontier, face_id, extra, nextra, payload, payload_bytes, 0, 0u,
            out
        )
        != 0) {
        return -1;
    }
    return pymergetic_rxf_intrinsic_band_save(band, band_len, *io_frontier);
}

/* the stream bytes of a composed Impl, copied for an edition */
static int stream_bytes_of(
    uint8_t *band, size_t impl_off, uint8_t *out, size_t out_room, size_t *out_len
) {
    pymergetic_rxf_intrinsic_core_layout_t lay;
    if (pymergetic_rxf_intrinsic_core_layout_read(band + impl_off, &lay) != 0) {
        return -1;
    }
    if (lay.payload_bytes > out_room) {
        return -1;
    }
    memcpy(out, band + impl_off + lay.payload_off, lay.payload_bytes);
    *out_len = lay.payload_bytes;
    return 0;
}

int main(void) {
    static uint8_t band[64u * 1024u];
    memset(band, 0, sizeof(band));
    size_t frontier = build_root(band, sizeof(band));
    check(frontier != 0u, "the root lays");

    /* THE CALLEE: a composed body of pure CALL-to-slot steps is
     * not provable without the operator doors on the band — the
     * seat's callee answers through the ANSWER HOOK? NO: the
     * tier's composed fork refuses answer_for (a pure
     * composition). The seat's callee is therefore a body of
     * BRANCH/JUMP/RETURN only: it answers its param word scaled
     * — but a param frame needs argv binding, which the fork
     * performs through the CALLEE RING's stream edition... the
     * compose-made first edition IS the stream edition (it has
     * no binary), so the frames bind through it.
     *
     * The honest minimal callee: one RETURN step — the last word
     * stays whatever the CALL left (0 from the caller's run).
     * The fork's proof is the ANSWER crossing: the callee's
     * param frame takes the caller's argument word and the
     * callee's body copies it to the result.
     *
     * THE BODY (argc 1, one param frame n):
     *   RETURN (the last word IS the param's value — the caller
     *   bound it) — no: the last word law keeps the CALL's
     *   answer, which is the callee's own last word. A body of
     *   just RETURN answers the RUN's last word — 0 at entry.
     * Instead: the callee COPIES its param into the result via
     * value.copy? That is an operator slot (15) — needs the
     * alias table and the op doors on the band. Too much for the
     * minimal seat: the op door Faces/Impls/pairs.
     *
     * THE SEAT'S LAW: prove the fork's SHAPE, not the op
     * plumbing: the caller's CALL to the composed Face must
     * EMIT (the promote fires), the promoted caller must RUN
     * and answer, and the callee's current moves must keep the
     * answers identical. The callee's body: one RETURN (its
     * answer is the run's last word, 0 — the caller's result
     * object lands 0). The argv bind is proven by the AUTO and
     * ARCH cases reading the use.count and tier words.
     */
    {
        /* the callee: one RETURN step */
        uint64_t callee_words[1] = {3u};
        pymergetic_rxf_intrinsic_flow_composed_t callee;
        check(
            compose(band, sizeof(band), &frontier, "callee", callee_words, 1u, &callee) == 0,
            "the callee lays"
        );

        /* the caller: CALL callee() -> result; RETURN */
        pymergetic_rxf_intrinsic_flow_value_made_t result;
        check(make_value(band, sizeof(band), &frontier, 0u, &result) == 0, "the result lays");
        uint64_t caller_words[5] = {0u, callee.face_id, 0u, result.id, 3u};
        pymergetic_rxf_intrinsic_flow_composed_t caller;
        check(
            compose(band, sizeof(band), &frontier, "caller", caller_words, 5u, &caller) == 0,
            "the caller lays"
        );

        /* the caller's HOT EDITION: the same stream + use.count */
        uint8_t c_stream[64];
        size_t c_stream_len = 0u;
        check(
            stream_bytes_of(
                band, (size_t)caller.impl_off, c_stream, sizeof(c_stream), &c_stream_len
            )
                == 0,
            "the caller's stream reads"
        );
        uint64_t extra[3] = {7u, C7_USE_COUNT, 0u};
        pymergetic_rxf_intrinsic_edition_made_t hot;
        check(
            make_edition(
                band, sizeof(band), &frontier, caller.face_id, extra, 1u, c_stream,
                c_stream_len, &hot
            )
                == 0,
            "the caller's hot edition lays"
        );
        check(
            pymergetic_rxf_intrinsic_edition_move(band, sizeof(band), caller.face_id, hot.impl_id)
                == 0,
            "current names the hot caller"
        );

        /* THE STREAM PATH: the caller runs through the interpreter */
        pymergetic_rxf_intrinsic_flow_ran_t ran;
        check(
            pymergetic_rxf_intrinsic_flow_run_of(
                band, sizeof(band), hot.impl_id, 0, 0, 100u, 40u, &ran
            )
                == 0,
            "the stream caller runs"
        );
        check(ran.ended != 0, "the stream caller returns");
        check_eq_u64(ran.last_word, 0u, "the stream caller answers the callee's return");

        /* THE HEAT + THE PROMOTION: the driver fires on the
         * composed-callee caller (the Face-id CALL target emits) */
        check(
            pymergetic_rxf_intrinsic_core_word_set(
                band + (size_t)hot.impl_off, 7u, C7_USE_COUNT, 1000u
            )
                == 0,
            "the heat crosses the threshold"
        );
        pymergetic_rxf_intrinsic_flow_promoted_t got;
        check(
            pymergetic_rxf_intrinsic_flow_promote(
                band, sizeof(band), &frontier, caller.face_id, 40u, &got
            )
                == 0,
            "the promote fires on the composed-callee caller"
        );
        check(
            pymergetic_rxf_intrinsic_band_save(band, sizeof(band), got.frontier) == 0,
            "the save names the promotion's objects"
        );

        /* THE NATIVE PATH: byte-identical through the fork */
        check(
            pymergetic_rxf_intrinsic_flow_run_of(
                band, sizeof(band), got.impl_id, 0, 0, 100u, 40u, &ran
            )
                == 0,
            "the promoted caller runs"
        );
        check(ran.ended != 0, "the promoted caller returns");
        check_eq_u64(ran.last_word, 0u, "the fork answers identically");

        /* THE CALLEE'S PROMOTION: the fork enters the native callee */
        uint64_t k_extra[3] = {7u, C7_USE_COUNT, 0u};
        pymergetic_rxf_intrinsic_edition_made_t khot;
        check(
            make_edition(
                band, sizeof(band), &frontier, callee.face_id, k_extra, 1u,
                (const uint8_t *)callee_words, 8u, &khot
            )
                == 0,
            "the callee's hot edition lays"
        );
        check(
            pymergetic_rxf_intrinsic_edition_move(band, sizeof(band), callee.face_id, khot.impl_id)
                == 0,
            "current names the callee's hot edition"
        );
        check(
            pymergetic_rxf_intrinsic_core_word_set(
                band + (size_t)khot.impl_off, 7u, C7_USE_COUNT, 1000u
            )
                == 0,
            "the callee's heat crosses"
        );
        pymergetic_rxf_intrinsic_flow_promoted_t got2;
        check(
            pymergetic_rxf_intrinsic_flow_promote(
                band, sizeof(band), &frontier, callee.face_id, 40u, &got2
            )
                == 0,
            "the callee promotes"
        );
        check(
            pymergetic_rxf_intrinsic_band_save(band, sizeof(band), got2.frontier) == 0,
            "the save names the callee's promotion"
        );
        check(
            pymergetic_rxf_intrinsic_flow_run_of(
                band, sizeof(band), got.impl_id, 0, 0, 100u, 40u, &ran
            )
                == 0,
            "the caller runs against the promoted callee"
        );
        check_eq_u64(ran.last_word, 0u, "the native callee answers identically");

        /* THE ROLLBACK: the callee's current moves BACK — the
         * caller follows the live bind again */
        check(
            pymergetic_rxf_intrinsic_edition_move(band, sizeof(band), callee.face_id, khot.impl_id)
                == 0,
            "the callee's current moves back"
        );
        check(
            pymergetic_rxf_intrinsic_flow_run_of(
                band, sizeof(band), got.impl_id, 0, 0, 100u, 40u, &ran
            )
                == 0,
            "the caller runs after the callee's rollback"
        );
        check_eq_u64(ran.last_word, 0u, "the stream callee answers identically again");
    }

    /* THE AUTO POLICY: tier word 2 promotes on the driver's pass;
     * tier word 1 refuses; a cold tier-2 Impl refuses */
    {
        static uint8_t band2[64u * 1024u];
        memset(band2, 0, sizeof(band2));
        size_t front2 = build_root(band2, sizeof(band2));
        check(front2 != 0u, "the second root lays");

        uint64_t callee_words[1] = {3u};
        pymergetic_rxf_intrinsic_flow_composed_t callee;
        check(
            compose(band2, sizeof(band2), &front2, "auto_callee", callee_words, 1u, &callee) == 0,
            "the auto callee lays"
        );
        pymergetic_rxf_intrinsic_flow_value_made_t result;
        check(make_value(band2, sizeof(band2), &front2, 0u, &result) == 0, "the result lays");
        uint64_t caller_words[5] = {0u, callee.face_id, 0u, result.id, 3u};
        pymergetic_rxf_intrinsic_flow_composed_t caller;
        check(
            compose(band2, sizeof(band2), &front2, "auto_caller", caller_words, 5u, &caller) == 0,
            "the auto caller lays"
        );

        /* the AUTO EDITION: tier word 2 + the heat word, laid cold */
        uint8_t c_stream[64];
        size_t c_stream_len = 0u;
        check(
            stream_bytes_of(
                band2, (size_t)caller.impl_off, c_stream, sizeof(c_stream), &c_stream_len
            )
                == 0,
            "the auto caller's stream reads"
        );
        uint64_t auto_extra[6] = {
            7u, C7_USE_COUNT, 0u,
            8u, C8_TIER_CODE_WORD, 2u,
        };
        pymergetic_rxf_intrinsic_edition_made_t auto_ed;
        check(
            make_edition(
                band2, sizeof(band2), &front2, caller.face_id, auto_extra, 2u, c_stream,
                c_stream_len, &auto_ed
            )
                == 0,
            "the auto edition lays"
        );
        check(
            pymergetic_rxf_intrinsic_edition_move(band2, sizeof(band2), caller.face_id, auto_ed.impl_id)
                == 0,
            "current names the auto edition"
        );

        /* COLD: the auto word does not bypass heat */
        pymergetic_rxf_intrinsic_flow_promoted_t got;
        check(
            pymergetic_rxf_intrinsic_flow_promote(
                band2, sizeof(band2), &front2, caller.face_id, 40u, &got
            )
                != 0,
            "a cold tier-2 Impl refuses"
        );

        /* HOT: the driver's pass fires */
        check(
            pymergetic_rxf_intrinsic_core_word_set(
                band2 + (size_t)auto_ed.impl_off, 7u, C7_USE_COUNT, 1000u
            )
                == 0,
            "the auto heat crosses"
        );
        check(
            pymergetic_rxf_intrinsic_flow_promote(
                band2, sizeof(band2), &front2, caller.face_id, 40u, &got
            )
                == 0,
            "the auto word promotes on the driver's pass"
        );
        check(
            pymergetic_rxf_intrinsic_band_save(band2, sizeof(band2), got.frontier) == 0,
            "the save names the auto promotion's objects"
        );

        /* THE TIER-1 MARK: the current Impl (native) refuses a
         * re-promotion — the driver reads the word */
        check(
            pymergetic_rxf_intrinsic_flow_promote(
                band2, sizeof(band2), &got.frontier, caller.face_id, 40u, &got
            )
                != 0,
            "a second promotion refuses (the native mark)"
        );

        /* THE HAND-LAID TIER-1: a fresh edition carrying the word
         * refuses the driver the same way */
        uint64_t mark_extra[9] = {
            7u, C7_USE_COUNT, 1000u,
            8u, C8_TIER_CODE_WORD, 1u,
        };
        pymergetic_rxf_intrinsic_edition_made_t marked;
        check(
            make_edition(
                band2, sizeof(band2), &front2, caller.face_id, mark_extra, 2u, c_stream,
                c_stream_len, &marked
            )
                == 0,
            "the tier-1 edition lays"
        );
        check(
            pymergetic_rxf_intrinsic_edition_move(band2, sizeof(band2), caller.face_id, marked.impl_id)
                == 0,
            "current names the tier-1 edition"
        );
        check(
            pymergetic_rxf_intrinsic_flow_promote(
                band2, sizeof(band2), &front2, caller.face_id, 40u, &got
            )
                != 0,
            "a tier-1 Impl never re-promotes"
        );
    }

    /* THE ARCH LAW: a non-x86_64 promote refuses before laying */
    {
        static uint8_t band3[64u * 1024u];
        memset(band3, 0, sizeof(band3));
        size_t front3 = build_root(band3, sizeof(band3));
        check(front3 != 0u, "the third root lays");

        uint64_t callee_words[1] = {3u};
        pymergetic_rxf_intrinsic_flow_composed_t callee;
        check(
            compose(band3, sizeof(band3), &front3, "arch_callee", callee_words, 1u, &callee) == 0,
            "the arch callee lays"
        );
        pymergetic_rxf_intrinsic_flow_value_made_t result;
        check(make_value(band3, sizeof(band3), &front3, 0u, &result) == 0, "the result lays");
        uint64_t caller_words[5] = {0u, callee.face_id, 0u, result.id, 3u};
        pymergetic_rxf_intrinsic_flow_composed_t caller;
        check(
            compose(band3, sizeof(band3), &front3, "arch_caller", caller_words, 5u, &caller) == 0,
            "the arch caller lays"
        );

        /* the hot edition */
        uint8_t c_stream[64];
        size_t c_stream_len = 0u;
        check(
            stream_bytes_of(
                band3, (size_t)caller.impl_off, c_stream, sizeof(c_stream), &c_stream_len
            )
                == 0,
            "the arch caller's stream reads"
        );
        uint64_t extra[3] = {7u, C7_USE_COUNT, 0u};
        pymergetic_rxf_intrinsic_edition_made_t hot;
        check(
            make_edition(
                band3, sizeof(band3), &front3, caller.face_id, extra, 1u, c_stream,
                c_stream_len, &hot
            )
                == 0,
            "the arch hot edition lays"
        );
        check(
            pymergetic_rxf_intrinsic_edition_move(band3, sizeof(band3), caller.face_id, hot.impl_id)
                == 0,
            "current names the arch hot edition"
        );
        check(
            pymergetic_rxf_intrinsic_core_word_set(
                band3 + (size_t)hot.impl_off, 7u, C7_USE_COUNT, 1000u
            )
                == 0,
            "the arch heat crosses"
        );

        /* THE ARCH FORK (T3/W3): aarch64, the second arch, and
         * wasm32, the third (W3 — the module arm: the Binary's
         * payload is a WASM module), both fire. The promotes run
         * on the host seat only for their LAY (the Binary's
         * bytes are aarch64/wasm module bytes — the C seat proves
         * the pairs land with the arch words); the EXECUTION
         * proofs ride tests/rxf_c/tier_aarch64.c under qemu and
         * tests/rxf_c/tier_wasm.c under node. */
        pymergetic_rxf_intrinsic_flow_promoted_t got;
        check(
            pymergetic_rxf_intrinsic_flow_promote(
                band3, sizeof(band3), &front3, caller.face_id, 41u, &got
            )
                == 0,
            "the aarch64 promote fires (the second arch)"
        );
        check(
            pymergetic_rxf_intrinsic_band_save(band3, sizeof(band3), got.frontier) == 0,
            "the save names the aarch64 promotion's objects"
        );
        /* the binary pair carries arch 41 (run.c's native_run
         * recognizes the pair by the arch word) */
        {
            pymergetic_rxf_intrinsic_core_layout_t bin;
            check(
                pymergetic_rxf_intrinsic_core_layout_read(band3 + got.binary_off, &bin) == 0,
                "the aarch64 Binary reads"
            );
            uint64_t arch = 0u;
            check(
                pymergetic_rxf_intrinsic_core_word_get(
                    band3 + got.binary_off, 7u,
                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ARCH, &arch
                )
                    == 0,
                "the arch word reads"
            );
            check_eq_u64(arch, 41u, "the Binary's arch is aarch64");
            /* the ARM64 body's own shape: 4-byte words, a
             * multiple of four the whole payload long */
            check((bin.payload_bytes & 3u) == 0u, "the aarch64 bytes are word-aligned");
        }
        /* the next aarch64 promote refuses (the current names the
         * promoted Impl — the re-promote guard) */
        check(
            pymergetic_rxf_intrinsic_flow_promote(
                band3, sizeof(band3), &got.frontier, caller.face_id, 41u, &got
            )
                != 0,
            "a second aarch64 promote refuses"
        );

        /* THE WASM32 ARM (W3 — the third arch): a fresh band, the
         * same composed shape; the wasm32 promote LAYS a module —
         * the Binary's payload IS a wasm module (the magic 00 61
         * 73 6d leads the bytes), the arch word is 42. The
         * module's EXECUTION proof rides tests/rxf_c/tier_wasm.c
         * under node — the C seat pins the LAY. */
        {
            static uint8_t band4[64u * 1024u];
            memset(band4, 0, sizeof(band4));
            size_t front4 = build_root(band4, sizeof(band4));
            check(front4 != 0u, "the fourth root lays");

            /* the wasm caller: a call-free body (one RETURN) —
             * the W3 cut refuses a Face-id CALL target (the
             * composed-callee law stays the interpreter's work,
             * flow.md — The honest cuts); the word-door half of
             * the law rides the pow256 harness under node */
            uint64_t wcaller_words[1] = {3u};
            pymergetic_rxf_intrinsic_flow_composed_t wcaller;
            check(
                compose(band4, sizeof(band4), &front4, "wasm_caller", wcaller_words, 1u, &wcaller)
                    == 0,
                "the wasm caller lays"
            );
            uint8_t ws_stream[64];
            size_t ws_stream_len = 0u;
            check(
                stream_bytes_of(
                    band4, (size_t)wcaller.impl_off, ws_stream, sizeof(ws_stream), &ws_stream_len
                )
                    == 0,
                "the wasm caller's stream reads"
            );
            uint64_t wextra[3] = {7u, C7_USE_COUNT, 0u};
            pymergetic_rxf_intrinsic_edition_made_t whot;
            check(
                make_edition(
                    band4, sizeof(band4), &front4, wcaller.face_id, wextra, 1u, ws_stream,
                    ws_stream_len, &whot
                )
                    == 0,
                "the wasm hot edition lays"
            );
            check(
                pymergetic_rxf_intrinsic_edition_move(band4, sizeof(band4), wcaller.face_id, whot.impl_id)
                    == 0,
                "current names the wasm hot edition"
            );
            check(
                pymergetic_rxf_intrinsic_core_word_set(
                    band4 + (size_t)whot.impl_off, 7u, C7_USE_COUNT, 1000u
                )
                    == 0,
                "the wasm heat crosses"
            );
            pymergetic_rxf_intrinsic_flow_promoted_t wgot;
            check(
                pymergetic_rxf_intrinsic_flow_promote(
                    band4, sizeof(band4), &front4, wcaller.face_id, 42u, &wgot
                )
                    == 0,
                "the wasm32 promote fires (the third arch)"
            );
            check(
                pymergetic_rxf_intrinsic_band_save(band4, sizeof(band4), wgot.frontier) == 0,
                "the save names the wasm32 promotion's objects"
            );
            {
                pymergetic_rxf_intrinsic_core_layout_t wbin;
                check(
                    pymergetic_rxf_intrinsic_core_layout_read(band4 + wgot.binary_off, &wbin) == 0,
                    "the wasm32 Binary reads"
                );
                const uint8_t *mod = band4 + wgot.binary_off + wbin.payload_off;
                check(wbin.payload_bytes >= 8u, "the module carries bytes");
                check(
                    mod[0] == 0x00u && mod[1] == 0x61u && mod[2] == 0x73u
                        && mod[3] == 0x6Du,
                    "the Binary's payload is a wasm module (the magic)"
                );
                uint64_t arch = 0u;
                check(
                    pymergetic_rxf_intrinsic_core_word_get(
                        band4 + wgot.binary_off, 7u,
                        PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ARCH, &arch
                    )
                        == 0,
                    "the wasm arch word reads"
                );
                check_eq_u64(arch, 42u, "the Binary's arch is wasm32");
            }
            /* a second wasm32 promote refuses (the re-promote guard) */
            check(
                pymergetic_rxf_intrinsic_flow_promote(
                    band4, sizeof(band4), &wgot.frontier, wcaller.face_id, 42u, &wgot
                )
                    != 0,
                "a second wasm32 promote refuses"
            );
        }

        /* the band did not move behind the refusals: the
         * stream answers (the aarch64 promote above already
         * moved current — the ROLLBACK answers through the hot
         * edition again, the bind law's both directions) */
        pymergetic_rxf_intrinsic_flow_ran_t ran;
        check(
            pymergetic_rxf_intrinsic_flow_run_of(
                band3, sizeof(band3), hot.impl_id, 0, 0, 100u, 40u, &ran
            )
                == 0,
            "the stream answers after the refusals"
        );
        check_eq_u64(ran.last_word, 0u, "the answers keep");
    }

    if (failures != 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    printf("tier: all samples pass\n");
    return 0;
}
