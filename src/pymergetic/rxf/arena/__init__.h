/* The arena: plain space with the band in it.
 *
 * The arena has no header and nothing lives in it but the band. Its positions
 * are bytes from arena byte 0, so an image can be opened at any address. The
 * band begins with the root object at byte 0. The root is the arena's own
 * account of itself, and it holds two things:
 *
 *   the world    its context words: the little the arena has to know about itself
 *   the lengths  its payload: for every type id below 256 the length of the
 *                payload of its instances, when the type gives one
 *
 * The ids that were given and released, to be given again, are kept in an object
 * of their own, the register: a child of the root, made when the first id is
 * released and made larger when it is full. Its context is the number of ranges
 * it holds, its payload the ranges, each a start and a number.
 *
 * The world:
 *
 *   limit        the capacity of the arena
 *   frontier     the fill marker: everything below it is the band
 *   mint         the next id to give when no released id waits
 *   hole_head    the position of the lowest hole, 0 when there is none
 *   hole_count   how many holes the band holds
 *   free_ids     the id of the register of the free ids, 0 while there is none
 *
 * A hole is the room of a released object: a valid, empty object (no identity,
 * no type, only zeros) of exactly its size, so that the band can always be
 * walked. `make` fills a hole before it takes room at the frontier, two holes
 * that touch are one, and a hole at the end is room again.
 *
 * Objects are appended at the frontier or put into a hole. The doors take the
 * pointer to arena byte 0 and read the limit from the root, so the arena
 * describes itself. Nothing here reads past the limit or writes past it, and a
 * door that refuses answers a status and has written nothing (a `make` that
 * refuses late, in a broken band, may have written the object, and says
 * broken). A band that comes from elsewhere is checked once, by `open`. */
#ifndef PYMERGETIC_RXF_ARENA_H
#define PYMERGETIC_RXF_ARENA_H

#include "../id/bootstrap.h"
#include "../object/form.h"

