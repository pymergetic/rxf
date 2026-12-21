/* The arena, implemented: the root and what it holds, the room, the holes, the walk, make, release. */

#include "__init__.h"

#define ROLE(name) pymergetic_rxf_object_word_##name

#define OK pymergetic_rxf_object_status_ok

/* an object of the band: where it stands, and its layout */
typedef struct {
    uint64_t at;
    pymergetic_rxf_object_layout_t layout;
} located_t;

static int32_t locate_full(const uint8_t *band, uint64_t id, located_t *where);
static int32_t release_object(uint8_t *band, uint64_t id, int internal);
static int32_t make_core(uint8_t *band, const pymergetic_rxf_arena_spec_t *spec, uint64_t *id, int index_room);
static void epoch_touch(uint8_t *band);
static void index_note(uint8_t *band, uint64_t id, uint64_t at);
static void index_clear(uint8_t *band, uint64_t id);
static int32_t index_fill(uint8_t *band);
static int32_t index_room(uint8_t *band);
static void index_moved_up(uint8_t *band, uint64_t from, uint64_t to, uint64_t delta);

/* the doors of the arena have a raw form (a read of the band as it lies) or a locked form (a write, called by whoever
 * holds the structure): the public doors at the end of the file are the same doors with the epoch and the lock around
 * them, and the code in between calls only the inner forms, so that nothing takes the structure twice */
static int32_t open_raw(const uint8_t *band, uint64_t size);
static int32_t layout_at_raw(const uint8_t *band, uint64_t at, pymergetic_rxf_object_layout_t *out);
static int32_t next_raw(const uint8_t *band, uint64_t at, uint64_t *next);
static int32_t locate_raw(const uint8_t *band, uint64_t id, uint64_t *at);
static int32_t find_raw(const uint8_t *band, uint64_t holder, const uint8_t *name, uint64_t name_len, uint64_t *id);
static int32_t world_get_raw(const uint8_t *band, unsigned field, uint64_t *value);
static int32_t fixed_length_raw(const uint8_t *band, uint64_t type, int64_t *fixed);
static int32_t free_ranges_get_raw(const uint8_t *band, uint64_t *ranges, uint64_t capacity, uint64_t *count);
static int32_t reserve_raw(uint8_t *band, uint64_t bound, uint64_t *at);
static int32_t world_set_locked(uint8_t *band, unsigned field, uint64_t value);
static int32_t commit_locked(uint8_t *band, uint64_t at, uint64_t actual);
static int32_t fixed_length_set_locked(uint8_t *band, uint64_t type, uint64_t length);
static int32_t free_ranges_set_locked(uint8_t *band, const uint64_t *ranges, uint64_t count);
static int32_t make_locked(uint8_t *band, const pymergetic_rxf_arena_spec_t *spec, uint64_t *id);
static int32_t move_locked(uint8_t *band, uint64_t child, uint64_t holder, uint64_t before);
static int32_t release_locked(uint8_t *band, uint64_t id);
static int32_t compact_locked(uint8_t *band, uint64_t weight, uint64_t *saved);
static int32_t index_build_locked(uint8_t *band, int *made);
static int32_t index_drop_locked(uint8_t *band);

void pymergetic_rxf_arena_spec_init(pymergetic_rxf_arena_spec_t *spec) {
    pymergetic_rxf_object_form_init(&spec->form);
    for (unsigned role = 0; role < pymergetic_rxf_object_role_limit; role++) {
        spec->word[role] = 0;
    }
    spec->name = NULL;
    spec->payload = NULL;
    spec->context = NULL;
    spec->before = 0;
    spec->forward_type = 0;
    spec->gap = 0;
}

/* ---- words of located objects ------------------------------------------------------------- */

/* The weight is a role like the others for everything below, though it is one byte of the prefix: a section is a weight,
 * and the code that asks for it need not know where it lies. */
static int32_t get_word(const uint8_t *band, const located_t *where, unsigned role, uint64_t *value) {
    if (role == ROLE(alloc_weight)) {
        if (!where->layout.has_weight) {
            return pymergetic_rxf_object_status_missing;
        }
        *value = band[where->at + where->layout.weight_at];
        return OK;
    }
    const uint64_t offset = pymergetic_rxf_object_word_offset(&where->layout, role);
    if (offset == 0) {
        return pymergetic_rxf_object_status_missing;
    }
    *value = pymergetic_rxf_object_load(band + where->at + offset, 8);
    return OK;
}

static int32_t put_word(uint8_t *band, const located_t *where, unsigned role, uint64_t value) {
    if (role == ROLE(alloc_weight)) {
        if (!where->layout.has_weight) {
            return pymergetic_rxf_object_status_missing;
        }
        if (value > 0xFFu) {
            return pymergetic_rxf_object_status_invalid;
        }
        band[where->at + where->layout.weight_at] = (uint8_t)value;
        return OK;
    }
    const uint64_t offset = pymergetic_rxf_object_word_offset(&where->layout, role);
    if (offset == 0) {
        return pymergetic_rxf_object_status_missing;
    }
    pymergetic_rxf_object_store(band + where->at + offset, 8, value);
    return OK;
}

static int has_word(const located_t *where, unsigned role) {
    if (role == ROLE(alloc_weight)) {
        return where->layout.has_weight;
    }
    return pymergetic_rxf_object_word_offset(&where->layout, role) != 0;
}

/* a hole has no identity: nothing in the band that has an id is a hole, and the root has one */
static int is_hole(const located_t *where) {
    return !has_word(where, ROLE(identity_me));
}

/* ---- the root and the world --------------------------------------------------------------- */

/* The root is read with the size it always has: the limit is not known before it is read. It
 * is the first thing every door needs, and it is checked for the parts the doors rely on. */
static int32_t load_root(const uint8_t *band, located_t *root) {
    root->at = 0;
    const int32_t status = pymergetic_rxf_object_layout(
        (const pymergetic_rxf_object_t *)band, pymergetic_rxf_arena_root_size, -1, &root->layout);
    if (status != OK) {
        return status;
    }
    if (root->layout.context_len < pymergetic_rxf_arena_world_count
        || root->layout.payload_len != pymergetic_rxf_arena_payload_size) {
        return pymergetic_rxf_object_status_broken;
    }
    return OK;
}

static int32_t world_slot(const uint8_t *band, unsigned field, uint64_t *offset) {
    if (field >= pymergetic_rxf_arena_world_count) {
        return pymergetic_rxf_object_status_invalid;
    }
    located_t root;
    const int32_t status = load_root(band, &root);
    if (status != OK) {
        return status;
    }
    *offset = root.layout.context_at + 8u * field;
    return OK;
}

static int32_t world_get_raw(const uint8_t *band, unsigned field, uint64_t *value) {
    uint64_t offset;
    const int32_t status = world_slot(band, field, &offset);
    if (status != OK) {
        return status;
    }
    *value = pymergetic_rxf_object_load(band + offset, 8);
    return OK;
}

static int32_t world_set_locked(uint8_t *band, unsigned field, uint64_t value) {
    uint64_t offset;
    const int32_t status = world_slot(band, field, &offset);
    if (status != OK) {
        return status;
    }
    pymergetic_rxf_object_store(band + offset, 8, value);
    return OK;
}

int32_t pymergetic_rxf_arena_init(uint8_t *band, uint64_t capacity) {
    if (capacity < pymergetic_rxf_arena_root_size) {
        return pymergetic_rxf_object_status_no_space;
    }
    /* the root is typed, a special case of a module: it has identity, hold, alloc and magic, and no
     * ring and no name; the context carries the world, the payload the lengths and the free ids */
    pymergetic_rxf_object_form_t form;
    pymergetic_rxf_object_form_init(&form);
    pymergetic_rxf_object_form_type(&form, pymergetic_rxf_ids_root_type);
    pymergetic_rxf_object_form_payload(&form, pymergetic_rxf_arena_payload_size, -1);
    static const unsigned roles[] = {
        ROLE(identity_me), ROLE(identity_prev), ROLE(identity_next), ROLE(hold_head), ROLE(hold_count),
        ROLE(alloc_weight), ROLE(alloc_span), ROLE(alloc_prev), ROLE(alloc_next), ROLE(magic),
    };
    for (unsigned i = 0; i < sizeof roles / sizeof roles[0]; i++) {
        pymergetic_rxf_object_form_word(&form, roles[i]);
    }
    pymergetic_rxf_object_form_context(&form, pymergetic_rxf_arena_world_count);

    uint64_t size;
    int32_t status = pymergetic_rxf_object_form_make(band, capacity, &form, &size);
    if (status != OK) {
        return status;
    }
    if (size != pymergetic_rxf_arena_root_size) {
        return pymergetic_rxf_object_status_broken;
    }
    located_t root;
    status = load_root(band, &root);
    if (status != OK) {
        return status;
    }
    put_word(band, &root, ROLE(alloc_weight), PYMERGETIC_RXF_ARENA_ROOT_WEIGHT);
    put_word(band, &root, ROLE(alloc_span), size);
    put_word(band, &root, ROLE(magic), PYMERGETIC_RXF_ARENA_MAGIC);
    for (uint64_t i = 0; i < pymergetic_rxf_arena_fixed_ids; i++) {
        band[root.layout.payload_at + i] = PYMERGETIC_RXF_ARENA_FIXED_NONE;
    }
    world_set_locked(band, pymergetic_rxf_arena_world_limit, capacity);
    world_set_locked(band, pymergetic_rxf_arena_world_frontier, size);
    world_set_locked(band, pymergetic_rxf_arena_world_mint, 1);
    return OK;
}

/* ---- the lengths that types give ---------------------------------------------------------- */

static int64_t fixed_of(const uint8_t *band, const located_t *root, uint64_t type) {
    if (type >= pymergetic_rxf_arena_fixed_ids) {
        return -1;
    }
    const uint8_t length = band[root->layout.payload_at + type];
    return length == PYMERGETIC_RXF_ARENA_FIXED_NONE ? -1 : (int64_t)length;
}

static int32_t fixed_length_raw(const uint8_t *band, uint64_t type, int64_t *fixed) {
    located_t root;
    const int32_t status = load_root(band, &root);
    if (status == OK) {
        *fixed = fixed_of(band, &root, type);
    }
    return status;
}

/* ---- the free ids ------------------------------------------------------------------------- */

/* The register is an object of the band, a child of the root: its context is the number of ranges
 * it holds, its payload has room for `capacity` ranges, each a start and a number, sorted, apart from
 * each other and below the mint. The world says its id; while it says 0 there is none. */
typedef struct {
    located_t at;
    uint64_t n;
    uint64_t capacity;
} ids_register_t;

static const char register_name[] = "free ids";

static int32_t register_find(const uint8_t *band, ids_register_t *reg, int *exists) {
    uint64_t id;
    int32_t status = world_get_raw(band, pymergetic_rxf_arena_world_free_ids, &id);
    if (status != OK) {
        return status;
    }
    *exists = id != 0;
    if (id == 0) {
        return OK;
    }
    status = locate_full(band, id, &reg->at);
    if (status == pymergetic_rxf_object_status_missing) {
        return pymergetic_rxf_object_status_broken; /* the world names an object that is not there */
    }
    if (status != OK) {
        return status;
    }
    if (reg->at.layout.context_len < 1 || reg->at.layout.payload_len % 16u != 0) {
        return pymergetic_rxf_object_status_broken;
    }
    reg->capacity = reg->at.layout.payload_len / 16u;
    reg->n = pymergetic_rxf_object_load(band + reg->at.at + reg->at.layout.context_at, 8);
    return reg->n > reg->capacity ? pymergetic_rxf_object_status_broken : OK;
}

static uint64_t reg_start(const uint8_t *band, const ids_register_t *reg, uint64_t i) {
    return pymergetic_rxf_object_load(band + reg->at.at + reg->at.layout.payload_at + 16u * i, 8);
}

static uint64_t reg_number(const uint8_t *band, const ids_register_t *reg, uint64_t i) {
    return pymergetic_rxf_object_load(band + reg->at.at + reg->at.layout.payload_at + 16u * i + 8u, 8);
}

static void reg_put(uint8_t *band, const ids_register_t *reg, uint64_t i, uint64_t start, uint64_t number) {
    pymergetic_rxf_object_store(band + reg->at.at + reg->at.layout.payload_at + 16u * i, 8, start);
    pymergetic_rxf_object_store(band + reg->at.at + reg->at.layout.payload_at + 16u * i + 8u, 8, number);
}

static void reg_set_n(uint8_t *band, ids_register_t *reg, uint64_t n) {
    pymergetic_rxf_object_store(band + reg->at.at + reg->at.layout.context_at, 8, n);
    reg->n = n;
}

