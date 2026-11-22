/* The core on bytes nobody chose: random bytes, random forms, random arenas and
 * arenas with damaged objects.
 *
 * Every buffer is allocated with exactly the size the core is told it may look
 * at, so under the address sanitizer a single byte read or written past it is
 * an error, and the undefined-behaviour sanitizer watches the shifts and the
 * conversions. What the core answers is checked against the laws it keeps:
 * an object it accepts lies inside the bytes it was given, on the grid of 8,
 * and what a form describes is what the layout reads. The root is the arena's
 * own account of itself (its limit is the memory), so it is never damaged. */

#include "pymergetic/rxf/arena/__init__.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint64_t state = UINT64_C(88172645463325252);

static uint64_t rnd(void) {
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

static uint64_t below(uint64_t n) {
    return rnd() % n;
}

#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            fprintf(stderr, "check failed: %s (%s:%d)\n", #cond, __FILE__, __LINE__); \
            return 1;                                                            \
        }                                                                        \
    } while (0)

/* ---- random bytes ------------------------------------------------------------------------- */

static int fuzz_layout(void) {
    for (int round = 0; round < 50000; round++) {
        const size_t n = (size_t)below(64);
        uint8_t *bytes = malloc(n ? n : 1);
        CHECK(bytes != NULL);
        for (size_t i = 0; i < n; i++) {
            bytes[i] = (uint8_t)rnd();
        }
        /* the gate is mostly an anchor, and the caps mostly the shapes that are allowed */
        if (n > 0 && below(10) < 8) {
            bytes[0] |= 1;
        }
        if (n > 1 && below(10) < 6) {
            bytes[1] &= (uint8_t)(0xF0u | (1u << below(4)));
        }
        pymergetic_rxf_object_layout_t layout;
        const int32_t status = pymergetic_rxf_object_layout((const pymergetic_rxf_object_t *)bytes, n, -1, &layout);
        if (status == pymergetic_rxf_object_status_ok) {
            CHECK(layout.size >= 8 && layout.size <= n && layout.size % 8 == 0);
            CHECK(layout.words_at <= layout.context_at && layout.context_at <= layout.payload_at);
            CHECK(layout.payload_at <= layout.name_at && layout.name_at + layout.name_len <= layout.size);
            CHECK(layout.payload_at + layout.payload_len <= layout.name_at);
            CHECK(layout.words_at + 8u * pymergetic_rxf_object_popcount64(layout.words_mask)
                  == layout.context_at);
            /* the walk of the words stays inside the object */
            for (unsigned role = 0; role < pymergetic_rxf_object_role_limit; role++) {
                const uint64_t at = pymergetic_rxf_object_word_offset(&layout, role);
                CHECK(at == 0 || (at >= layout.words_at && at + 8 <= layout.context_at));
            }
        } else {
            CHECK(status >= pymergetic_rxf_object_status_cut && status <= pymergetic_rxf_object_status_length);
        }
        free(bytes);
    }
    return 0;
}

/* ---- random forms ------------------------------------------------------------------------- */

