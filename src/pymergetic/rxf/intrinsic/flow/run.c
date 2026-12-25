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
 * the runner copies the payload to an executable page and
 * enters at the entry — the firmware seat jumps from the band
 * bytes directly (code.md — Run; the page is the host's answer
 * of the same law, the bytes never change).
 *
 * ROUND P2B — THE EXECUTABLE PAGE CACHE. Before P2B the host
 * half mmap'ed a FRESH page per operator call and munmap'ed it
 * on the way back — roughly two syscalls per op, the measured
 * per-op floor P1 named. The cache: the run context remembers
 * CACHED, PINNED pages keyed by the BINARY ID — the same
 * immutable premise as P1's caches (a Binary's payload never
 * changes while the object stands; the writer lays fresh
 * objects, never edits a standing payload — so a remembered page
 * holds exactly the bytes the Binary names). A re-point binds a
 * DIFFERENT Binary (a different id) — a different page; the
 * repoint proof passes through the cache untouched. THE PIN LAW
 * IS UNTOUCHED: code.use.count +1 before the jump, -1 after,
 * every call — the cache never absorbs the pin (a cached page is
 * not a held pin; between calls the Binary counts zero, the
 * page is only the host's copy of bytes the band still owns).
 * The pages die with the run: the run context is STACK in
 * run_loop's frame (the thread law — parallel runs never share)
 * and EVERY exit of the loop munmaps each cached page — no page
 * outlives the run.
 * ROUND P1 — THE RUN CONTEXT'S CACHES. The runner re-resolves the
 * same facts EVERY step: the ids -> offsets through the index
 * pairs, the objects' header layouts (the caps walk
 * layout_read runs per word read), the pair spans (where an
 * Impl's alias/binary pairs stand — the pairs_at arithmetic).
 * THE PREMISE every cache stands on: WHAT IS IMMUTABLE DURING A
 * RUN IS CACHEABLE, nothing else. Immutable, per the format's own
 * laws: an object's IDENTITY and its HEADER (caps, words, pairs)
 * never change while the object stands — the writer lays fresh
 * objects, never edits a standing header; the alias and binary
 * pairs of an Impl are its own body (editions are live-bound at
 * the FACE level: version.face.current moves, a re-point changes
 * which Impl the runner picks up on its NEXT resolution, never
 * the pairs of an Impl already standing); the runner's own
 * writes (pin/unpin of code.use.count, the argv payload words,
 * the field stores) touch WORD and PAYLOAD bytes, never a caps
 * byte or a pair. NOT CACHEABLE (the line the caches never
 * cross): the live Face -> Impl bind (version.face.current) —
 * flow.md's bind law keeps it LIVE per call, the repoint proof
 * depends on it; and every payload word (the value objects'
 * words change with every store). So the run context remembers:
 *   - id -> offset, N = 16, linear probe (the hot ids: the argv
 *     frames, the param frames, the door Impls, the Binaries)
 *   - offset -> parsed layout, N = 16, linear probe (the header
 *     walk's answer — the layout fact)
 *   - the alias pair SPANS, N = 8 (impl_off -> pairs_at + count)
 *   - the binary pair SPANS, N = 8 (impl_off -> pairs_at + count)
 *   - the EXECUTABLE PAGES, N = 8 (binary id -> the copied page)
 * A plain array each, no hash, INVALIDATED BY NOTHING (the
 * premise), STACK in run_loop's frame (the thread law — parallel
 * runs never share), consulted before the walk. The walks
 * themselves keep their shapes: a miss falls through to the door,
 * the door's answers stay byte-identical.
 *
 * ROUND P2B — THE CONTINUATION POOL. The law (the user's settled
 * decision): a composed-to-composed call must not pay a FRESH
 * continuation per call — a POOL of reusable frames lives in the
 * run context. What stands today is already half of it: the
 * chain parks in the runner's own fixed C array (round 12 — the
 * parkable band objects are a later round), so no fresh mint per
 * call happens on the band either way. The pool names the other
 * half explicitly: the array is the pool, the push at a composed
 * call TAKES a frame from it, the pop at the callee's RETURN
 * RETURNS the frame to it — a frame below the pool's high-water
 * mark is a REUSED frame (repeated composed calls — a fold loop
 * calling the same callee, tail recursion — park on the same
 * pool slots, never a fresh one). The depth cap keeps its exact
 * semantics: depth counts the frames the run holds NOW, the cap
 * refuses at FLOW_MAX_CONTINUATIONS as before, every answer stays
 * byte-identical — the pool is a performance law, never a
 * semantics change.
 */
#include "pymergetic/rxf/intrinsic/flow/run.h"

#include "pymergetic/rxf/intrinsic/flow/__init__.h"

#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/compiler/emit.h"
#include "pymergetic/rxf/intrinsic/compiler/tier.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/bytes_get.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/edition/make.h"
#include "pymergetic/rxf/intrinsic/edition/move.h"
#include "pymergetic/rxf/intrinsic/flow/step.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/intrinsic/index/next.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>
#include <sys/mman.h>

/* one continuation frame of the chain (run.h — the continuation
 * law): the caller's stream, the pc after the call, the result
 * object the callee's answer lands in. The frame also parks the
 * caller's Impl LAYOUT (by value): the alias table the caller's
 * own slot calls resolve through — the pop restores it without
 * a second band walk.
 *
 * ROUND P2B — THE POOL FRAME: the frames are POOL STORAGE, not
 * per-call mints — the pool (below) hands one out at a composed
 * call's push and takes it back at the return's pop. A frame
 * carries no lifetime of its own; the pool's depth and
 * high-water mark are the only bookkeeping (the take/return law
 * the pool comment in the header spells). */
typedef struct {
    const uint64_t *steps;                       /* the caller's stream */
    size_t steps_words;                          /* its length in words */
    size_t pc;                                   /* where the caller resumes */
    uint64_t result_id;                          /* where the answer lands */
    pymergetic_rxf_intrinsic_core_layout_t impl; /* the caller's Impl */
    size_t impl_off;                             /* the caller's Impl's band offset */
} pymergetic_rxf_intrinsic_flow_frame_t;

/* THE CONTINUATION POOL (P2B — the header comment spells the
 * law): the run's own reusable frames. take: the push at a
 * composed call takes frames[depth]; give: the pop returns it.
 * hwm names the pool's HIGH-WATER MARK — a push at depth below
 * hwm lands on a frame a previous call already used (REUSE, the
 * pool's whole point: repeated composed calls pay no fresh
 * frame); hwm only ever grows within a run. The depth cap keeps
 * its exact semantics: a take past MAX_CONTINUATIONS refuses,
 * exactly the round-12 refusal word. */
typedef struct {
    pymergetic_rxf_intrinsic_flow_frame_t frames[PYMERGETIC_RXF_INTRINSIC_FLOW_MAX_CONTINUATIONS];
    size_t depth; /* the frames the run holds now (the pop's count) */
    size_t hwm;   /* the deepest the run ever parked — the reuse mark */
} pymergetic_rxf_intrinsic_flow_pool_t;

/* the door call's machine signature (emit.h — the emitted entry
 * takes its arguments in the SysV registers, answers in rax) */
typedef uint64_t (*pymergetic_rxf_intrinsic_flow_door_t)(uint64_t, uint64_t, uint64_t);

/* ROUND DS — THE DOOR CALL'S OWN SIGNATURE: rdi/rsi carry the
 * band and its length (the runner's own), rdx/rcx/r8/r9 the
 * argv value words, the SysV stack slot the scratch out-pointer
 * (the register after the value words — the C compiler places
 * the 7th parameter there, the alignment its own law). */
typedef uint64_t (*pymergetic_rxf_intrinsic_flow_door6_t)(uint64_t, uint64_t, uint64_t, uint64_t,
                                                          uint64_t, uint64_t, uint64_t);

/* ROUND P1 — THE RUN CONTEXT: the caches of one run, STACK in
 * run_loop's frame (the header comment spells the premise). The
 * tables are plain arrays with a round-robin hand — the tour
 * runs few distinct objects; a probe over 16 entries is cheaper
 * than any hash. */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_CACHE 16u

typedef struct {
    uint64_t id; /* the remembered id (0 unused) */
    size_t off;  /* its band offset */
} pymergetic_rxf_intrinsic_flow_id_entry_t;

typedef struct {
    int used;   /* 0: the slot is empty (offset 0 — the root — is a real key) */
    size_t off; /* the remembered object's offset */
    pymergetic_rxf_intrinsic_core_layout_t lay; /* its parsed header (the layout fact) */
} pymergetic_rxf_intrinsic_flow_lay_entry_t;

typedef struct {
    int used;        /* 0: the slot is empty */
    size_t impl_off; /* the Impl's band offset (the key) */
    size_t pairs_at; /* where its pairs stand (a band offset) */
    uint64_t count;  /* how many pairs the table holds */
} pymergetic_rxf_intrinsic_flow_span_entry_t;

/* ROUND P2B — ONE CACHED EXECUTABLE PAGE: the host's copy of one
 * Binary's payload, keyed by the BINARY ID (the header comment
 * spells the premise — the payload never changes while the
 * Binary stands, so the page holds exactly the bytes the band
 * names; a re-point binds a different Binary, a different id, a
 * different page). */
typedef struct {
    int used;          /* 0: the slot is empty */
    uint64_t bin_id;   /* the Binary's id (the key) */
    void *page;        /* the mmap'ed executable copy */
    size_t page_bytes; /* its length (the munmap length) */
} pymergetic_rxf_intrinsic_flow_page_entry_t;

typedef struct {
    /* id -> offset (the index pairs' answers) */
    pymergetic_rxf_intrinsic_flow_id_entry_t ids[PYMERGETIC_RXF_INTRINSIC_FLOW_CACHE];
    size_t id_cursor;
    /* offset -> layout (the header walk's answers) */
    pymergetic_rxf_intrinsic_flow_lay_entry_t lays[PYMERGETIC_RXF_INTRINSIC_FLOW_CACHE];
    size_t lay_cursor;
    /* the alias pair spans (impl_off -> where + how many) */
    pymergetic_rxf_intrinsic_flow_span_entry_t alias[8u];
    size_t alias_cursor;
    /* the binary pair spans (impl_off -> where + how many) */
    pymergetic_rxf_intrinsic_flow_span_entry_t bins[8u];
    size_t bin_cursor;
    /* the executable pages (binary id -> the copied page) */
    pymergetic_rxf_intrinsic_flow_page_entry_t pages[8u];
    size_t page_cursor;
} pymergetic_rxf_intrinsic_flow_ctx_t;

/* THE CACHE CONSULT/FILL: id -> offset. A hit answers the
 * remembered offset; a miss walks the index door and fills the
 * next slot (the round-robin hand). The premise: an id's pair
 * never moves while the object stands — the save rewrites the
 * tables only between runs. The empty mark is UINT64_MAX (the
 * root's id 0 is a real, cacheable id — 0 is not a sentinel). */
static int ctx_lookup(const uint8_t *band, size_t band_len,
                      pymergetic_rxf_intrinsic_flow_ctx_t *ctx, uint64_t id, size_t *out_off) {
    for (size_t i = 0u; i < PYMERGETIC_RXF_INTRINSIC_FLOW_CACHE; ++i) {
        if (ctx->ids[i].id == id && ctx->ids[i].id != UINT64_MAX) {
            *out_off = ctx->ids[i].off;
            return 0;
        }
    }
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, id, out_off) != 0) {
        return -1; /* a miss is never remembered */
    }
    pymergetic_rxf_intrinsic_flow_id_entry_t *slot = &ctx->ids[ctx->id_cursor];
    ctx->id_cursor = (ctx->id_cursor + 1u) % PYMERGETIC_RXF_INTRINSIC_FLOW_CACHE;
    slot->id = id;
    slot->off = *out_off;
    return 0;
}

/* THE CACHE CONSULT/FILL: offset -> layout. A hit answers the
 * remembered parse; a miss runs the header walk and fills. The
 * premise: an object's header never changes while it stands —
 * the payload words change, the caps never do. */