/* the ranges are sorted, each at least 1, apart from each other (not even touching), and below the mint */
static int range_ok(uint64_t start, uint64_t number, uint64_t previous_end, uint64_t mint) {
    return start >= 1 && number >= 1 && start < mint && number <= mint - start && start > previous_end;
}

static int register_well_formed(const uint8_t *band, const ids_register_t *reg, uint64_t mint) {
    uint64_t previous_end = 0;
    for (uint64_t i = 0; i < reg->n; i++) {
        const uint64_t start = reg_start(band, reg, i);
        const uint64_t number = reg_number(band, reg, i);
        if (!range_ok(start, number, previous_end, mint)) {
            return 0;
        }
        previous_end = start + number;
    }
    return 1;
}

/* make the register, with room for `capacity` ranges and none in it; its id goes into the world */
static int32_t register_make(uint8_t *band, uint64_t capacity, uint64_t *id) {
    pymergetic_rxf_arena_spec_t spec;
    pymergetic_rxf_arena_spec_init(&spec);
    for (unsigned role = ROLE(ring_parent); role <= ROLE(identity_next); role++) {
        pymergetic_rxf_object_form_word(&spec.form, role);
    }
    pymergetic_rxf_object_form_word(&spec.form, ROLE(alloc_weight));
    spec.word[ROLE(alloc_weight)] = PYMERGETIC_RXF_ARENA_REGISTER_WEIGHT;
    pymergetic_rxf_object_form_name(&spec.form, (uint8_t)(sizeof register_name - 1));
    pymergetic_rxf_object_form_context(&spec.form, 1);
    pymergetic_rxf_object_form_payload(&spec.form, capacity * 16u, -1);
    spec.word[ROLE(ring_parent)] = 0; /* a child of the root */
    spec.name = (const uint8_t *)register_name;
    static const uint64_t none = 0;
    spec.context = &none;
    return make_core(band, &spec, id, 0); /* (inside a release: the index is not made larger from here) */
}

/* The register has room for `need` ranges: it is made when there is none, and made larger when it is full.
 * Larger means a new object: the ranges are copied, the world points at it, and the old one is released
 * (its id and room are free then, and the ranges of the new one take the id). */
static int32_t register_room(uint8_t *band, uint64_t need) {
    ids_register_t old;
    int exists;
    int32_t status = register_find(band, &old, &exists);
    if (status != OK) {
        return status;
    }
    if (exists && old.capacity >= need) {
        return OK;
    }
    uint64_t capacity = pymergetic_rxf_arena_free_first;
    while (capacity < need || (exists && capacity <= old.capacity)) {
        capacity *= 2;
    }
    uint64_t fresh_id;
    epoch_touch(band);
    status = register_make(band, capacity, &fresh_id);
    if (status != OK) {
        return status;
    }
    /* the make may have taken an id from the old register, so the old one is read after it */
    uint64_t previous_id = 0;
    if (exists) {
        status = register_find(band, &old, &exists);
        if (status == OK) {
            status = get_word(band, &old.at, ROLE(identity_me), &previous_id);
        }
        if (status != OK) {
            return status;
        }
    }
    ids_register_t fresh;
    status = locate_full(band, fresh_id, &fresh.at);
    if (status != OK) {
        return status;
    }
    fresh.capacity = capacity;
    fresh.n = 0;
    if (exists) {
        for (uint64_t i = 0; i < old.n; i++) {
            reg_put(band, &fresh, i, reg_start(band, &old, i), reg_number(band, &old, i));
        }
        reg_set_n(band, &fresh, old.n);
    }
    status = world_set_locked(band, pymergetic_rxf_arena_world_free_ids, fresh_id);
    if (status != OK || !exists) {
        return status;
    }
    return release_object(band, previous_id, 1);
}

/* an id was released: it joins the register, next to a range it touches. The register has room (register_room) */
static int32_t ranges_insert(uint8_t *band, uint64_t id) {
    ids_register_t reg;
    int exists;
    int32_t status = register_find(band, &reg, &exists);
    if (status != OK) {
        return status;
    }
    if (!exists) {
        return pymergetic_rxf_object_status_broken; /* register_room made sure there is one */
    }
    uint64_t i = 0;
    while (i < reg.n && reg_start(band, &reg, i) < id) {
        i++;
    }
    const int before = i > 0 && reg_start(band, &reg, i - 1) + reg_number(band, &reg, i - 1) == id;
    const int after = i < reg.n && id + 1 == reg_start(band, &reg, i);
    if (before && after) {
        reg_put(band, &reg, i - 1, reg_start(band, &reg, i - 1), reg_number(band, &reg, i - 1) + 1 + reg_number(band, &reg, i));
        for (uint64_t k = i; k + 1 < reg.n; k++) {
            reg_put(band, &reg, k, reg_start(band, &reg, k + 1), reg_number(band, &reg, k + 1));
        }
        reg_set_n(band, &reg, reg.n - 1);
    } else if (before) {
        reg_put(band, &reg, i - 1, reg_start(band, &reg, i - 1), reg_number(band, &reg, i - 1) + 1);
    } else if (after) {
        reg_put(band, &reg, i, id, reg_number(band, &reg, i) + 1);
    } else {
        if (reg.n >= reg.capacity) {
            return pymergetic_rxf_object_status_broken; /* register_room makes sure there is room */
        }
        for (uint64_t k = reg.n; k > i; k--) {
            reg_put(band, &reg, k, reg_start(band, &reg, k - 1), reg_number(band, &reg, k - 1));
        }
        reg_put(band, &reg, i, id, 1);
        reg_set_n(band, &reg, reg.n + 1);
    }
    return OK;
}

/* the lowest free id, taken out of the register; `found` says whether there was one */
static int32_t ranges_take(uint8_t *band, uint64_t *id, int *found) {
    *found = 0;
    ids_register_t reg;
    int exists;
    const int32_t status = register_find(band, &reg, &exists);
    if (status != OK || !exists || reg.n == 0) {
        return status;
    }
    const uint64_t start = reg_start(band, &reg, 0);
    const uint64_t number = reg_number(band, &reg, 0);
    *id = start;
    *found = 1;
    if (number == 1) {
        for (uint64_t k = 0; k + 1 < reg.n; k++) {
            reg_put(band, &reg, k, reg_start(band, &reg, k + 1), reg_number(band, &reg, k + 1));
        }
        reg_set_n(band, &reg, reg.n - 1);
    } else {
        reg_put(band, &reg, 0, start + 1, number - 1);
    }
    return OK;
}

static int32_t free_ranges_get_raw(
    const uint8_t *band, uint64_t *ranges, uint64_t capacity, uint64_t *count) {
    ids_register_t reg;
    int exists;
    const int32_t status = register_find(band, &reg, &exists);
    if (status != OK) {
        return status;
    }
    *count = exists ? reg.n : 0;
    if (*count > capacity) {
        return pymergetic_rxf_object_status_no_space;
    }
    for (uint64_t i = 0; i < *count; i++) {
        ranges[2 * i] = reg_start(band, &reg, i);
        ranges[2 * i + 1] = reg_number(band, &reg, i);
    }
    return OK;
}

static int32_t free_ranges_set_locked(uint8_t *band, const uint64_t *ranges, uint64_t count) {
    uint64_t mint;
    int32_t status = world_get_raw(band, pymergetic_rxf_arena_world_mint, &mint);
    if (status != OK) {
        return status;
    }
    uint64_t previous_end = 0;
    for (uint64_t i = 0; i < count; i++) {
        if (!range_ok(ranges[2 * i], ranges[2 * i + 1], previous_end, mint)) {
            return pymergetic_rxf_object_status_invalid;
        }
        previous_end = ranges[2 * i] + ranges[2 * i + 1];
    }
    /* an id that an object has is not free: a register that said so would give it twice */
    uint64_t at = 0;
    for (;;) {
        located_t where;
        status = layout_at_raw(band, at, &where.layout);
        if (status == pymergetic_rxf_object_status_missing) {
            break; /* the end of the band */
        }
        if (status != OK) {
            return status;
        }
        where.at = at;
        uint64_t me;
        if (get_word(band, &where, ROLE(identity_me), &me) == OK) {
            for (uint64_t i = 0; i < count; i++) {
                if (me >= ranges[2 * i] && me - ranges[2 * i] < ranges[2 * i + 1]) {
                    return pymergetic_rxf_object_status_invalid;
                }
            }
        }
        at += where.layout.size;
    }
    ids_register_t reg;
    int exists;
    status = register_find(band, &reg, &exists);
    if (status != OK) {
        return status;
    }
    if (!exists && count == 0) {
        return OK;
    }
    status = register_room(band, count > 0 ? count : 1);
    if (status != OK) {
        return status;
    }
    status = register_find(band, &reg, &exists);
    if (status != OK || !exists) {
        return status != OK ? status : pymergetic_rxf_object_status_broken;
    }
    for (uint64_t i = 0; i < count; i++) {
        reg_put(band, &reg, i, ranges[2 * i], ranges[2 * i + 1]);
    }
    reg_set_n(band, &reg, count);
    return OK;
}

/* ---- room --------------------------------------------------------------------------------- */

/* the limit and the frontier, and the one law between them */
static int32_t extent(const uint8_t *band, uint64_t *limit, uint64_t *frontier) {
    int32_t status = world_get_raw(band, pymergetic_rxf_arena_world_limit, limit);
    if (status == OK) {
        status = world_get_raw(band, pymergetic_rxf_arena_world_frontier, frontier);
    }
    if (status != OK) {
        return status;
    }
    if (*frontier < pymergetic_rxf_arena_root_size || *frontier > *limit || (*frontier & 7u)) {
        return pymergetic_rxf_object_status_broken;
    }
    return OK;
}

static int32_t reserve_raw(uint8_t *band, uint64_t bound, uint64_t *at) {
    uint64_t limit;
    uint64_t frontier;
    const int32_t status = extent(band, &limit, &frontier);
    if (status != OK) {
        return status;
    }
    if (bound > limit - frontier) {
        return pymergetic_rxf_object_status_no_space;
    }
    *at = frontier;
    return OK;
}

static int32_t commit_locked(uint8_t *band, uint64_t at, uint64_t actual) {
    uint64_t limit;
    uint64_t frontier;
    const int32_t status = extent(band, &limit, &frontier);
    if (status != OK) {
        return status;
    }
    if (at != frontier || (actual & 7u) || actual > limit - frontier) {
        return pymergetic_rxf_object_status_invalid;
    }
    return world_set_locked(band, pymergetic_rxf_arena_world_frontier, frontier + actual);
}

/* ---- the walk ----------------------------------------------------------------------------- */

/* The band as a walk sees it: the frontier and the root are read once, not again for every object (the root's layout
 * is the cost of a step otherwise). Every loop over the band opens one. */
typedef struct {
    const uint8_t *band;
    uint64_t frontier;
    located_t root;
} walk_t;

static int32_t walk_open(const uint8_t *band, walk_t *walk) {
    uint64_t limit;
    walk->band = band;
    const int32_t status = extent(band, &limit, &walk->frontier);
    if (status != OK) {
        return status;
    }
    return load_root(band, &walk->root);
}

static int32_t walk_layout(const walk_t *walk, uint64_t at, pymergetic_rxf_object_layout_t *out) {
    if (at >= walk->frontier || (at & 7u)) {
        return pymergetic_rxf_object_status_missing;
    }
    const pymergetic_rxf_object_t *object = (const pymergetic_rxf_object_t *)(walk->band + at);
    int32_t status = pymergetic_rxf_object_layout(object, walk->frontier - at, -1, out);
    if (status == pymergetic_rxf_object_status_length) {
        /* a value that the type measures: the length is in the root, found without a walk */
        status = pymergetic_rxf_object_layout(
            object, walk->frontier - at, fixed_of(walk->band, &walk->root, out->type), out);
    }
    return status;
}

static int32_t layout_at_raw(
    const uint8_t *band, uint64_t at, pymergetic_rxf_object_layout_t *out) {
    walk_t walk;
    const int32_t status = walk_open(band, &walk);
    if (status != OK) {
        return status;
    }
    return walk_layout(&walk, at, out);
}

static int32_t next_raw(const uint8_t *band, uint64_t at, uint64_t *next) {
    pymergetic_rxf_object_layout_t layout;
    const int32_t status = layout_at_raw(band, at, &layout);
    if (status == OK) {
        *next = at + layout.size;
    }
    return status;
}

/* ---- the index of the ids ------------------------------------------------------------------ */