static int fuzz_forms(void) {
    for (int round = 0; round < 17000; round++) {
        pymergetic_rxf_object_form_t form;
        pymergetic_rxf_object_form_init(&form);
        for (unsigned role = 0; role < pymergetic_rxf_object_role_limit; role++) {
            if (below(3) == 0) {
                pymergetic_rxf_object_form_word(&form, role);
            }
        }
        if (below(4)) {
            pymergetic_rxf_object_form_type(&form, below(3) ? below(300) : rnd());
        }
        if (below(2)) {
            pymergetic_rxf_object_form_payload(&form, below(3) ? below(40) : below(5000), below(3) == 0 ? (int64_t)below(40) : -1);
        }
        if (below(2)) {
            pymergetic_rxf_object_form_name(&form, (uint8_t)below(256));
        }
        if (below(2)) {
            pymergetic_rxf_object_form_context(&form, (uint8_t)below(256));
        }
        uint64_t size;
        const int32_t status = pymergetic_rxf_object_form_size(&form, &size);
        if (status != pymergetic_rxf_object_status_ok) {
            continue;
        }
        uint8_t *bytes = malloc(size);
        CHECK(bytes != NULL);
        uint64_t made;
        CHECK(pymergetic_rxf_object_form_make(bytes, size, &form, &made) == pymergetic_rxf_object_status_ok);
        CHECK(made == size);
        pymergetic_rxf_object_layout_t layout;
        CHECK(pymergetic_rxf_object_layout((const pymergetic_rxf_object_t *)bytes, size, form.fixed, &layout)
              == pymergetic_rxf_object_status_ok);
        CHECK(layout.size == size && layout.payload_len == form.payload_len);
        CHECK(layout.name_len == form.name_len && layout.context_len == form.context_len);
        for (unsigned role = 0; role < pymergetic_rxf_object_role_limit; role++) {
            /* the weight is a byte of the prefix and no word: the layout says so with its own field */
            const int on = role == pymergetic_rxf_object_word_alloc_weight ? layout.has_weight != 0
                                                                           : pymergetic_rxf_object_word_offset(&layout, role) != 0;
            CHECK(on == (pymergetic_rxf_object_form_has_word(&form, role) != 0));
        }
        /* one byte less is refused, and nothing of the object is written */
        uint8_t *small = malloc(size - 1);
        CHECK(small != NULL);
        CHECK(pymergetic_rxf_object_form_make(small, size - 1, &form, &made) == pymergetic_rxf_object_status_no_space);
        CHECK(pymergetic_rxf_object_layout((const pymergetic_rxf_object_t *)bytes, size - 1, form.fixed, &layout)
              == pymergetic_rxf_object_status_cut);
        free(small);
        free(bytes);
    }
    return 0;
}

/* ---- random arenas ------------------------------------------------------------------------ */

static uint8_t scratch[8192];

/* make a random object under a random holder; the id, or 0 when the arena said no */
static int make_random(uint8_t *band, uint64_t *holders, size_t *holder_count, size_t holder_cap,
                       uint64_t *id, int32_t *status) {
    pymergetic_rxf_arena_spec_t spec;
    pymergetic_rxf_arena_spec_init(&spec);
    spec.forward_type = below(2) ? 1 : 0; /* half of the types need not exist: the others are refused (missing) */
    spec.before = below(4) == 0 ? below(60) : 0; /* in front of a child that may be none of this parent's */
    for (unsigned role = pymergetic_rxf_object_word_ring_parent; role <= pymergetic_rxf_object_word_identity_next;
         role++) {
        pymergetic_rxf_object_form_word(&spec.form, role);
    }
    spec.word[pymergetic_rxf_object_word_ring_parent] = holders[below(*holder_count)];
    const int hold = below(3) == 0;
    if (hold) {
        pymergetic_rxf_object_form_word(&spec.form, pymergetic_rxf_object_word_hold_head);
        pymergetic_rxf_object_form_word(&spec.form, pymergetic_rxf_object_word_hold_count);
    }
    static const unsigned extra[] = {
        pymergetic_rxf_object_word_alloc_weight, pymergetic_rxf_object_word_alloc_span,
        pymergetic_rxf_object_word_magic, pymergetic_rxf_object_word_alloc_reserve,
        pymergetic_rxf_object_word_version_current, pymergetic_rxf_object_word_acl_deny,
        pymergetic_rxf_object_role_ext_first, pymergetic_rxf_object_role_ext_first + 19,
        pymergetic_rxf_object_role_limit - 1,
    };
    for (size_t i = 0; i < sizeof extra / sizeof extra[0]; i++) {
        if (below(4) == 0) {
            pymergetic_rxf_object_form_word(&spec.form, extra[i]);
            spec.word[extra[i]] = rnd();
            if (extra[i] == pymergetic_rxf_object_word_alloc_weight && below(2)) {
                /* a weight that a section can have: the borders of the arena are the objects of the type border */
                spec.word[extra[i]] = 25 * (below(10));
            }
        }
    }
    /* room in front of the object: the reserve of a section (a hole), sometimes on the grid and sometimes not */
    spec.gap = below(5) == 0 ? (below(4) == 0 ? below(100) : 8 * below(20)) : 0;
    if (below(5)) {
        pymergetic_rxf_object_form_type(&spec.form, below(40));
    }
    uint64_t context[8];
    if (below(3) == 0) {
        const uint8_t words = (uint8_t)below(8);
        for (uint8_t i = 0; i < words; i++) {
            context[i] = rnd();
        }
        pymergetic_rxf_object_form_context(&spec.form, words);
        spec.context = context;
    }
    if (below(3) == 0) {
        pymergetic_rxf_object_form_payload(&spec.form, below(300), -1);
        spec.payload = scratch;
    }
    if (below(2)) {
        pymergetic_rxf_object_form_name(&spec.form, (uint8_t)below(40));
        spec.name = scratch;
    }
    *status = pymergetic_rxf_arena_make(band, &spec, id);
    if (*status == pymergetic_rxf_object_status_ok && hold && *holder_count < holder_cap) {
        holders[(*holder_count)++] = *id;
    }
    return 0;
}

