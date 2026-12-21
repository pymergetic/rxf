/* The arena in python: plain space with the band in it, and a view of its objects.
 *
 * An arena is made with its root, and every further object is a `make`. An
 * `Object` is a view of the bytes at a position: it reads through the same
 * layout as the C side, and what a setter writes a getter reads. */

#include "../__bind__.hpp"
#include "../object/status.h"
#include "__init__.hpp"

#include <nanobind/stl/map.h>
#include <nanobind/stl/optional.h>
#include <nanobind/stl/pair.h>
#include <nanobind/stl/string.h>
#include <nanobind/stl/unique_ptr.h>
#include <nanobind/stl/vector.h>

#include <cstring>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace pymergetic::rxf::bind {

namespace {

/* the bytes of the arena, on a grid of 8: its own, or memory that someone else gave (a buffer: shared memory,
 * a mapped file) which is used where it is, not copied */
struct space_t {
    std::vector<uint64_t> store; /* empty when the memory is not ours */
    uint8_t *external = nullptr;
    Py_buffer held{};
    bool has_buffer = false;
    bool writable = true;
    uint64_t size = 0;

    explicit space_t(uint64_t capacity) : store((capacity + 7) / 8, 0), size(capacity) {}
    space_t() = default;
    space_t(const space_t &) = delete;
    space_t &operator=(const space_t &) = delete;
    ~space_t() {
        if (has_buffer) {
            PyBuffer_Release(&held);
        }
    }

    uint8_t *base() { return external != nullptr ? external : reinterpret_cast<uint8_t *>(store.data()); }
    arena::band_t band() { return arena::band_t{base()}; }
    /* the band for a door that writes: refused when the memory was attached read-only */
    arena::band_t wband() {
        refuse_when_read_only();
        return band();
    }
    void refuse_when_read_only() const {
        if (!writable) {
            PyErr_SetString(PyExc_PermissionError, "the arena is attached read-only");
            throw nb::python_error();
        }
    }
};

/* a view of the object at a position of an arena: it holds the arena, so the bytes outlive the view */
struct view_t {
    nb::object owner;
    space_t *space;
    uint64_t at;
    uint64_t id = 0;
    bool has_id = false; /* an object with an identity is known by it: see `fresh` */
};

/* A view is a position, and a write door may move the objects behind a section that grows (and `compact` all of
 * them). So a view of an object with an id remembers the id, and every use checks that the object that stands at the
 * position still has it: a view of what moved or was released says so (StaleViewError) and never reads another object. */
view_t make_view(nb::handle owner, space_t *space, uint64_t at) {
    view_t view{nb::borrow(owner), space, at};
    object::layout_t layout;
    if (space->band().layout_at(at, layout) == pymergetic_rxf_object_status_ok) {
        const std::optional<uint64_t> id = space->band().at(at)->word(layout, pymergetic_rxf_object_word_identity_me);
        if (id) {
            view.id = *id;
            view.has_id = true;
        }
    }
    return view;
}

[[noreturn]] void stale(const view_t &view);

void fresh(const view_t &view, const object::layout_t &layout) {
    if (!view.has_id) {
        return;
    }
    const std::optional<uint64_t> id = view.space->band().at(view.at)->word(layout, pymergetic_rxf_object_word_identity_me);
    if (!id || *id != view.id) {
        stale(view);
    }
}

[[noreturn]] void stale(const view_t &view) {
    throw stale_error("the object " + std::to_string(view.id) + " is no longer at " + std::to_string(view.at) +
                      ": a door that writes moved it, or it was released");
}

object::layout_t layout_of(const view_t &view) {
    object::layout_t layout;
    const int32_t status = view.space->band().layout_at(view.at, layout);
    if (status != pymergetic_rxf_object_status_ok && status != pymergetic_rxf_object_status_busy && view.has_id) {
        stale(view); /* nothing that is an object stands there any more */
    }
    check(status);
    fresh(view, layout);
    return layout;
}

object::object_t *object_of(const view_t &view) {
    if (view.has_id) {
        try {
            layout_of(view); /* the check */
        } catch (const busy_error &) {
            /* the structure is being written, or a writer died in it: the gate can still be read and the lock taken
             * (that is how it is recovered), and nothing here reads more than byte 0 */
        }
    }
    return view.space->band().at(view.at);
}

/* The check of bytes that come from elsewhere failed. A band that was made with an older layout of the root has another
 * number of world words (the root grows when the world does): say that, since "broken" would blame the file. */
void refuse_open(int32_t status, const uint8_t *raw, uint64_t size) {
    if (status == pymergetic_rxf_object_status_broken && size > 6 && (raw[0] & 1u) != 0
        && raw[6] != pymergetic_rxf_arena_world_count) {
        throw error("refused: broken: the root of this band has " + std::to_string(raw[6]) +
                    " world words and the root of this build has " + std::to_string(pymergetic_rxf_arena_world_count) +
                    ": the band was made with another version of the layout (make it again, or open it with the build "
                    "that made it)");
    }
    check(status);
}

uint64_t world_of(space_t &space, unsigned field) {
    const std::optional<uint64_t> value = space.band().world(field);
    if (!value) {
        throw error("refused: broken");
    }
    return *value;
}

/* the words the arena gives itself: a caller does not set them */
bool managed(unsigned role) {
    return role <= pymergetic_rxf_object_word_identity_next
        || role == pymergetic_rxf_object_word_hold_head || role == pymergetic_rxf_object_word_hold_count
        || role == pymergetic_rxf_object_word_version_current;
}

} // namespace