/* The index is an object of the section `index` (weight 1500): a table with one position per id, the child of the
 * root, named "index". The world says where it stands (`world_index`, a position, 0 while there is none), and the doors
 * keep it: `make` writes the position of the new object, `release` clears it, and whatever moves objects (a section
 * that grows, `compact`) writes them all again. It is an accelerator and nothing else: a position it gives is
 * checked against the object that stands there (its id), and a position that is none, or an id that is not in the table,
 * is looked for by the walk. So a stale index costs time and never gives a wrong answer, and an image may leave it
 * out (the band builds it again: `index_build`). */
static const char index_name[] = "index";

/* where the table stands, how many entries it has, and the frontier it was checked against; 0 when the band has no
 * (valid) index */
static int index_table(const uint8_t *band, uint64_t *table, uint64_t *entries, uint64_t *frontier) {
    uint64_t at;
    uint64_t limit;
    if (world_get_raw(band, pymergetic_rxf_arena_world_index, &at) != OK || at == 0
        || extent(band, &limit, frontier) != OK) {
        return 0;
    }
    if (at < pymergetic_rxf_arena_root_size || at >= *frontier || (at & 7u)) {
        return 0;
    }
    located_t where;
    where.at = at;
    if (layout_at_raw(band, at, &where.layout) != OK || is_hole(&where) || where.layout.size > *frontier - at
        || where.layout.name_len != sizeof index_name - 1 || (where.layout.payload_len & 7u)) {
        return 0;
    }
    for (unsigned i = 0; i < sizeof index_name - 1; i++) {
        if (band[at + where.layout.name_at + i] != (uint8_t)index_name[i]) {
            return 0;
        }
    }
    *table = at + where.layout.payload_at;
    *entries = where.layout.payload_len / 8;
    return 1;
}

static int32_t locate_walk(const uint8_t *band, uint64_t id, located_t *where) {
    walk_t walk;
    int32_t opened = walk_open(band, &walk);
    if (opened != OK) {
        return opened;
    }
    uint64_t at = 0;
    for (;;) {
        pymergetic_rxf_object_layout_t layout;
        int32_t status = walk_layout(&walk, at, &layout);
        if (status == pymergetic_rxf_object_status_missing) {
            return pymergetic_rxf_object_status_missing; /* the end of the band: no such id */
        }
        if (status != OK) {
            return status;
        }
        const uint64_t offset = pymergetic_rxf_object_word_offset(&layout, ROLE(identity_me));
        if (offset != 0 && pymergetic_rxf_object_load(band + at + offset, 8) == id) {
            where->at = at;
            where->layout = layout;
            return OK;
        }
        at += layout.size;
    }
}

static int32_t locate_full(const uint8_t *band, uint64_t id, located_t *where) {
    uint64_t table;
    uint64_t entries;
    uint64_t frontier;
    if (id != 0 && index_table(band, &table, &entries, &frontier) && id < entries) {
        const uint64_t at = pymergetic_rxf_object_load(band + table + 8u * id, 8);
        located_t found;
        found.at = at;
        if (at >= pymergetic_rxf_arena_root_size && at < frontier && (at & 7u) == 0
            && layout_at_raw(band, at, &found.layout) == OK && found.layout.size <= frontier - at) {
            const uint64_t offset = pymergetic_rxf_object_word_offset(&found.layout, ROLE(identity_me));
            if (offset != 0 && pymergetic_rxf_object_load(band + at + offset, 8) == id) {
                *where = found;
                return OK;
            }
        }
    }
    return locate_walk(band, id, where);
}

static int32_t locate_raw(const uint8_t *band, uint64_t id, uint64_t *at) {
    located_t where;
    const int32_t status = locate_full(band, id, &where);
    if (status == OK) {
        *at = where.at;
    }
    return status;
}

/* does any object have this type (the root has one, a hole none) */
static int32_t any_object_has_type(const uint8_t *band, uint64_t type, int *used) {
    *used = 0;
    walk_t walk;
    const int32_t opened = walk_open(band, &walk);
    if (opened != OK) {
        return opened;
    }
    uint64_t at = 0;
    for (;;) {
        located_t where;
        where.at = at;
        const int32_t status = walk_layout(&walk, at, &where.layout);
        if (status == pymergetic_rxf_object_status_missing) {
            return OK;
        }
        if (status != OK) {
            return status;
        }
        if (!is_hole(&where) && where.layout.type_width && where.layout.type == type) {
            *used = 1;
            return OK;
        }
        at += where.layout.size;
    }
}

static int32_t fixed_length_set_locked(uint8_t *band, uint64_t type, uint64_t length) {
    if (type >= pymergetic_rxf_arena_fixed_ids || length >= PYMERGETIC_RXF_ARENA_FIXED_NONE) {
        return pymergetic_rxf_object_status_invalid;
    }
    located_t object;
    located_t root;
    int32_t status = locate_full(band, type, &object);
    if (status == OK) {
        status = load_root(band, &root);
    }
    if (status != OK) {
        return status;
    }
    uint8_t *slot = band + root.layout.payload_at + type;
    if (*slot == length) {
        return OK;
    }
    int used;
    status = any_object_has_type(band, type, &used);
    if (status != OK) {
        return status;
    }
    if (used) {
        return pymergetic_rxf_object_status_invalid; /* the sizes of its instances would change */
    }
    *slot = (uint8_t)length;
    return OK;
}

/* ---- holes -------------------------------------------------------------------------------- */

/* The room of a released object, zeroed, as an object that is valid and empty: the gate with caps
 * bytes 1 and 5, a payload and its length, and nothing else. Its size is exactly `size` (a multiple
 * of 8, at least 8), because the payload is as long as it takes to fill it. */
static void make_hole(uint8_t *at, uint64_t size) {
    for (uint64_t i = 0; i < size; i++) {
        at[i] = 0;
    }
    unsigned width = 1;
    while (width < 8 && size - (3u + width) >= ((uint64_t)1 << (8u * width))) {
        width *= 2;
    }
    at[0] = 0x23; /* byte 0, caps byte 1 and caps byte 5 */
    at[1] = 0x10; /* a payload */
    at[2] = (uint8_t)width; /* the width nibble of its length */
    pymergetic_rxf_object_store(at + 3, width, size - (3u + width));
}

/* Merge the holes that touch, and give back the room of a hole at the end. Every hole is at or
 * above the lowest one, so the walk begins there. The world is told the new count and the lowest. */
static int32_t coalesce(uint8_t *band) {
    uint64_t head;
    uint64_t limit;
    uint64_t frontier;
    int32_t status = world_get_raw(band, pymergetic_rxf_arena_world_hole_head, &head);
    if (status == OK) {
        status = extent(band, &limit, &frontier);
    }
    if (status != OK) {
        return status;
    }
    walk_t walk;
    status = walk_open(band, &walk);
    if (status != OK) {
        return status;
    }
    uint64_t holes = 0;
    uint64_t lowest = 0;
    uint64_t biggest = 0;
    uint64_t new_frontier = frontier;
    uint64_t run_at = 0;
    uint64_t run_size = 0;
    uint64_t at = head;
    while (head != 0 && at <= frontier) {
        int in_hole = 0;
        uint64_t size = 0;
        if (at < frontier) {
            located_t where;
            where.at = at;
            status = walk_layout(&walk, at, &where.layout);
            if (status != OK) {
                return status;
            }
            size = where.layout.size;
            in_hole = is_hole(&where);
        }
        if (in_hole) {
            if (run_size == 0) {
                run_at = at;
            }
            run_size += size;
        } else if (run_size != 0) {
            /* a run of holes ends here: one hole, or room again when it touches the frontier */
            if (run_at + run_size == frontier) {
                new_frontier = run_at;
                for (uint64_t i = 0; i < run_size; i++) {
                    band[run_at + i] = 0;
                }
            } else {
                make_hole(band + run_at, run_size);
                holes++;
                if (run_size > biggest) {
                    biggest = run_size;
                }
                if (lowest == 0) {
                    lowest = run_at;
                }
            }
            run_size = 0;
        }
        if (at >= frontier) {
            break;
        }
        at += size;
    }
    world_set_locked(band, pymergetic_rxf_arena_world_hole_head, lowest);
    world_set_locked(band, pymergetic_rxf_arena_world_hole_count, holes);
    world_set_locked(band, pymergetic_rxf_arena_world_hole_max, biggest);
    if (new_frontier != frontier) {
        world_set_locked(band, pymergetic_rxf_arena_world_frontier, new_frontier);
    }
    return OK;
}

/* The band is sorted by weight, and a border ends a section; the borders stand in the order of falling
 * weight. An object of weight w stands in the section that ends at the first border whose weight is not above
 * w, so that [lo, hi) is the part of the band that holds it: from the end of the border before to that border.
 * An object without a weight is of the last section, behind every border: it ends at the frontier. The root
 * is the first object, and it is never in a section. */
static int32_t section(const uint8_t *band, uint64_t frontier, int weighted, uint64_t weight, uint64_t *lo,
                       uint64_t *hi, int *has_border, uint64_t *last_weight) {
    walk_t walk;
    const int32_t status = walk_open(band, &walk);
    if (status != OK) {
        return status;
    }
    const located_t root = walk.root;
    *lo = root.layout.size;
    *hi = frontier;
    *has_border = 0;
    *last_weight = 0;
    for (uint64_t at = root.layout.size; at < frontier;) {
        located_t where;
        where.at = at;
        const int32_t found = walk_layout(&walk, at, &where.layout);
        if (found != OK) {
            return found;
        }
        uint64_t border_weight;
        if (!is_hole(&where) && where.layout.type_width && where.layout.type == pymergetic_rxf_ids_border
            && get_word(band, &where, ROLE(alloc_weight), &border_weight) == OK) {
            if (weighted && border_weight <= weight) {
                *hi = at;
                return OK;
            }
            *lo = at + where.layout.size;
            *has_border = 1;
            *last_weight = border_weight;
        }
        at += where.layout.size;
    }
    return OK;
}

/* The lowest hole inside [lo, hi) that an object of `needed` bytes fits into: exactly, or with room for a hole
 * behind it. A hole never crosses a border, so a hole that starts inside a section ends inside it. */
static int32_t take_hole(uint8_t *band, uint64_t needed, uint64_t lo, uint64_t hi, uint64_t *at,
                         uint64_t *room, int *found) {
    *found = 0;
    uint64_t head;
    uint64_t count;
    uint64_t biggest;
    uint64_t limit;
    uint64_t frontier;
    int32_t status = world_get_raw(band, pymergetic_rxf_arena_world_hole_head, &head);
    if (status == OK) {
        status = world_get_raw(band, pymergetic_rxf_arena_world_hole_count, &count);
    }
    if (status == OK) {
        status = world_get_raw(band, pymergetic_rxf_arena_world_hole_max, &biggest);
    }
    if (status == OK) {
        status = extent(band, &limit, &frontier);
    }
    if (status != OK) {
        return status;
    }
    if (count == 0 || head == 0 || needed > biggest) {
        return OK; /* no hole, or none that big: nothing to look for, and no walk over the band to learn it */
    }
    walk_t walk;
    status = walk_open(band, &walk);
    if (status != OK) {
        return status;
    }
    /* the walk begins at the lowest hole, or at the start of the section when that is higher (it ends at a border, and
     * so is a place where an object begins): what stands below the section is none of its business */
    uint64_t pos = head < lo ? lo : head;
    const int sees_every_hole = head >= lo && hi >= frontier; /* from the lowest hole to the end of the band */
    uint64_t seen = 0; /* the biggest hole this walk met */
    while (pos < frontier && pos < hi) {
        located_t where;
        where.at = pos;
        status = walk_layout(&walk, pos, &where.layout);
        if (status != OK) {
            return status;
        }
        if (pos >= lo && is_hole(&where)) {
            if (where.layout.size > seen) {
                seen = where.layout.size;
            }
            if (where.layout.size == needed || where.layout.size >= needed + 8) {
                *at = pos;
                *room = where.layout.size;
                *found = 1;
                return OK;
            }
        }
        pos += where.layout.size;
    }
    if (sees_every_hole && seen < biggest) {
        world_set_locked(band, pymergetic_rxf_arena_world_hole_max, seen); /* now it is known exactly */
    }
    return OK;
}

/* an object of `size` bytes was written into the hole of `room` bytes at `at`: what is left of the hole is a
 * hole, and the world counts */