static int ctx_layout(const uint8_t *band, size_t off, pymergetic_rxf_intrinsic_flow_ctx_t *ctx,
                      pymergetic_rxf_intrinsic_core_layout_t *out_lay) {
    for (size_t i = 0u; i < PYMERGETIC_RXF_INTRINSIC_FLOW_CACHE; ++i) {
        if (ctx->lays[i].used != 0 && ctx->lays[i].off == off) {
            *out_lay = ctx->lays[i].lay;
            return 0;
        }
    }
    if (pymergetic_rxf_intrinsic_core_layout_read(pymergetic_rxf_intrinsic_core_ptr_add(band, off),
                                                  out_lay) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_flow_lay_entry_t *slot = &ctx->lays[ctx->lay_cursor];
    ctx->lay_cursor = (ctx->lay_cursor + 1u) % PYMERGETIC_RXF_INTRINSIC_FLOW_CACHE;
    slot->used = 1;
    slot->off = off;
    slot->lay = *out_lay;
    return 0;
}

/* THE RUN CONTEXT'S ZERO: the fresh run's empty room (the ids'
 * sentinel is UINT64_MAX, the spans', layouts' and pages' is the
 * used flag — a page slot holds no mapping before its first
 * fill, so the release walk below munmaps nothing on a fresh
 * ctx). run_loop calls this once per run. */
static void ctx_init(pymergetic_rxf_intrinsic_flow_ctx_t *ctx) {
    for (size_t i = 0u; i < PYMERGETIC_RXF_INTRINSIC_FLOW_CACHE; ++i) {
        ctx->ids[i].id = UINT64_MAX;
        ctx->ids[i].off = 0u;
        ctx->lays[i].used = 0;
        ctx->lays[i].off = 0u;
    }
    for (size_t i = 0u; i < 8u; ++i) {
        ctx->alias[i].used = 0;
        ctx->alias[i].impl_off = 0u;
        ctx->bins[i].used = 0;
        ctx->bins[i].impl_off = 0u;
        ctx->pages[i].used = 0;
        ctx->pages[i].bin_id = 0u;
        ctx->pages[i].page = 0;
        ctx->pages[i].page_bytes = 0u;
    }
    ctx->id_cursor = 0u;
    ctx->lay_cursor = 0u;
    ctx->alias_cursor = 0u;
    ctx->bin_cursor = 0u;
    ctx->page_cursor = 0u;
}

/* ROUND P2B — THE PAGE RELEASE: the run's end path. Every cached
 * page of the run context dies with the run — the loop's EVERY
 * exit calls this walk, so no page outlives the run (the header
 * comment's lifetime law). munmap's own verdict is taken as
 * given (a failed munmap at run end has no recovery the runner
 * could offer; the mapping dies with the process in the worst
 * case, and the law this walk keeps is the RUNNER's bookkeeping:
 * the slot is empty again either way). */
static void ctx_pages_release(pymergetic_rxf_intrinsic_flow_ctx_t *ctx) {
    for (size_t i = 0u; i < 8u; ++i) {
        if (ctx->pages[i].used != 0 && ctx->pages[i].page != 0) {
            (void)munmap(ctx->pages[i].page, ctx->pages[i].page_bytes);
        }
        ctx->pages[i].used = 0;
        ctx->pages[i].bin_id = 0u;
        ctx->pages[i].page = 0;
        ctx->pages[i].page_bytes = 0u;
    }
    ctx->page_cursor = 0u;
}

/* ROUND P2B — THE PAGE CONSULT/FILL: the executable page of one
 * Binary (the operator jump's host half). A hit answers the
 * remembered page — ZERO syscalls, the bytes identical to the
 * Binary's payload (the premise: the payload never changes while
 * the object stands). A miss mmaps a fresh page, copies the
 * payload, remembers it. The round-robin hand (the same shape as
 * the span tables: the tour runs few distinct Binaries). Returns
 * 0 with the page; -1 when mmap refuses or the payload is empty.
 * The page is NOT a pin: the caller keeps the pin law (use.count
 * +1 before the jump, -1 after) untouched. */
static int ctx_page_of(const uint8_t *band, size_t bin_off,
                       const pymergetic_rxf_intrinsic_core_layout_t *bin, uint64_t bin_id,
                       pymergetic_rxf_intrinsic_flow_ctx_t *ctx, void **out_page) {
    for (size_t i = 0u; i < 8u; ++i) {
        if (ctx->pages[i].used != 0 && ctx->pages[i].bin_id == bin_id) {
            *out_page = ctx->pages[i].page;
            return 0; /* the cache answers: zero mmap, zero copy */
        }
    }
    if (bin->payload_bytes == 0u) {
        return -1; /* nothing to execute */
    }
    void *page = mmap(0, bin->payload_bytes, PROT_READ | PROT_WRITE | PROT_EXEC,
                      MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (page == MAP_FAILED) {
        return -1;
    }
    uint8_t *dst = (uint8_t *)page;
    const uint8_t *src = pymergetic_rxf_intrinsic_core_ptr_add(band, bin_off + bin->payload_off);
    for (size_t i = 0u; i < bin->payload_bytes; ++i) {
        dst[i] = src[i];
    }
    pymergetic_rxf_intrinsic_flow_page_entry_t *slot = &ctx->pages[ctx->page_cursor];
    /* the hand may pass a USED slot (more than 8 distinct
     * Binaries in one run): the old page dies first — the run
     * still owns every mapping it made, one walk at the end */
    if (slot->used != 0 && slot->page != 0) {
        (void)munmap(slot->page, slot->page_bytes);
    }
    slot->used = 1;
    slot->bin_id = bin_id;
    slot->page = page;
    slot->page_bytes = bin->payload_bytes;
    ctx->page_cursor = (ctx->page_cursor + 1u) % 8u;
    *out_page = page;
    return 0;
}

/* THE LIVE BIND (run.h): resolve a call target through the band.
 * The target is a Face id; version.face.current names the live
 * Impl; the Impl's payload is the callee's step stream. Answers
 * the stream and its length; -1 when any hop refuses (the id
 * does not resolve, the Face carries no current, the Impl holds
 * no payload — an intrinsic callee answers a binary, not a
 * stream: refused by THIS door, the slot path runs it).
 *
 * ROUND DS — THE THIRD SHAPE: an Impl with a binary pair, NO
 * tier word and code.door.argv set (caps 8 bit 4) is a DOOR —
 * the answer marks it (DOOR_MARK below) and the caller runs the
 * door's own C ABI (door_call). The stream and native answers
 * keep their shapes; the door sits between them. */
/* the door answer's mark: callee == 0 and the words carry the
 * Impl offset ORed with this bit — the caller forks on it */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_DOOR_MARK ((size_t)1u << 62)
static int live_bind(uint8_t *band, size_t band_len, pymergetic_rxf_intrinsic_flow_ctx_t *ctx,
                     uint64_t face_id, const uint64_t **out_steps, size_t *out_words) {
    /* the Face by id (through the run context's caches) */
    size_t face_off = 0u;
    if (ctx_lookup(band, band_len, ctx, face_id, &face_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t face;
    if (ctx_layout(band, face_off, ctx, &face) != 0) {
        return -1;
    }

    /* version.face.current names the live Impl (code.md — Run).
     * THE LIVE BIND STAYS LIVE (the header's not-cacheable line):
     * the current word is READ from the band every call, never
     * cached — a re-point between calls changes the answer. */
    uint8_t c4 = pymergetic_rxf_intrinsic_core_caps_get(&face.header, 4u);
    if ((c4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT) == 0u) {
        return -1; /* the Face carries no current word */
    }
    size_t place;
    if (pymergetic_rxf_intrinsic_core_word_place(
            &face, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, &place) != 0) {
        return -1;
    }
    uint64_t impl_id = pymergetic_rxf_intrinsic_core_word_read(
        pymergetic_rxf_intrinsic_core_ptr_add(band, face_off + place), 8u);

    /* the Impl by id (through the run context's caches) */
    size_t impl_off = 0u;
    if (ctx_lookup(band, band_len, ctx, impl_id, &impl_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t impl;
    if (ctx_layout(band, impl_off, ctx, &impl) != 0) {
        return -1;
    }

    /* ROUND T1 — THE TIER RECOGNITION: an Impl that carries BOTH
     * a binary pair AND tier.code.word 1 is the promotion's
     * native edition (the promoted Impl carries NO stream — its
     * body is the binary). The runner does not walk a stream: it
     * answers the native shape and the caller enters the body.
     * An Impl with a binary pair and no native tier stays what
     * it was before this round (an intrinsic callee — the slot
     * path's business, refused here exactly as before). */
    uint8_t c7 = pymergetic_rxf_intrinsic_core_caps_get(&impl.header, 7u);
    uint8_t c8 = pymergetic_rxf_intrinsic_core_caps_get(&impl.header, 8u);
    int has_binary = (c7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT) != 0;
    if (has_binary) {
        if ((c8 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_TIER_CODE_WORD) != 0u) {
            /* the tier word: 1 native — the caller enters the
             * body (run_walk's live-bind caller checks this
             * shape before it walks) */
            size_t tplace = 0u;
            if (pymergetic_rxf_intrinsic_core_word_place(
                    &impl, 8u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_TIER_CODE_WORD, &tplace) == 0) {
                uint64_t tier = pymergetic_rxf_intrinsic_core_word_read(
                    pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + tplace), 8u);
                if (tier == 1u) {
                    *out_steps = 0;
                    *out_words = impl_off; /* the caller reads the
                                            * native shape off it */
                    return 0;
                }
            }
        }
        /* ROUND DS — THE DOOR SHAPE: a binary pair with NO tier
         * word and code.door.argv set names the door's OWN C
         * ABI (the four shape words, bit-map.md) — the caller
         * runs the door through door_call, the runner IS the
         * caller. A binary Impl WITHOUT the shape words stays
         * what it was before this round (an intrinsic callee —
         * the slot path's business, refused here exactly as
         * before). */
        if ((c8 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_DOOR_ARGV) != 0u) {
            *out_steps = 0;
            *out_words = impl_off | PYMERGETIC_RXF_INTRINSIC_FLOW_DOOR_MARK;
            return 0;
        }
        return -1; /* a binary without the native tier: an
                    * intrinsic Impl — the slot path's business */
    }
    /* an intrinsic carrying code.source.text is likewise not a
     * stream; the honest check is the payload: a composed Impl's
     * payload is its whole body */
    if (impl.payload_bytes < 8u || (impl.payload_bytes & 7u) != 0u) {
        return -1; /* no stream (or not word-aligned): refused */
    }
    *out_steps =
        (const uint64_t *)pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + impl.payload_off);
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
static int alias_span_of(uint8_t *band, const pymergetic_rxf_intrinsic_core_layout_t *impl,
                         size_t impl_off, size_t *out_pairs_at, uint64_t *out_count) {
    uint8_t c7 = pymergetic_rxf_intrinsic_core_caps_get(&impl->header, 7u);
    if ((c7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_ALIAS_COUNT) == 0u) {
        return -1; /* no alias table: not a slot target */
    }
    size_t place = 0u;
    if (pymergetic_rxf_intrinsic_core_word_place(
            impl, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_ALIAS_COUNT, &place) != 0) {
        return -1;
    }
    uint64_t count = pymergetic_rxf_intrinsic_core_word_read(
        pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + place), 8u);
    /* the alias pairs ride AFTER the last word, behind the
     * include ids and the binary pairs (bit order — bit-map.md):
     * the pairs start walks the same arithmetic layout_read did */
    size_t pairs_at = impl_off + impl->words_start + impl->words_len;
    /* inherit.bases.count pairs (caps 3 bit 6, 16 bytes each) */
    {
        uint8_t c3 = pymergetic_rxf_intrinsic_core_caps_get(&impl->header, 3u);
        if ((c3 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT) != 0u &&
            pymergetic_rxf_intrinsic_core_word_place(
                impl, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT, &place) == 0) {
            uint64_t n = pymergetic_rxf_intrinsic_core_word_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + place), 8u);
            pairs_at += 16u * (size_t)n;
        }
    }
    /* layout.field.count pairs (caps 5 bit 3, 16 bytes each) */
    {
        uint8_t c5 = pymergetic_rxf_intrinsic_core_caps_get(&impl->header, 5u);
        if ((c5 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT) != 0u &&
            pymergetic_rxf_intrinsic_core_word_place(
                impl, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT, &place) == 0) {
            uint64_t n = pymergetic_rxf_intrinsic_core_word_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + place), 8u);
            pairs_at += 16u * (size_t)n;
        }
    }
    /* include ids (caps 7 bit 1, 8 bytes each) */
    if ((c7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_INCLUDE_COUNT) != 0u &&
        pymergetic_rxf_intrinsic_core_word_place(
            impl, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_INCLUDE_COUNT, &place) == 0) {
        uint64_t n = pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + place), 8u);
        pairs_at += 8u * (size_t)n;
    }
    /* binary pairs (caps 7 bit 2, 16 bytes each) */
    if ((c7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT) != 0u &&
        pymergetic_rxf_intrinsic_core_word_place(
            impl, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT, &place) == 0) {
        uint64_t n = pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + place), 8u);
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
/* THE SPAN CONSULT (both pair tables): the remembered span of
 * an Impl — the alias pairs' or the binary pairs' (where they
 * stand, how many). Answers the entry, or NULL when not in. */
static pymergetic_rxf_intrinsic_flow_span_entry_t *
span_find(pymergetic_rxf_intrinsic_flow_span_entry_t *table, size_t n, size_t impl_off) {
    for (size_t i = 0u; i < n; ++i) {
        if (table[i].used != 0 && table[i].impl_off == impl_off) {
            return &table[i];
        }
    }
    return 0;
}

/* the span table's next slot: the plain round-robin hand (the
 * tour runs few Impls — the oldest entry parts first, no LRU) */
static pymergetic_rxf_intrinsic_flow_span_entry_t *
span_pick(pymergetic_rxf_intrinsic_flow_span_entry_t *table, size_t n, size_t *cursor) {
    pymergetic_rxf_intrinsic_flow_span_entry_t *slot = &table[*cursor];
    *cursor = (*cursor + 1u) % n;
    return slot;
}

/* the alias pair a slot names on the CURRENT Impl: answers the
 * Impl id the slot pins; -1 when the Impl carries no alias
 * table or the slot is not in it (run.h — the disambiguation
 * law: a target is a slot exactly when the table carries it).
 * ROUND P1: the span (where the pairs stand, how many) comes
 * from the run context's CACHE first — the per-call pairs_at
 * walk is the cost the cache takes off the fold loops' hot
 * path. The scan over the pairs keeps its old shape: the alias
 * pairs ride in the table's own order (never sorted — the
 * pairs hold SLOTS, the lowering lays them in use order), the
 * walk stays linear over the cached span. */
static int alias_pair_of(uint8_t *band, const pymergetic_rxf_intrinsic_core_layout_t *impl,
                         size_t impl_off, uint64_t slot, pymergetic_rxf_intrinsic_flow_ctx_t *ctx,
                         uint64_t *out_impl_id) {
    pymergetic_rxf_intrinsic_flow_span_entry_t *entry = span_find(ctx->alias, 8u, impl_off);
    size_t pairs_at = 0u;
    uint64_t count = 0u;
    if (entry != 0) {
        pairs_at = entry->pairs_at;
        count = entry->count;
    } else if (alias_span_of(band, impl, impl_off, &pairs_at, &count) == 0) {
        entry = span_pick(ctx->alias, 8u, &ctx->alias_cursor);
        entry->used = 1;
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
            pymergetic_rxf_intrinsic_core_ptr_add(band, pairs_at + 16u * (size_t)i), 8u);
        if (s == slot) {
            *out_impl_id = pymergetic_rxf_intrinsic_core_word_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, pairs_at + 16u * (size_t)i + 8u), 8u);
            return 0;
        }
    }
    return -1; /* the slot is not in the table */
}

/* the width door resolution: the argument value object's word.
 * ROUND P1: through the run context's caches — the id->offset
 * and the layout are immutable facts (the header's premise); the
 * WORD itself is read fresh every call (the payload bytes change
 * with every store — never cached). */