/* the walk covers the band exactly, every object is whole, and the holes are the holes the world counts */
static int walk_whole(const uint8_t *band, uint64_t expect_live) {
    uint64_t frontier;
    uint64_t holes_counted;
    CHECK(pymergetic_rxf_arena_world_get(band, pymergetic_rxf_arena_world_frontier, &frontier) == 0);
    CHECK(pymergetic_rxf_arena_world_get(band, pymergetic_rxf_arena_world_hole_count, &holes_counted) == 0);
    uint64_t at = 0;
    uint64_t live = 0;
    uint64_t holes = 0;
    while (at < frontier) {
        pymergetic_rxf_object_layout_t layout;
        CHECK(pymergetic_rxf_arena_layout_at(band, at, &layout) == pymergetic_rxf_object_status_ok);
        CHECK(layout.size > 0 && layout.size % 8 == 0);
        if (pymergetic_rxf_object_word_offset(&layout, pymergetic_rxf_object_word_identity_me) == 0) {
            holes++;
        } else {
            live++;
        }
        at += layout.size;
    }
    CHECK(at == frontier);
    if (live != expect_live || holes != holes_counted) {
        fprintf(stderr, "the walk finds %llu live objects and %llu holes; expected %llu live, the world counts %llu holes\n",
                (unsigned long long)live, (unsigned long long)holes, (unsigned long long)expect_live,
                (unsigned long long)holes_counted);
    }
    CHECK(live == expect_live);
    CHECK(holes == holes_counted);
    return 0;
}

/* one random operation on the arena: a make, a release, a move or a find; the answer has to be one the door gives */
static int operate(uint8_t *band, uint64_t *holders, size_t *holder_count, uint64_t *made, uint64_t *released,
                   uint64_t *known) {
    const uint64_t pick = below(20);
    if (pick < 14) {
        uint64_t id = 0;
        int32_t status;
        make_random(band, holders, holder_count, 64, &id, &status);
        /* missing: its parent or its type is not there (released); invalid: the id of its parent was given
         * again to an object that holds nothing */
        CHECK(status == pymergetic_rxf_object_status_ok || status == pymergetic_rxf_object_status_no_space
              || status == pymergetic_rxf_object_status_missing || status == pymergetic_rxf_object_status_invalid);
        if (status == pymergetic_rxf_object_status_ok) {
            (*made)++;
            CHECK(id != 0);
            if (id > *known) {
                *known = id; /* ids are given again: a new object may have a low one */
            }
        }
    } else if (pick < 17) {
        /* no_space: the register of the free ids needs room for the id, and the arena has none */
        const int32_t status = pymergetic_rxf_arena_release(band, below(*known + 2));
        CHECK(status == pymergetic_rxf_object_status_ok || status == pymergetic_rxf_object_status_invalid
              || status == pymergetic_rxf_object_status_missing || status == pymergetic_rxf_object_status_no_space);
        if (status == pymergetic_rxf_object_status_ok) {
            (*released)++;
        }
    } else if (pick < 19) {
        const int32_t status = pymergetic_rxf_arena_move(
            band, below(*known + 2), holders[below(*holder_count)], below(3) == 0 ? below(*known + 2) : 0);
        CHECK(status == pymergetic_rxf_object_status_ok || status == pymergetic_rxf_object_status_invalid
              || status == pymergetic_rxf_object_status_missing);
    } else {
        uint64_t found;
        const int32_t status = pymergetic_rxf_arena_find(
            band, holders[below(*holder_count)], scratch, below(6), &found);
        CHECK(status == pymergetic_rxf_object_status_ok || status == pymergetic_rxf_object_status_invalid
              || status == pymergetic_rxf_object_status_missing);
    }
    return 0;
}