static int32_t use_hole(uint8_t *band, uint64_t at, uint64_t room, uint64_t size) {
    uint64_t head;
    uint64_t count;
    int32_t status = world_get_raw(band, pymergetic_rxf_arena_world_hole_head, &head);
    if (status == OK) {
        status = world_get_raw(band, pymergetic_rxf_arena_world_hole_count, &count);
    }
    if (status != OK) {
        return status;
    }
    if (room > size) {
        make_hole(band + at + size, room - size);
        if (at == head) {
            head = at + size; /* the rest of the lowest hole is the lowest hole */
        }
    } else {
        count--;
        if (at == head) {
            head = 0;
            uint64_t frontier;
            uint64_t limit;
            status = extent(band, &limit, &frontier);
            for (uint64_t pos = at + size; status == OK && count > 0 && pos < frontier;) {
                located_t where;
                where.at = pos;
                status = layout_at_raw(band, pos, &where.layout);
                if (status == OK && is_hole(&where)) {
                    head = pos;
                    break;
                }
                pos += where.layout.size;
            }
            if (status != OK) {
                return status;
            }
        }
    }
    world_set_locked(band, pymergetic_rxf_arena_world_hole_head, head);
    world_set_locked(band, pymergetic_rxf_arena_world_hole_count, count);
    return OK;
}

/* ---- growing a section ------------------------------------------------------------------- */

/* A section whose room is used up grows into the room of the sections behind it, and no object is released or
 * made again for that: the border that ends it moves up, and with it everything between the border and the nearest
 * hole behind it (the room of a later section, or the room behind the frontier). Nothing in the band stores a
 * position of an object that has no weight, and the ids and the rings are ids, so a move is a copy of bytes and a
 * new count of the holes. The nearest hole is the cheapest source: when the section behind has room right behind the
 * border, only the border moves. A section grows by what it needs and a slack, so that it does not move for every
 * object; when the band has no room for the slack, by what it needs. */
enum { grow_slack = 256 };

/* `count` bytes at `from` move up by `distance`, the last byte first: the two places may overlap */
static void move_up(uint8_t *from, uint64_t count, uint64_t distance) {
    for (uint64_t i = count; i > 0; i--) {
        from[i - 1 + distance] = from[i - 1];
    }
}

static int32_t grow_section(uint8_t *band, uint64_t lo, uint64_t hi, uint64_t needed) {
    uint64_t limit;
    uint64_t frontier;
    int32_t status = extent(band, &limit, &frontier);
    if (status != OK) {
        return status;
    }
    walk_t walk;
    status = walk_open(band, &walk);
    if (status != OK) {
        return status;
    }
    /* the room the section has: the hole that ends at its border, when there is one */
    uint64_t room = 0;
    for (uint64_t pos = lo; pos < hi;) {
        located_t where;
        where.at = pos;
        status = walk_layout(&walk, pos, &where.layout);
        if (status != OK) {
            return status;
        }
        room = is_hole(&where) ? where.layout.size : 0;
        pos += where.layout.size;
    }
    if (room >= needed) {
        return pymergetic_rxf_object_status_broken; /* then the hole would have been found */
    }
    const uint64_t least = needed - room;
    /* a tight section (its border weighs as much as the world says, or more) takes what it needs and no slack */
    uint64_t tight = 0;
    uint64_t border_weight = 0;
    located_t border;
    border.at = hi;
    status = layout_at_raw(band, hi, &border.layout);
    if (status == OK) {
        status = world_get_raw(band, pymergetic_rxf_arena_world_tight, &tight);
    }
    if (status != OK) {
        return status;
    }
    const int is_tight = tight != 0 && get_word(band, &border, ROLE(alloc_weight), &border_weight) == OK
        && border_weight >= tight;
    const uint64_t slack = is_tight ? least : least + grow_slack;
    /* the nearest hole behind the border that holds what is needed; the section takes the slack too when the hole
     * has it. When there is none, the room behind the frontier. */
    uint64_t source = frontier;
    uint64_t source_size = 0;
    uint64_t grow = 0;
    for (uint64_t pos = hi; pos < frontier && grow == 0;) {
        located_t where;
        where.at = pos;
        status = walk_layout(&walk, pos, &where.layout);
        if (status != OK) {
            return status;
        }
        const uint64_t size = where.layout.size;
        if (is_hole(&where) && (size == least || size >= least + 8)) {
            source = pos;
            source_size = size;
            grow = (size == slack || size >= slack + 8) ? slack : least;
        }
        pos += size;
    }
    const int in_hole = grow != 0;
    if (!in_hole) {
        if (slack <= limit - frontier) {
            grow = slack;
        } else if (least <= limit - frontier) {
            grow = least;
        } else {
            return pymergetic_rxf_object_status_no_space;
        }
    }
    epoch_touch(band); /* from here the band is written, and a refusal no longer means that nothing was */
    move_up(band + hi, source - hi, grow);
    index_moved_up(band, hi, source, grow);
    make_hole(band + hi, grow);
    if (in_hole) {
        if (source_size > grow) {
            make_hole(band + source + grow, source_size - grow);
        }
    } else {
        world_set_locked(band, pymergetic_rxf_arena_world_frontier, frontier + grow);
    }
    /* every hole behind the border moved, and there is a new one: the lowest hole is the new one, or one below */
    uint64_t head = 0;
    status = world_get_raw(band, pymergetic_rxf_arena_world_hole_head, &head);
    if (status != OK) {
        return status;
    }
    world_set_locked(band, pymergetic_rxf_arena_world_hole_head, head == 0 || head >= hi ? hi : head);
    status = coalesce(band);
    if (status == OK) {
        status = index_fill(band); /* what moved stands elsewhere */
    }
    return status;
}

/* ---- compacting ---------------------------------------------------------------------------- */

/* Close the holes in the sections whose border weighs `weight` or more (the borders fall in weight, so these are the
 * first sections of the band, from the root to the end of the last such border): every object of the region moves
 * down over the holes before it, and the room that is freed is one hole behind the region, where the next section
 * begins (or room again behind the frontier, when the region is the whole band). The weight is also written to the
 * world: from now on those sections grow by what they need and no slack. A weight of 0 closes nothing and says that
 * no section is tight. Ids stay, positions behind the first closed hole change (see "A section grows"). */
static int32_t compact_locked(uint8_t *band, uint64_t weight, uint64_t *saved) {
    *saved = 0;
    int32_t status = world_set_locked(band, pymergetic_rxf_arena_world_tight, weight);
    if (status != OK || weight == 0) {
        return status;
    }
    located_t root;
    status = load_root(band, &root);
    uint64_t limit;
    uint64_t frontier;
    if (status == OK) {
        status = extent(band, &limit, &frontier);
    }
    if (status != OK) {
        return status;
    }
    walk_t walk;
    status = walk_open(band, &walk);
    if (status != OK) {
        return status;
    }
    /* the region ends behind the last border that weighs this much */
    uint64_t end = 0;
    for (uint64_t at = root.layout.size; at < frontier;) {
        located_t where;
        where.at = at;
        status = walk_layout(&walk, at, &where.layout);
        if (status != OK) {
            return status;
        }
        uint64_t border_weight;
        if (!is_hole(&where) && where.layout.type_width && where.layout.type == pymergetic_rxf_ids_border
            && get_word(band, &where, ROLE(alloc_weight), &border_weight) == OK && border_weight >= weight) {
            end = at + where.layout.size;
        }
        at += where.layout.size;
    }
    if (end == 0) {
        return OK;
    }
    uint64_t write = root.layout.size;
    uint64_t index_at = 0;
    (void)world_get_raw(band, pymergetic_rxf_arena_world_index, &index_at);
    uint64_t index_to = index_at;
    epoch_touch(band);
    for (uint64_t read = root.layout.size; read < end;) {
        located_t where;
        where.at = read;
        status = walk_layout(&walk, read, &where.layout);
        if (status != OK) {
            return status;
        }
        const uint64_t size = where.layout.size;
        if (!is_hole(&where)) {
            if (write != read) {
                for (uint64_t i = 0; i < size; i++) {
                    band[write + i] = band[read + i]; /* downwards: the first byte first */
                }
            }
            if (read == index_at) {
                index_to = write; /* the index moves with the rest */
            }
            write += size;
        }
        read += size;
    }
    const uint64_t freed = end - write;
    if (freed == 0) {
        return OK;
    }
    if (index_at != 0) {
        world_set_locked(band, pymergetic_rxf_arena_world_index, index_to);
    }
    make_hole(band + write, freed);
    /* the lowest hole is the new one: the region has no other */
    world_set_locked(band, pymergetic_rxf_arena_world_hole_head, write);
    *saved = freed;
    status = coalesce(band);
    if (status == OK) {
        status = index_fill(band);
    }
    return status;
}

/* ---- keeping the index --------------------------------------------------------------------- */

static void index_note(uint8_t *band, uint64_t id, uint64_t at) {
    uint64_t table;
    uint64_t entries;
    uint64_t frontier;
    if (id != 0 && index_table(band, &table, &entries, &frontier) && id < entries) {
        pymergetic_rxf_object_store(band + table + 8u * id, 8, at);
    }
}

static void index_clear(uint8_t *band, uint64_t id) {
    index_note(band, id, 0);
}

/* write the table again from the band: one walk. What was moved, or never noted, is right after it. */
static int32_t index_fill(uint8_t *band) {
    uint64_t table;
    uint64_t entries;
    uint64_t frontier;
    if (!index_table(band, &table, &entries, &frontier)) {
        return OK; /* no index, nothing to keep */
    }
    for (uint64_t i = 0; i < entries; i++) {
        pymergetic_rxf_object_store(band + table + 8u * i, 8, 0);
    }
    walk_t walk;
    const int32_t opened = walk_open(band, &walk);
    if (opened != OK) {
        return opened;
    }
    for (uint64_t at = pymergetic_rxf_arena_root_size; at < frontier;) {
        located_t where;
        where.at = at;
        const int32_t status = walk_layout(&walk, at, &where.layout);
        if (status != OK) {
            return status;
        }
        uint64_t id;
        if (get_word(band, &where, ROLE(identity_me), &id) == OK && id != 0 && id < entries) {
            pymergetic_rxf_object_store(band + table + 8u * id, 8, at);
        }
        at += where.layout.size;
    }
    return OK;
}

/* the index object stands elsewhere now: the objects between `from` and `to` moved by `delta` (up) */
static void index_moved_up(uint8_t *band, uint64_t from, uint64_t to, uint64_t delta) {
    uint64_t at;
    if (world_get_raw(band, pymergetic_rxf_arena_world_index, &at) == OK && at >= from && at < to) {
        world_set_locked(band, pymergetic_rxf_arena_world_index, at + delta);
    }
}

/* make the index: a table of `entries` positions, and write it from the band */
static int32_t index_make(uint8_t *band, uint64_t entries) {
    pymergetic_rxf_arena_spec_t spec;
    pymergetic_rxf_arena_spec_init(&spec);
    for (unsigned role = ROLE(ring_parent); role <= ROLE(identity_next); role++) {
        pymergetic_rxf_object_form_word(&spec.form, role);
    }
    pymergetic_rxf_object_form_word(&spec.form, ROLE(alloc_weight));
    spec.word[ROLE(alloc_weight)] = PYMERGETIC_RXF_ARENA_INDEX_WEIGHT;
    pymergetic_rxf_object_form_name(&spec.form, (uint8_t)(sizeof index_name - 1));
    pymergetic_rxf_object_form_payload(&spec.form, entries * 8u, -1);
    spec.word[ROLE(ring_parent)] = 0; /* a child of the root */
    spec.name = (const uint8_t *)index_name;
    uint64_t id;
    int32_t status = make_core(band, &spec, &id, 0);
    if (status != OK) {
        return status;
    }
    located_t made;
    status = locate_walk(band, id, &made);
    if (status != OK) {
        return status;
    }
    world_set_locked(band, pymergetic_rxf_arena_world_index, made.at);
    return index_fill(band);
}

/* the table of an index that exists has room for every id that can be given now (the mint, and the one that the index
 * itself takes while it is made larger): when it has not, a larger one is made (twice the room), written from the band,
 * and the old one is released */
static int32_t index_room(uint8_t *band) {
    uint64_t table;
    uint64_t entries;
    uint64_t frontier;
    if (!index_table(band, &table, &entries, &frontier)) {
        return OK; /* the index is optional: a band without one has nothing to keep */
    }
    uint64_t mint;
    int32_t status = world_get_raw(band, pymergetic_rxf_arena_world_mint, &mint);
    if (status != OK) {
        return status;
    }
    if (entries >= mint + 2) {
        return OK;
    }
    uint64_t entries_now = entries;
    while (entries_now < mint + 2) {
        entries_now *= 2;
    }
    uint64_t old_at;
    located_t old;
    uint64_t old_id;
    status = world_get_raw(band, pymergetic_rxf_arena_world_index, &old_at);
    old.at = old_at;
    if (status == OK) {
        status = layout_at_raw(band, old_at, &old.layout);
    }
    if (status == OK) {
        status = get_word(band, &old, ROLE(identity_me), &old_id);
    }
    if (status != OK) {
        return status;
    }
    epoch_touch(band);
    status = index_make(band, entries_now);
    if (status != OK) {
        return status;
    }
    /* the new one is the index now; the old one is an object like any other, and goes */
    return release_object(band, old_id, 1);
}