static int arg_word(uint8_t *band, size_t band_len, pymergetic_rxf_intrinsic_flow_ctx_t *ctx,
                    uint64_t id, uint64_t *out_word) {
    size_t off = 0u;
    if (ctx_lookup(band, band_len, ctx, id, &off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t lay;
    if (ctx_layout(band, off, ctx, &lay) != 0) {
        return -1;
    }
    if (lay.payload_bytes < 8u) {
        return -1; /* a value object holds one word */
    }
    *out_word = pymergetic_rxf_intrinsic_core_word_read(
        pymergetic_rxf_intrinsic_core_ptr_add(band, off + lay.payload_off), 8u);
    return 0;
}

/* THE PLACE RESOLUTION (the field doors' runner half): the base
 * object's payload word names the INSTANCE (the reference law);
 * the field object's layout.offset places the field; the width
 * follows the ref (language.md: a width lives once — the field
 * object's ref.face names the scalar Face, the scalar Impl's
 * layout.width is the width). Answers the place inside the band
 * and the width; -1 on any refused hop. */
static int field_place(uint8_t *band, size_t band_len, pymergetic_rxf_intrinsic_flow_ctx_t *ctx,
                       uint64_t base_id, uint64_t field_id, size_t *out_at, uint64_t *out_width) {
    /* the base object's word: the instance's id (the payload word
     * reads fresh — the reference the caller wrote; the id->off
     * and layout ride the caches) */
    uint64_t inst_id = 0u;
    {
        size_t base_off = 0u;
        if (ctx_lookup(band, band_len, ctx, base_id, &base_off) != 0) {
            return -1;
        }
        pymergetic_rxf_intrinsic_core_layout_t base;
        if (ctx_layout(band, base_off, ctx, &base) != 0) {
            return -1;
        }
        if (base.payload_bytes < 8u) {
            return -1;
        }
        inst_id = pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, base_off + base.payload_off), 8u);
    }
    size_t inst_off = 0u;
    if (ctx_lookup(band, band_len, ctx, inst_id, &inst_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t inst;
    if (ctx_layout(band, inst_off, ctx, &inst) != 0) {
        return -1;
    }
    /* the field object: layout.offset */
    size_t fld_off = 0u;
    if (ctx_lookup(band, band_len, ctx, field_id, &fld_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t fld;
    if (ctx_layout(band, fld_off, ctx, &fld) != 0) {
        return -1;
    }
    uint8_t fc5 = pymergetic_rxf_intrinsic_core_caps_get(&fld.header, 5u);
    if ((fc5 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_OFFSET) == 0u) {
        return -1; /* the field carries no offset word */
    }
    size_t place = 0u;
    if (pymergetic_rxf_intrinsic_core_word_place(
            &fld, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_OFFSET, &place) != 0) {
        return -1;
    }
    uint64_t offset = pymergetic_rxf_intrinsic_core_word_read(
        pymergetic_rxf_intrinsic_core_ptr_add(band, fld_off + place), 8u);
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
    if ((fc5 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_FACE) != 0u &&
        pymergetic_rxf_intrinsic_core_word_place(
            &fld, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_FACE, &place) == 0) {
        uint64_t face_id = pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, fld_off + place), 8u);
        size_t sface_off = 0u;
        if (ctx_lookup(band, band_len, ctx, face_id, &sface_off) == 0) {
            pymergetic_rxf_intrinsic_core_layout_t sface;
            if (ctx_layout(band, sface_off, ctx, &sface) == 0) {
                uint8_t sc4 = pymergetic_rxf_intrinsic_core_caps_get(&sface.header, 4u);
                if ((sc4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT) != 0u &&
                    pymergetic_rxf_intrinsic_core_word_place(
                        &sface, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT,
                        &place) == 0) {
                    uint64_t simpl_id = pymergetic_rxf_intrinsic_core_word_read(
                        pymergetic_rxf_intrinsic_core_ptr_add(band, sface_off + place), 8u);
                    size_t simpl_off = 0u;
                    if (ctx_lookup(band, band_len, ctx, simpl_id, &simpl_off) == 0) {
                        pymergetic_rxf_intrinsic_core_layout_t simpl;
                        if (ctx_layout(band, simpl_off, ctx, &simpl) == 0) {
                            uint8_t sc5 = pymergetic_rxf_intrinsic_core_caps_get(&simpl.header, 5u);
                            if ((sc5 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_WIDTH) != 0u &&
                                pymergetic_rxf_intrinsic_core_word_place(
                                    &simpl, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_WIDTH,
                                    &place) == 0) {
                                width = pymergetic_rxf_intrinsic_core_word_read(
                                    pymergetic_rxf_intrinsic_core_ptr_add(band, simpl_off + place),
                                    8u);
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
 * and entry answer the bytes. Returns 0 on success.
 * ROUND P2B: the bind also answers the Binary's ID — the
 * executable page cache's key (a re-point binds a different
 * Binary, a different id; the page follows the id, the repoint
 * proof passes through the cache). */
static int door_bind(uint8_t *band, size_t band_len, pymergetic_rxf_intrinsic_flow_ctx_t *ctx,
                     uint64_t impl_id, uint64_t arch_id, size_t *out_binary_off,
                     uint64_t *out_entry, uint64_t *out_bin_id) {
    size_t impl_off = 0u;
    if (ctx_lookup(band, band_len, ctx, impl_id, &impl_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t impl;
    if (ctx_layout(band, impl_off, ctx, &impl) != 0) {
        return -1;
    }
    /* the door's Face: version.impl.bind */
    uint8_t c4 = pymergetic_rxf_intrinsic_core_caps_get(&impl.header, 4u);
    if ((c4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND) == 0u) {
        return -1;
    }
    size_t place = 0u;
    if (pymergetic_rxf_intrinsic_core_word_place(
            &impl, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND, &place) != 0) {
        return -1;
    }
    uint64_t face_id = pymergetic_rxf_intrinsic_core_word_read(
        pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + place), 8u);
    /* the live follow: the Face's current (a re-point changes
     * what the next call reaches — the bytes unchanged) */
    size_t face_off = 0u;
    if (ctx_lookup(band, band_len, ctx, face_id, &face_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t face;
    if (ctx_layout(band, face_off, ctx, &face) != 0) {
        return -1;
    }
    uint8_t fc4 = pymergetic_rxf_intrinsic_core_caps_get(&face.header, 4u);
    if ((fc4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT) == 0u) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_word_place(
            &face, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, &place) != 0) {
        return -1;
    }
    uint64_t live_id = pymergetic_rxf_intrinsic_core_word_read(
        pymergetic_rxf_intrinsic_core_ptr_add(band, face_off + place), 8u);
    size_t live_off = 0u;
    if (ctx_lookup(band, band_len, ctx, live_id, &live_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t live;
    if (ctx_layout(band, live_off, ctx, &live) != 0) {
        return -1;
    }
    /* the binary pair of the arch (code.binary.count after the
     * last word, behind include): walk the pairs the same way
     * alias_pair_of does, then match the arch. ROUND P1: the span
     * (where the binary pairs stand, how many) rides the run
     * context's BIN-SPAN cache — the live Impl's binary pairs
     * are its own body, immutable for the duration of the run
     * (the header's premise); the LIVE BIND above stays live. */
    uint8_t c7 = pymergetic_rxf_intrinsic_core_caps_get(&live.header, 7u);
    if ((c7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT) == 0u) {
        return -1; /* the door Impl carries no binary */
    }
    if (pymergetic_rxf_intrinsic_core_word_place(
            &live, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT, &place) != 0) {
        return -1;
    }
    size_t pairs_at = 0u;
    uint64_t bcount = 0u;
    {
        pymergetic_rxf_intrinsic_flow_span_entry_t *span = span_find(ctx->bins, 8u, live_off);
        if (span != 0) {
            pairs_at = span->pairs_at;
            bcount = span->count;
        } else {
            bcount = pymergetic_rxf_intrinsic_core_word_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, live_off + place), 8u);
            pairs_at = live_off + live.words_start + live.words_len;
            {
                uint8_t c3 = pymergetic_rxf_intrinsic_core_caps_get(&live.header, 3u);
                if ((c3 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT) != 0u &&
                    pymergetic_rxf_intrinsic_core_word_place(
                        &live, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT, &place) ==
                        0) {
                    uint64_t n = pymergetic_rxf_intrinsic_core_word_read(
                        pymergetic_rxf_intrinsic_core_ptr_add(band, live_off + place), 8u);
                    pairs_at += 16u * (size_t)n;
                }
            }
            {
                uint8_t c5 = pymergetic_rxf_intrinsic_core_caps_get(&live.header, 5u);
                if ((c5 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT) != 0u &&
                    pymergetic_rxf_intrinsic_core_word_place(
                        &live, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT, &place) ==
                        0) {
                    uint64_t n = pymergetic_rxf_intrinsic_core_word_read(
                        pymergetic_rxf_intrinsic_core_ptr_add(band, live_off + place), 8u);
                    pairs_at += 16u * (size_t)n;
                }
            }
            if ((c7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_INCLUDE_COUNT) != 0u &&
                pymergetic_rxf_intrinsic_core_word_place(
                    &live, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_INCLUDE_COUNT, &place) == 0) {
                uint64_t n = pymergetic_rxf_intrinsic_core_word_read(
                    pymergetic_rxf_intrinsic_core_ptr_add(band, live_off + place), 8u);
                pairs_at += 8u * (size_t)n;
            }
            span = span_pick(ctx->bins, 8u, &ctx->bin_cursor);
            span->used = 1;
            span->impl_off = live_off;
            span->pairs_at = pairs_at;
            span->count = bcount;
        }
    }
    for (uint64_t i = 0u; i < bcount; ++i) {
        uint64_t arch = pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, pairs_at + 16u * (size_t)i), 8u);
        uint64_t bid = pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, pairs_at + 16u * (size_t)i + 8u), 8u);
        if (arch != arch_id) {
            continue;
        }
        /* the Binary: the entry word + the payload bytes (through
         * the run context's caches) */
        size_t bin_off = 0u;
        if (ctx_lookup(band, band_len, ctx, bid, &bin_off) != 0) {
            return -1;
        }
        pymergetic_rxf_intrinsic_core_layout_t bin;
        if (ctx_layout(band, bin_off, ctx, &bin) != 0) {
            return -1;
        }
        uint8_t bc7 = pymergetic_rxf_intrinsic_core_caps_get(&bin.header, 7u);
        if ((bc7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ENTRY) == 0u) {
            return -1;
        }
        if (pymergetic_rxf_intrinsic_core_word_place(
                &bin, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ENTRY, &place) != 0) {
            return -1;
        }
        *out_binary_off = bin_off;
        *out_entry = pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, bin_off + place), 8u);
        *out_bin_id = bid; /* the page cache's key (P2B) */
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
static int operator_call(uint8_t *band, size_t band_len,
                         const pymergetic_rxf_intrinsic_core_layout_t *impl, size_t impl_off,
                         uint64_t slot, uint64_t arch_id, const uint64_t *argv, uint64_t argc,
                         pymergetic_rxf_intrinsic_flow_ctx_t *ctx, uint64_t *out_answer) {
    /* the alias pair: the slot -> the door's Impl id (through the
     * run context's span cache — round P1) */
    uint64_t door_impl = 0u;
    if (alias_pair_of(band, impl, impl_off, slot, ctx, &door_impl) != 0) {
        return -1;
    }
    /* the door's binary */
    size_t bin_off = 0u;
    uint64_t entry = 0u;
    uint64_t bin_id = 0u;
    if (door_bind(band, band_len, ctx, door_impl, arch_id, &bin_off, &entry, &bin_id) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t bin;
    if (ctx_layout(band, bin_off, ctx, &bin) != 0) {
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
        if (arg_word(band, band_len, ctx, argv[0], &a) != 0 ||
            arg_word(band, band_len, ctx, argv[1], &b) != 0) {
            return -1;
        }
    } else if (slot == 11u || slot == 12u) {
        /* word.not, word.neg: one word (the same discard law) */
        if (argc != 1u && argc != 2u) {
            return -1;
        }
        if (arg_word(band, band_len, ctx, argv[0], &a) != 0) {
            return -1;
        }
    } else if (slot == 15u) {
        /* value.copy: one word */
        if (argc != 1u) {
            return -1;
        }
        if (arg_word(band, band_len, ctx, argv[0], &a) != 0) {
            return -1;
        }
    } else if (slot == 13u) {
        /* field.get: the resolved place */
        if (argc != 2u) {
            return -1;
        }
        size_t at = 0u;
        uint64_t width = 0u;
        if (field_place(band, band_len, ctx, argv[0], argv[1], &at, &width) != 0) {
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
        if (field_place(band, band_len, ctx, argv[0], argv[1], &at, &width) != 0) {
            return -1;
        }
        if (arg_word(band, band_len, ctx, argv[2], &c) != 0) {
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
                    &bin, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, &place) == 0) {
                uint64_t use = pymergetic_rxf_intrinsic_core_word_read(
                    pymergetic_rxf_intrinsic_core_ptr_add(band, bin_off + place), 8u);
                pymergetic_rxf_intrinsic_core_word_write(
                    pymergetic_rxf_intrinsic_core_ptr_add_mut(band, bin_off + place), 8u, use + 1u);
            }
        }
    }

    /* jump: the executable page comes from the run context's PAGE
     * CACHE (P2B — the header comment spells the premise), a miss
     * copying the payload once per Binary per run; enter at the
     * entry (the host half — the firmware jumps from the band).
     * The page outlives the call (the cache holds it until the
     * run's end walk) — the PIN below still pairs +1/-1 around
     * the jump, every call. */
    uint64_t answer = 0u;
    {
        void *page = 0;
        if (ctx_page_of(band, bin_off, &bin, bin_id, ctx, &page) != 0) {
            return -1;
        }
        uint8_t *dst = (uint8_t *)page;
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
    }

    /* unpin: code.use.count -1 on the way back */
    {
        uint8_t bc7 = pymergetic_rxf_intrinsic_core_caps_get(&bin.header, 7u);
        if ((bc7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT) != 0u) {
            size_t place = 0u;
            if (pymergetic_rxf_intrinsic_core_word_place(
                    &bin, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, &place) == 0) {
                uint64_t use = pymergetic_rxf_intrinsic_core_word_read(
                    pymergetic_rxf_intrinsic_core_ptr_add(band, bin_off + place), 8u);
                pymergetic_rxf_intrinsic_core_word_write(
                    pymergetic_rxf_intrinsic_core_ptr_add_mut(band, bin_off + place), 8u,
                    (use != 0u) ? use - 1u : 0u);
            }
        }
    }
    *out_answer = answer;
    return 0;
}

/* ROUND DS — THE DOOR CALL: run a door's OWN C ABI (the third
 * callee shape, run.h's DS paragraph). The live bind walked the
 * Face -> current-Impl hop and answered the door's Impl; the
 * four shape words on it (bit-map.md — The door shape) drive
 * the call:
 *   - code.door.argv: how many argv words cross as value words
 *     into rdx, rcx, r8, r9 (rdi/rsi are ALWAYS band/band_len —
 *     the runner owns them; a pointer argv word rides as a u64,
 *     the door reads the bytes through it);
 *   - code.door.scratch: 0 a fixed ONE-word scratch out-pointer
 *     rides the register AFTER the value words; a nonzero value
 *     names the 1-based argv position holding the ELEMENT COUNT
 *     (the runner answers a stack buffer of that many words,
 *     capped at 16, refuse beyond);
 *   - code.door.inout: the 1-based argv position whose value
 *     word is written BACK after the call (write's frontier);
 *   - code.door.answer: 0 the door's rax lands in the CALL's
 *     result object; 1 Scratch[0] lands there and a nonzero rax
 *     REFUSES the call (the same refusal any refused hop
 *     answers).
 * The pin law holds (use.count +1 before the jump, -1 after) and
 * the executable page rides the run context's cache — the
 * operator doors' own mechanics, nothing new under them. The
 * runner IS the caller: no bridge for this hop. The door
 * binary's INTERNAL calls still ride the baked bridge (the
 * seat's service). Returns 0 on success; -1 on a refused hop
 * (the argv shape does not match the step, a word does not
 * resolve, the scratch cap, the binary, the room, or the door's
 * own refusal under answer 1). */
static int door_call(uint8_t *band, size_t band_len, pymergetic_rxf_intrinsic_flow_ctx_t *ctx,
                     const pymergetic_rxf_intrinsic_core_layout_t *impl, size_t impl_off,
                     uint64_t arch_id, const uint64_t *argv, uint64_t argc, uint64_t *out_answer) {
    /* the shape words off the door's Impl (the argv bit is the
     * shape's own promise — the caller checked it; the other
     * three default when absent: answer rax, one-word scratch,
     * no inout) */
    uint8_t c8 = pymergetic_rxf_intrinsic_core_caps_get(&impl->header, 8u);
    size_t place = 0u;
    if (pymergetic_rxf_intrinsic_core_word_place(
            impl, 8u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_DOOR_ARGV, &place) != 0) {
        return -1;
    }
    uint64_t argv_count = pymergetic_rxf_intrinsic_core_word_read(
        pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + place), 8u);
    uint64_t answer_map = 0u; /* 0: rax; 1: Scratch[0], rax refuses */
    if ((c8 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_DOOR_ANSWER) != 0u &&
        pymergetic_rxf_intrinsic_core_word_place(
            impl, 8u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_DOOR_ANSWER, &place) == 0) {
        answer_map = pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + place), 8u);
    }
    uint64_t scratch_word = 0u; /* 0: one word; else the argv position */
    if ((c8 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_DOOR_SCRATCH) != 0u &&
        pymergetic_rxf_intrinsic_core_word_place(
            impl, 8u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_DOOR_SCRATCH, &place) == 0) {
        scratch_word = pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + place), 8u);
    }
    uint64_t inout_pos = 0u; /* 0: none; else the argv position */
    if ((c8 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_DOOR_INOUT) != 0u &&
        pymergetic_rxf_intrinsic_core_word_place(
            impl, 8u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_DOOR_INOUT, &place) == 0) {
        inout_pos = pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + place), 8u);
    }
    /* the shape the CALL step spells must match: the step carries
     * every argv word the shape names (it may carry the discard
     * partner too — the comparison shape's law). The value
     * registers end at r9: a shape past four argv words refuses
     * (the positional law's own bound). */
    if (argv_count > 4u || argc < argv_count) {
        return -1; /* the step's argv does not cover the shape */
    }
    if (scratch_word > argv_count || inout_pos > argv_count) {
        return -1; /* a position outside the argv map */
    }

    /* the value words: the argv objects' payload words, positional
     * (arg_word — the existing helper; a pointer argv holds the
     * address, the door reads the bytes through it) */
    uint64_t words[4] = {0u, 0u, 0u, 0u};
    for (uint64_t i = 0u; i < argv_count; ++i) {
        if (arg_word(band, band_len, ctx, argv[i], &words[i]) != 0) {
            return -1;
        }
    }

    /* the scratch: the out-pointer rides the register AFTER the
     * value words; the element count comes from the scratch word
     * (0: one word; else the argv position names it — its VALUE
     * word crosses as a value word, the count is the number it
     * holds) */
    uint64_t scratch[16];
    for (unsigned i = 0u; i < 16u; ++i) {
        scratch[i] = 0u;
    }
    uint64_t scratch_words = 1u;
    if (scratch_word != 0u) {
        scratch_words = words[scratch_word - 1u];
        if (scratch_words == 0u || scratch_words > 16u) {
            return -1; /* the scratch cap: a count past 16 refuses */
        }
    }

    /* the binary: the Impl's OWN pair for the arch (the span walk
     * door_bind spells — the door Impl IS the live target here,
     * no alias hop). ROUND DS: the binary pair walk runs inline
     * (native_enter's own shape) — door_bind re-resolves a Face
     * and this hop already holds the live Impl. */
    uint8_t c7 = pymergetic_rxf_intrinsic_core_caps_get(&impl->header, 7u);
    if ((c7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT) == 0u) {
        return -1; /* the door Impl carries no binary */
    }
    if (pymergetic_rxf_intrinsic_core_word_place(
            impl, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT, &place) != 0) {
        return -1;
    }
    size_t pairs_at = 0u;
    uint64_t bcount = 0u;
    {
        pymergetic_rxf_intrinsic_flow_span_entry_t *span = span_find(ctx->bins, 8u, impl_off);
        if (span != 0) {
            pairs_at = span->pairs_at;
            bcount = span->count;
        } else {
            bcount = pymergetic_rxf_intrinsic_core_word_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + place), 8u);
            pairs_at = impl_off + impl->words_start + impl->words_len;
            {
                uint8_t c3 = pymergetic_rxf_intrinsic_core_caps_get(&impl->header, 3u);
                if ((c3 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT) != 0u &&
                    pymergetic_rxf_intrinsic_core_word_place(
                        impl, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT, &place) ==
                        0) {
                    uint64_t n = pymergetic_rxf_intrinsic_core_word_read(
                        pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + place), 8u);
                    pairs_at += 16u * (size_t)n;
                }
            }
            {
                uint8_t c5 = pymergetic_rxf_intrinsic_core_caps_get(&impl->header, 5u);
                if ((c5 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT) != 0u &&
                    pymergetic_rxf_intrinsic_core_word_place(
                        impl, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT, &place) ==
                        0) {
                    uint64_t n = pymergetic_rxf_intrinsic_core_word_read(
                        pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + place), 8u);
                    pairs_at += 16u * (size_t)n;
                }
            }
            if ((c7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_INCLUDE_COUNT) != 0u &&
                pymergetic_rxf_intrinsic_core_word_place(
                    impl, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_INCLUDE_COUNT, &place) == 0) {
                uint64_t n = pymergetic_rxf_intrinsic_core_word_read(
                    pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + place), 8u);
                pairs_at += 8u * (size_t)n;
            }
            span = span_pick(ctx->bins, 8u, &ctx->bin_cursor);
            span->used = 1;
            span->impl_off = impl_off;
            span->pairs_at = pairs_at;
            span->count = bcount;
        }
    }
    size_t bin_off = 0u;
    uint64_t entry = 0u;
    uint64_t bin_id = 0u;
    {
        int found = 0;
        for (uint64_t i = 0u; i < bcount; ++i) {
            uint64_t arch = pymergetic_rxf_intrinsic_core_word_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, pairs_at + 16u * (size_t)i), 8u);
            uint64_t bid = pymergetic_rxf_intrinsic_core_word_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, pairs_at + 16u * (size_t)i + 8u), 8u);
            if (arch != arch_id) {
                continue;
            }
            if (ctx_lookup(band, band_len, ctx, bid, &bin_off) != 0) {
                return -1;
            }
            pymergetic_rxf_intrinsic_core_layout_t bin;
            if (ctx_layout(band, bin_off, ctx, &bin) != 0) {
                return -1;
            }
            uint8_t bc7 = pymergetic_rxf_intrinsic_core_caps_get(&bin.header, 7u);
            if ((bc7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ENTRY) == 0u) {
                return -1;
            }
            if (pymergetic_rxf_intrinsic_core_word_place(
                    &bin, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ENTRY, &place) != 0) {
                return -1;
            }
            entry = pymergetic_rxf_intrinsic_core_word_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, bin_off + place), 8u);
            bin_id = bid;
            found = 1;
            break;
        }
        if (found == 0) {
            return -1; /* no binary for the arch */
        }
    }
    pymergetic_rxf_intrinsic_core_layout_t bin;
    if (ctx_layout(band, bin_off, ctx, &bin) != 0) {
        return -1;
    }

    /* THE IN/OUT CELL: the argv position the inout word names
     * holds the frontier VALUE — the door mutates the word the
     * pointer names, so the runner hands a cell it owns and
     * writes the mutated word back after the call. The argv word
     * the position names crosses a REGISTER, the cell's ADDRESS
     * crosses it (write's rdx is size_t* — the door writes
     * through the pointer). */
    uint64_t inout_cell = 0u;
    uint64_t inout_id = 0u;
    if (inout_pos != 0u) {
        inout_id = argv[inout_pos - 1u];
        inout_cell = words[inout_pos - 1u]; /* the value word */
    }

    /* pin: code.use.count +1 on the Binary (before the jump) */
    {
        uint8_t bc7 = pymergetic_rxf_intrinsic_core_caps_get(&bin.header, 7u);
        if ((bc7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT) != 0u &&
            pymergetic_rxf_intrinsic_core_word_place(
                &bin, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, &place) == 0) {
            uint64_t use = pymergetic_rxf_intrinsic_core_word_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, bin_off + place), 8u);
            pymergetic_rxf_intrinsic_core_word_write(
                pymergetic_rxf_intrinsic_core_ptr_add_mut(band, bin_off + place), 8u, use + 1u);
        }
    }

    /* THE REGISTERS, POSITIONALLY (bit-map.md — the positional
     * law): rdi=band, rsi=band_len, the argv words in order into
     * rdx, rcx, r8, r9; the scratch out-pointer rides the NEXT
     * slot — the register the value words did not take, the
     * SysV stack slot when all four carry words. The inout
     * cell's address crosses where the shape named it (the argv
     * word IS the cell's address). The 7-word signature lets
     * the C compiler place every argument by its own ABI law —
     * the runner plants the words, the compiler the bytes. */
    uint64_t answer = 0u;
    {
        void *page = 0;
        if (ctx_page_of(band, bin_off, &bin, bin_id, ctx, &page) != 0) {
            return -1;
        }
        uint8_t *dst = (uint8_t *)page;
        if (inout_pos != 0u) {
            words[inout_pos - 1u] = (uint64_t)(uintptr_t)&inout_cell;
        }
        uint64_t args7[7] = {0u, 0u, 0u, 0u, 0u, 0u, 0u};
        args7[0] = (uint64_t)(uintptr_t)band;
        args7[1] = (uint64_t)band_len;
        for (uint64_t i = 0u; i < argv_count; ++i) {
            args7[2u + i] = words[i];
        }
        args7[2u + argv_count] = (uint64_t)(uintptr_t)scratch;
        union {
            void *data;
            pymergetic_rxf_intrinsic_flow_door6_t fn;
        } cast;
        cast.data = (void *)(dst + (size_t)entry);
        answer = cast.fn(args7[0], args7[1], args7[2], args7[3], args7[4], args7[5], args7[6]);
    }

    /* unpin: code.use.count -1 on the way back */
    {
        uint8_t bc7 = pymergetic_rxf_intrinsic_core_caps_get(&bin.header, 7u);
        if ((bc7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT) != 0u &&
            pymergetic_rxf_intrinsic_core_word_place(
                &bin, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, &place) == 0) {
            uint64_t use = pymergetic_rxf_intrinsic_core_word_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, bin_off + place), 8u);
            pymergetic_rxf_intrinsic_core_word_write(
                pymergetic_rxf_intrinsic_core_ptr_add_mut(band, bin_off + place), 8u,
                (use != 0u) ? use - 1u : 0u);
        }
    }

    /* the write-back: the mutated word lands in its value object */
    if (inout_pos != 0u) {
        if (pymergetic_rxf_intrinsic_flow_value_word_write(band, band_len, inout_id, inout_cell) !=
            0) {
            return -1;
        }
    }

    /* the answer: rax or Scratch[0] (a nonzero rax under answer
     * 1 REFUSES the call — the same refusal any refused hop
     * answers) */
    if (answer_map != 0u) {
        if (answer != 0u) {
            return -1; /* the door refused: the run ends with the word */
        }
        *out_answer = scratch[0];
        return 0;
    }
    *out_answer = answer;
    return 0;
}