static int fuzz_arena(void) {
    for (int round = 0; round < 10; round++) {
        const uint64_t capacity = pymergetic_rxf_arena_root_size + 512 + below(1 << 14);
        uint8_t *band = malloc(capacity);
        CHECK(band != NULL);
        memset(band, 0xA5, capacity);  /* what was there before: the arena is plain space */
        CHECK(pymergetic_rxf_arena_init(band, capacity) == pymergetic_rxf_object_status_ok);
        uint64_t holders[64] = {0};
        size_t holder_count = 1;
        uint64_t made = 0;
        uint64_t released = 0;
        uint64_t known = 0;
        for (int i = 0; i < 500; i++) {
            /* after every operation the structure holds still: the lock of the root is given back, the epoch is even,
             * and it moved by at least two for a door that wrote (more when the door wrote before it knew whether it
             * would refuse, and a door that refused without writing moved it by none) */
            uint64_t epoch_before;
            CHECK(pymergetic_rxf_arena_epoch(band, &epoch_before) == 0 && epoch_before % 2 == 0);
            const uint64_t changed_before = made + released;
            CHECK(operate(band, holders, &holder_count, &made, &released, &known) == 0);
            uint64_t epoch_after;
            CHECK(pymergetic_rxf_arena_epoch(band, &epoch_after) == 0 && epoch_after % 2 == 0);
            CHECK(!pymergetic_rxf_object_locked((const pymergetic_rxf_object_t *)band));
            CHECK(epoch_after >= epoch_before);
            if (made + released != changed_before) {
                CHECK(epoch_after >= epoch_before + 2 * (made + released - changed_before));
            }
            /* the children of any holder come as one stable piece: the door answers, or says what is wrong with the holder */
            uint64_t kids[128];
            uint64_t count = 0;
            const int32_t listed = pymergetic_rxf_arena_children(band, holders[below(holder_count)], kids, 128, &count);
            CHECK(listed == pymergetic_rxf_object_status_ok || listed == pymergetic_rxf_object_status_invalid
                  || listed == pymergetic_rxf_object_status_missing || listed == pymergetic_rxf_object_status_no_space);
        }
        if (round == 0) {
            /* a frozen structure is read and not written; given back, it is written again; there is nothing to recover */
            uint64_t frozen_epoch;
            uint64_t now;
            int changed = 1;
            CHECK(pymergetic_rxf_arena_epoch(band, &frozen_epoch) == 0);
            CHECK(pymergetic_rxf_arena_freeze(band) == pymergetic_rxf_object_status_ok);
            CHECK(pymergetic_rxf_arena_freeze(band) == pymergetic_rxf_object_status_busy);
            CHECK(pymergetic_rxf_arena_release(band, 1) == pymergetic_rxf_object_status_busy);
            CHECK(pymergetic_rxf_arena_epoch(band, &now) == 0 && now == frozen_epoch);
            CHECK(pymergetic_rxf_arena_locate(band, 0, &now) == pymergetic_rxf_object_status_ok);
            pymergetic_rxf_arena_thaw(band);
            CHECK(pymergetic_rxf_arena_recover(band, &changed) == 0 && changed == 0);
        }
        /* the band holds every live object, and the holes the released ones left (or none, when they were room again) */
        uint64_t register_id;
        CHECK(pymergetic_rxf_arena_world_get(band, pymergetic_rxf_arena_world_free_ids, &register_id) == 0);
        /* (the register of the free ids is one more live object, once there is one) */
        CHECK(walk_whole(band, 1 + made - released + (register_id != 0 ? 1 : 0)) == 0);
        /* what the doors made is a band that `open` accepts as it is: another process may map it */
        CHECK(pymergetic_rxf_arena_open(band, capacity) == pymergetic_rxf_object_status_ok);
        uint64_t mint;
        CHECK(pymergetic_rxf_arena_world_get(band, pymergetic_rxf_arena_world_mint, &mint) == 0);
        CHECK(mint >= 1);

        /* room is reserved before it is taken, and a bound that does not fit is refused */
        uint64_t at;
        uint64_t limit;
        uint64_t frontier;
        CHECK(pymergetic_rxf_arena_world_get(band, pymergetic_rxf_arena_world_limit, &limit) == 0);
        CHECK(pymergetic_rxf_arena_world_get(band, pymergetic_rxf_arena_world_frontier, &frontier) == 0);
        CHECK(pymergetic_rxf_arena_reserve(band, limit - frontier, &at) == pymergetic_rxf_object_status_ok && at == frontier);
        CHECK(pymergetic_rxf_arena_reserve(band, limit - frontier + 1, &at) == pymergetic_rxf_object_status_no_space);
        free(band);
    }
    return 0;
}