static int index_exists(const uint8_t *band) {
    uint64_t table;
    uint64_t entries;
    uint64_t frontier;
    return index_table(band, &table, &entries, &frontier);
}

/* make the index when the band has none (room for twice the ids there are), or write it again from the band */
static int32_t index_build_locked(uint8_t *band, int *made) {
    *made = 0;
    if (index_exists(band)) {
        int32_t status = index_room(band);
        if (status == OK) {
            status = index_fill(band);
        }
        return status;
    }
    uint64_t mint;
    const int32_t status = world_get_raw(band, pymergetic_rxf_arena_world_mint, &mint);
    if (status != OK) {
        return status;
    }
    uint64_t entries = 64;
    while (entries < 2 * (mint + 2)) {
        entries *= 2;
    }
    *made = 1;
    return index_make(band, entries);
}

/* drop the index: the world forgets it, and the object is released (the doors do not release it otherwise) */
static int32_t index_drop_locked(uint8_t *band) {
    uint64_t at;
    located_t where;
    uint64_t id;
    int32_t status = world_get_raw(band, pymergetic_rxf_arena_world_index, &at);
    if (status != OK || at == 0) {
        return status;
    }
    where.at = at;
    status = layout_at_raw(band, at, &where.layout);
    if (status == OK) {
        status = get_word(band, &where, ROLE(identity_me), &id);
    }
    if (status != OK) {
        return status;
    }
    /* released first: when the band has no room for the register that the release needs, the index stays, whole */
    status = release_object(band, id, 1);
    if (status == OK) {
        world_set_locked(band, pymergetic_rxf_arena_world_index, 0);
    }
    return status;
}

/* ---- open --------------------------------------------------------------------------------- */

static int32_t open_raw(const uint8_t *band, uint64_t size) {
    if (size < pymergetic_rxf_arena_root_size) {
        return pymergetic_rxf_object_status_cut;
    }
    located_t root;
    int32_t status = load_root(band, &root);
    if (status != OK) {
        return status;
    }
    /* the root is what init makes: this size, this type, these words, this world */
    static const unsigned roles[] = {
        ROLE(identity_me), ROLE(identity_prev), ROLE(identity_next), ROLE(hold_head), ROLE(hold_count),
        ROLE(alloc_weight), ROLE(alloc_span), ROLE(alloc_prev), ROLE(alloc_next), ROLE(magic),
    };
    for (unsigned i = 0; i < sizeof roles / sizeof roles[0]; i++) {
        if (!has_word(&root, roles[i])) {
            return pymergetic_rxf_object_status_broken;
        }
    }
    uint64_t magic;
    uint64_t me;
    uint64_t span;
    get_word(band, &root, ROLE(magic), &magic);
    get_word(band, &root, ROLE(identity_me), &me);
    get_word(band, &root, ROLE(alloc_span), &span);
    if (root.layout.size != pymergetic_rxf_arena_root_size || !root.layout.type_width
        || root.layout.type != pymergetic_rxf_ids_root_type || root.layout.has_name
        || magic != PYMERGETIC_RXF_ARENA_MAGIC || me != 0 || span != pymergetic_rxf_arena_root_size) {
        return pymergetic_rxf_object_status_broken;
    }
    uint64_t world[pymergetic_rxf_arena_world_count];
    for (unsigned field = 0; field < pymergetic_rxf_arena_world_count; field++) {
        world[field] = pymergetic_rxf_object_load(band + root.layout.context_at + 8u * field, 8);
    }
    const uint64_t limit = world[pymergetic_rxf_arena_world_limit];
    const uint64_t frontier = world[pymergetic_rxf_arena_world_frontier];
    const uint64_t mint = world[pymergetic_rxf_arena_world_mint];
    /* the limit may not promise memory that is not there (the arena may have more room than the band uses) */
    if (limit > size || frontier < pymergetic_rxf_arena_root_size || frontier > limit || (frontier & 7u)
        || mint < 1) {
        return pymergetic_rxf_object_status_broken;
    }
    /* where the index stands, when there is one, is a place in the band (what stands there is the analyst's business:
     * the index only accelerates, and every position it gives is checked) */
    const uint64_t index_at = world[pymergetic_rxf_arena_world_index];
    if (index_at != 0 && (index_at < pymergetic_rxf_arena_root_size || index_at >= frontier || (index_at & 7u))) {
        return pymergetic_rxf_object_status_broken;
    }
    /* the walk covers the band exactly, with objects that are whole: so every door may walk it afterwards.
     * The holes it meets are the holes the world counts, and the lowest is the one it says. The register
     * of the free ids, when the world names one, is an object the walk meets: it is well formed. */
    const uint64_t register_id = world[pymergetic_rxf_arena_world_free_ids];
    ids_register_t reg = {{0, {0}}, 0, 0};
    int found = 0;
    walk_t walk;
    status = walk_open(band, &walk);
    if (status != OK) {
        return status;
    }
    uint64_t at = pymergetic_rxf_arena_root_size;
    uint64_t holes = 0;
    uint64_t lowest = 0;
    uint64_t biggest_hole = 0;
    while (at < frontier) {
        located_t where;
        where.at = at;
        status = walk_layout(&walk, at, &where.layout);
        if (status != OK) {
            return status == pymergetic_rxf_object_status_cut ? pymergetic_rxf_object_status_broken : status;
        }
        if (is_hole(&where)) {
            holes++;
            if (where.layout.size > biggest_hole) {
                biggest_hole = where.layout.size;
            }
            if (lowest == 0) {
                lowest = at;
            }
        } else if (register_id != 0 && !found) {
            uint64_t id;
            if (get_word(band, &where, ROLE(identity_me), &id) == OK && id == register_id) {
                reg.at = where;
                found = 1;
            }
        }
        at += where.layout.size;
    }
    if (holes != world[pymergetic_rxf_arena_world_hole_count] || lowest != world[pymergetic_rxf_arena_world_hole_head]) {
        return pymergetic_rxf_object_status_broken;
    }
    /* the world's word for the biggest hole is a bound: no hole in the band is bigger (a make that looks for room
     * trusts it, and a bound that is too low would send every object to the frontier) */
    if (biggest_hole > world[pymergetic_rxf_arena_world_hole_max]) {
        return pymergetic_rxf_object_status_broken;
    }
    if (register_id != 0) {
        if (!found || reg.at.layout.context_len < 1 || reg.at.layout.payload_len % 16u != 0) {
            return pymergetic_rxf_object_status_broken;
        }
        reg.capacity = reg.at.layout.payload_len / 16u;
        reg.n = pymergetic_rxf_object_load(band + reg.at.at + reg.at.layout.context_at, 8);
        if (reg.n > reg.capacity || !register_well_formed(band, &reg, mint)) {
            return pymergetic_rxf_object_status_broken;
        }
    }
    return OK;
}

/* ---- make --------------------------------------------------------------------------------- */

/* the id for a new object: the lowest free one, and when none waits, the mint */
static int32_t take_id(uint8_t *band, uint64_t *id) {
    int found;
    int32_t status = ranges_take(band, id, &found);
    if (status != OK || found) {
        return status;
    }
    uint64_t mint;
    status = world_get_raw(band, pymergetic_rxf_arena_world_mint, &mint);
    if (status != OK) {
        return status;
    }
    *id = mint;
    return world_set_locked(band, pymergetic_rxf_arena_world_mint, mint + 1);
}

/* The circle of the ids: the root's next is the oldest, its prev the newest, and the newest closes at
 * the root. The object stands in the band already. */
static int32_t thread_identity(uint8_t *band, const located_t *fresh, uint64_t *id) {
    located_t root;
    int32_t status = load_root(band, &root);
    if (status != OK) {
        return status;
    }
    uint64_t old_tail;
    if (get_word(band, &root, ROLE(identity_prev), &old_tail) != OK) {
        return pymergetic_rxf_object_status_broken;
    }
    uint64_t fresh_id;
    status = take_id(band, &fresh_id);
    if (status != OK) {
        return status;
    }
    put_word(band, fresh, ROLE(identity_me), fresh_id);
    put_word(band, fresh, ROLE(identity_next), 0); /* closes at the root */
    if (old_tail == 0) {
        put_word(band, fresh, ROLE(identity_prev), 0);
        put_word(band, &root, ROLE(identity_next), fresh_id); /* the first one: the root's oldest */
    } else {
        located_t tail;
        status = locate_full(band, old_tail, &tail);
        if (status != OK) {
            return status;
        }
        put_word(band, fresh, ROLE(identity_prev), old_tail);
        put_word(band, &tail, ROLE(identity_next), fresh_id);
    }
    put_word(band, &root, ROLE(identity_prev), fresh_id); /* the newest */
    *id = fresh_id;
    return OK;
}

/* hook a child into the ring of its holder: in front of the child `before` (which has to be a child of the
 * holder, see check_before), or last in the ring, which is closed */
static int32_t ring_push_plain(uint8_t *band, uint64_t holder, uint64_t child, uint64_t child_at, uint64_t before) {
    located_t parent;
    located_t member;
    int32_t status = locate_full(band, holder, &parent);
    if (status == OK && child_at != 0) {
        /* the caller has just written the child and knows where it stands: no lookup of it */
        member.at = child_at;
        status = layout_at_raw(band, child_at, &member.layout);
    } else if (status == OK) {
        status = locate_full(band, child, &member);
    }
    if (status != OK) {
        return status;
    }
    uint64_t head = 0;
    uint64_t count = 0;
    get_word(band, &parent, ROLE(hold_head), &head);
    get_word(band, &parent, ROLE(hold_count), &count);
    put_word(band, &member, ROLE(ring_parent), holder);
    if (head == 0) {
        /* the ring of one: the child closes the circle on itself */
        put_word(band, &member, ROLE(ring_prev), child);
        put_word(band, &member, ROLE(ring_next), child);
        put_word(band, &parent, ROLE(hold_head), child);
    } else {
        /* in front of `before`; last is in front of the first one, round the closed ring */
        const uint64_t anchor_id = before != 0 ? before : head;
        located_t anchor;
        located_t prev;
        uint64_t prev_id = 0;
        status = locate_full(band, anchor_id, &anchor);
        if (status != OK) {
            return status;
        }
        get_word(band, &anchor, ROLE(ring_prev), &prev_id);
        status = locate_full(band, prev_id, &prev);
        if (status != OK) {
            return status;
        }
        put_word(band, &member, ROLE(ring_prev), prev_id);
        put_word(band, &member, ROLE(ring_next), anchor_id);
        put_word(band, &prev, ROLE(ring_next), child);
        put_word(band, &anchor, ROLE(ring_prev), child);
        if (before != 0 && anchor_id == head) {
            put_word(band, &parent, ROLE(hold_head), child); /* in front of the first one: it is the first */
        }
    }
    put_word(band, &parent, ROLE(hold_count), count + 1);
    return OK;
}

/* take a child out of its ring: the ring closes over the gap, the count shrinks, and the
 * object's three ring words are 0. It stays in the band; the callers decide what it is next. */
static int32_t unhook_plain(uint8_t *band, uint64_t child) {
    located_t member;
    int32_t status = locate_full(band, child, &member);
    if (status != OK) {
        return status;
    }
    uint64_t parent_id;
    uint64_t prev;
    uint64_t next;
    if (get_word(band, &member, ROLE(ring_parent), &parent_id) != OK
        || get_word(band, &member, ROLE(ring_prev), &prev) != OK
        || get_word(band, &member, ROLE(ring_next), &next) != OK || prev == 0) {
        return pymergetic_rxf_object_status_invalid; /* in no ring: a hooked child has a sibling, itself at least */
    }
    located_t parent;
    status = locate_full(band, parent_id, &parent);
    if (status != OK) {
        return status;
    }
    uint64_t head;
    uint64_t count;
    if (get_word(band, &parent, ROLE(hold_head), &head) != OK
        || get_word(band, &parent, ROLE(hold_count), &count) != OK) {
        return pymergetic_rxf_object_status_broken;
    }
    if (prev == child && next == child) {
        put_word(band, &parent, ROLE(hold_head), 0); /* the ring of one unhooks into nothing */
    } else {
        located_t before;
        located_t after;
        status = locate_full(band, prev, &before);
        if (status == OK) {
            status = locate_full(band, next, &after);
        }
        if (status != OK) {
            return status;
        }
        put_word(band, &before, ROLE(ring_next), next);
        put_word(band, &after, ROLE(ring_prev), prev);
        if (head == child) {
            put_word(band, &parent, ROLE(hold_head), next); /* the first one hands its place on */
        }
    }
    put_word(band, &parent, ROLE(hold_count), count ? count - 1 : 0);
    put_word(band, &member, ROLE(ring_parent), 0);
    put_word(band, &member, ROLE(ring_prev), 0);
    put_word(band, &member, ROLE(ring_next), 0);
    return OK;
}