void bind_arena(nb::module_ &m) {
    m.doc() = "the arena: space with a band in it, and views of its objects";
    m.attr("REGISTER_WEIGHT") = static_cast<uint64_t>(PYMERGETIC_RXF_ARENA_REGISTER_WEIGHT);
    m.attr("INDEX_WEIGHT") = static_cast<uint64_t>(PYMERGETIC_RXF_ARENA_INDEX_WEIGHT);
    m.attr("FIXED_IDS") = static_cast<uint64_t>(pymergetic_rxf_arena_fixed_ids);
    m.attr("FIELD_NUMBER") = static_cast<uint64_t>(pymergetic_rxf_arena_field_number);
    m.attr("FIELD_ID") = static_cast<uint64_t>(pymergetic_rxf_arena_field_id);
    m.attr("FIELD_NO_RUN") = static_cast<uint64_t>(PYMERGETIC_RXF_ARENA_FIELD_NO_RUN);

    nb::class_<view_t>(m, "Object", "the object at a position of an arena")
        .def_prop_ro("at", [](const view_t &v) { return v.at; }, "where it stands, in bytes from arena byte 0")
        .def_prop_ro("size", [](const view_t &v) { return layout_of(v).size; })
        .def_prop_ro("gate", [](const view_t &v) { return object_of(v)->gate(); }, "byte 0")
        .def_prop_ro("locked", [](const view_t &v) { return object_of(v)->locked(); },
                     "is the lock of the object taken (bit 6 of its gate)")
        .def("try_lock",
             [](const view_t &v) {
                 v.space->refuse_when_read_only();
                 return object_of(v)->try_lock();
             },
             "take the lock in one atomic step: True when this caller holds it now, False when somebody did already")
        .def("unlock",
             [](const view_t &v) {
                 v.space->refuse_when_read_only();
                 object_of(v)->unlock();
             },
             "give the lock back (only the holder may)")
        .def("describe",
             [](const view_t &v) {
                 described_t d = describe(v.space->base() + v.at, layout_of(v));
                 d["at"] = v.at;
                 return d;
             },
             "everything the object says, as a dict")
        .def_prop_ro("type", [](const view_t &v) -> std::optional<uint64_t> {
                 const object::layout_t l = layout_of(v);
                 if (!l.type_width) {
                     return std::nullopt;
                 }
                 return l.type;
             })
        .def_prop_ro("name", [](const view_t &v) -> std::optional<nb::bytes> {
                 const object::layout_t l = layout_of(v);
                 if (!l.has_name) {
                     return std::nullopt;
                 }
                 return nb::bytes(reinterpret_cast<const char *>(v.space->base() + v.at + l.name_at), l.name_len);
             })
        .def_prop_ro("payload", [](const view_t &v) -> std::optional<nb::bytes> {
                 const object::layout_t l = layout_of(v);
                 if (!l.has_payload) {
                     return std::nullopt;
                 }
                 return nb::bytes(
                     reinterpret_cast<const char *>(v.space->base() + v.at + l.payload_at), l.payload_len);
             })
        .def_prop_ro("context", [](const view_t &v) -> std::optional<std::vector<uint64_t>> {
                 const object::layout_t l = layout_of(v);
                 if (!l.has_context) {
                     return std::nullopt;
                 }
                 std::vector<uint64_t> out;
                 for (unsigned i = 0; i < l.context_len; ++i) {
                     out.push_back(pymergetic_rxf_object_load(v.space->base() + v.at + l.context_at + 8u * i, 8));
                 }
                 return out;
             })
        .def("word",
             [](const view_t &v, const std::string &name) -> std::optional<uint64_t> {
                 return object_of(v)->word(layout_of(v), role_of(name));
             },
             nb::arg("name"), "a word by the name of its role, None when the object has not switched it on")
        .def("set_word",
             [](const view_t &v, const std::string &name, uint64_t value) {
                 v.space->refuse_when_read_only();
                 check(object_of(v)->word_set(layout_of(v), role_of(name), value));
             },
             nb::arg("name"), nb::arg("value"), "set a word the object has; refused (missing) when it has not")
        .def("set_type",
             [](const view_t &v, uint64_t value) {
                 v.space->refuse_when_read_only();
                 check(object_of(v)->type_set(layout_of(v), value));
             },
             nb::arg("value"), "set the type; the value has to fit the width the caps chose")
        .def_prop_ro("id", [](const view_t &v) {
                 return object_of(v)->word(layout_of(v), pymergetic_rxf_object_word_identity_me);
             });

    nb::class_<space_t>(m, "Arena")
        .def("__init__",
             [](space_t *self, uint64_t capacity) {
                 if (capacity < pymergetic_rxf_arena_root_size) {
                     throw nb::value_error("an arena holds at least the root: 128 bytes");
                 }
                 new (self) space_t(capacity);
                 check(self->band().init(capacity));
             },
             nb::arg("capacity"), "plain space of that many bytes with the root in it, nothing else")
        .def_static("from_bytes",
             [](nb::bytes raw, std::optional<uint64_t> capacity) {
                 const uint64_t size = capacity.value_or(raw.size());
                 if (size < raw.size()) {
                     throw nb::value_error("the capacity is smaller than the bytes");
                 }
                 auto space = std::make_unique<space_t>(size);
                 std::memcpy(space->base(), raw.c_str(), raw.size());
                 /* the bytes come from elsewhere: the root is checked once, here, before anything trusts it (a copy is
                  * nobody's to write: whatever lock and epoch it carries is a crash, and `recover` is for that) */
                 const int32_t status = space->band().open_as_it_lies(size);
                 if (status != pymergetic_rxf_object_status_ok) {
                     const std::optional<uint64_t> promised = space->band().world(pymergetic_rxf_arena_world_limit);
                     if (promised && *promised > size) {
                         throw nb::value_error("the root says more room than there is");
                     }
                     refuse_open(status, reinterpret_cast<const uint8_t *>(raw.c_str()), raw.size());
                 }
                 /* an arena opened in more room than its image had gets the larger limit */
                 if (world_of(*space, pymergetic_rxf_arena_world_limit) < size) {
                     check(space->band().world_set(pymergetic_rxf_arena_world_limit, size));
                 }
                 return space;
             },
             nb::arg("raw"), nb::arg("capacity") = nb::none(),
             "open the bytes of an arena, optionally in more room than they had")
        .def_static("attach",
             [](nb::object buffer, bool writable, bool create, bool as_it_lies) {
                 auto space = std::make_unique<space_t>();
                 const int flags = writable ? PyBUF_WRITABLE : PyBUF_SIMPLE;
                 if (PyObject_GetBuffer(buffer.ptr(), &space->held, flags) != 0) {
                     throw nb::python_error();
                 }
                 space->has_buffer = true; /* from here the arena releases the buffer, whatever happens next */
                 space->external = static_cast<uint8_t *>(space->held.buf);
                 space->writable = writable;
                 space->size = static_cast<uint64_t>(space->held.len);
                 if (reinterpret_cast<uintptr_t>(space->external) % 8 != 0) {
                     throw nb::value_error("the memory is not on a grid of 8");
                 }
                 if (create) {
                     if (!writable) {
                         throw nb::value_error("an arena is made in memory that can be written");
                     }
                     if (space->size < pymergetic_rxf_arena_root_size) {
                         throw nb::value_error("an arena holds at least the root");
                     }
                     std::memset(space->external, 0, space->size);
                     check(space->band().init(space->size));
                     return space;
                 }
                 /* memory that holds an arena already: it is checked once, here, and then used where it is */
                 const int32_t status = as_it_lies ? space->band().open_as_it_lies(space->size) : space->band().open(space->size);
                 if (status != pymergetic_rxf_object_status_ok) {
                     const std::optional<uint64_t> promised = space->band().world(pymergetic_rxf_arena_world_limit);
                     if (promised && *promised > space->size) {
                         throw nb::value_error("the root says more room than there is");
                     }
                     refuse_open(status, space->external, space->size);
                 }
                 return space;
             },
             nb::arg("buffer"), nb::arg("writable") = true, nb::arg("create") = false, nb::arg("as_it_lies") = false,
             "use memory as an arena without copying it: any buffer (shared memory, a mapped file); `create` "
             "zeroes it and writes the root, otherwise it is opened as it is. A read-only attach refuses every "
             "change. The arena keeps the buffer until it is gone. The check waits for a quiet structure when others write "
             "(BusyError); `as_it_lies` takes the band as it is, for whoever recovers a band that a writer died in")
        .def_prop_ro("writable", [](const space_t &s) { return s.writable; },
                     "false when the memory was attached read-only")
        .def_prop_ro("owns_memory", [](const space_t &s) { return s.external == nullptr; },
                     "true when the bytes are the arena's own, false when they are memory it was attached to")
        .def_prop_ro("capacity", [](const space_t &s) { return s.size; }, "the bytes of the arena")
        .def_prop_ro("limit", [](space_t &s) { return world_of(s, pymergetic_rxf_arena_world_limit); },
                     "the capacity as the root says it")
        .def_prop_ro("frontier", [](space_t &s) { return world_of(s, pymergetic_rxf_arena_world_frontier); },
                     "the fill marker: where the next object stands")
        .def_prop_ro("mint", [](space_t &s) { return world_of(s, pymergetic_rxf_arena_world_mint); },
                     "the next id to give")
        .def("set_mint",
             [](space_t &s, uint64_t mint) {
                 if (mint < world_of(s, pymergetic_rxf_arena_world_mint)) {
                     throw nb::value_error("the mint only moves forward");
                 }
                 check(s.wband().world_set(pymergetic_rxf_arena_world_mint, mint));
             },
             nb::arg("mint"), "move the mint forward: the ids in between are never given")
        .def_prop_ro("index_at", [](space_t &s) { return world_of(s, pymergetic_rxf_arena_world_index); },
                     "where the index of the ids stands in the band (a position, void after any write), 0 while "
                     "the band has none")
        .def("build_index",
             [](space_t &s) {
                 int made = 0;
                 check(s.wband().index_build(made));
                 return made != 0;
             },
             "make the index of the ids when the band has none, or write it again from the band; True when it was "
             "made. With it, `locate` and every lookup by id is no longer a walk over the band")
        .def("drop_index", [](space_t &s) { check(s.wband().index_drop()); },
             "take the index away (an image may leave it out; the band builds it again when it is opened for writing)")
        .def_prop_ro("tight", [](space_t &s) { return world_of(s, pymergetic_rxf_arena_world_tight); },
                     "the weight from which the sections are tight (they grow by what they need and no slack, and "
                     "`compact` has closed their holes); 0 when none is")
        .def("compact",
             [](space_t &s, uint64_t weight) {
                 uint64_t saved = 0;
                 check(s.wband().compact(weight, saved));
                 return saved;
             },
             nb::arg("weight"),
             "close the holes in the sections whose border weighs `weight` or more: their objects move down, the "
             "room that is freed is one hole behind them. The weight is kept (`tight`): those sections grow by what "
             "they need and no slack from now on. 0 closes nothing and says that no section is tight. Returns the "
             "bytes freed; positions behind the first closed hole change, ids do not")
        .def("make",
             [](space_t &s, uint64_t parent, std::optional<uint64_t> type, const std::optional<text_t> &name,
                const std::optional<text_t> &payload, std::optional<std::vector<uint64_t>> context, bool hold,
                std::optional<std::map<std::string, uint64_t>> words, bool forward_type,
                std::optional<uint64_t> before, uint64_t gap) {
                 arena::spec_t spec;
                 spec.gap = gap;
                 spec.forward_type = forward_type ? 1 : 0;
                 spec.before = before.value_or(0);
                 object::form::form_t form;
                 for (unsigned role = pymergetic_rxf_object_word_ring_parent;
                      role <= pymergetic_rxf_object_word_identity_next; ++role) {
                     form.word(role);
                 }
                 spec.word[pymergetic_rxf_object_word_ring_parent] = parent;
                 if (hold) {
                     form.word(pymergetic_rxf_object_word_hold_head).word(pymergetic_rxf_object_word_hold_count);
                 }
                 if (type) {
                     form.type(*type);
                 }
                 std::string payload_bytes;
                 if (payload) {
                     /* a value of a type that gives its length has no length of its own: the root knows it */
                     int64_t fixed = -1;
                     if (type) {
                         check(s.band().fixed_length(*type, fixed));
                     }
                     payload_bytes = to_bytes(*payload);
                     form.payload(payload_bytes.size(), fixed);
                     spec.payload = reinterpret_cast<const uint8_t *>(payload_bytes.data());
                 }
                 std::string name_bytes;
                 if (name) {
                     name_bytes = to_bytes(*name);
                     if (name_bytes.size() > 255) {
                         throw nb::value_error("a name has at most 255 bytes");
                     }
                     form.name(static_cast<uint8_t>(name_bytes.size()));
                     spec.name = reinterpret_cast<const uint8_t *>(name_bytes.data());
                 }
                 std::vector<uint64_t> context_words;
                 if (context) {
                     if (context->size() > 255) {
                         throw nb::value_error("a context has at most 255 words");
                     }
                     context_words = *context;
                     form.context(static_cast<uint8_t>(context_words.size()));
                     spec.context = context_words.data();
                 }
                 if (words) {
                     for (const auto &entry : *words) {
                         const unsigned role = role_of(entry.first);
                         if (managed(role)) {
                             throw nb::value_error(("the arena gives this word: " + entry.first).c_str());
                         }
                         form.word(role);
                         spec.word[role] = entry.second;
                     }
                 }
                 spec.form = form;
                 uint64_t id;
                 check(s.wband().make(spec, id));
                 return id;
             },
             nb::kw_only(), nb::arg("parent"), nb::arg("type") = nb::none(), nb::arg("name") = nb::none(),
             nb::arg("payload") = nb::none(), nb::arg("context") = nb::none(), nb::arg("hold") = false,
             nb::arg("words") = nb::none(), nb::arg("forward_type") = false,
             nb::arg("before") = nb::none(), nb::arg("gap") = 0,
             "make an object (in a hole of its section that fits, or at the frontier) and link it: its id. It gets "
             "an identity, a place in the ring of the parent, and hold words when asked. Its type has to be an "
             "object that exists; only the bootstrap names a type that is made later (forward_type). `gap` is "
             "room left as a hole in front of it (at the frontier only): the reserve of the section a border ends")
        .def("reserve",
             [](space_t &s, uint64_t bound) {
                 uint64_t at;
                 check(s.band().reserve(bound, at));
                 return at;
             },
             nb::arg("bound"), "the position an object of at most `bound` bytes would stand at; takes nothing")
        .def("commit",
             [](space_t &s, uint64_t at, uint64_t actual) { check(s.wband().commit(at, actual)); },
             nb::arg("at"), nb::arg("actual"), "take the room: the object at `at` is `actual` bytes")
        .def_prop_ro("hole_head", [](space_t &s) { return world_of(s, pymergetic_rxf_arena_world_hole_head); },
                     "the position of the lowest hole, 0 when there is none")
        .def_prop_ro("hole_count", [](space_t &s) { return world_of(s, pymergetic_rxf_arena_world_hole_count); },
                     "how many holes the band holds: the room of released objects")
        .def("fixed_length",
             [](space_t &s, uint64_t type) -> std::optional<uint64_t> {
                 int64_t fixed;
                 check(s.band().fixed_length(type, fixed));
                 if (fixed < 0) {
                     return std::nullopt;
                 }
                 return static_cast<uint64_t>(fixed);
             },
             nb::arg("type"), "the payload length the instances of a type have, None when the type gives none")
        .def("set_fixed_length",
             [](space_t &s, uint64_t type, uint64_t length) { check(s.wband().fixed_length_set(type, length)); },
             nb::arg("type"), nb::arg("length"),
             "say that the instances of a type (an object below 256) have a payload of this many bytes, "
             "0 to 254; refused while objects have the type, unless it is the length it already has")
        .def_prop_ro("free_ids",
                     [](space_t &s) {
                         std::vector<uint64_t> flat(2 * pymergetic_rxf_arena_free_first);
                         uint64_t count = 0;
                         int32_t status = s.band().free_ranges(flat.data(), flat.size() / 2, count);
                         if (status == pymergetic_rxf_object_status_no_space) {
                             /* the register holds more than that: `count` says how many, ask again with room */
                             flat.resize(2 * count);
                             uint64_t again = 0;
                             status = s.band().free_ranges(flat.data(), count, again);
                         }
                         check(status);
                         std::vector<std::pair<uint64_t, uint64_t>> out;
                         for (uint64_t i = 0; i < count; ++i) {
                             out.emplace_back(flat[2 * i], flat[2 * i + 1]);
                         }
                         return out;
                     },
                     "the register of the free ids: ranges (start, number), lowest first; none while it is not made")
        .def("set_free_ids",
             [](space_t &s, const std::vector<std::pair<uint64_t, uint64_t>> &ranges) {
                 std::vector<uint64_t> flat;
                 for (const auto &range : ranges) {
                     flat.push_back(range.first);
                     flat.push_back(range.second);
                 }
                 check(s.wband().free_ranges_set(flat.data(), ranges.size()));
             },
             nb::arg("ranges"),
             "write the register of the free ids: ranges (start, number), sorted, apart from each other and "
             "below the mint; the register is made, or made larger, when it has not the room")
        .def("children",
             [](space_t &s, uint64_t holder) {
                 /* the door reads the ring as one stable piece; a ring that grew between two reads is read again */
                 std::vector<uint64_t> out(64);
                 uint64_t count = 0;
                 int32_t status = pymergetic_rxf_object_status_no_space;
                 for (unsigned tries = 0; tries < 8 && status == pymergetic_rxf_object_status_no_space; ++tries) {
                     status = s.band().children(holder, out.data(), out.size(), count);
                     if (status == pymergetic_rxf_object_status_no_space) {
                         out.resize(count);
                     }
                 }
                 check(status);
                 out.resize(count);
                 return out;
             },
             nb::arg("holder"),
             "the ids of the children of a holder, in the order of its ring, read as one stable piece "
             "(BusyError when the structure does not hold still; missing for an unknown holder; invalid for one "
             "that holds nothing)")
        .def_prop_ro("epoch",
                     [](space_t &s) {
                         uint64_t value = 0;
                         check(s.band().epoch(value));
                         return value;
                     },
                     "the epoch of the structure: odd while a door writes it, at least two higher after every write door")
        .def("freeze",
             [](space_t &s) { check(s.wband().freeze()); },
             "hold the structure still: the lock of the root without a move of the epoch. Readers go on, writers "
             "get BusyError until thaw")
        .def("thaw", [](space_t &s) { s.wband().thaw(); }, "give the lock of the root back (after freeze)")
        .def("recover",
             [](space_t &s) {
                 int changed = 0;
                 check(s.wband().recover(changed));
                 return changed != 0;
             },
             "after a writer died holding the lock: clear the lock and make the epoch even; true when it had to. "
             "Only for whoever knows that nobody holds the lock for real")
        .def("find",
             [](space_t &s, uint64_t holder, const text_t &name) -> std::optional<uint64_t> {
                 uint64_t at;
                 check(s.band().locate(holder, at));  /* an unknown holder is refused, not "no such child" */
                 const std::string raw = to_bytes(name);
                 uint64_t id;
                 const int32_t status =
                     s.band().find(holder, reinterpret_cast<const uint8_t *>(raw.data()), raw.size(), id);
                 if (status == pymergetic_rxf_object_status_missing) {
                     return std::nullopt;
                 }
                 check(status);
                 return id;
             },
             nb::arg("holder"), nb::arg("name"), "the child of a holder with that name, None when it has none")
        .def("move",
             [](space_t &s, uint64_t id, uint64_t holder, std::optional<uint64_t> before) {
                 check(s.wband().move(id, holder, before.value_or(0)));
             },
             nb::arg("id"), nb::arg("holder"), nb::arg("before") = nb::none(),
             "hang an object under another holder: last in its ring, or in front of its child `before`; same id")
        .def("release", [](space_t &s, uint64_t id) { check(s.wband().release(id)); }, nb::arg("id"),
             "release an object: it leaves its ring and the circle, its id is free again, and its room is a hole")
        .def("locate",
             [](space_t &s, uint64_t id) -> std::optional<uint64_t> {
                 uint64_t at;
                 const int32_t status = s.band().locate(id, at);
                 if (status == pymergetic_rxf_object_status_missing) {
                     return std::nullopt;
                 }
                 check(status);
                 return at;
             },
             nb::arg("id"), "where an id lives, None when there is no such id")
        .def("object",
             [](nb::pointer_and_handle<space_t> self, uint64_t id) -> std::optional<view_t> {
                 uint64_t at;
                 const int32_t status = self.p->band().locate(id, at);
                 if (status == pymergetic_rxf_object_status_missing) {
                     return std::nullopt;
                 }
                 check(status);
                 return make_view(self.h, self.p, at);
             },
             nb::arg("id"), "the object with an id, None when there is none")
        .def("at",
             [](nb::pointer_and_handle<space_t> self, uint64_t at) {
                 object::layout_t layout;
                 check(self.p->band().layout_at(at, layout));
                 return make_view(self.h, self.p, at);
             },
             nb::arg("at"), "the object at a position")
        .def("objects",
             [](nb::pointer_and_handle<space_t> self) {
                 std::vector<view_t> out;
                 uint64_t at = 0;
                 const uint64_t frontier = world_of(*self.p, pymergetic_rxf_arena_world_frontier);
                 while (at < frontier) {
                     uint64_t next;
                     check(self.p->band().next(at, next));
                     out.push_back(make_view(self.h, self.p, at));
                     at = next;
                 }
                 return out;
             },
             "every object of the band, from byte 0 to the frontier")
        .def("bytes",
             [](space_t &s) {
                 return nb::bytes(reinterpret_cast<const char *>(s.base()), world_of(s, pymergetic_rxf_arena_world_frontier));
             },
             "the band: the bytes from arena byte 0 to the frontier")
        .def("read",
             [](space_t &s, uint64_t at, uint64_t size) {
                 if (at > s.size || size > s.size - at) {
                     throw nb::index_error("beyond the arena");
                 }
                 return nb::bytes(reinterpret_cast<const char *>(s.base() + at), size);
             },
             nb::arg("at"), nb::arg("size"), "a copy of `size` bytes of the arena from a position")
        .def("poke",
             [](space_t &s, uint64_t at, nb::bytes data) {
                 s.refuse_when_read_only();
                 if (at > s.size || data.size() > s.size - at) {
                     throw nb::index_error("beyond the arena");
                 }
                 std::memcpy(s.base() + at, data.c_str(), data.size());
             },
             nb::arg("at"), nb::arg("data"), "write bytes into the arena, unchecked by the format (for tests that break it)");
}

} // namespace pymergetic::rxf::bind