/* an arena with damaged objects: the doors may refuse, and may not touch what is not theirs */
static int fuzz_damage(void) {
    for (int round = 0; round < 7; round++) {
        const uint64_t capacity = 4096;
        uint8_t *band = malloc(capacity);
        CHECK(band != NULL);
        CHECK(pymergetic_rxf_arena_init(band, capacity) == pymergetic_rxf_object_status_ok);
        uint64_t holders[64] = {0};
        size_t holder_count = 1;
        for (int i = 0; i < 40; i++) {
            uint64_t id;
            int32_t status;
            make_random(band, holders, &holder_count, 64, &id, &status);
        }
        uint64_t frontier;
        CHECK(pymergetic_rxf_arena_world_get(band, pymergetic_rxf_arena_world_frontier, &frontier) == 0);
        for (int hit = 0; hit < 200; hit++) {
            /* a copy in exactly the room it uses: damage, then ask everything */
            uint8_t *copy = malloc(capacity);
            CHECK(copy != NULL);
            memcpy(copy, band, capacity);
            for (unsigned k = 1 + (unsigned)below(4); k > 0; k--) {
                copy[pymergetic_rxf_arena_root_size + below(frontier - pymergetic_rxf_arena_root_size)] = (uint8_t)rnd();
            }
            uint64_t at = 0;
            for (uint64_t steps = 0; steps < capacity / 8 + 2; steps++) {
                uint64_t next;
                if (pymergetic_rxf_arena_next(copy, at, &next) != pymergetic_rxf_object_status_ok) {
                    break;
                }
                at = next;
            }
            uint64_t found;
            (void)pymergetic_rxf_arena_locate(copy, below(60), &found);
            (void)pymergetic_rxf_arena_find(copy, below(60), scratch, below(6), &found);
            (void)pymergetic_rxf_arena_move(copy, below(60), below(60), below(3) == 0 ? below(60) : 0);
            (void)pymergetic_rxf_arena_release(copy, below(60));
            uint64_t id;
            int32_t status;
            make_random(copy, holders, &holder_count, 64, &id, &status);
            free(copy);
        }
        /* bytes from elsewhere, damaged anywhere (the root too): open says whether they are an arena, and after an
         * ok every door may walk them, without reading or writing outside the memory */
        for (int hit = 0; hit < 200; hit++) {
            uint8_t *copy = malloc(capacity);
            CHECK(copy != NULL);
            memcpy(copy, band, capacity);
            for (unsigned k = 1 + (unsigned)below(3); k > 0; k--) {
                copy[below(frontier)] = (uint8_t)rnd();
            }
            if (pymergetic_rxf_arena_open_as_it_lies(copy, capacity) == pymergetic_rxf_object_status_ok) {
                /* open takes the band as it lies: a damaged lock bit or epoch looks like a writer that died inside a
                 * door, and every door says busy until somebody recovers the band */
                int changed;
                CHECK(pymergetic_rxf_arena_recover(copy, &changed) == 0);
                uint64_t at = 0;
                uint64_t front;
                CHECK(pymergetic_rxf_arena_world_get(copy, pymergetic_rxf_arena_world_frontier, &front) == 0);
                while (at < front) {
                    uint64_t next;
                    CHECK(pymergetic_rxf_arena_next(copy, at, &next) == pymergetic_rxf_object_status_ok);
                    at = next;
                }
                CHECK(at == front);
                uint64_t found;
                (void)pymergetic_rxf_arena_locate(copy, below(60), &found);
                (void)pymergetic_rxf_arena_find(copy, below(60), scratch, below(6), &found);
                (void)pymergetic_rxf_arena_move(copy, below(60), below(60), below(3) == 0 ? below(60) : 0);
                (void)pymergetic_rxf_arena_release(copy, below(60));
                uint64_t id;
                int32_t status;
                make_random(copy, holders, &holder_count, 64, &id, &status);
            }
            free(copy);
        }
        free(band);
    }
    return 0;
}