/* ---- the version word of a holder ----------------------------------------------------------- */

/* A holder with children has a version word: odd while one of its rings is being changed, two higher after every
 * change. The reader of a ring (`children`) waits while it is odd and starts again when it moved. The root holds
 * no version word: the epoch of the structure, which every writing door moves, is its version. */
static uint64_t *version_slot(const uint8_t *band, uint64_t holder) {
    located_t where;
    if (locate_full(band, holder, &where) != OK || !has_word(&where, ROLE(version_current))) {
        return NULL;
    }
    return (uint64_t *)(uintptr_t)(band + where.at + pymergetic_rxf_object_word_offset(&where.layout, ROLE(version_current)));
}

static void version_move(uint64_t *slot) {
    if (slot != NULL) {
        __atomic_fetch_add(slot, 1, __ATOMIC_ACQ_REL);
    }
}

static int32_t ring_push(uint8_t *band, uint64_t holder, uint64_t child, uint64_t child_at, uint64_t before) {
    uint64_t *version = version_slot(band, holder);
    version_move(version); /* odd */
    const int32_t status = ring_push_plain(band, holder, child, child_at, before);
    version_move(version); /* even */
    return status;
}

static int32_t unhook(uint8_t *band, uint64_t child) {
    located_t member;
    uint64_t holder = 0;
    uint64_t *version = NULL;
    if (locate_full(band, child, &member) == OK && get_word(band, &member, ROLE(ring_parent), &holder) == OK) {
        version = version_slot(band, holder);
    }
    version_move(version);
    const int32_t status = unhook_plain(band, child);
    version_move(version);
    return status;
}

/* cut an object out of the circle of the ids: its neighbours point at each other */
static int32_t unlink_identity(uint8_t *band, const located_t *object) {
    uint64_t prev;
    uint64_t next;
    if (get_word(band, object, ROLE(identity_prev), &prev) != OK
        || get_word(band, object, ROLE(identity_next), &next) != OK) {
        return pymergetic_rxf_object_status_broken;
    }
    located_t before;
    located_t after;
    int32_t status = locate_full(band, prev, &before);
    if (status == OK) {
        status = locate_full(band, next, &after);
    }
    if (status != OK) {
        return status;
    }
    /* (the root is one of the neighbours at the ends of the circle) */
    put_word(band, &before, ROLE(identity_next), next);
    put_word(band, &after, ROLE(identity_prev), prev);
    return OK;
}

/* is `candidate` the object `ancestor`, or somewhere below it: walk up the parents */
static int32_t inside(const uint8_t *band, uint64_t candidate, uint64_t ancestor, int *answer) {
    uint64_t frontier;
    uint64_t limit;
    int32_t status = extent(band, &limit, &frontier);
    if (status != OK) {
        return status;
    }
    uint64_t at = candidate;
    for (uint64_t steps = 0; steps <= frontier / 8; steps++) {
        if (at == ancestor) {
            *answer = 1;
            return OK;
        }
        if (at == 0) {
            *answer = 0;
            return OK;
        }
        located_t where;
        status = locate_full(band, at, &where);
        if (status != OK) {
            return status;
        }
        if (get_word(band, &where, ROLE(ring_parent), &at) != OK) {
            return pymergetic_rxf_object_status_broken;
        }
    }
    return pymergetic_rxf_object_status_broken; /* the parents do not lead to the root */
}

/* the three ring words, all of them: an object in a ring has them, and has a sibling (itself at least) */
static int in_a_ring(const uint8_t *band, const located_t *where) {
    uint64_t prev;
    return has_word(where, ROLE(ring_parent)) && has_word(where, ROLE(ring_prev)) && has_word(where, ROLE(ring_next))
        && get_word(band, where, ROLE(ring_prev), &prev) == OK && prev != 0;
}

static int32_t find_raw(
    const uint8_t *band, uint64_t holder, const uint8_t *name, uint64_t name_len, uint64_t *id) {
    located_t parent;
    int32_t status = locate_full(band, holder, &parent);
    if (status != OK) {
        return status;
    }
    uint64_t head;
    uint64_t count;
    if (get_word(band, &parent, ROLE(hold_head), &head) != OK
        || get_word(band, &parent, ROLE(hold_count), &count) != OK) {
        return pymergetic_rxf_object_status_invalid;
    }
    uint64_t limit;
    uint64_t frontier;
    status = extent(band, &limit, &frontier);
    if (status != OK) {
        return status;
    }
    if (count > frontier / 8) {
        return pymergetic_rxf_object_status_broken; /* a ring holds no more objects than the band has, whatever the count says */
    }
    uint64_t at = head;
    for (uint64_t seen = 0; at != 0 && seen < count; seen++) {
        located_t child;
        status = locate_full(band, at, &child);
        if (status == pymergetic_rxf_object_status_missing) {
            return pymergetic_rxf_object_status_broken; /* the ring runs into an id that is not there */
        }
        if (status != OK) {
            return status;
        }
        if (child.layout.has_name && child.layout.name_len == name_len) {
            uint64_t i = 0;
            while (i < name_len && band[child.at + child.layout.name_at + i] == name[i]) {
                i++;
            }
            if (i == name_len) {
                *id = at;
                return OK;
            }
        }
        if (get_word(band, &child, ROLE(ring_next), &at) != OK) {
            return pymergetic_rxf_object_status_broken;
        }
    }
    return pymergetic_rxf_object_status_missing;
}

/* `before` is 0 (last), or a child of `holder` that is not `child` itself */
static int32_t check_before(const uint8_t *band, uint64_t holder, uint64_t before, uint64_t child) {
    if (before == 0) {
        return OK;
    }
    if (before == child) {
        return pymergetic_rxf_object_status_invalid;
    }
    located_t where;
    const int32_t status = locate_full(band, before, &where);
    if (status != OK) {
        return status;
    }
    uint64_t parent;
    if (!in_a_ring(band, &where) || get_word(band, &where, ROLE(ring_parent), &parent) != OK || parent != holder) {
        return pymergetic_rxf_object_status_invalid;
    }
    return OK;
}

static int32_t move_locked(uint8_t *band, uint64_t child, uint64_t holder, uint64_t before) {
    if (child == 0 || child == holder) {
        return pymergetic_rxf_object_status_invalid;
    }
    located_t member;
    located_t target;
    int32_t status = locate_full(band, child, &member);
    if (status == OK) {
        status = locate_full(band, holder, &target);
    }
    if (status != OK) {
        return status;
    }
    if (!in_a_ring(band, &member) || !has_word(&target, ROLE(hold_head)) || !has_word(&target, ROLE(hold_count))) {
        return pymergetic_rxf_object_status_invalid;
    }
    int below = 0;
    status = inside(band, holder, child, &below);
    if (status != OK) {
        return status;
    }
    if (below) {
        return pymergetic_rxf_object_status_invalid; /* it would hang under itself, and leave the root's tree */
    }
    status = check_before(band, holder, before, child);
    if (status != OK) {
        return status;
    }
    uint64_t child_weight;
    uint64_t holder_weight;
    if (get_word(band, &member, ROLE(alloc_weight), &child_weight) == OK
        && get_word(band, &target, ROLE(alloc_weight), &holder_weight) == OK && holder_weight != 0
        && holder_weight < child_weight) {
        return pymergetic_rxf_object_status_invalid; /* a high weight is not the child of a lower one */
    }
    status = unhook(band, child);
    if (status != OK) {
        return status;
    }
    return ring_push(band, holder, child, 0, before);
}

/* the words the arena gives itself: they start empty, whatever the spec says */
static int managed(unsigned role) {
    return role == ROLE(identity_me) || role == ROLE(identity_prev) || role == ROLE(identity_next)
        || role == ROLE(ring_parent) || role == ROLE(ring_prev) || role == ROLE(ring_next)
        || role == ROLE(hold_head) || role == ROLE(hold_count) || role == ROLE(version_current);
}