/* THE COMPOSED HEAT (T1 — run.h): +1 on the Impl's code.use.
 * count word, MONOTONIC (never unpinned — the heat the promotion
 * driver reads; the Binary's +1/-1 pin pair is a holder count,
 * this word is a run count). A MISSING word is not an error —
 * the older bands keep their answers, no heat is counted. */
static void tier_heat_impl(uint8_t *band, const pymergetic_rxf_intrinsic_core_layout_t *impl,
                           size_t impl_off) {
    uint8_t c7 = pymergetic_rxf_intrinsic_core_caps_get(&impl->header, 7u);
    if ((c7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT) == 0u) {
        return;
    }
    size_t place = 0u;
    if (pymergetic_rxf_intrinsic_core_word_place(
            impl, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, &place) != 0) {
        return;
    }
    uint64_t use = pymergetic_rxf_intrinsic_core_word_read(
        pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + place), 8u);
    pymergetic_rxf_intrinsic_core_word_write(
        pymergetic_rxf_intrinsic_core_ptr_add_mut(band, impl_off + place), 8u, use + 1u);
}
/* THE NATIVE ENTRY (run.h — T1): the machine signature the tier
 * emit lays. band/band_len/impl_off/arch_id ride the SysV
 * argument registers; ctx is the promoted call's own room (the
 * bridge reads its caches through it). Answers the run's last
 * word. */