#ifdef __cplusplus
extern "C" {
#endif

/* what the root says about the arena, as the context word it lies in */
enum {
    pymergetic_rxf_arena_world_limit = 0,
    pymergetic_rxf_arena_world_frontier = 1,
    pymergetic_rxf_arena_world_mint = 2,
    pymergetic_rxf_arena_world_hole_head = 3,
    pymergetic_rxf_arena_world_hole_count = 4,
    pymergetic_rxf_arena_world_free_ids = 5,
    pymergetic_rxf_arena_world_epoch = 6, /* the epoch of the structure: odd while a door changes it */
    /* the weight from which the sections of the band are tight: `compact` closes the holes in the sections whose
     * border weighs this much or more, and they grow by what they need and no slack. 0: no section is tight. */
    pymergetic_rxf_arena_world_tight = 7,
    pymergetic_rxf_arena_world_index = 8, /* where the index of the ids stands (a position), 0 while there is none */
    /* a bound for the size of the biggest hole: no hole is bigger. `make` looks for room only when its object is not
     * bigger than this (a band whose holes are all too small is not walked to find that out); it is exact after every
     * release, `compact` and growth of a section, and a make that has walked past every hole lowers it to what it saw. */
    pymergetic_rxf_arena_world_hole_max = 9,
    pymergetic_rxf_arena_world_count = 10
};

/* The payload of the root: one byte of length for each of the first 256 type ids. */
enum {
    pymergetic_rxf_arena_fixed_ids = 256,
    pymergetic_rxf_arena_payload_size = 256
};

/* the register of the free ids begins with room for this many ranges, and doubles when it is full */
enum { pymergetic_rxf_arena_free_first = 4 };

/* the root is always this big: the first thing the arena has to read */
enum { pymergetic_rxf_arena_root_size = 432 };

/* The fields of a type: objects of the type `field`, children of the type whose instances they describe. The
 * context of a field object is three words: its kind, its position (the index of the context word of an instance
 * that it describes), and its run, `NO_RUN` for one word, or the index of the context word of the instance that says
 * how many words, from the position on, the field describes (the bases of a type are a count and then that many ids). */
enum {
    pymergetic_rxf_arena_field_number = 0, /* the word is a number */
    pymergetic_rxf_arena_field_id = 1,     /* the word is the id of an object */
    pymergetic_rxf_arena_field_ids = 64    /* how many fields of the kind id the check of a release looks at */
};
#define PYMERGETIC_RXF_ARENA_FIELD_NO_RUN UINT64_MAX

/* a type that gives no payload length has this byte in the lengths of the root */
#define PYMERGETIC_RXF_ARENA_FIXED_NONE 0xFFu

/* "rxf0bj!" and a zero, as the little endian word the root carries as magic */
#define PYMERGETIC_RXF_ARENA_MAGIC UINT64_C(0x00216A6230667872)

/* the weight of the root: the highest there is, it is pinned */
#define PYMERGETIC_RXF_ARENA_ROOT_WEIGHT UINT64_MAX

/* The weight of the register of the free ids. The arena makes the register itself, so the arena says which section
 * it stands in: the one that ends at the border `registers`, which takes this weight (see bootstrap.py). A band
 * without that border has the register behind its last border, where the band grows. */
#define PYMERGETIC_RXF_ARENA_REGISTER_WEIGHT UINT64_C(1750)

/* The weight of the index of the ids: the section that ends at the border `index`, as for the register. */
#define PYMERGETIC_RXF_ARENA_INDEX_WEIGHT UINT64_C(1500)

/* everything `make` needs: the form says which words, how long the name, the
 * context and the payload are; the values are here. The words the arena gives
 * itself (identity, ring, hold) start empty, whatever is in here. */
typedef struct {
    pymergetic_rxf_object_form_t form;
    uint64_t word[pymergetic_rxf_object_role_limit]; /* by role: the named ones, and those of the extension */
    const uint8_t *name;      /* name_len bytes */
    const uint8_t *payload;   /* payload_len bytes, NULL for zeros */
    const uint64_t *context;  /* context_len words, NULL for zeros */
    uint64_t before;          /* the id of the child of the parent to hang in front of; 0: last in the ring */
    uint8_t forward_type;     /* 1: the type is made later (only the bootstrap needs this), see `make` */
    uint64_t gap;             /* bytes left as a hole in front of the object: the reserve of the section it ends */
} pymergetic_rxf_arena_spec_t;

void pymergetic_rxf_arena_spec_init(pymergetic_rxf_arena_spec_t *spec);

/* Make an empty band in `capacity` bytes at `band`: the root, and nothing else. */
int32_t pymergetic_rxf_arena_init(uint8_t *band, uint64_t capacity);

/* Open a band that was made elsewhere (a file, shared memory, another host) and lies
 * in `size` bytes of memory. The root says how big the arena is, and the band is
 * the arena's own account of itself, so it is checked once, here, before it is
 * trusted: the root has the shape it always has, the limit is no more than the
 * memory there is, the frontier is inside the limit and on the grid of 8, the mint is
 * a number that can be given, the free ids are well formed, and the walk from byte 0
 * covers the band exactly with objects that are whole, and counts the holes the
 * world says. Every other door may be used after an ok. A status other than ok
 * (cut, gate, broken, ...) means the bytes are no arena. */
int32_t pymergetic_rxf_arena_open(const uint8_t *band, uint64_t size);

/* The same check without the wait for a quiet structure: `open` reads the epoch around its walk like every reading door
 * (a band that others write is checked as one piece, or says busy), and a band left by a writer that died has an odd
 * epoch for ever, so `open` says busy to it for ever. This one takes the band as it lies, with whatever lock and epoch it
 * has, so that whoever recovers it (`recover`) can open it first. A band that is being written may be reported
 * broken by this one, falsely. */
int32_t pymergetic_rxf_arena_open_as_it_lies(const uint8_t *band, uint64_t size);

int32_t pymergetic_rxf_arena_world_get(const uint8_t *band, unsigned field, uint64_t *value);
int32_t pymergetic_rxf_arena_world_set(uint8_t *band, unsigned field, uint64_t value);

/* The payload length the instances of a type have, -1 when the type gives none.
 * Types from 256 up give none: their instances say their length themselves. */
int32_t pymergetic_rxf_arena_fixed_length(const uint8_t *band, uint64_t type, int64_t *fixed);

/* Say that the instances of a type (below 256, and an object that exists) have a
 * payload of this many bytes, 0 to 254. Refused (invalid) while any object has the
 * type, unless it is the length it already has: the sizes of those objects
 * would change. */
int32_t pymergetic_rxf_arena_fixed_length_set(uint8_t *band, uint64_t type, uint64_t length);

/* The ranges of free ids: `count` pairs (start, number) in `ranges`, which has room for
 * `capacity` pairs. `get` says the number of ranges in `count` also when it answers no_space
 * (there are more than `capacity`). `set` takes them sorted, apart from each other (not even
 * touching) and below the mint, and no id of them may be the id of an object (invalid otherwise:
 * the arena would give it twice); the register is made or made larger when it has not the room. */
int32_t pymergetic_rxf_arena_free_ranges_get(
    const uint8_t *band, uint64_t *ranges, uint64_t capacity, uint64_t *count);
int32_t pymergetic_rxf_arena_free_ranges_set(uint8_t *band, const uint64_t *ranges, uint64_t count);

/* Room for an object whose size is not known yet: answers the position it
 * would stand at, the frontier, and checks that `bound` bytes fit. Nothing is
 * taken; the room is taken by `commit`, with the actual size. */
int32_t pymergetic_rxf_arena_reserve(uint8_t *band, uint64_t bound, uint64_t *at);

/* Take the room: the object at `at` (the frontier, as `reserve` said) is
 * `actual` bytes. */
int32_t pymergetic_rxf_arena_commit(uint8_t *band, uint64_t at, uint64_t actual);

/* the layout of the object at a position of the band (below the frontier) */
int32_t pymergetic_rxf_arena_layout_at(
    const uint8_t *band, uint64_t at, pymergetic_rxf_object_layout_t *out);

/* the position behind the object at `at`: the frontier at the end of the band */
int32_t pymergetic_rxf_arena_next(const uint8_t *band, uint64_t at, uint64_t *next);

/* the position of the object with an id */
int32_t pymergetic_rxf_arena_locate(const uint8_t *band, uint64_t id, uint64_t *at);

/* Make an object: put it into a hole that fits, or at the frontier; write it, give it an id (the
 * lowest free one, else the mint), thread it into the circle of the ids and hook it into the ring
 * of its parent: last, or in front of the child `spec->before`, which has to be a child of that
 * parent (missing when there is none, invalid when it is another's).
 *
 * Its type, when it has one, has to be an object that exists (missing otherwise): no object stands
 * without its type. The register of the free ids is no type (invalid). The one exception to the rule
 * is the bootstrap, where a type is the type of objects that are made before it (the module `types`
 * has the type `module`, which `types` holds): there the spec says `forward_type`, and whoever fills
 * the arena has to make the types it names. */
int32_t pymergetic_rxf_arena_make(uint8_t *band, const pymergetic_rxf_arena_spec_t *spec, uint64_t *id);

/* The child of a holder with this name: ok, or missing when it has none. The
 * holder is one of the objects that hold (invalid when it is not). */
int32_t pymergetic_rxf_arena_find(
    const uint8_t *band, uint64_t holder, const uint8_t *name, uint64_t name_len, uint64_t *id);

/* Hang an object under another holder, last in its ring, or in front of the child
 * `before` of that holder (0 for last). It keeps its id and its place in the band.
 * Refused (invalid) for the root, for an object that is in no ring, for a target that
 * does not hold, for a target inside the object's own subtree, and for a `before` that
 * is no child of the target or is the object itself: nothing is written then. */
int32_t pymergetic_rxf_arena_move(uint8_t *band, uint64_t child, uint64_t holder, uint64_t before);

/* Release an object. First the links around it go: it leaves its ring and the
 * circle of the ids, so it is unknown. Then it is cleaned up at once: its id is
 * free to be given again, its bytes are zeroed, and its room becomes a hole
 * (merged with the holes next to it; a hole at the end is room again).
 *
 * Refused (invalid), and nothing written: for the root, for the register of the free ids,
 * for an object that still holds children (it would leave them without a parent), for a
 * type that objects still have (no object stands without its type), and for an object whose id is
 * in a context word that the schema of its type says is an id (see the fields above). Ids in context
 * words that no field describes are only numbers to the arena: whoever put an id there has to take it
 * away first. */
int32_t pymergetic_rxf_arena_release(uint8_t *band, uint64_t id);

/* Make the band compact up to a border: the holes in the sections whose border weighs `weight` or more are closed (the
 * objects of those sections move down over them), `saved` is the number of bytes that were freed behind them (a hole
 * where the next section begins, or room again when the sections are the whole band). The weight is written to the
 * world (`world_tight`): from now on those sections grow by what they need and no slack, while the sections behind
 * them may keep room, so that a running band is not shuffled for every object, and a band that is saved as an image can
 * be pulled together first. 0 closes nothing and says that no section is tight. The ids stay; positions do not (see
 * "A section grows" in the specification). */
int32_t pymergetic_rxf_arena_compact(uint8_t *band, uint64_t weight, uint64_t *saved);

/* ---- the index of the ids ----
 *
 * `locate`, and every door that looks an object up by its id, is a walk over the band, as long as the band. The index
 * is a table with one position per id, an object of the section `index` that the doors keep: `make` writes the
 * position of what it made, `release` clears it, and whatever moves objects (a section that grows, `compact`) writes
 * the table again. It is optional, in an image as in a running band: a position that the table gives is checked against
 * the object that stands there, and an id that is not in the table is looked for by the walk, so a missing or stale
 * index costs time and never gives a wrong answer. The index is the arena's own: the doors do not release it.
 *
 * `index_build` makes the index when the band has none (room for twice the ids there are, made larger when the mint
 * outgrows it), and writes the table again from the band when it has one; `made` says which. `index_drop` takes it away
 * (for an image that leaves it out: the band builds it again when it is opened for writing). */
int32_t pymergetic_rxf_arena_index_build(uint8_t *band, int *made);
int32_t pymergetic_rxf_arena_index_drop(uint8_t *band);

/* ---- the structure: its lock and its epoch ----
 *
 * Every door that writes the structure (make, move, release, commit, fixed_length_set, free_ranges_set, world_set)
 * takes the lock of the root, bit 6 of its gate, for its own time and moves the epoch, a world word of the root:
 * odd while it changes the band, at least two higher afterwards. A writer that finds the lock taken tries a bounded time and
 * says `busy`. Every door that reads (layout_at, next, locate, find, world_get, fixed_length, free_ranges_get,
 * reserve, children) never takes a lock: it reads the epoch, reads, reads the epoch again, and starts again when
 * it was odd or moved; after a bounded number of tries it says `busy`. So readers never block a writer, and
 * never see a half-written band. The writers are one at a time: there is one frontier, one circle of ids, one
 * list of holes. */

/* The children of a holder in the order of its ring, written to `out` (as many as `capacity`); `count` is how many
 * there are. no_space when `capacity` was too small (`count` is right then). A holder's own version word is checked
 * as well as the epoch. invalid for an object that holds nothing. */
int32_t pymergetic_rxf_arena_children(
    const uint8_t *band, uint64_t holder, uint64_t *out, uint64_t capacity, uint64_t *count);

/* The epoch as it is now: an atomic reading that never waits. */
int32_t pymergetic_rxf_arena_epoch(const uint8_t *band, uint64_t *value);

/* Hold the structure still: take the lock of the root without moving the epoch. Readers go on reading (nothing
 * changes), writers get `busy` until `thaw`. busy when somebody holds it. */
int32_t pymergetic_rxf_arena_freeze(uint8_t *band);
void pymergetic_rxf_arena_thaw(uint8_t *band);

/* After a writer died while it held the lock: clear the lock and make the epoch even again. `changed` says whether
 * it had to. Whoever calls this has to know that nobody holds the lock for real; check the band with the analyst
 * first (it is as the writer left it, possibly half written). */
int32_t pymergetic_rxf_arena_recover(uint8_t *band, int *changed);

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_ARENA_H */