static int32_t make_core(uint8_t *band, const pymergetic_rxf_arena_spec_t *spec, uint64_t *id, int index_room_first) {
    const pymergetic_rxf_object_form_t *form = &spec->form;
    pymergetic_rxf_object_form_t held;

    /* an object that is not the root has an identity and a place in a ring */
    for (unsigned role = ROLE(ring_parent); role <= ROLE(identity_next); role++) {
        if (!pymergetic_rxf_object_form_has_word(form, role)) {
            return pymergetic_rxf_object_status_invalid;
        }
    }
    if (pymergetic_rxf_object_form_has_word(form, ROLE(hold_head)) != pymergetic_rxf_object_form_has_word(form, ROLE(hold_count))) {
        return pymergetic_rxf_object_status_invalid;
    }
    if (pymergetic_rxf_object_form_has_word(form, ROLE(hold_head)) && !pymergetic_rxf_object_form_has_word(form, ROLE(version_current))) {
        /* a holder carries the version of its ring: a reader of the ring checks it, a writer of the ring moves it */
        held = *form;
        pymergetic_rxf_object_form_word(&held, ROLE(version_current));
        form = &held;
    }

    /* a weight is one byte of the prefix: a value above it is refused before anything is written */
    if (pymergetic_rxf_object_form_has_word(form, ROLE(alloc_weight)) && spec->word[ROLE(alloc_weight)] > 0xFFu) {
        return pymergetic_rxf_object_status_invalid;
    }

    /* a name has no dot: a path is written the way a python module is, so a dot inside a name would make it ambiguous */
    for (unsigned i = 0; spec->name != NULL && i < form->name_len; i++) {
        if (spec->name[i] == (uint8_t)'.') {
            return pymergetic_rxf_object_status_invalid;
        }
    }

    /* the parent has to be there and hold, and the type has to be there: refused before anything is written */
    located_t parent;
    int32_t status = locate_full(band, spec->word[ROLE(ring_parent)], &parent);
    if (status != OK) {
        return status;
    }
    if (!has_word(&parent, ROLE(hold_head)) || !has_word(&parent, ROLE(hold_count))) {
        return pymergetic_rxf_object_status_invalid;
    }
    if ((form->caps[1] & 0x0Fu) && !spec->forward_type) {
        located_t type;
        status = locate_full(band, form->type, &type);
        if (status != OK) {
            return status; /* no object stands without its type */
        }
        uint64_t register_id;
        status = world_get_raw(band, pymergetic_rxf_arena_world_free_ids, &register_id);
        if (status != OK) {
            return status;
        }
        if (register_id != 0 && form->type == register_id) {
            return pymergetic_rxf_object_status_invalid; /* the register of the free ids is the arena's own, no type */
        }
    }
    status = check_before(band, spec->word[ROLE(ring_parent)], spec->before, 0);
    if (status != OK) {
        return status;
    }
    /* a high weight is not the child of a lower one (a parent without a weight says nothing) */
    uint64_t parent_weight;
    if (pymergetic_rxf_object_form_has_word(form, ROLE(alloc_weight)) && get_word(band, &parent, ROLE(alloc_weight), &parent_weight) == OK
        && parent_weight != 0 && parent_weight < spec->word[ROLE(alloc_weight)]) {
        return pymergetic_rxf_object_status_invalid;
    }

    uint64_t size;
    status = pymergetic_rxf_object_form_size(form, &size);
    if (status != OK) {
        return status;
    }
    /* what is checked is checked: from here the band is written. The index has room for the id this object gets (made
     * larger when it has not), before the room of the object is looked for, since that moves what stands behind. */
    if (index_room_first) {
        status = index_room(band);
        if (status != OK) {
            return status;
        }
    }
    uint64_t limit;
    uint64_t frontier;
    status = extent(band, &limit, &frontier);
    if (status != OK) {
        return status;
    }
    /* the room: the lowest hole of its section that fits, or the frontier when the section is the last */
    const int weighted = pymergetic_rxf_object_form_has_word(form, ROLE(alloc_weight)) && spec->word[ROLE(alloc_weight)] != 0;
    uint64_t holes;
    uint64_t biggest;
    status = world_get_raw(band, pymergetic_rxf_arena_world_hole_count, &holes);
    if (status == OK) {
        status = world_get_raw(band, pymergetic_rxf_arena_world_hole_max, &biggest);
    }
    if (status != OK) {
        return status;
    }
    uint64_t lo = 0;
    uint64_t hi = frontier;
    /* a border ends the section whose reserve the holes before it are: it stands at the frontier, behind the
     * borders that are there (it is no object of the section that it ends) */
    const int is_border = (form->caps[1] & 0x0Fu) && form->type == pymergetic_rxf_ids_border;
    const uint64_t gap = spec->gap;
    if (gap % 8 != 0 || (gap != 0 && weighted && !is_border)) {
        return pymergetic_rxf_object_status_invalid; /* a hole is on the grid of 8, and a weighted object has its section */
    }
    int has_border = 0;
    uint64_t last_weight = 0;
    if (is_border || gap != 0) {
        lo = frontier;
        if (is_border && pymergetic_rxf_object_form_has_word(form, ROLE(alloc_weight))) {
            /* the borders stand in the order of falling weight: this one is lighter than the last */
            uint64_t from;
            uint64_t to;
            status = section(band, frontier, 0, 0, &from, &to, &has_border, &last_weight);
            if (status != OK) {
                return status;
            }
            if (has_border && spec->word[ROLE(alloc_weight)] >= last_weight) {
                return pymergetic_rxf_object_status_invalid;
            }
        }
    } else if (weighted || (holes != 0 && size <= biggest)) {
        /* (an object without a weight looks for a hole only when one could be big enough: no walk over the band to find the
         * section that holes are not in) */
        status = section(band, frontier, weighted, spec->word[ROLE(alloc_weight)], &lo, &hi, &has_border, &last_weight);
        if (status != OK) {
            return status;
        }
    }
    uint64_t at = 0;
    uint64_t room = 0;
    int in_hole;
    status = take_hole(band, size, lo, hi, &at, &room, &in_hole);
    if (status != OK) {
        return status;
    }
    if (!in_hole && hi != frontier) {
        /* the section is full: it grows into the room behind it (the objects behind its border move up) */
        status = grow_section(band, lo, hi, size);
        if (status != OK) {
            return status;
        }
        status = extent(band, &limit, &frontier);
        if (status == OK) {
            status = section(band, frontier, weighted, spec->word[ROLE(alloc_weight)], &lo, &hi, &has_border, &last_weight);
        }
        if (status == OK) {
            status = take_hole(band, size, lo, hi, &at, &room, &in_hole);
        }
        if (status != OK) {
            return status;
        }
        if (!in_hole) {
            return pymergetic_rxf_object_status_broken; /* it has grown, and the room is not there */
        }
    }
    if (!in_hole) {
        if (hi != frontier || gap > limit - frontier || size > limit - frontier - gap) {
            return pymergetic_rxf_object_status_no_space;
        }
        at = frontier + gap; /* the gap is made below, when the object stands */
        room = limit - at;
    }
    status = pymergetic_rxf_object_form_make(band + at, room, form, &size);
    if (status != OK) {
        return status;
    }
    located_t fresh;
    fresh.at = at;
    status = pymergetic_rxf_object_layout((const pymergetic_rxf_object_t *)(band + at), size, form->fixed, &fresh.layout);
    if (status != OK) {
        return status;
    }

    for (unsigned role = 0; role < pymergetic_rxf_object_role_limit; role++) {
        if (pymergetic_rxf_object_form_has_word(form, role) && !managed(role)) {
            put_word(band, &fresh, role, spec->word[role]);
        }
    }
    if (has_word(&fresh, ROLE(alloc_span)) && spec->word[ROLE(alloc_span)] == 0) {
        put_word(band, &fresh, ROLE(alloc_span), size);
    }
    uint8_t *object = band + at;
    for (uint64_t i = 0; spec->context != NULL && i < fresh.layout.context_len; i++) {
        pymergetic_rxf_object_store(object + fresh.layout.context_at + 8u * i, 8, spec->context[i]);
    }
    for (uint64_t i = 0; spec->payload != NULL && i < fresh.layout.payload_len; i++) {
        object[fresh.layout.payload_at + i] = spec->payload[i];
    }
    for (uint64_t i = 0; spec->name != NULL && i < fresh.layout.name_len; i++) {
        object[fresh.layout.name_at + i] = spec->name[i];
    }

    /* the object stands in the band from here on */
    if (in_hole) {
        status = use_hole(band, at, room, size);
    } else {
        status = world_set_locked(band, pymergetic_rxf_arena_world_frontier, at + size);
        if (status == OK && gap != 0) {
            uint64_t head;
            uint64_t count;
            make_hole(band + frontier, gap);
            status = world_get_raw(band, pymergetic_rxf_arena_world_hole_head, &head);
            if (status == OK) {
                status = world_get_raw(band, pymergetic_rxf_arena_world_hole_count, &count);
            }
            if (status == OK) {
                world_set_locked(band, pymergetic_rxf_arena_world_hole_count, count + 1);
                if (head == 0) {
                    world_set_locked(band, pymergetic_rxf_arena_world_hole_head, frontier);
                }
                uint64_t bound = 0;
                if (world_get_raw(band, pymergetic_rxf_arena_world_hole_max, &bound) == OK && gap > bound) {
                    world_set_locked(band, pymergetic_rxf_arena_world_hole_max, gap);
                }
            }
        }
    }
    if (status != OK) {
        return status;
    }
    uint64_t fresh_id;
    status = thread_identity(band, &fresh, &fresh_id);
    if (status != OK) {
        return status;
    }

    /* the anchor of the band points at the object behind the root: the first one placed */
    located_t root;
    uint64_t anchor;
    if (load_root(band, &root) == OK && get_word(band, &root, ROLE(alloc_next), &anchor) == OK && anchor == 0) {
        put_word(band, &root, ROLE(alloc_next), at);
    }

    status = ring_push(band, spec->word[ROLE(ring_parent)], fresh_id, at, spec->before);
    if (status != OK) {
        return status;
    }
    index_note(band, fresh_id, at);
    *id = fresh_id;
    return OK;
}

static int32_t make_locked(uint8_t *band, const pymergetic_rxf_arena_spec_t *spec, uint64_t *id) {
    return make_core(band, spec, id, 1);
}

/* Does a context word that a field of the schema says is an id hold `id`. The fields are objects of the type
 * `field`, children of the type whose instances they describe: a first walk collects the fields of the kind id
 * (up to a few dozen), a second looks at the context of every object whose type has some. */
static int32_t referenced_by_context(const uint8_t *band, uint64_t id, int *referenced) {
    *referenced = 0;
    uint64_t holder[pymergetic_rxf_arena_field_ids];
    uint64_t position[pymergetic_rxf_arena_field_ids];
    uint64_t run[pymergetic_rxf_arena_field_ids];
    uint64_t fields = 0;
    walk_t walk;
    const int32_t opened = walk_open(band, &walk);
    if (opened != OK) {
        return opened;
    }
    uint64_t at = 0;
    for (;;) {
        located_t where;
        where.at = at;
        const int32_t status = walk_layout(&walk, at, &where.layout);
        if (status == pymergetic_rxf_object_status_missing) {
            break; /* the end of the band */
        }
        if (status != OK) {
            return status;
        }
        uint64_t parent;
        if (!is_hole(&where) && where.layout.type_width && where.layout.type == pymergetic_rxf_ids_field
            && where.layout.context_len >= 3 && get_word(band, &where, ROLE(ring_parent), &parent) == OK
            && pymergetic_rxf_object_load(band + at + where.layout.context_at, 8) == pymergetic_rxf_arena_field_id) {
            if (fields == pymergetic_rxf_arena_field_ids) {
                return pymergetic_rxf_object_status_broken; /* more fields of the kind id than the check can look at */
            }
            holder[fields] = parent;
            position[fields] = pymergetic_rxf_object_load(band + at + where.layout.context_at + 8, 8);
            run[fields] = pymergetic_rxf_object_load(band + at + where.layout.context_at + 16, 8);
            fields++;
        }
        at += where.layout.size;
    }
    if (fields == 0) {
        return OK;
    }
    at = 0;
    for (;;) {
        located_t where;
        where.at = at;
        const int32_t status = walk_layout(&walk, at, &where.layout);
        if (status == pymergetic_rxf_object_status_missing) {
            return OK;
        }
        if (status != OK) {
            return status;
        }
        if (!is_hole(&where) && where.layout.type_width && where.layout.context_len > 0) {
            for (uint64_t f = 0; f < fields; f++) {
                if (holder[f] != where.layout.type || position[f] >= where.layout.context_len) {
                    continue;
                }
                const uint8_t *words = band + at + where.layout.context_at;
                uint64_t words_in_field = 1;
                if (run[f] != PYMERGETIC_RXF_ARENA_FIELD_NO_RUN) {
                    words_in_field = run[f] < where.layout.context_len ? pymergetic_rxf_object_load(words + 8u * run[f], 8) : 0;
                }
                for (uint64_t k = 0; k < words_in_field && position[f] + k < where.layout.context_len; k++) {
                    if (pymergetic_rxf_object_load(words + 8u * (position[f] + k), 8) == id) {
                        *referenced = 1;
                        return OK;
                    }
                }
            }
        }
        at += where.layout.size;
    }
}

/* `internal`: the release of the old register by the arena itself, when it is made larger */
static int32_t release_object(uint8_t *band, uint64_t id, int internal) {
    if (id == 0) {
        return pymergetic_rxf_object_status_invalid; /* the root is never released */
    }
    located_t object;
    int32_t status = locate_full(band, id, &object);
    if (status != OK) {
        return status;
    }
    /* (`object` is read again below, after the register: making it may grow a section, and then what stands behind
     * the border has moved) */
    uint64_t held;
    if (get_word(band, &object, ROLE(hold_count), &held) == OK && held != 0) {
        return pymergetic_rxf_object_status_invalid; /* its children would be left without a parent */
    }
    /* a type that objects still have is not released; the register of the free ids is no type, and its
     * replacement by a larger one (internal) must not fail half way, whatever the objects say */
    int used = 0;
    if (!internal) {
        status = any_object_has_type(band, id, &used);
        if (status != OK) {
            return status;
        }
    }
    if (used) {
        return pymergetic_rxf_object_status_invalid; /* objects of this type would be left without it */
    }
    int referenced = 0;
    if (!internal) {
        status = referenced_by_context(band, id, &referenced);
        if (status != OK) {
            return status;
        }
    }
    if (referenced) {
        return pymergetic_rxf_object_status_invalid; /* a context word that is an id would be left pointing at nothing */
    }
    uint64_t register_id;
    if (world_get_raw(band, pymergetic_rxf_arena_world_free_ids, &register_id) != 0) {
        return pymergetic_rxf_object_status_broken;
    }
    if (!internal && id == register_id) {
        return pymergetic_rxf_object_status_invalid; /* the register of the free ids is the arena's own */
    }
    uint64_t index_at;
    if (world_get_raw(band, pymergetic_rxf_arena_world_index, &index_at) != 0) {
        return pymergetic_rxf_object_status_broken;
    }
    if (!internal && index_at != 0 && object.at == index_at) {
        return pymergetic_rxf_object_status_invalid; /* the index is the arena's own too: `index_drop` takes it away */
    }
    /* the id needs room in the register: it is made, or made larger, before anything of this object is touched */
    ids_register_t reg;
    int exists;
    status = register_find(band, &reg, &exists);
    if (status == OK) {
        status = register_room(band, (exists ? reg.n : 0) + 1);
    }
    if (status != OK) {
        return status;
    }
    status = locate_full(band, id, &object);
    if (status != OK) {
        return status;
    }
    uint64_t holes;
    uint64_t lowest;
    if (world_get_raw(band, pymergetic_rxf_arena_world_hole_count, &holes) != 0
        || world_get_raw(band, pymergetic_rxf_arena_world_hole_head, &lowest) != 0) {
        return pymergetic_rxf_object_status_broken;
    }

    /* first the links around the object go, so that it is unknown ... */
    if (in_a_ring(band, &object)) {
        status = unhook(band, id);
        if (status != OK) {
            return status;
        }
    }
    status = unlink_identity(band, &object);
    if (status != OK) {
        return status;
    }
    /* ... and then it is cleaned up at once: its id is free again, its length no longer given, its room a hole */
    status = ranges_insert(band, id);
    if (status != OK) {
        return status;
    }
    index_clear(band, id);
    located_t root;
    status = load_root(band, &root);
    if (status != OK) {
        return status;
    }
    if (id < pymergetic_rxf_arena_fixed_ids) {
        band[root.layout.payload_at + id] = PYMERGETIC_RXF_ARENA_FIXED_NONE;
    }
    make_hole(band + object.at, object.layout.size);
    world_set_locked(band, pymergetic_rxf_arena_world_hole_count, holes + 1);
    if (lowest == 0 || object.at < lowest) {
        world_set_locked(band, pymergetic_rxf_arena_world_hole_head, object.at);
    }
    return coalesce(band);
}