typedef uint64_t (*pymergetic_rxf_intrinsic_flow_native_t)(const uint8_t *band, size_t band_len,
                                                           size_t impl_off, uint64_t arch_id,
                                                           void *ctx);

/* ROUND T2 — THE ARGV BIND, LIFTED: the words a caller hands a
 * composed callee cross through the CALLEE'S param frames — the
 * frames hang under the callee Face's STREAM edition (the ring
 * member without a binary pair: a promoted Impl carries none,
 * its body is the binary). The walk resolves the stream edition
 * (head, then prev — the newest is head->prev; 32 hops' cap) and
 * writes min(hold.inst.count, argc) words, skipping the reserved
 * recursion/status pair and the unnamed translator temps —
 * native_call's own law, spelled once for the two callers T2
 * names: the stream->native call (run_walk) and the promoted
 * body's bridge (tier_bridge). */
static int composed_argv_bind(uint8_t *band, size_t band_len,
                              pymergetic_rxf_intrinsic_flow_ctx_t *runctx, uint64_t face_id,
                              const uint64_t *argv, uint64_t argc) {
    /* the frames' owner: the stream edition of the Face's ring */
    size_t frames_impl_off = 0u;
    int have_frames = 0;
    {
        size_t face_off = 0u;
        if (ctx_lookup(band, band_len, runctx, face_id, &face_off) == 0) {
            pymergetic_rxf_intrinsic_core_layout_t face;
            if (ctx_layout(band, face_off, runctx, &face) == 0) {
                uint8_t fc4 = pymergetic_rxf_intrinsic_core_caps_get(&face.header, 4u);
                if ((fc4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD) != 0u) {
                    size_t hplace = 0u;
                    if (pymergetic_rxf_intrinsic_core_word_place(
                            &face, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD,
                            &hplace) == 0) {
                        uint64_t head_id = pymergetic_rxf_intrinsic_core_word_read(
                            pymergetic_rxf_intrinsic_core_ptr_add(band, face_off + hplace), 8u);
                        /* the ring walk: head, then prev (the ring's
                         * newest), then prev again — find the Impl
                         * with NO binary pair; give up after 32
                         * hops (a malformed ring is not this
                         * door's business to fix) */
                        uint64_t cur_id = head_id;
                        for (unsigned hop = 0u; hop < 32u && cur_id != 0u; ++hop) {
                            size_t cur_off = 0u;
                            if (ctx_lookup(band, band_len, runctx, cur_id, &cur_off) != 0) {
                                break;
                            }
                            pymergetic_rxf_intrinsic_core_layout_t clay;
                            if (ctx_layout(band, cur_off, runctx, &clay) != 0) {
                                break;
                            }
                            uint8_t cc7 = pymergetic_rxf_intrinsic_core_caps_get(&clay.header, 7u);
                            if ((cc7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT) == 0u &&
                                clay.payload_bytes >= 8u && (clay.payload_bytes & 7u) == 0u) {
                                frames_impl_off = cur_off; /* the stream edition */
                                have_frames = 1;
                                break;
                            }
                            size_t pplace = 0u;
                            if (pymergetic_rxf_intrinsic_core_word_place(
                                    &clay, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV,
                                    &pplace) != 0) {
                                break;
                            }
                            cur_id = pymergetic_rxf_intrinsic_core_word_read(
                                pymergetic_rxf_intrinsic_core_ptr_add(band, cur_off + pplace), 8u);
                        }
                    }
                }
            }
        }
    }
    if (have_frames == 0) {
        return 0; /* no stream edition: no frames to bind — the honest shape */
    }
    pymergetic_rxf_intrinsic_core_layout_t cimpl;
    if (ctx_layout(band, frames_impl_off, runctx, &cimpl) != 0) {
        return -1;
    }
    uint64_t pcount = 0u;
    size_t cplace = 0u;
    if (pymergetic_rxf_intrinsic_core_word_place(
            &cimpl, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_HOLD_INST_COUNT, &cplace) == 0) {
        pcount = pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, frames_impl_off + cplace), 8u);
    }
    if (pcount > argc) {
        pcount = argc;
    }
    if (pcount == 0u) {
        return 0;
    }
    uint64_t fhead = 0u;
    uint64_t fcount = 0u;
    if (pymergetic_rxf_intrinsic_core_word_place(
            &cimpl, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, &cplace) == 0) {
        fhead = pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, frames_impl_off + cplace), 8u);
    }
    if (pymergetic_rxf_intrinsic_core_word_place(
            &cimpl, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, &cplace) == 0) {
        fcount = pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, frames_impl_off + cplace), 8u);
    }
    uint64_t fcur = fhead;
    uint64_t bound = 0u;
    for (uint64_t fi = 0u; fi < fcount && fcur != 0u && bound < pcount; ++fi) {
        size_t foff = 0u;
        if (ctx_lookup(band, band_len, runctx, fcur, &foff) != 0) {
            break;
        }
        pymergetic_rxf_intrinsic_core_layout_t flay;
        if (ctx_layout(band, foff, runctx, &flay) != 0) {
            break;
        }
        uint8_t nbuf[16];
        int is_reserved = 0;
        if (flay.name_bytes == 9u || flay.name_bytes == 6u) {
            int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
                pymergetic_rxf_intrinsic_core_ptr_add(band, foff),
                pymergetic_rxf_intrinsic_core_bytes_name, nbuf, sizeof(nbuf));
            if (got == 9 && nbuf[0] == (uint8_t)'r' && nbuf[1] == (uint8_t)'e' &&
                nbuf[2] == (uint8_t)'c' && nbuf[3] == (uint8_t)'u' && nbuf[4] == (uint8_t)'r' &&
                nbuf[5] == (uint8_t)'s' && nbuf[6] == (uint8_t)'i' && nbuf[7] == (uint8_t)'o' &&
                nbuf[8] == (uint8_t)'n') {
                is_reserved = 1;
            }
            if (got == 6 && nbuf[0] == (uint8_t)'s' && nbuf[1] == (uint8_t)'t' &&
                nbuf[2] == (uint8_t)'a' && nbuf[3] == (uint8_t)'t' && nbuf[4] == (uint8_t)'u' &&
                nbuf[5] == (uint8_t)'s') {
                is_reserved = 1;
            }
        }
        if (flay.name_bytes == 0u) {
            is_reserved = 1; /* a translator temp */
        }
        if (is_reserved) {
            uint64_t nx = 0u;
            if (pymergetic_rxf_intrinsic_core_word_get(
                    pymergetic_rxf_intrinsic_core_ptr_add(band, foff), 3u,
                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &nx) != 0) {
                break;
            }
            fcur = nx;
            continue;
        }
        uint64_t word = 0u;
        if (pymergetic_rxf_intrinsic_flow_value_word(band, band_len, argv[bound], &word) != 0) {
            return -1;
        }
        if (pymergetic_rxf_intrinsic_flow_value_word_write(band, band_len, fcur, word) != 0) {
            return -1;
        }
        ++bound;
        uint64_t nx = 0u;
        if (pymergetic_rxf_intrinsic_core_word_get(
                pymergetic_rxf_intrinsic_core_ptr_add(band, foff), 3u,
                PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &nx) != 0) {
            break;
        }
        fcur = nx;
    }
    return 0;
}

/* ROUND T1 — THE NATIVE CALLEE: a promoted composed Impl runs
 * from another stream's CALL. The argv words cross through the
 * band (the callee's param frames — the same walk the stream
 * callee takes, spelled once here), then the body enters through
 * the operator doors' own mechanics: bind the binary pair, pin,
 * page, call, unpin. The answer lands in the CALL's result
 * object by the caller (the step walk writes it — the promoted
 * body keeps the interpreter's last-word law). */
static int native_run(uint8_t *band, size_t band_len, size_t impl_off, uint64_t arch_id,
                      uint64_t *out_last);
static int native_enter(uint8_t *band, size_t band_len, pymergetic_rxf_intrinsic_flow_ctx_t *nctx,
                        size_t impl_off, uint64_t arch_id, uint64_t *out_last);
/* T2 — the bridge's composed fork runs a stream callee through
 * the runner's own loop; run_loop is defined below the bridge,
 * so the declaration rides here (the C one-pass law) */
static int
run_loop(uint8_t *band, size_t band_len, const uint64_t *steps, size_t steps_words,
         const pymergetic_rxf_intrinsic_core_layout_t *impl, size_t impl_off,
         uint64_t (*answer_for)(uint64_t target, const uint64_t *args, unsigned argc, void *ctx),
         void *ctx, size_t max_steps, uint64_t arch_id, pymergetic_rxf_intrinsic_flow_ran_t *out);
static int native_call(uint8_t *band, size_t band_len, pymergetic_rxf_intrinsic_flow_ctx_t *runctx,
                       uint64_t arch_id, uint64_t face_id, size_t impl_off, const uint64_t *cur,
                       size_t pc, uint64_t argc, uint64_t *out_answer) {
    /* THE ARGV BIND (T2 — the lifted walk): the promoted Impl
     * carries no frames (its body is the binary); the param
     * frames hang under the STREAM edition — composed_argv_bind
     * resolves it and writes the words the interpreter's own
     * argv law spells (the same helper the bridge's composed
     * fork rides). */
    if (composed_argv_bind(band, band_len, runctx, face_id, &cur[pc + 3u], argc) != 0) {
        return -1;
    }
    /* the body's own run: its ctx, its pages, its answer */
    uint64_t last = 0u;
    if (native_run(band, band_len, impl_off, arch_id, &last) != 0) {
        return -1;
    }
    /* the answer lands in the CALL's result object — the stream
     * step's own word — and answers the caller */
    {
        uint64_t result_id = cur[pc + 3u + argc];
        if (pymergetic_rxf_intrinsic_flow_value_word_write(band, band_len, result_id, last) != 0) {
            return -1;
        }
    }
    *out_answer = last;
    return 0;
}

/* THE PROMOTED CALL'S OWN ROOM: the native callee builds its own
 * run context on its stack (the thread law), runs the body,
 * releases the pages. The body's own bridge calls pass THIS ctx
 * back — the caches of one promoted call, never shared. */
static int native_run(uint8_t *band, size_t band_len, size_t impl_off, uint64_t arch_id,
                      uint64_t *out_last) {
    pymergetic_rxf_intrinsic_flow_ctx_t nctx;
    ctx_init(&nctx);
    /* the body's binary pair: bind, pin, page, enter */
    uint64_t last = 0u;
    int rc = native_enter(band, band_len, &nctx, impl_off, arch_id, &last);
    ctx_pages_release(&nctx);
    if (rc != 0) {
        return -1;
    }
    *out_last = last;
    return 0;
}

/* THE PROMOTED BODY'S OWN ENTRY: the binary pair of the Impl
 * names the Binary the promotion laid; the operator doors' own
 * mechanics run it (pin, page, call, unpin). THE SIGNATURE the
 * emitted body carries: (band, band_len, impl_off, arch_id,
 * ctx) — the ctx rides r8 of the entry's registers, the bridge
 * receives it back as its sixth word. */