/* ---- sections: borders, weights, and sections that grow -------------------------------------------- */

enum { border_count = 3, live_max = 256 };
static const uint64_t border_weights[border_count] = {192, 160, 128};
static const uint64_t object_weights[] = {224, 176, 144, 80, 0};

/* a border (the type `border` need not exist: the bootstrap is not here) or an object with a weight, under the root */
static int32_t make_in_section(uint8_t *band, int border, uint64_t weight, uint64_t gap, uint64_t payload,
                               uint64_t *id) {
    pymergetic_rxf_arena_spec_t spec;
    pymergetic_rxf_arena_spec_init(&spec);
    for (unsigned role = pymergetic_rxf_object_word_ring_parent; role <= pymergetic_rxf_object_word_identity_next;
         role++) {
        pymergetic_rxf_object_form_word(&spec.form, role);
    }
    spec.word[pymergetic_rxf_object_word_ring_parent] = 0;
    if (weight != 0) {
        pymergetic_rxf_object_form_word(&spec.form, pymergetic_rxf_object_word_alloc_weight);
        spec.word[pymergetic_rxf_object_word_alloc_weight] = weight;
    }
    if (border) {
        pymergetic_rxf_object_form_type(&spec.form, pymergetic_rxf_ids_border);
        spec.forward_type = 1;
    }
    if (payload != 0) {
        pymergetic_rxf_object_form_payload(&spec.form, payload, -1);
        spec.payload = scratch;
    }
    spec.gap = gap;
    return pymergetic_rxf_arena_make(band, &spec, id);
}

/* where an object of this weight has to stand: after the border before its section, before the border that ends it */
static int stands_in_its_section(const uint8_t *band, const uint64_t *borders, uint64_t id, uint64_t weight) {
    uint64_t at;
    if (pymergetic_rxf_arena_locate(band, id, &at) != 0) {
        return 0;
    }
    uint64_t lower = 0;
    for (int i = 0; i < border_count; i++) {
        uint64_t border_at;
        if (pymergetic_rxf_arena_locate(band, borders[i], &border_at) != 0) {
            return 0;
        }
        if (weight != 0 && border_weights[i] <= weight) {
            return at > lower && at < border_at;
        }
        lower = border_at;
    }
    return at > lower; /* behind the last border: no weight, or a weight below every border */
}

/* where an id stands, found by the walk over the band with the public doors (no index, no lookup): 0 when it is not there */
static uint64_t walk_for(const uint8_t *band, uint64_t id) {
    uint64_t at = 0;
    for (;;) {
        pymergetic_rxf_object_layout_t layout;
        if (pymergetic_rxf_arena_layout_at(band, at, &layout) != 0) {
            return UINT64_MAX; /* the end of the band: nowhere */
        }
        const uint64_t offset = pymergetic_rxf_object_word_offset(&layout, pymergetic_rxf_object_word_identity_me);
        if (offset != 0 && pymergetic_rxf_object_load(band + at + offset, 8) == id) {
            return at;
        }
        at += layout.size;
    }
}

