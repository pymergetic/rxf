/* The object's python face: the arena, the objects, the ids that exist from the start.
 *
 * The arena is plain space. An empty arena has nothing in it: the root is
 * placed by make_root, and every further object by make. The doors read and
 * write objects through the same head and spec as the C side, so what is put
 * in by a setter comes out of a getter, and the tests hold the model to
 * itself that way (encode and decode do the same for a single object, without
 * an arena). */

#include "pymergetic/rxf/object/__init__.h"

#include <nanobind/nanobind.h>
#include <nanobind/stl/map.h>
#include <nanobind/stl/optional.h>
#include <nanobind/stl/pair.h>
#include <nanobind/stl/string.h>
#include <nanobind/stl/tuple.h>
#include <nanobind/stl/vector.h>

#include "pymergetic/rxf/__bind__.hpp"

#include <cstring>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace nb = nanobind;

namespace {

using words_map = std::map<std::string, uint64_t>;

/* the bytes of a python bytes or str (a str is UTF-8) */
std::string to_bytes(nb::handle h) {
    if (nb::isinstance<nb::bytes>(h)) {
        nb::bytes b = nb::borrow<nb::bytes>(h);
        return std::string(b.c_str(), b.size());
    }
    if (nb::isinstance<nb::str>(h)) {
        return nb::cast<std::string>(h);
    }
    throw nb::type_error("expected bytes or str");
}

/* a spec and the buffers it points into */
struct built_spec {
    pymergetic_rxf_object_spec_t spec;
    std::string name;
    std::string payload;
    std::vector<uint64_t> context;
    built_spec() {
        pymergetic_rxf_object_spec_init(&spec);
    }
};

/* the words the arena gives and the ring and hold groups belong to it */
bool managed_role(pymergetic_rxf_object_words_header_word_t role) {
    switch (role) {
    case pymergetic_rxf_object_words_header_word_identity_me:
    case pymergetic_rxf_object_words_header_word_identity_prev:
    case pymergetic_rxf_object_words_header_word_identity_next:
    case pymergetic_rxf_object_words_header_word_ring_parent:
    case pymergetic_rxf_object_words_header_word_ring_prev:
    case pymergetic_rxf_object_words_header_word_ring_next:
    case pymergetic_rxf_object_words_header_word_hold_head:
    case pymergetic_rxf_object_words_header_word_hold_count:
        return true;
    default:
        return false;
    }
}

pymergetic_rxf_object_words_header_word_t role_of(const std::string &name) {
    pymergetic_rxf_object_words_header_word_t role;
    if (pymergetic_rxf_object_words_header_caps_word_from_name(name.c_str(), &role) != 0) {
        throw nb::value_error(("no such word: " + name).c_str());
    }
    return role;
}

/* the fields of a spec from the python arguments; `free_words` lets the
 * words of the groups the arena manages be set too (a bare encode needs them) */
void fill_spec(built_spec &b, std::optional<uint64_t> type, const nb::object &name,
               const nb::object &payload, bool payload_by_type,
               const std::optional<std::vector<uint64_t>> &context,
               const std::optional<words_map> &words, bool free_words) {
    pymergetic_rxf_object_spec_t &spec = b.spec;
    if (type) {
        spec.has_type = 1;
        spec.type = *type;
    }
    if (!name.is_none()) {
        b.name = to_bytes(name);
        spec.has_name = 1;
        spec.name = reinterpret_cast<const uint8_t *>(b.name.data());
        spec.name_len = b.name.size();
    }
    if (!payload.is_none()) {
        b.payload = to_bytes(payload);
        spec.has_payload = 1;
        spec.payload = reinterpret_cast<const uint8_t *>(b.payload.data());
        spec.payload_len = b.payload.size();
        spec.payload_by_type = payload_by_type ? 1 : 0;
    } else if (payload_by_type) {
        throw nb::value_error("payload_by_type needs a payload");
    }
    if (context) {
        b.context = *context;
        spec.has_context = 1;
        spec.context = b.context.data();
        spec.context_words = b.context.size();
    }
    if (words) {
        for (const auto &entry : *words) {
            pymergetic_rxf_object_words_header_word_t role = role_of(entry.first);
            if (!free_words && managed_role(role)) {
                throw nb::value_error(("the arena gives this word: " + entry.first).c_str());
            }
            pymergetic_rxf_bind_check(pymergetic_rxf_object_spec_word(&spec, role, entry.second));
        }
    }
}

/* what the head of an object says, as a python dict */
nb::dict head_dict(const uint8_t *object, const pymergetic_rxf_object_head_t &h) {
    nb::dict d;
    d["size"] = h.size;
    d["caps"] = nb::bytes(reinterpret_cast<const char *>(object), h.caps_count);
    d["type_width"] = h.type_width;
    if (h.type_width) {
        d["type"] = h.type;
    } else {
        d["type"] = nb::none();
    }
    if (h.has_name) {
        d["name"] = nb::bytes(reinterpret_cast<const char *>(object + h.name_at), h.name_len);
    } else {
        d["name"] = nb::none();
    }
    if (h.has_payload) {
        d["payload"] = nb::bytes(reinterpret_cast<const char *>(object + h.payload_at), h.payload_len);
    } else {
        d["payload"] = nb::none();
    }
    d["payload_by_type"] = h.has_payload && h.payload_width == 0;
    if (h.has_context) {
        nb::list context;
        for (uint64_t i = 0; i < h.context_len; ++i) {
            uint64_t value;
            std::memcpy(&value, object + h.context_at + 8 * i, sizeof(value));
            context.append(value);
        }
        d["context"] = context;
    } else {
        d["context"] = nb::none();
    }
    nb::dict words;
    for (int role = 0; role < (int)pymergetic_rxf_object_words_header_word_count; ++role) {
        auto r = static_cast<pymergetic_rxf_object_words_header_word_t>(role);
        uint64_t value;
        if (pymergetic_rxf_object_word_get(object, &h, r, &value) == 0) {
            words[pymergetic_rxf_object_words_header_caps_word_name(r)] = value;
        }
    }
    d["words"] = words;
    d["padding_clean"] = pymergetic_rxf_object_head_padding_clean(object, &h) == 0;
    return d;
}

uint8_t *arena_of(pymergetic_rxf_band_t &self) {
    return self.bytes.get();
}

pymergetic_rxf_object_root_world_t *world_of(pymergetic_rxf_band_t &self) {
    pymergetic_rxf_object_root_world_t *world;
    pymergetic_rxf_bind_check(pymergetic_rxf_object_root_world_at(arena_of(self), &world));
    return world;
}

/* an object of the arena by id: where it stands and its head */
struct located {
    uint64_t at;
    pymergetic_rxf_object_head_t head;
};

located locate(pymergetic_rxf_band_t &self, uint64_t id) {
    located where;
    pymergetic_rxf_bind_check(pymergetic_rxf_object_words_identity_locate(
        arena_of(self), id, &where.at, &where.head));
    return where;
}

/* the ids that exist from the start, by their names */
struct id_row {
    const char *name;
    uint64_t value;
};

const id_row id_rows[] = {
    {"ROOT", pymergetic_rxf_object_bootstrap_id_root},
    {"PYMERGETIC", pymergetic_rxf_object_bootstrap_id_pymergetic},
    {"RXF", pymergetic_rxf_object_bootstrap_id_rxf},
    {"TYPES", pymergetic_rxf_object_bootstrap_id_types},
    {"TYPE", pymergetic_rxf_object_bootstrap_id_type},
    {"MODULE", pymergetic_rxf_object_bootstrap_id_module},
    {"ROOT_TYPE", pymergetic_rxf_object_bootstrap_id_root_type},
    {"BORDER", pymergetic_rxf_object_bootstrap_id_border},
    {"UINT", pymergetic_rxf_object_bootstrap_id_uint},
    {"U8", pymergetic_rxf_object_bootstrap_id_u8},
    {"U16", pymergetic_rxf_object_bootstrap_id_u16},
    {"U32", pymergetic_rxf_object_bootstrap_id_u32},
    {"U64", pymergetic_rxf_object_bootstrap_id_u64},
    {"INT", pymergetic_rxf_object_bootstrap_id_int},
    {"I8", pymergetic_rxf_object_bootstrap_id_i8},
    {"I16", pymergetic_rxf_object_bootstrap_id_i16},
    {"I32", pymergetic_rxf_object_bootstrap_id_i32},
    {"I64", pymergetic_rxf_object_bootstrap_id_i64},
    {"FLOAT", pymergetic_rxf_object_bootstrap_id_float},
    {"F32", pymergetic_rxf_object_bootstrap_id_f32},
    {"F64", pymergetic_rxf_object_bootstrap_id_f64},
    {"BOOL", pymergetic_rxf_object_bootstrap_id_bool},
    {"BYTES", pymergetic_rxf_object_bootstrap_id_bytes},
    {"STRING", pymergetic_rxf_object_bootstrap_id_string},
    {"LIST", pymergetic_rxf_object_bootstrap_id_list},
    {"MAP", pymergetic_rxf_object_bootstrap_id_map},
    {"CLASS", pymergetic_rxf_object_bootstrap_id_class},
    {"FUNCTION", pymergetic_rxf_object_bootstrap_id_function},
    {"NONE", pymergetic_rxf_object_bootstrap_id_none},
    {"REF", pymergetic_rxf_object_bootstrap_id_ref},
    {"STRUCT", pymergetic_rxf_object_bootstrap_id_struct},
    {"METHOD", pymergetic_rxf_object_bootstrap_id_method},
    {"INTRINSIC", pymergetic_rxf_object_bootstrap_id_intrinsic},
    {"LAST_EARLY", pymergetic_rxf_object_bootstrap_id_last_early},
    {"FIRST_LATE", pymergetic_rxf_object_bootstrap_id_first_late},
    {"IMAGE", pymergetic_rxf_object_bootstrap_id_image},
    {"ORIGINAL", pymergetic_rxf_object_bootstrap_id_original},
    {"CHANGED", pymergetic_rxf_object_bootstrap_id_changed},
    {"STATE", pymergetic_rxf_object_bootstrap_id_state},
    {"TEMP", pymergetic_rxf_object_bootstrap_id_temp},
};

} // namespace