static int32_t release_locked(uint8_t *band, uint64_t id) {
    return release_object(band, id, 0);
}

/* ---- the structure: its lock and its epoch ---------------------------------------------------- */

/* Whoever writes the structure of the band (a door that makes, moves, releases, sets a world word) holds the lock
 * of the root, bit 6 of its gate, for the time of the door, and moves the epoch, a world word of the root: odd
 * while the door changes the band, two higher after it. Whoever reads (a door that locates, finds, walks)
 * never takes a lock: it reads the epoch, reads, and reads the epoch again; when the epoch was odd or moved,
 * what it read may be torn, and it starts again. The doors are the same in both forms: the inner forms (`_raw`, `_locked`) are
 * what the code above calls, and the doors below are those with the epoch and the lock around them. */

#if defined(__x86_64__) || defined(__i386__)
#define PM_RELAX() __builtin_ia32_pause()
#else
#define PM_RELAX() ((void)0)
#endif

enum {
    write_spins = 1 << 22, /* a writer that finds the lock taken tries this often (about a tenth of a second) before it says busy */
    read_tries = 1 << 16   /* a reader that finds the structure moving tries this often before it says busy */
};

/* the epoch word of the root; NULL when the band has no (valid) root */
static uint64_t *epoch_slot(const uint8_t *band) {
    uint64_t offset;
    if (world_slot(band, pymergetic_rxf_arena_world_epoch, &offset) != OK) {
        return NULL;
    }
    return (uint64_t *)(uintptr_t)(band + offset);
}

static int epoch_even(const uint64_t *slot, uint64_t *value) {
    *value = __atomic_load_n(slot, __ATOMIC_ACQUIRE);
    return (*value & 1u) == 0;
}

static int epoch_same(const uint64_t *slot, uint64_t before) {
    __atomic_thread_fence(__ATOMIC_ACQUIRE);
    return __atomic_load_n(slot, __ATOMIC_RELAXED) == before;
}

/* take the lock of the root: spin a bounded time. 1 when it is taken. */
static int lock_take(uint8_t *band) {
    for (unsigned spin = 0; spin < write_spins; spin++) {
        if (pymergetic_rxf_object_try_lock((pymergetic_rxf_object_t *)band)) {
            return 1;
        }
        PM_RELAX();
    }
    return 0;
}

static int32_t write_begin(uint8_t *band, uint64_t *old) {
    if (!pymergetic_rxf_object_exists((const pymergetic_rxf_object_t *)band)) {
        return pymergetic_rxf_object_status_gate;
    }
    if (!lock_take(band)) {
        return pymergetic_rxf_object_status_busy;
    }
    uint64_t *slot = epoch_slot(band);
    *old = 0;
    if (slot != NULL) {
        /* odd: a stale odd one (a writer that died with the lock) moves on to the next odd one, never back */
        *old = __atomic_load_n(slot, __ATOMIC_RELAXED);
        __atomic_store_n(slot, *old + 1u + (*old & 1u), __ATOMIC_RELEASE);
    }
    return OK;
}

/* A door that refused has written nothing (that is the law of every refusal but `broken`, which says the band was
 * not as it should be): the epoch goes back to what it was, since nothing it guards has changed. */
static void write_end(uint8_t *band, int32_t status, uint64_t old) {
    uint64_t *slot = epoch_slot(band);
    if (slot != NULL) {
        /* untouched: the epoch is what the door made it when it began (a door that wrote something before it
         * refused has moved it on: `epoch_touch`), and the refusal is none of `broken` */
        const uint64_t now = __atomic_load_n(slot, __ATOMIC_RELAXED);
        const int untouched = status != OK && status != pymergetic_rxf_object_status_broken && (old & 1u) == 0 && now == old + 1u;
        __atomic_store_n(slot, untouched ? old : (now | 1u) + 1u, __ATOMIC_RELEASE);
    }
    pymergetic_rxf_object_unlock((pymergetic_rxf_object_t *)band);
}

/* A door has written something before it knows whether it will refuse: the epoch moves on by two, so that the refusal
 * does not take it back. (The lock of the root is held, and the epoch is odd.) */
static void epoch_touch(uint8_t *band) {
    uint64_t *slot = epoch_slot(band);
    if (slot != NULL) {
        __atomic_fetch_add(slot, 2, __ATOMIC_ACQ_REL);
    }
}

#define PM_READ_DOOR(NAME, PARAMS, ARGS)                                                                                \
    int32_t pymergetic_rxf_arena_##NAME PARAMS {                                                                        \
        const uint64_t *slot = epoch_slot(band);                                                                        \
        for (unsigned tries = 0; tries < read_tries; tries++) {                                                         \
            uint64_t before = 0;                                                                                        \
            if (slot != NULL && !epoch_even(slot, &before)) {                                                           \
                PM_RELAX();                                                                                             \
                continue;                                                                                               \
            }                                                                                                           \
            const int32_t status = NAME##_raw ARGS;                                                                     \
            if (slot == NULL || epoch_same(slot, before)) {                                                             \
                return status;                                                                                          \
            }                                                                                                           \
        }                                                                                                               \
        return pymergetic_rxf_object_status_busy;                                                                              \
    }

#define PM_WRITE_DOOR(NAME, PARAMS, ARGS)                                                                               \
    int32_t pymergetic_rxf_arena_##NAME PARAMS {                                                                        \
        uint64_t old = 0;                                                                                               \
        int32_t status = write_begin(band, &old);                                                                       \
        if (status != OK) {                                                                                             \
            return status;                                                                                              \
        }                                                                                                               \
        status = NAME##_locked ARGS;                                                                                    \
        write_end(band, status, old);                                                                                   \
        return status;                                                                                                  \
    }

PM_READ_DOOR(open, (const uint8_t *band, uint64_t size), (band, size))
PM_READ_DOOR(layout_at, (const uint8_t *band, uint64_t at, pymergetic_rxf_object_layout_t *out), (band, at, out))
PM_READ_DOOR(next, (const uint8_t *band, uint64_t at, uint64_t *next), (band, at, next))
PM_READ_DOOR(locate, (const uint8_t *band, uint64_t id, uint64_t *at), (band, id, at))
PM_READ_DOOR(find, (const uint8_t *band, uint64_t holder, const uint8_t *name, uint64_t name_len, uint64_t *id), (band, holder, name, name_len, id))
PM_READ_DOOR(world_get, (const uint8_t *band, unsigned field, uint64_t *value), (band, field, value))
PM_READ_DOOR(fixed_length, (const uint8_t *band, uint64_t type, int64_t *fixed), (band, type, fixed))
PM_READ_DOOR(free_ranges_get, (const uint8_t *band, uint64_t *ranges, uint64_t capacity, uint64_t *count), (band, ranges, capacity, count))
PM_READ_DOOR(reserve, (uint8_t *band, uint64_t bound, uint64_t *at), (band, bound, at))

PM_WRITE_DOOR(world_set, (uint8_t *band, unsigned field, uint64_t value), (band, field, value))
PM_WRITE_DOOR(commit, (uint8_t *band, uint64_t at, uint64_t actual), (band, at, actual))
PM_WRITE_DOOR(fixed_length_set, (uint8_t *band, uint64_t type, uint64_t length), (band, type, length))
PM_WRITE_DOOR(free_ranges_set, (uint8_t *band, const uint64_t *ranges, uint64_t count), (band, ranges, count))
PM_WRITE_DOOR(make, (uint8_t *band, const pymergetic_rxf_arena_spec_t *spec, uint64_t *id), (band, spec, id))
PM_WRITE_DOOR(move, (uint8_t *band, uint64_t child, uint64_t holder, uint64_t before), (band, child, holder, before))
PM_WRITE_DOOR(compact, (uint8_t *band, uint64_t weight, uint64_t *saved), (band, weight, saved))
PM_WRITE_DOOR(index_build, (uint8_t *band, int *made), (band, made))
PM_WRITE_DOOR(index_drop, (uint8_t *band), (band))
PM_WRITE_DOOR(release, (uint8_t *band, uint64_t id), (band, id))

/* the children of a holder, in the order of its ring: the same read as the doors above, and the holder's own version
 * word has to hold still as well (the ring of an other holder may change meanwhile, this one has not) */
static int32_t children_raw(const uint8_t *band, uint64_t holder, uint64_t *out, uint64_t capacity, uint64_t *count) {
    located_t parent;
    int32_t status = locate_full(band, holder, &parent);
    if (status != OK) {
        return status;
    }
    uint64_t head = 0;
    uint64_t total = 0;
    if (get_word(band, &parent, ROLE(hold_head), &head) != OK || get_word(band, &parent, ROLE(hold_count), &total) != OK) {
        return pymergetic_rxf_object_status_invalid;
    }
    uint64_t frontier = 0;
    if (world_get_raw(band, pymergetic_rxf_arena_world_frontier, &frontier) != OK || total > frontier / 8u) {
        return pymergetic_rxf_object_status_broken; /* more children than the band has room for: a torn reading, or a broken band */
    }
    *count = total;
    uint64_t at = head;
    for (uint64_t i = 0; i < total; i++) {
        located_t member;
        status = locate_full(band, at, &member);
        if (status != OK) {
            return pymergetic_rxf_object_status_broken;
        }
        if (i < capacity) {
            out[i] = at;
        }
        if (get_word(band, &member, ROLE(ring_next), &at) != OK) {
            return pymergetic_rxf_object_status_broken;
        }
    }
    return total > capacity ? pymergetic_rxf_object_status_no_space : OK;
}

int32_t pymergetic_rxf_arena_children(
    const uint8_t *band, uint64_t holder, uint64_t *out, uint64_t capacity, uint64_t *count) {
    const uint64_t *slot = epoch_slot(band);
    for (unsigned tries = 0; tries < read_tries; tries++) {
        uint64_t before = 0;
        if (slot != NULL && !epoch_even(slot, &before)) {
            PM_RELAX();
            continue;
        }
        const uint64_t *version = version_slot(band, holder);
        uint64_t seen = 0;
        if (version != NULL && !epoch_even(version, &seen)) {
            PM_RELAX();
            continue;
        }
        const int32_t status = children_raw(band, holder, out, capacity, count);
        if ((slot == NULL || epoch_same(slot, before)) && (version == NULL || epoch_same(version, seen))) {
            return status;
        }
    }
    return pymergetic_rxf_object_status_busy;
}

int32_t pymergetic_rxf_arena_open_as_it_lies(const uint8_t *band, uint64_t size) {
    return open_raw(band, size);
}

int32_t pymergetic_rxf_arena_epoch(const uint8_t *band, uint64_t *value) {
    const uint64_t *slot = epoch_slot(band);
    if (slot == NULL) {
        return pymergetic_rxf_object_status_broken;
    }
    *value = __atomic_load_n(slot, __ATOMIC_ACQUIRE);
    return OK;
}

int32_t pymergetic_rxf_arena_freeze(uint8_t *band) {
    if (!pymergetic_rxf_object_exists((const pymergetic_rxf_object_t *)band)) {
        return pymergetic_rxf_object_status_gate;
    }
    return lock_take(band) ? OK : pymergetic_rxf_object_status_busy;
}

void pymergetic_rxf_arena_thaw(uint8_t *band) {
    pymergetic_rxf_object_unlock((pymergetic_rxf_object_t *)band);
}

int32_t pymergetic_rxf_arena_recover(uint8_t *band, int *changed) {
    *changed = 0;
    if (!pymergetic_rxf_object_exists((const pymergetic_rxf_object_t *)band)) {
        return pymergetic_rxf_object_status_gate;
    }
    uint64_t *slot = epoch_slot(band);
    if (slot == NULL) {
        return pymergetic_rxf_object_status_broken;
    }
    if (pymergetic_rxf_object_locked((const pymergetic_rxf_object_t *)band)) {
        pymergetic_rxf_object_unlock((pymergetic_rxf_object_t *)band);
        *changed = 1;
    }
    const uint64_t epoch = __atomic_load_n(slot, __ATOMIC_ACQUIRE);
    if ((epoch & 1u) != 0) {
        __atomic_store_n(slot, epoch + 1u, __ATOMIC_RELEASE);
        *changed = 1;
    }
    return OK;
}