static int fuzz_sections(void) {
    for (int round = 0; round < 8; round++) {
        const uint64_t capacity = 4096 + below(1 << 15);
        uint8_t *band = malloc(capacity);
        CHECK(band != NULL);
        memset(band, 0xA5, capacity);
        CHECK(pymergetic_rxf_arena_init(band, capacity) == pymergetic_rxf_object_status_ok);
        uint64_t borders[border_count];
        for (int i = 0; i < border_count; i++) {
            CHECK(make_in_section(band, 1, border_weights[i], 8 * below(40), 0, &borders[i]) == pymergetic_rxf_object_status_ok);
        }
        uint64_t live[live_max];
        uint64_t weight[live_max];
        size_t count = 0;
        int made_index = 0;
        if (below(10) < 6) {
            CHECK(pymergetic_rxf_arena_index_build(band, &made_index) == pymergetic_rxf_object_status_ok);
        }
        for (int op = 0; op < 400; op++) {
            uint64_t epoch_before;
            uint64_t epoch_after;
            CHECK(pymergetic_rxf_arena_epoch(band, &epoch_before) == 0);
            if (below(40) == 0) {
                /* the index is made, written again, or taken away: the answers do not change */
                if (below(3) == 0) {
                    const int32_t status = pymergetic_rxf_arena_index_drop(band);
                    CHECK(status == pymergetic_rxf_object_status_ok || status == pymergetic_rxf_object_status_no_space);
                } else {
                    const int32_t status = pymergetic_rxf_arena_index_build(band, &made_index);
                    CHECK(status == pymergetic_rxf_object_status_ok || status == pymergetic_rxf_object_status_no_space);
                }
            } else if (below(25) == 0) {
                /* the band is pulled together up to a border (or not at all: 0), or all of it (1): ids stay, the
                 * objects keep their sections */
                static const uint64_t lines[] = {0, 1, 128, 160, 192, 144};
                uint64_t saved = 0;
                CHECK(pymergetic_rxf_arena_compact(band, lines[below(sizeof lines / sizeof lines[0])], &saved)
                      == pymergetic_rxf_object_status_ok);
                CHECK(pymergetic_rxf_arena_open(band, capacity) == pymergetic_rxf_object_status_ok);
                for (size_t i = 0; i < count; i++) {
                    CHECK(stands_in_its_section(band, borders, live[i], weight[i]));
                }
            } else if (count == 0 || (below(10) < 7 && count < live_max)) {
                const uint64_t w = object_weights[below(sizeof object_weights / sizeof object_weights[0])];
                uint64_t id = 0;
                const int32_t status = make_in_section(band, 0, w, 0, below(200), &id);
                CHECK(status == pymergetic_rxf_object_status_ok || status == pymergetic_rxf_object_status_no_space);
                if (status == pymergetic_rxf_object_status_ok) {
                    live[count] = id;
                    weight[count++] = w;
                }
            } else {
                const size_t pick = below(count);
                /* no_space: the register of the free ids needs room for the id, and the band has none; invalid: the
                 * object is the type of the root or of the borders (ids 6 and 7), and a type that objects have stays */
                const int32_t status = pymergetic_rxf_arena_release(band, live[pick]);
                CHECK(status == pymergetic_rxf_object_status_ok || status == pymergetic_rxf_object_status_no_space
                      || status == pymergetic_rxf_object_status_invalid);
                if (status == pymergetic_rxf_object_status_ok) {
                    live[pick] = live[count - 1];
                    weight[pick] = weight[count - 1];
                    count--;
                }
            }
            CHECK(pymergetic_rxf_arena_epoch(band, &epoch_after) == 0 && epoch_after % 2 == 0);
            CHECK(epoch_after >= epoch_before);
            /* whatever grew or moved, every object that was made is still there, in its section */
            if (op % 20 == 0 || count < 3) {
                CHECK(pymergetic_rxf_arena_open(band, capacity) == pymergetic_rxf_object_status_ok);
                for (size_t i = 0; i < count; i++) {
                    CHECK(stands_in_its_section(band, borders, live[i], weight[i]));
                    /* and what the lookup says is what the walk says, with the index and without it */
                    uint64_t at;
                    CHECK(pymergetic_rxf_arena_locate(band, live[i], &at) == 0 && at == walk_for(band, live[i]));
                }
            }
        }
        CHECK(pymergetic_rxf_arena_open(band, capacity) == pymergetic_rxf_object_status_ok);
        free(band);
    }
    return 0;
}

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "usage: rxf_fuzz layout|forms|arena|damage|sections SEED\n");
        return 2;
    }
    /* every seed is another run of the same section: the sections and the seeds are run side by side */
    state ^= (strtoull(argv[2], NULL, 10) + 1) * UINT64_C(0x9E3779B97F4A7C15);
    if (state == 0) {
        state = 1;
    }
    for (size_t i = 0; i < sizeof scratch; i++) {
        scratch[i] = (uint8_t)rnd();
    }
    int failed;
    if (strcmp(argv[1], "layout") == 0) {
        failed = fuzz_layout();
    } else if (strcmp(argv[1], "forms") == 0) {
        failed = fuzz_forms();
    } else if (strcmp(argv[1], "arena") == 0) {
        failed = fuzz_arena();
    } else if (strcmp(argv[1], "damage") == 0) {
        failed = fuzz_damage();
    } else if (strcmp(argv[1], "sections") == 0) {
        failed = fuzz_sections();
    } else {
        fprintf(stderr, "no such section: %s\n", argv[1]);
        return 2;
    }
    if (failed) {
        return 1;
    }
    printf("ok\n");
    return 0;
}