void pymergetic_rxf_object_bind(nb::module_ &m) {
    nb::exception<pymergetic_rxf_object_error>(m, "ObjectError", PyExc_ValueError);

    /* the ids that exist from the start */
    nb::module_ ids = m.def_submodule("ids", "the ids of the objects that exist from the start");
    for (const id_row &row : id_rows) {
        ids.attr(row.name) = row.value;
    }

    /* one object, without an arena: a spec to bytes and bytes to a head */
    m.def("encode",
          [](std::optional<uint64_t> type, nb::object name, nb::object payload,
             bool payload_by_type, std::optional<std::vector<uint64_t>> context,
             std::optional<words_map> words) {
              built_spec b;
              fill_spec(b, type, name, payload, payload_by_type, context, words, true);
              pymergetic_rxf_object_head_t head;
              pymergetic_rxf_bind_check(pymergetic_rxf_object_spec_plan(&b.spec, &head));
              std::vector<uint8_t> out(head.size);
              int64_t written = pymergetic_rxf_object_spec_write(out.data(), out.size(), &b.spec, &head);
              if (written < 0) {
                  pymergetic_rxf_bind_check((int32_t)-written);
              }
              return nb::bytes(reinterpret_cast<const char *>(out.data()), out.size());
          },
          nb::kw_only(), nb::arg("type") = nb::none(), nb::arg("name") = nb::none(),
          nb::arg("payload") = nb::none(), nb::arg("payload_by_type") = false,
          nb::arg("context") = nb::none(), nb::arg("words") = nb::none(),
          "the bytes of one object: every word may be set, no arena gives any");

    m.def("decode",
          [](nb::bytes raw) {
              pymergetic_rxf_object_head_t head;
              const uint8_t *at = reinterpret_cast<const uint8_t *>(raw.c_str());
              pymergetic_rxf_bind_check(pymergetic_rxf_object_head_read(at, raw.size(), &head));
              return head_dict(at, head);
          },
          nb::arg("raw"), "what the head of the object at the start of the bytes says");

    nb::class_<pymergetic_rxf_band_t>(m, "Arena")
        .def(nb::init<size_t>(), nb::arg("capacity"),
             "plain space of that many bytes, nothing in it yet")
        .def("capacity", [](pymergetic_rxf_band_t &self) { return self.size; },
             "the bytes of the arena")
        .def("make_root",
             [](pymergetic_rxf_band_t &self, uint64_t type) {
                 pymergetic_rxf_bind_check(pymergetic_rxf_object_root_make(
                     arena_of(self), self.size, type));
                 return (uint64_t)0;
             },
             nb::arg("type"),
             "place the root at byte 0 as an instance of a type: its id, 0")
        .def("make",
             [](pymergetic_rxf_band_t &self, std::optional<uint64_t> type, nb::object name,
                nb::object payload, bool payload_by_type,
                std::optional<std::vector<uint64_t>> context, std::optional<uint64_t> parent,
                bool hold, std::optional<words_map> words) {
                 built_spec b;
                 fill_spec(b, type, name, payload, payload_by_type, context, words, false);
                 pymergetic_rxf_object_spec_t &spec = b.spec;
                 /* every object has an identity, the arena gives the three words */
                 pymergetic_rxf_object_spec_word(&spec, pymergetic_rxf_object_words_header_word_identity_me, 0);
                 pymergetic_rxf_object_spec_word(&spec, pymergetic_rxf_object_words_header_word_identity_prev, 0);
                 pymergetic_rxf_object_spec_word(&spec, pymergetic_rxf_object_words_header_word_identity_next, 0);
                 if (parent) {
                     pymergetic_rxf_object_spec_word(&spec, pymergetic_rxf_object_words_header_word_ring_parent, *parent);
                     pymergetic_rxf_object_spec_word(&spec, pymergetic_rxf_object_words_header_word_ring_prev, 0);
                     pymergetic_rxf_object_spec_word(&spec, pymergetic_rxf_object_words_header_word_ring_next, 0);
                 }
                 if (hold) {
                     pymergetic_rxf_object_spec_word(&spec, pymergetic_rxf_object_words_header_word_hold_head, 0);
                     pymergetic_rxf_object_spec_word(&spec, pymergetic_rxf_object_words_header_word_hold_count, 0);
                 }
                 uint64_t id;
                 pymergetic_rxf_bind_check(pymergetic_rxf_object_make(arena_of(self), &spec, &id));
                 return id;
             },
             nb::kw_only(), nb::arg("type") = nb::none(), nb::arg("name") = nb::none(),
             nb::arg("payload") = nb::none(), nb::arg("payload_by_type") = false,
             nb::arg("context") = nb::none(), nb::arg("parent") = nb::none(),
             nb::arg("hold") = false, nb::arg("words") = nb::none(),
             "place an object and link it into the tree: its id. It gets an identity, a "
             "place in the ring of the parent (when there is one) and hold words (when asked)")
        .def("object",
             [](pymergetic_rxf_band_t &self, uint64_t id) -> nb::object {
                 uint64_t at;
                 pymergetic_rxf_object_head_t head;
                 int32_t status = pymergetic_rxf_object_words_identity_locate(
                     arena_of(self), id, &at, &head);
                 if (status == pymergetic_rxf_object_status_missing) {
                     return nb::none();
                 }
                 pymergetic_rxf_bind_check(status);
                 nb::dict d = head_dict(arena_of(self) + at, head);
                 d["id"] = id;
                 d["at"] = at;
                 return d;
             },
             nb::arg("id"), "what an object says, None when there is no such id")
        .def("read_at",
             [](pymergetic_rxf_band_t &self, uint64_t at) {
                 if (at >= self.size) {
                     throw nb::index_error("beyond the arena");
                 }
                 pymergetic_rxf_object_head_t head;
                 pymergetic_rxf_bind_check(pymergetic_rxf_object_head_read(
                     arena_of(self) + at, self.size - at, &head));
                 nb::dict d = head_dict(arena_of(self) + at, head);
                 d["at"] = at;
                 return d;
             },
             nb::arg("at"), "what the object at a position says")
        .def("walk",
             [](pymergetic_rxf_band_t &self) {
                 pymergetic_rxf_object_root_world_t *world = world_of(self);
                 std::vector<std::pair<uint64_t, uint64_t>> out;
                 uint64_t pos = 0;
                 while (pos < world->frontier) {
                     pymergetic_rxf_object_head_t head;
                     pymergetic_rxf_bind_check(pymergetic_rxf_object_head_read(
                         arena_of(self) + pos, world->limit - pos, &head));
                     out.emplace_back(pos, head.size);
                     pos += head.size;
                 }
                 return out;
             },
             "every object of the band from byte 0 to the frontier: (position, size)")
        .def("place",
             [](pymergetic_rxf_band_t &self, uint64_t id) -> std::optional<uint64_t> {
                 uint64_t at;
                 int32_t status = pymergetic_rxf_object_words_identity_place(arena_of(self), id, &at);
                 if (status == pymergetic_rxf_object_status_missing) {
                     return std::nullopt;
                 }
                 pymergetic_rxf_bind_check(status);
                 return at;
             },
             nb::arg("id"), "where an id lives, None when there is no such id")
        .def("limit", [](pymergetic_rxf_band_t &self) { return world_of(self)->limit; },
             "the capacity of the arena, from the world")
        .def("frontier", [](pymergetic_rxf_band_t &self) { return world_of(self)->frontier; },
             "the fill marker: where the next object is placed")
        .def("mint", [](pymergetic_rxf_band_t &self) { return world_of(self)->mint; },
             "the next id to hand out")
        .def("set_mint",
             [](pymergetic_rxf_band_t &self, uint64_t mint) {
                 pymergetic_rxf_bind_check(pymergetic_rxf_object_root_mint_set(arena_of(self), mint));
             },
             nb::arg("mint"), "move the mint forward, the ids in between are never handed out")
        .def("children",
             [](pymergetic_rxf_band_t &self, uint64_t holder) {
                 std::vector<uint64_t> out;
                 uint64_t first;
                 pymergetic_rxf_bind_check(pymergetic_rxf_object_words_hold_first(arena_of(self), holder, &first));
                 uint64_t id = first;
                 while (id != 0) {
                     out.push_back(id);
                     pymergetic_rxf_bind_check(pymergetic_rxf_object_words_ring_next(arena_of(self), id, &id));
                     if (id == first) {
                         break;
                     }
                 }
                 return out;
             },
             nb::arg("holder"), "the children of a holder, in the order of its ring")
        .def("circle",
             [](pymergetic_rxf_band_t &self) {
                 std::vector<uint64_t> out;
                 uint64_t id;
                 pymergetic_rxf_bind_check(pymergetic_rxf_object_words_identity_next(arena_of(self), 0, &id));
                 while (id != 0) {
                     out.push_back(id);
                     pymergetic_rxf_bind_check(pymergetic_rxf_object_words_identity_next(arena_of(self), id, &id));
                 }
                 return out;
             },
             "every id after the root, in the order the objects were made")
        .def("find",
             [](pymergetic_rxf_band_t &self, uint64_t holder, nb::object name) -> std::optional<uint64_t> {
                 std::string raw = to_bytes(name);
                 uint64_t member;
                 int32_t status = pymergetic_rxf_object_words_ring_find(
                     arena_of(self), holder, reinterpret_cast<const uint8_t *>(raw.data()),
                     raw.size(), &member);
                 if (status == pymergetic_rxf_object_status_missing) {
                     return std::nullopt;
                 }
                 pymergetic_rxf_bind_check(status);
                 return member;
             },
             nb::arg("holder"), nb::arg("name"), "the child of a holder with that name")
        .def("word",
             [](pymergetic_rxf_band_t &self, uint64_t id, const std::string &name) {
                 located where = locate(self, id);
                 uint64_t value;
                 pymergetic_rxf_bind_check(pymergetic_rxf_object_word_get(
                     arena_of(self) + where.at, &where.head, role_of(name), &value));
                 return value;
             },
             nb::arg("id"), nb::arg("name"), "a word of an object, by the name of its role")
        .def("set_word",
             [](pymergetic_rxf_band_t &self, uint64_t id, const std::string &name, uint64_t value) {
                 located where = locate(self, id);
                 pymergetic_rxf_bind_check(pymergetic_rxf_object_word_set(
                     arena_of(self) + where.at, &where.head, role_of(name), value));
             },
             nb::arg("id"), nb::arg("name"), nb::arg("value"),
             "set a word of an object that has it, by the name of its role")
        .def("bytes",
             [](pymergetic_rxf_band_t &self) {
                 return nb::bytes(reinterpret_cast<const char *>(arena_of(self)), self.size);
             },
             "all the bytes of the arena");
}