static int native_enter(uint8_t *band, size_t band_len, pymergetic_rxf_intrinsic_flow_ctx_t *nctx,
                        size_t impl_off, uint64_t arch_id, uint64_t *out_last) {
    pymergetic_rxf_intrinsic_core_layout_t impl;
    if (ctx_layout(band, impl_off, nctx, &impl) != 0) {
        return -1;
    }
    /* the binary pair: the span walk door_bind spells — the
     * promoted Impl IS the live target (no alias hop, its own
     * pair) */
    uint8_t c7 = pymergetic_rxf_intrinsic_core_caps_get(&impl.header, 7u);
    if ((c7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT) == 0u) {
        return -1;
    }
    size_t place = 0u;
    if (pymergetic_rxf_intrinsic_core_word_place(
            &impl, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT, &place) != 0) {
        return -1;
    }
    /* the span (where the pairs stand): the same walk the slot
     * path runs (inherit/field/include skips) */
    size_t pairs_at = 0u;
    uint64_t bcount = 0u;
    {
        pymergetic_rxf_intrinsic_flow_span_entry_t *span = span_find(nctx->bins, 8u, impl_off);
        if (span != 0) {
            pairs_at = span->pairs_at;
            bcount = span->count;
        } else {
            bcount = pymergetic_rxf_intrinsic_core_word_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + place), 8u);
            pairs_at = impl_off + impl.words_start + impl.words_len;
            {
                uint8_t c3 = pymergetic_rxf_intrinsic_core_caps_get(&impl.header, 3u);
                if ((c3 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT) != 0u &&
                    pymergetic_rxf_intrinsic_core_word_place(
                        &impl, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT, &place) ==
                        0) {
                    uint64_t n = pymergetic_rxf_intrinsic_core_word_read(
                        pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + place), 8u);
                    pairs_at += 16u * (size_t)n;
                }
            }
            {
                uint8_t c5 = pymergetic_rxf_intrinsic_core_caps_get(&impl.header, 5u);
                if ((c5 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT) != 0u &&
                    pymergetic_rxf_intrinsic_core_word_place(
                        &impl, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT, &place) ==
                        0) {
                    uint64_t n = pymergetic_rxf_intrinsic_core_word_read(
                        pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + place), 8u);
                    pairs_at += 16u * (size_t)n;
                }
            }
            if ((c7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_INCLUDE_COUNT) != 0u &&
                pymergetic_rxf_intrinsic_core_word_place(
                    &impl, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_INCLUDE_COUNT, &place) == 0) {
                uint64_t n = pymergetic_rxf_intrinsic_core_word_read(
                    pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + place), 8u);
                pairs_at += 8u * (size_t)n;
            }
            span = span_pick(nctx->bins, 8u, &nctx->bin_cursor);
            span->used = 1;
            span->impl_off = impl_off;
            span->pairs_at = pairs_at;
            span->count = bcount;
        }
    }
    /* the arch's pair */
    for (uint64_t i = 0u; i < bcount; ++i) {
        uint64_t arch = pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, pairs_at + 16u * (size_t)i), 8u);
        uint64_t bid = pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, pairs_at + 16u * (size_t)i + 8u), 8u);
        if (arch != arch_id) {
            continue;
        }
        size_t bin_off = 0u;
        if (ctx_lookup(band, band_len, nctx, bid, &bin_off) != 0) {
            return -1;
        }
        pymergetic_rxf_intrinsic_core_layout_t bin;
        if (ctx_layout(band, bin_off, nctx, &bin) != 0) {
            return -1;
        }
        uint8_t bc7 = pymergetic_rxf_intrinsic_core_caps_get(&bin.header, 7u);
        if ((bc7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ENTRY) == 0u) {
            return -1;
        }
        if (pymergetic_rxf_intrinsic_core_word_place(
                &bin, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ENTRY, &place) != 0) {
            return -1;
        }
        uint64_t entry = pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, bin_off + place), 8u);
        /* the Binary's pin (the run's own law: +1 before the
         * jump, -1 after — the Impl's heat is the run-of count
         * the door above already made, never a per-op count) */
        {
            if ((bc7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT) != 0u &&
                pymergetic_rxf_intrinsic_core_word_place(
                    &bin, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, &place) == 0) {
                uint64_t use = pymergetic_rxf_intrinsic_core_word_read(
                    pymergetic_rxf_intrinsic_core_ptr_add(band, bin_off + place), 8u);
                pymergetic_rxf_intrinsic_core_word_write(
                    pymergetic_rxf_intrinsic_core_ptr_add_mut(band, bin_off + place), 8u, use + 1u);
            }
        }
        /* THE ORIGIN: the Binary's code.edition.bind names the
         * Impl the bytes were emitted FROM — its stream words,
         * its alias pairs, its payload offset (the emit's own
         * baked arithmetic). The entry receives THE ORIGIN's
         * offset: the body addresses the band through it. */
        size_t origin_off = impl_off;
        if ((bc7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_EDITION_BIND) != 0u &&
            pymergetic_rxf_intrinsic_core_word_place(
                &bin, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_EDITION_BIND, &place) == 0) {
            uint64_t origin_id = pymergetic_rxf_intrinsic_core_word_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, bin_off + place), 8u);
            if (ctx_lookup(band, band_len, nctx, origin_id, &origin_off) != 0) {
                return -1; /* the origin does not resolve */
            }
        }
        /* the page + the call */
        int rc = -1;
        {
            void *page = 0;
            if (ctx_page_of(band, bin_off, &bin, bid, nctx, &page) == 0) {
                uint8_t *dst = (uint8_t *)page;
                union {
                    void *data;
                    pymergetic_rxf_intrinsic_flow_native_t fn;
                } cast;
                cast.data = (void *)(dst + (size_t)entry);
                *out_last = cast.fn(band, band_len, origin_off, arch_id, nctx);
                rc = 0;
            }
        }
        /* the unpin (the Binary; the Impl's heat pin stays for
         * the caller's next read — the run's own heat count,
         * exactly the stream runner's composed pin) */
        {
            if ((bc7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT) != 0u &&
                pymergetic_rxf_intrinsic_core_word_place(
                    &bin, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, &place) == 0) {
                uint64_t use = pymergetic_rxf_intrinsic_core_word_read(
                    pymergetic_rxf_intrinsic_core_ptr_add(band, bin_off + place), 8u);
                pymergetic_rxf_intrinsic_core_word_write(
                    pymergetic_rxf_intrinsic_core_ptr_add_mut(band, bin_off + place), 8u,
                    (use != 0u) ? use - 1u : 0u);
            }
        }
        return rc;
    }
    return -1; /* no binary for the arch */
}

/* THE TIER BRIDGE (run.h — T1): the emitted body calls this one
 * C door per CALL step. The step's own words live in the band
 * at step_off; the promoted Impl's alias table resolves the slot
 * exactly the way operator_call spells it (the same pin/page/
 * call/unpin mechanics — the promoted body rides the operator
 * doors' own path, nothing new under it). THE ANSWER word comes
 * back in rax and stays there: the interpreter's last-word law
 * keeps it (only a CALL updates the last word; the body's own
 * control flow never clobbers rax). The argv/result words are
 * read from the stream (the ids are move-stable; the words
 * themselves change with every store — read at run time). The
 * ctx_in pointer is the promoted call's OWN run context — the
 * one native_entry built on its stack (the thread law: one
 * context per call, never static). */
static uint64_t tier_bridge(const uint8_t *band_in, size_t band_len, size_t impl_off,
                            uint64_t arch_id, size_t step_off, void *ctx_in) {
    uint8_t *band = (uint8_t *)(uintptr_t)band_in;
    pymergetic_rxf_intrinsic_flow_ctx_t *ctx = (pymergetic_rxf_intrinsic_flow_ctx_t *)ctx_in;
    if (band == 0 || ctx == 0) {
        return 0u;
    }
    /* step_off is the ABSOLUTE place of the step's kind word in
     * the caller's memory (the body computed band + impl +
     * payload_off + 8*pc): read the words straight from it */
    const uint64_t *step = (const uint64_t *)(uintptr_t)step_off;
    uint64_t target = step[1u];
    uint64_t argc = step[2u];
    if (target == 0u || argc > 6u) {
        return 0u; /* the emit's own caps: a malformed step answers 0 */
    }
    /* THE T2 FORK — THE COMPOSED CALLEE: a target past the
     * operator slots names a FACE; the bridge performs the LIVE
     * BIND itself (the law the emit left to the C side): the
     * Face's current is read from the band EVERY call — the
     * re-point law — the argv words cross through the callee's
     * param frames, and the callee runs its own shape (a stream
     * edition through the runner's own loop; a promoted edition
     * through the native entry). The caller's bytes stay the
     * same through any re-point: only the bind moves. */
    if (target > 15u) {
        /* the Face by id (the live bind's own hop, through the
         * promoted call's caches) */
        size_t face_off = 0u;
        if (ctx_lookup(band, band_len, ctx, target, &face_off) != 0) {
            return 0u;
        }
        pymergetic_rxf_intrinsic_core_layout_t face;
        if (ctx_layout(band, face_off, ctx, &face) != 0) {
            return 0u;
        }
        /* version.face.current — READ EVERY CALL (the live bind's
         * law: a re-point between calls changes the callee) */
        uint8_t fc4 = pymergetic_rxf_intrinsic_core_caps_get(&face.header, 4u);
        if ((fc4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT) == 0u) {
            return 0u;
        }
        size_t fplace = 0u;
        if (pymergetic_rxf_intrinsic_core_word_place(
                &face, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, &fplace) != 0) {
            return 0u;
        }
        uint64_t impl_id = pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, face_off + fplace), 8u);
        size_t callee_off = 0u;
        if (ctx_lookup(band, band_len, ctx, impl_id, &callee_off) != 0) {
            return 0u;
        }
        pymergetic_rxf_intrinsic_core_layout_t callee;
        if (ctx_layout(band, callee_off, ctx, &callee) != 0) {
            return 0u;
        }
        /* the argv bind: the callee's param frames take the
         * caller's argument words (composed_argv_bind resolves
         * the stream edition of the ring — the frames hang under
         * it, never under the promoted body) */
        if (composed_argv_bind(band, band_len, ctx, target, step + 3u, argc) != 0) {
            return 0u;
        }
        /* THE CALLEE'S OWN SHAPE: the tier recognition — a binary
         * pair + tier.code.word 1 is the native edition (enter
         * the body); anything else with a word-aligned payload is
         * the stream (the runner's own loop); neither refuses */
        uint64_t answer = 0u;
        {
            uint8_t cc7 = pymergetic_rxf_intrinsic_core_caps_get(&callee.header, 7u);
            uint8_t cc8 = pymergetic_rxf_intrinsic_core_caps_get(&callee.header, 8u);
            int is_native = 0;
            if ((cc7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT) != 0u &&
                (cc8 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_TIER_CODE_WORD) != 0u) {
                size_t tplace = 0u;
                if (pymergetic_rxf_intrinsic_core_word_place(
                        &callee, 8u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_TIER_CODE_WORD, &tplace) ==
                    0) {
                    is_native =
                        pymergetic_rxf_intrinsic_core_word_read(
                            pymergetic_rxf_intrinsic_core_ptr_add(band, callee_off + tplace), 8u) ==
                        1u;
                }
            }
            if (is_native == 0 && (cc7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT) != 0u &&
                (cc8 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_DOOR_ARGV) != 0u) {
                /* ROUND DS — THE DOOR CALLEE: the promoted body's
                 * bridge runs the door through the runner's own
                 * door path — the mirror of run_walk's fork (a
                 * promoted caller also resolves doors; the body's
                 * bytes stay unchanged) */
                if (door_call(band, band_len, ctx, &callee, callee_off, arch_id, step + 3u, argc,
                              &answer) != 0) {
                    return 0u; /* the door refused: the honest answer */
                }
            } else if (is_native) {
                /* the promoted callee: its own room, its own
                 * pages, its own answer (native_run's law) */
                if (native_run(band, band_len, callee_off, arch_id, &answer) != 0) {
                    return 0u;
                }
            } else {
                /* the stream callee: the runner's own loop — a
                 * FRESH run (its own continuation pool and run
                 * context, the thread law), max_steps the door's
                 * own cap, answer_for NULL (a pure composition:
                 * an unresolved target refuses) */
                if (callee.payload_bytes < 8u || (callee.payload_bytes & 7u) != 0u) {
                    return 0u; /* no stream: refused */
                }
                pymergetic_rxf_intrinsic_flow_ran_t ran;
                if (run_loop(band, band_len,
                             (const uint64_t *)pymergetic_rxf_intrinsic_core_ptr_add(
                                 band, callee_off + callee.payload_off),
                             callee.payload_bytes / 8u, &callee, callee_off, 0, 0, 100000u, arch_id,
                             &ran) != 0) {
                    return 0u;
                }
                answer = ran.last_word;
            }
        }
        /* the result word lands in the CALL's result object (the
         * same law the slot path writes) */
        {
            uint64_t result_id = step[3u + argc];
            (void)pymergetic_rxf_intrinsic_flow_value_word_write(band, band_len, result_id, answer);
        }
        return answer;
    }
    uint64_t slot = target;
    /* the promoted Impl's own header walk: the alias table
     * resolves through the Impl the body names (impl_off) */
    pymergetic_rxf_intrinsic_core_layout_t impl;
    if (pymergetic_rxf_intrinsic_core_layout_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off), &impl) != 0) {
        return 0u;
    }
    uint64_t answer = 0u;
    /* the slot call: the CURRENT Impl's alias pair — the same
     * resolution operator_call runs (the bridge's ctx carries
     * its own caches; the promoted call owns them) */
    {
        uint64_t door_impl = 0u;
        if (alias_pair_of(band, &impl, impl_off, slot, ctx, &door_impl) != 0) {
            return 0u;
        }
        size_t bin_off = 0u;
        uint64_t entry = 0u;
        uint64_t bin_id = 0u;
        if (door_bind(band, band_len, ctx, door_impl, arch_id, &bin_off, &entry, &bin_id) != 0) {
            return 0u;
        }
        pymergetic_rxf_intrinsic_core_layout_t bin;
        if (ctx_layout(band, bin_off, ctx, &bin) != 0) {
            return 0u;
        }
        /* the argument resolution per family (operator_call's
         * own law — the argv words name the caller's value
         * objects; the words cross through the band) */
        uint64_t a = 0u;
        uint64_t b = 0u;
        uint64_t c = 0u;
        const uint64_t *argv = step + 3u;
        int ok = 0;
        if (slot <= 10u) {
            if (argc == 2u || argc == 3u) {
                ok = arg_word(band, band_len, ctx, argv[0u], &a) == 0 &&
                     arg_word(band, band_len, ctx, argv[1u], &b) == 0;
            }
        } else if (slot == 11u || slot == 12u) {
            if (argc == 1u || argc == 2u) {
                ok = arg_word(band, band_len, ctx, argv[0u], &a) == 0;
            }
        } else if (slot == 15u) {
            if (argc == 1u) {
                ok = arg_word(band, band_len, ctx, argv[0u], &a) == 0;
            }
        } else if (slot == 13u) {
            size_t at = 0u;
            uint64_t width = 0u;
            if (argc == 2u) {
                ok = field_place(band, band_len, ctx, argv[0u], argv[1u], &at, &width) == 0;
                if (ok) {
                    a = (uint64_t)at;
                    b = width;
                }
            }
        } else if (slot == 14u) {
            size_t at = 0u;
            uint64_t width = 0u;
            if (argc == 3u) {
                ok = field_place(band, band_len, ctx, argv[0u], argv[1u], &at, &width) == 0 &&
                     arg_word(band, band_len, ctx, argv[2u], &c) == 0;
                if (ok) {
                    a = (uint64_t)at;
                    b = width;
                }
            }
        }
        if (!ok) {
            return 0u;
        }
        /* pin the Binary (the operator door's own pin) */
        {
            uint8_t bc7 = pymergetic_rxf_intrinsic_core_caps_get(&bin.header, 7u);
            if ((bc7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT) != 0u) {
                size_t place = 0u;
                if (pymergetic_rxf_intrinsic_core_word_place(
                        &bin, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, &place) == 0) {
                    uint64_t use = pymergetic_rxf_intrinsic_core_word_read(
                        pymergetic_rxf_intrinsic_core_ptr_add(band, bin_off + place), 8u);
                    pymergetic_rxf_intrinsic_core_word_write(
                        pymergetic_rxf_intrinsic_core_ptr_add_mut(band, bin_off + place), 8u,
                        use + 1u);
                }
            }
        }
        /* the page + the call (the operator doors' own law) */
        {
            void *page = 0;
            if (ctx_page_of(band, bin_off, &bin, bin_id, ctx, &page) != 0) {
                return 0u;
            }
            uint8_t *dst = (uint8_t *)page;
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
        }
        /* unpin the Binary */
        {
            uint8_t bc7 = pymergetic_rxf_intrinsic_core_caps_get(&bin.header, 7u);
            if ((bc7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT) != 0u) {
                size_t place = 0u;
                if (pymergetic_rxf_intrinsic_core_word_place(
                        &bin, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, &place) == 0) {
                    uint64_t use = pymergetic_rxf_intrinsic_core_word_read(
                        pymergetic_rxf_intrinsic_core_ptr_add(band, bin_off + place), 8u);
                    pymergetic_rxf_intrinsic_core_word_write(
                        pymergetic_rxf_intrinsic_core_ptr_add_mut(band, bin_off + place), 8u,
                        (use != 0u) ? use - 1u : 0u);
                }
            }
        }
    }
    /* the result word lands in the stream's own result object
     * (the CALL step's law: the answer crosses through the
     * band; the body's rax keeps it too) */
    {
        uint64_t result_id = step[3u + argc];
        (void)pymergetic_rxf_intrinsic_flow_value_word_write(band, band_len, result_id, answer);
    }
    return answer;
}

/* THE TIER COND HELPER (run.h — T1): the condition object's
 * payload word — the emitted body's BRANCH steps call this one
 * door instead of baking the word (the no-bake law: the payload
 * word changes with every store, the id is move-stable) */
static uint64_t tier_cond(const uint8_t *band, size_t band_len, void *ctx, uint64_t cond_id) {
    (void)ctx;
    uint64_t word = 0u;
    if (pymergetic_rxf_intrinsic_flow_value_word(band, band_len, cond_id, &word) != 0) {
        return 0u;
    }
    return word;
}

/* THE RUN'S WALK (P2B split): the loop body over the run context
 * and the pool — both by pointer, both owned by run_loop below,
 * so every exit of this walk funnels through run_loop's single
 * release path (the page cache dies with the run, every exit).
 * The walk keeps run_loop's old shape verbatim: the same stream
 * variables, the same bind order, the same refusal words. */
static int
run_walk(uint8_t *band, size_t band_len, const uint64_t *steps, size_t steps_words,
         const pymergetic_rxf_intrinsic_core_layout_t *impl, size_t impl_off,
         uint64_t (*answer_for)(uint64_t target, const uint64_t *args, unsigned argc, void *ctx),
         void *ctx, size_t max_steps, uint64_t arch_id, pymergetic_rxf_intrinsic_flow_ctx_t *runctx,
         pymergetic_rxf_intrinsic_flow_pool_t *pool, pymergetic_rxf_intrinsic_flow_ran_t *out) {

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
            if (pool->depth == 0u) {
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
            if (live_bind(band, band_len, runctx, target, &callee, &callee_words) == 0) {
                /* ROUND DS — THE DOOR CALLEE: the live bind
                 * answered a DOOR Impl (callee == 0, the words
                 * carry its offset ORed with the door mark): the
                 * runner IS the caller — door_call binds the
                 * Impl's own binary, resolves the argv value
                 * words, plants the registers positionally, and
                 * calls the door's own C ABI. The answer lands in
                 * the CALL's result object by the step walk
                 * below (the same law every callee's answer
                 * follows); a refusal ends the run. No
                 * continuation parks (the door is machine code,
                 * not a stream). */
                if (callee == 0 && (callee_words & PYMERGETIC_RXF_INTRINSIC_FLOW_DOOR_MARK) != 0u) {
                    size_t door_off = callee_words & ~PYMERGETIC_RXF_INTRINSIC_FLOW_DOOR_MARK;
                    pymergetic_rxf_intrinsic_core_layout_t dimpl;
                    if (ctx_layout(band, door_off, runctx, &dimpl) != 0) {
                        return -1;
                    }
                    uint64_t door_answer = 0u;
                    if (door_call(band, band_len, runctx, &dimpl, door_off, arch_id, &cur[pc + 3u],
                                  argc, &door_answer) != 0) {
                        return -1;
                    }
                    pymergetic_rxf_intrinsic_flow_stepped_t one;
                    if (pymergetic_rxf_intrinsic_flow_step(band, band_len, cur, cur_words, pc,
                                                           door_answer, &one) != 0) {
                        return -1;
                    }
                    last = door_answer; /* the answer-word law */
                    ++ran;
                    pc = one.pc;
                    if (one.ended != 0) {
                        if (pool->depth != 0u) {
                            /* the door's answer crosses the pool's
                             * pop like any step that ends a stream */
                            --pool->depth;
                            uint64_t result_id = pool->frames[pool->depth].result_id;
                            if (pymergetic_rxf_intrinsic_flow_value_word_write(
                                    band, band_len, result_id, last) != 0) {
                                return -1;
                            }
                            cur = pool->frames[pool->depth].steps;
                            cur_words = pool->frames[pool->depth].steps_words;
                            pc = pool->frames[pool->depth].pc;
                            cur_impl_lay = pool->frames[pool->depth].impl;
                            cur_impl = &cur_impl_lay;
                            cur_impl_off = pool->frames[pool->depth].impl_off;
                            continue;
                        }
                        out->steps_run = ran;
                        out->ended = 1;
                        out->last_word = last;
                        return 0;
                    }
                    continue;
                }
                /* ROUND T1 — THE NATIVE CALLEE: the live bind
                 * answered a PROMOTED Impl (callee == 0, the
                 * words carry its band offset): the argv words
                 * cross first (the same walk below — the
                 * promoted body reads its params through the
                 * band), then the body runs natively and its
                 * last word lands in the result object; the
                 * caller's stream never parks a continuation for
                 * it (the body has none — the emit's cut). */
                if (callee == 0) {
                    /* the argv bind: the promoted Impl's param
                     * frames take the caller's argument words —
                     * the same walk the stream callee takes. The
                     * Impl the caller must bind lives at
                     * callee_words (live_bind's answer for the
                     * native shape) */
                    uint64_t native_answer = 0u;
                    if (native_call(band, band_len, runctx, arch_id, target, callee_words, cur, pc,
                                    (uint64_t)argc, &native_answer) != 0) {
                        return -1;
                    }
                    /* the step walk writes the answer into the
                     * result object (the CALL step's own law —
                     * the same word native_call already landed)
                     * and advances the pc */
                    pymergetic_rxf_intrinsic_flow_stepped_t one;
                    if (pymergetic_rxf_intrinsic_flow_step(band, band_len, cur, cur_words, pc,
                                                           native_answer, &one) != 0) {
                        return -1;
                    }
                    last = native_answer; /* the answer-word law:
                                           * the native call IS
                                           * the last word */
                    ++ran;
                    pc = one.pc;
                    continue;
                }
                /* THE POOL TAKE (P2B — the header comment's law):
                 * a composed call parks on a REUSABLE frame — a
                 * take below the high-water mark lands on a frame
                 * an earlier call already used; only a take AT the
                 * mark reaches fresh storage, and the mark grows
                 * with it. The depth cap keeps its exact round-12
                 * refusal word. */
                if (pool->depth >= PYMERGETIC_RXF_INTRINSIC_FLOW_MAX_CONTINUATIONS) {
                    return -1; /* the continuation depth cap */
                }
                pool->frames[pool->depth].steps = cur;
                pool->frames[pool->depth].steps_words = cur_words;
                pool->frames[pool->depth].pc = pc + 4u + argc;
                pool->frames[pool->depth].result_id = cur[pc + 3u + argc];
                pool->frames[pool->depth].impl = cur_impl_lay;
                pool->frames[pool->depth].impl_off = cur_impl_off;
                ++pool->depth;
                if (pool->depth > pool->hwm) {
                    pool->hwm = pool->depth; /* the fresh-frame mark */
                }
                /* THE ARGV BIND (T2 — the lifted walk): the callee's
                 * param frames take the caller's argument words.
                 * composed_argv_bind resolves the frames' OWNER —
                 * the callee ring's member WITHOUT a binary pair
                 * (the stream edition; a promoted Impl carries
                 * none, its body is the binary — and an edition
                 * laid by edition.make carries no frames at all:
                 * the frames hang under the ring's oldest member,
                 * the lowering's own Impl) — and writes min(
                 * hold.inst.count, argc) words, skipping the
                 * reserved pair. The SAME helper the bridge's
                 * composed fork rides (T1's inline walk had a
                 * latent flaw: it bound the CURRENT Impl's frames,
                 * which a frame-less hot edition makes a no-op —
                 * the round-16 tests masked it by hand-binding). */
                if (composed_argv_bind(band, band_len, runctx, target, &cur[pc + 3u], argc) != 0) {
                    return -1;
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
                    if (ctx_lookup(band, band_len, runctx, target, &face_off) == 0) {
                        pymergetic_rxf_intrinsic_core_layout_t face;
                        if (ctx_layout(band, face_off, runctx, &face) == 0) {
                            uint8_t c4 = pymergetic_rxf_intrinsic_core_caps_get(&face.header, 4u);
                            if ((c4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT) !=
                                0u) {
                                size_t place = 0u;
                                if (pymergetic_rxf_intrinsic_core_word_place(
                                        &face, 4u,
                                        PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT,
                                        &place) == 0) {
                                    uint64_t impl_id = pymergetic_rxf_intrinsic_core_word_read(
                                        pymergetic_rxf_intrinsic_core_ptr_add(band,
                                                                              face_off + place),
                                        8u);
                                    size_t callee_impl_off = 0u;
                                    if (ctx_lookup(band, band_len, runctx, impl_id,
                                                   &callee_impl_off) == 0) {
                                        if (ctx_layout(band, callee_impl_off, runctx,
                                                       &cur_impl_lay) == 0) {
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
                if (operator_call(band, band_len, cur_impl, cur_impl_off, target, arch_id,
                                  &cur[pc + 3u], argc, runctx, &slot_answer) == 0) {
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
        if (pymergetic_rxf_intrinsic_flow_step(band, band_len, cur, cur_words, pc, answer, &one) !=
            0) {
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
            if (pool->depth != 0u) {
                /* RETURN: pop the continuation — THE POOL GIVE
                 * (P2B): the frame returns to the pool and the
                 * next composed call takes it again (repeated
                 * calls reuse pool storage; the pop only drops
                 * the depth, the slot stays warm). The callee's
                 * answer word lands in the caller's result object
                 * and the caller's loop resumes at its pc. */
                --pool->depth;
                uint64_t result_id = pool->frames[pool->depth].result_id;
                if (pymergetic_rxf_intrinsic_flow_value_word_write(band, band_len, result_id,
                                                                   last) != 0) {
                    return -1;
                }
                cur = pool->frames[pool->depth].steps;
                cur_words = pool->frames[pool->depth].steps_words;
                pc = pool->frames[pool->depth].pc;
                /* restore the caller's Impl (the parked layout) */
                cur_impl_lay = pool->frames[pool->depth].impl;
                cur_impl = &cur_impl_lay;
                cur_impl_off = pool->frames[pool->depth].impl_off;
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

/* THE RUN LOOP (P2B shape): the run's own room — the continuation
 * pool (STACK, this frame: a run's frames never outlive it, the
 * same thread law the caches keep) and the run context. The walk
 * runs; the SINGLE exit path below releases the page cache after
 * it — every cached page dies with the run, no exit skips the
 * walk (the header comment's lifetime law). The pool needs no
 * release: its frames are this frame's own storage. */
static int
run_loop(uint8_t *band, size_t band_len, const uint64_t *steps, size_t steps_words,
         const pymergetic_rxf_intrinsic_core_layout_t *impl, size_t impl_off,
         uint64_t (*answer_for)(uint64_t target, const uint64_t *args, unsigned argc, void *ctx),
         void *ctx, size_t max_steps, uint64_t arch_id, pymergetic_rxf_intrinsic_flow_ran_t *out) {
    pymergetic_rxf_intrinsic_flow_ctx_t runctx;
    ctx_init(&runctx);
    pymergetic_rxf_intrinsic_flow_pool_t pool;
    pool.depth = 0u;
    pool.hwm = 0u;
    int rc = run_walk(band, band_len, steps, steps_words, impl, impl_off, answer_for, ctx,
                      max_steps, arch_id, &runctx, &pool, out);
    ctx_pages_release(&runctx);
    return rc;
}

int pymergetic_rxf_intrinsic_flow_run(
    uint8_t *band, size_t band_len, const uint64_t *steps, size_t steps_words,
    uint64_t (*answer_for)(uint64_t target, const uint64_t *args, unsigned argc, void *ctx),
    void *ctx, size_t max_steps, pymergetic_rxf_intrinsic_flow_ran_t *out) {
    /* a bare stream: no top-level Impl, the x86_64 arch (the
     * seed's first arch; the band's arch objects are the later
     * wiring) */
    return run_loop(band, band_len, steps, steps_words, 0, 0u, answer_for, ctx, max_steps, 40u,
                    out);
}

int pymergetic_rxf_intrinsic_flow_run_arch(
    uint8_t *band, size_t band_len, const uint64_t *steps, size_t steps_words,
    uint64_t (*answer_for)(uint64_t target, const uint64_t *args, unsigned argc, void *ctx),
    void *ctx, size_t max_steps, uint64_t arch_id, pymergetic_rxf_intrinsic_flow_ran_t *out) {
    return run_loop(band, band_len, steps, steps_words, 0, 0u, answer_for, ctx, max_steps, arch_id,
                    out);
}

int pymergetic_rxf_intrinsic_flow_run_of(
    uint8_t *band, size_t band_len, uint64_t impl_id,
    uint64_t (*answer_for)(uint64_t target, const uint64_t *args, unsigned argc, void *ctx),
    void *ctx, size_t max_steps, uint64_t arch_id, pymergetic_rxf_intrinsic_flow_ran_t *out) {
    /* THE LOWERED-PROGRAM DOOR: the Impl's payload IS the stream,
     * its alias table IS the top-level table — a whole lowered
     * .rx function runs from the band through this one hop.
     *
     * ROUND T1 — THE TIER: an Impl that ALSO carries a binary
     * pair for the arch with tier.code.word 1 is the promoted
     * native edition — the run enters the body directly (the
     * argv already landed in the param frames: the caller bound
     * them before the call). */
    size_t impl_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, impl_id, &impl_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t impl;
    if (pymergetic_rxf_intrinsic_core_layout_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off), &impl) != 0) {
        return -1;
    }
    /* the tier recognition: a binary pair + tier word 1 -> the
     * native run (the promoted Impl carries NO stream — its body
     * is the binary; the tier word tells the two apart) */
    {
        uint8_t c7 = pymergetic_rxf_intrinsic_core_caps_get(&impl.header, 7u);
        uint8_t c8 = pymergetic_rxf_intrinsic_core_caps_get(&impl.header, 8u);
        int has_binary = (c7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT) != 0;
        if (has_binary && (c8 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_TIER_CODE_WORD) != 0u) {
            size_t place = 0u;
            if (pymergetic_rxf_intrinsic_core_word_place(
                    &impl, 8u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_TIER_CODE_WORD, &place) == 0) {
                uint64_t tier = pymergetic_rxf_intrinsic_core_word_read(
                    pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + place), 8u);
                if (tier == 1u) {
                    uint64_t last = 0u;
                    if (native_run(band, band_len, impl_off, arch_id, &last) != 0) {
                        return -1;
                    }
                    out->steps_run = 0u; /* the body's own steps are
                                          * not the stream's steps */
                    out->ended = 1;
                    out->last_word = last;
                    return 0;
                }
            }
        }
    }
    if (impl.payload_bytes < 8u || (impl.payload_bytes & 7u) != 0u) {
        return -1; /* no stream: refused */
    }
    const uint64_t *steps =
        (const uint64_t *)pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + impl.payload_off);
    /* ROUND T1 — THE HEAT (run.h): +1 on the Impl's code.use.
     * count — a MONOTONIC run count, never unpinned (the pin
     * law's +1/-1 pair is the BINARY's, a holder count; the
     * composed Impl's word is the HEAT the promotion driver
     * reads — use.md's word, the tier's policy reading). The
     * count rides every run_of of a composed body: cheap, the
     * layout is already in hand. */
    tier_heat_impl(band, &impl, impl_off);
    return run_loop(band, band_len, steps, impl.payload_bytes / 8u, &impl, impl_off, answer_for,
                    ctx, max_steps, arch_id, out);
}

/* ------------------------------------------------------------------ */
/* ROUND T1 — THE PROMOTION DRIVER (flow.md — The tier)                */
/* ------------------------------------------------------------------ */

int pymergetic_rxf_intrinsic_flow_promote(uint8_t *band, size_t band_len, size_t *io_frontier,
                                          uint64_t face_id, uint64_t arch_id,
                                          pymergetic_rxf_intrinsic_flow_promoted_t *out) {
    /* the Face by id */
    size_t face_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, face_id, &face_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t face;
    if (pymergetic_rxf_intrinsic_core_layout_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, face_off), &face) != 0) {
        return -1;
    }
    /* current names the live Impl */
    uint8_t c4 = pymergetic_rxf_intrinsic_core_caps_get(&face.header, 4u);
    if ((c4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT) == 0u) {
        return -1;
    }
    size_t place = 0u;
    if (pymergetic_rxf_intrinsic_core_word_place(
            &face, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, &place) != 0) {
        return -1;
    }
    uint64_t impl_id = pymergetic_rxf_intrinsic_core_word_read(
        pymergetic_rxf_intrinsic_core_ptr_add(band, face_off + place), 8u);
    size_t impl_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, impl_id, &impl_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t impl;
    if (pymergetic_rxf_intrinsic_core_layout_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off), &impl) != 0) {
        return -1;
    }

    /* THE HEAT CHECKS (T2 — the auto policy): a hot composed
     * body —
     *   - code.use.count >= PROMOTE_HEAT (the runner's pin counted
     *     the runs; AUTO NEVER BYPASSES HEAT — tier word 2 names
     *     who may pull the trigger, not a shorter fuse)
     *   - a word-aligned payload (the stream)
     *   - no binary pair yet (the re-promote guard: a promoted
     *     or intrinsic Impl refuses)
     *   - the tier word: 1 refuses (the ALREADY-NATIVE mark —
     *     the driver never re-promotes); 0/absent or 2 proceeds
     *     (0/absent: the stream; 2: AUTO — the driver's pass may
     *     fire without an explicit caller's intent, flow.md —
     *     The tier.code.word values)
     */
    uint8_t c7 = pymergetic_rxf_intrinsic_core_caps_get(&impl.header, 7u);
    uint8_t c8 = pymergetic_rxf_intrinsic_core_caps_get(&impl.header, 8u);
    if ((c7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT) == 0u) {
        return -1; /* no heat word: the band never counted this Impl */
    }
    size_t use_place = 0u;
    if (pymergetic_rxf_intrinsic_core_word_place(
            &impl, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, &use_place) != 0) {
        return -1;
    }
    uint64_t heat = pymergetic_rxf_intrinsic_core_word_read(
        pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + use_place), 8u);
    if (heat < (uint64_t)PYMERGETIC_RXF_INTRINSIC_FLOW_PROMOTE_HEAT) {
        return -1; /* not hot: the driver is a policy door, the law stays */
    }
    if ((c7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT) != 0u) {
        return -1; /* already carries a binary: promoted or intrinsic */
    }
    if (impl.payload_bytes < 8u || (impl.payload_bytes & 7u) != 0u) {
        return -1; /* no stream: nothing to emit */
    }
    if ((c8 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_TIER_CODE_WORD) != 0u) {
        size_t tplace = 0u;
        if (pymergetic_rxf_intrinsic_core_word_place(
                &impl, 8u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_TIER_CODE_WORD, &tplace) == 0) {
            if (pymergetic_rxf_intrinsic_core_word_read(
                    pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + tplace), 8u) == 1u) {
                return -1; /* tier word 1: the ALREADY-NATIVE mark — the driver refuses */
            }
        }
    }
    /* THE ARCH LAW (ROUND S6 — the emit reads the name): the
     * promote resolves the arch id to its object's NAME before
     * anything is laid (compiler/emit.h —
     * emit_target_of_arch: the flat identity walk, the name
     * decides; the seed's 40/41 are mint answers). The
     * stream-emit owns three back ends — x86_64 (T1/T2),
     * aarch64 (T3) and wasm32 (W3 — the module arm: the Binary's
     * payload is a WASM module, the seat's runtime resolves the
     * export); a name with no stream-emit back end refuses HERE,
     * before anything is laid; an unknown name or a nameless
     * arch object refuses with the word. */
    {
        uint8_t arch_name[64];
        size_t arch_name_len = 0u;
        int target = pymergetic_rxf_intrinsic_compiler_emit_target_of_arch(
            band, band_len, arch_id, arch_name, sizeof(arch_name), &arch_name_len);
        if (target != (int)PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_X86_64 &&
            target != (int)PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_AARCH64 &&
            target != (int)PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_WASM32) {
            return -1; /* the arch has no stream-emit back end */
        }
    }

    /* THE EMIT: the stream -> the arch's bytes (compiler/tier.h —
     * the arch fork) */
    pymergetic_rxf_intrinsic_compiler_tier_emitted_t em;
    if (pymergetic_rxf_intrinsic_compiler_tier_emit_arch(band, band_len, impl_off, arch_id,
                                                         tier_bridge, tier_cond, &em) != 0) {
        return -1;
    }

    /* THE ALIAS PAIRS: the stream's operator slots resolve
     * through ITS alias table — the promoted body calls the same
     * slots, so the native edition carries the SAME pairs (the
     * copy is honest: the pairs are words, the door reads them
     * off whichever Impl runs the body). The span walk below is
     * the same arithmetic alias_span_of spells. */
    uint8_t alias_pairs_copy[16u * 16u];
    size_t alias_bytes = 0u;
    unsigned nalias = 0u;
    {
        uint8_t ic7 = pymergetic_rxf_intrinsic_core_caps_get(&impl.header, 7u);
        size_t aplace = 0u;
        if ((ic7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_ALIAS_COUNT) != 0u &&
            pymergetic_rxf_intrinsic_core_word_place(
                &impl, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_ALIAS_COUNT, &aplace) == 0) {
            uint64_t count = pymergetic_rxf_intrinsic_core_word_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + aplace), 8u);
            /* the span: after the last word, behind inherit/field
             * pairs, include ids and BINARY pairs — the hot Impl
             * carries none of those (a composed body); the walk
             * still spells the full law */
            size_t pairs_at = impl_off + impl.words_start + impl.words_len;
            {
                uint8_t ic3 = pymergetic_rxf_intrinsic_core_caps_get(&impl.header, 3u);
                if ((ic3 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT) != 0u &&
                    pymergetic_rxf_intrinsic_core_word_place(
                        &impl, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT,
                        &aplace) == 0) {
                    uint64_t n = pymergetic_rxf_intrinsic_core_word_read(
                        pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + aplace), 8u);
                    pairs_at += 16u * (size_t)n;
                }
            }
            {
                uint8_t ic5 = pymergetic_rxf_intrinsic_core_caps_get(&impl.header, 5u);
                if ((ic5 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT) != 0u &&
                    pymergetic_rxf_intrinsic_core_word_place(
                        &impl, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT, &aplace) ==
                        0) {
                    uint64_t n = pymergetic_rxf_intrinsic_core_word_read(
                        pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + aplace), 8u);
                    pairs_at += 16u * (size_t)n;
                }
            }
            if ((ic7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_INCLUDE_COUNT) != 0u &&
                pymergetic_rxf_intrinsic_core_word_place(
                    &impl, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_INCLUDE_COUNT, &aplace) == 0) {
                uint64_t n = pymergetic_rxf_intrinsic_core_word_read(
                    pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off + aplace), 8u);
                pairs_at += 8u * (size_t)n;
            }
            if (count > 16u || pairs_at + 16u * (size_t)count > band_len) {
                return -1; /* the honest cap: the tour's tables */
            }
            for (uint64_t i = 0u; i < count; ++i) {
                for (unsigned b = 0u; b < 16u; ++b) {
                    alias_pairs_copy[alias_bytes + b] = *pymergetic_rxf_intrinsic_core_ptr_add(
                        band, pairs_at + 16u * (size_t)i + (size_t)b);
                }
                alias_bytes += 16u;
                ++nalias;
            }
        }
    }

    /* THE LAY: a Binary carrying the bytes, then the new Impl
     * (edition.make with the pair list), then the current move */
    uint64_t bin_id = 0u;
    if (pymergetic_rxf_intrinsic_index_mint(band, band_len, &bin_id) != 0) {
        return -1;
    }
    {
        /* the Binary: identity, arch/entry/use/edition words, the
         * bytes as payload — core.make the same way the tests lay
         * the op doors' binaries */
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
        unsigned w = 0u;
        spec.words[w].caps_k = 2u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
        spec.words[w].value = bin_id;
        ++w;
        spec.words[w].caps_k = 7u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ARCH;
        spec.words[w].value = arch_id;
        ++w;
        spec.words[w].caps_k = 7u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ENTRY;
        spec.words[w].value = (uint64_t)em.entry;
        ++w;
        spec.words[w].caps_k = 7u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT;
        spec.words[w].value = 0u;
        ++w;
        /* code.edition.bind: the Impl the bytes were emitted FROM —
         * the ORIGIN the body addresses at run time (its stream
         * bytes, its alias pairs; code.md: every Binary names the
         * Impl back) */
        spec.words[w].caps_k = 7u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_EDITION_BIND;
        spec.words[w].value = impl_id;
        ++w;
        spec.nwords = w;
        spec.pairs = 0;
        spec.pairs_bytes = 0u;
        spec.len.payload = em.code;
        spec.len.payload_bytes = em.code_len;
        spec.len.payload_long = 1u;
        uint8_t obj[8192];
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
        size_t bin_off = 0u;
        if (pymergetic_rxf_intrinsic_band_write(band, band_len, io_frontier, obj, obj_len,
                                                &bin_off) != 0) {
            return -1;
        }
        out->binary_id = bin_id;
        out->binary_off = bin_off;
    }
    /* the new Impl: edition.make with the binary pair + the tier
     * word 1 + use.count 0 + the stream's alias pairs */
    {
        /* the pair list: the binary pair, then the alias pairs
         * (bit-map.md: after the last word, in bit order — the
         * binary pairs first, then the alias pairs) */
        uint8_t pairs[16u + 16u * 16u];
        size_t pairs_bytes = 0u;
        pymergetic_rxf_intrinsic_core_word_write(pairs + pairs_bytes, 8u, arch_id);
        pairs_bytes += 8u;
        pymergetic_rxf_intrinsic_core_word_write(pairs + pairs_bytes, 8u, bin_id);
        pairs_bytes += 8u;
        for (size_t i = 0u; i < alias_bytes; ++i) {
            pairs[pairs_bytes + i] = alias_pairs_copy[i];
        }
        pairs_bytes += alias_bytes;
        /* the extra words: binary.count 1, alias.count nalias,
         * tier.code.word 1, use.count 0 — the count words ride the
         * spec, the pairs ride the pair list (edition.make's T1
         * growth) */
        uint64_t extra[12];
        unsigned nextra = 0u;
        extra[nextra * 3u + 0u] = 7u;
        extra[nextra * 3u + 1u] = (uint64_t)PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT;
        extra[nextra * 3u + 2u] = 1u;
        ++nextra;
        extra[nextra * 3u + 0u] = 7u;
        extra[nextra * 3u + 1u] = (uint64_t)PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_ALIAS_COUNT;
        extra[nextra * 3u + 2u] = (uint64_t)nalias;
        ++nextra;
        extra[nextra * 3u + 0u] = 7u;
        extra[nextra * 3u + 1u] = (uint64_t)PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT;
        extra[nextra * 3u + 2u] = 0u;
        ++nextra;
        extra[nextra * 3u + 0u] = 8u;
        extra[nextra * 3u + 1u] = (uint64_t)PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_TIER_CODE_WORD;
        extra[nextra * 3u + 2u] = 1u;
        ++nextra;
        pymergetic_rxf_intrinsic_edition_made_t made;
        if (pymergetic_rxf_intrinsic_edition_make(band, band_len, io_frontier, face_id, extra,
                                                  nextra, 0, 0u, pairs, pairs_bytes, &made) != 0) {
            return -1;
        }
        out->impl_id = made.impl_id;
        out->impl_off = made.impl_off;
    }
    /* THE CURRENT MOVE: the Face's live bind swings — the next
     * call enters the promoted body (the seamless switch) */
    if (pymergetic_rxf_intrinsic_edition_move(band, band_len, face_id, out->impl_id) != 0) {
        return -1;
    }
    out->frontier = *io_frontier;
    return 0;
}
