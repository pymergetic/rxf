/* One object without an arena, in python: a description to bytes and bytes to a description.
 *
 * `encode` builds the form of the description, makes the object, and writes
 * every word, the context, the payload and the name through the layout.
 * `decode` reads the layout of the bytes it is given and describes what it
 * finds. What encode puts in decode gives back: the tests hold the model to
 * itself that way. */

#include "../__bind__.hpp"
#include "form.hpp"
#include "status.h"

#include <nanobind/stl/map.h>
#include <nanobind/stl/optional.h>
#include <nanobind/stl/string.h>
#include <nanobind/stl/tuple.h>
#include <nanobind/stl/vector.h>

#include <cstring>
#include <map>
#include <optional>
#include <string>
#include <tuple>
#include <vector>

namespace pymergetic::rxf::bind {

namespace {

const char *const word_names[pymergetic_rxf_object_word_count] = {
    "ring_parent", "ring_prev", "ring_next",
    "identity_me", "identity_prev", "identity_next",
    "hold_head", "hold_count",
    "alloc_weight", "alloc_span", "alloc_prev", "alloc_next",
    "magic", "alloc_reserve",
    "version_current", "version_back", "version_prev", "version_next",
    "acl_allow", "acl_deny",
};

/* the payload length a type gives: none is -1 */
int64_t fixed_of(const std::optional<uint64_t> &length) {
    return length ? static_cast<int64_t>(*length) : -1;
}

bool all_zero(const uint8_t *from, const uint8_t *to) {
    for (const uint8_t *p = from; p < to; ++p) {
        if (*p != 0) {
            return false;
        }
    }
    return true;
}

} // namespace

std::string to_bytes(const text_t &text) {
    if (const auto *bytes = std::get_if<nb::bytes>(&text)) {
        return std::string(bytes->c_str(), bytes->size());
    }
    return nb::cast<std::string>(std::get<nb::str>(text));
}

described_t describe(const uint8_t *object, const object::layout_t &l) {
    nb::dict d;
    d["size"] = l.size;
    d["caps"] = nb::bytes(reinterpret_cast<const char *>(object), l.caps_len);
    d["gate"] = object[0];
    d["type_width"] = l.type_width;
    d["type"] = l.type_width ? nb::object(nb::cast(l.type)) : nb::none();
    d["name"] = l.has_name
        ? nb::object(nb::bytes(reinterpret_cast<const char *>(object + l.name_at), l.name_len))
        : nb::none();
    d["payload_width"] = l.payload_width;
    d["payload"] = l.has_payload
        ? nb::object(nb::bytes(reinterpret_cast<const char *>(object + l.payload_at), l.payload_len))
        : nb::none();
    if (l.has_context) {
        nb::list context;
        for (unsigned i = 0; i < l.context_len; ++i) {
            context.append(pymergetic_rxf_object_load(object + l.context_at + 8u * i, 8));
        }
        d["context"] = context;
    } else {
        d["context"] = nb::none();
    }
    nb::dict words;
    for (unsigned role = 0; role < pymergetic_rxf_object_role_limit; ++role) {
        const uint64_t offset = pymergetic_rxf_object_word_offset(&l, role);
        if (offset != 0) {
            words[word_name(role)] = pymergetic_rxf_object_load(object + offset, 8);
        }
    }
    if (l.has_weight) {
        words["alloc_weight"] = l.weight; /* one byte of the prefix, told like the words */
    }
    d["words"] = words;

    nb::dict offsets;
    offsets["words"] = l.words_at;
    if (l.has_weight) {
        offsets["weight"] = l.weight_at;
    }
    offsets["context"] = l.context_at;
    offsets["payload"] = l.payload_at;
    offsets["name"] = l.name_at;
    d["offsets"] = offsets;

    /* the padding: between the prefix and the grid, and behind the last byte */
    const uint64_t prefix_len = static_cast<uint64_t>(l.caps_len) + l.type_width + l.has_name
        + l.has_context + l.payload_width + l.has_weight;
    d["padding_clean"] = all_zero(object + prefix_len, object + l.words_at)
        && all_zero(object + l.name_at + l.name_len, object + l.size);
    return described_t(d);
}


const char *status_name(int32_t status) {
    switch (status) {
    case pymergetic_rxf_object_status_ok: return "ok";
    case pymergetic_rxf_object_status_cut: return "cut";
    case pymergetic_rxf_object_status_gate: return "gate";
    case pymergetic_rxf_object_status_width: return "width";
    case pymergetic_rxf_object_status_reserved: return "reserved";
    case pymergetic_rxf_object_status_length: return "length";
    case pymergetic_rxf_object_status_invalid: return "invalid";
    case pymergetic_rxf_object_status_no_space: return "no_space";
    case pymergetic_rxf_object_status_missing: return "missing";
    case pymergetic_rxf_object_status_broken: return "broken";
    case pymergetic_rxf_object_status_busy: return "busy";
    default: return "unknown";
    }
}

void check(int32_t status) {
    if (status == pymergetic_rxf_object_status_busy) {
        throw busy_error(std::string("refused: ") + status_name(status));
    }
    if (status != pymergetic_rxf_object_status_ok) {
        throw error(std::string("refused: ") + status_name(status));
    }
}

/* the roles 20 and up have no name: `role_20` ... `role_61`, a word that every reader finds the place of */
const char *word_name(unsigned role) {
    static const std::vector<std::string> extension = [] {
        std::vector<std::string> names;
        for (unsigned r = pymergetic_rxf_object_word_count; r < pymergetic_rxf_object_role_limit; r++) {
            names.push_back("role_" + std::to_string(r));
        }
        return names;
    }();
    if (role < pymergetic_rxf_object_word_count) {
        return word_names[role];
    }
    return role < pymergetic_rxf_object_role_limit ? extension[role - pymergetic_rxf_object_word_count].c_str() : "?";
}

unsigned role_of(const std::string &name) {
    for (unsigned role = 0; role < pymergetic_rxf_object_role_limit; role++) {
        if (name == word_name(role)) {
            return role;
        }
    }
    throw nb::value_error(("no such word: " + name).c_str());
}

void bind_object(nb::module_ &m) {
    m.doc() = "one object without an arena: its words, its form, the refusals of the core";
    /* the constructor registers the python exception and the translation from bind::error */
    nb::exception<bind::error> object_error(m, "ObjectError", PyExc_ValueError);
    /* registered after its base: the more special translation is tried first */
    nb::exception<bind::busy_error>(m, "BusyError", object_error);
    nb::exception<bind::stale_error>(m, "StaleViewError", object_error);

    /* the words: name, caps byte, bit - in the order of the bits */
    std::vector<std::tuple<std::string, unsigned, unsigned>> words;
    for (unsigned role = 0; role < pymergetic_rxf_object_word_count; role++) {
        words.emplace_back(word_name(role), pymergetic_rxf_object_word_byte(role), pymergetic_rxf_object_word_bit(role));
    }
    m.def("words", [words] { return words; },
          "the words: name, caps byte and bit of each, in the order of the bits");
    m.def("status_name", [](int32_t status) { return std::string(bind::status_name(status)); },
          nb::arg("status"), "the name of a status the core answers");
    m.attr("ROLE_EXT_FIRST") = static_cast<uint64_t>(pymergetic_rxf_object_role_ext_first);
    m.attr("ROLE_LIMIT") = static_cast<uint64_t>(pymergetic_rxf_object_role_limit);
    m.attr("EXT_MAX") = static_cast<uint64_t>(pymergetic_rxf_object_ext_max);
    m.attr("GATE_LOCK") = static_cast<uint64_t>(pymergetic_rxf_object_gate_lock);
    m.attr("GATE_EXT") = static_cast<uint64_t>(pymergetic_rxf_object_gate_ext);

    m.def("form_size",
          [](std::optional<uint64_t> type, std::optional<uint64_t> name_len,
             std::optional<uint64_t> context_len, std::optional<uint64_t> payload_len,
             std::optional<uint64_t> fixed_length, const std::vector<std::string> &words) {
              if (name_len && *name_len > 255) {
                  throw nb::value_error("a name has at most 255 bytes");
              }
              if (context_len && *context_len > 255) {
                  throw nb::value_error("a context has at most 255 words");
              }
              object::form::form_t form;
              for (const std::string &name : words) {
                  form.word(role_of(name));
              }
              if (type) {
                  form.type(*type);
              }
              if (payload_len) {
                  form.payload(*payload_len, fixed_of(fixed_length));
              }
              if (name_len) {
                  form.name(static_cast<uint8_t>(*name_len));
              }
              if (context_len) {
                  form.context(static_cast<uint8_t>(*context_len));
              }
              uint64_t size;
              check(form.size(size));
              return size;
          },
          nb::kw_only(), nb::arg("type") = nb::none(), nb::arg("name_len") = nb::none(),
          nb::arg("context_len") = nb::none(), nb::arg("payload_len") = nb::none(),
          nb::arg("fixed_length") = nb::none(), nb::arg("words") = std::vector<std::string>{},
          "the exact size of the object with these words, lengths and type; fixed_length is the payload "
          "length the type gives (a value of a type that gives one has no length of its own)");

    m.def("encode",
          [](std::optional<uint64_t> type, const std::optional<text_t> &name, const std::optional<text_t> &payload,
             std::optional<std::vector<uint64_t>> context, std::optional<std::map<std::string, uint64_t>> words,
             std::optional<uint64_t> fixed_length) {
              object::form::form_t form;
              if (words) {
                  for (const auto &entry : *words) {
                      form.word(role_of(entry.first));
                  }
              }
              if (type) {
                  form.type(*type);
              }
              std::string payload_bytes;
              if (payload) {
                  payload_bytes = to_bytes(*payload);
                  form.payload(payload_bytes.size(), fixed_of(fixed_length));
              }
              std::string name_bytes;
              if (name) {
                  name_bytes = to_bytes(*name);
                  if (name_bytes.size() > 255) {
                      throw nb::value_error("a name has at most 255 bytes");
                  }
                  form.name(static_cast<uint8_t>(name_bytes.size()));
              }
              if (context) {
                  if (context->size() > 255) {
                      throw nb::value_error("a context has at most 255 words");
                  }
                  form.context(static_cast<uint8_t>(context->size()));
              }
              uint64_t size;
              check(form.size(size));
              std::vector<uint8_t> out(size);
              check(form.make(out.data(), out.size(), size));

              auto *made = reinterpret_cast<object::object_t *>(out.data());
              object::layout_t layout;
              check(made->layout(out.size(), fixed_of(fixed_length), layout));
              if (words) {
                  for (const auto &entry : *words) {
                      check(made->word_set(layout, role_of(entry.first), entry.second));
                  }
              }
              if (context) {
                  for (size_t i = 0; i < context->size(); ++i) {
                      pymergetic_rxf_object_store(out.data() + layout.context_at + 8 * i, 8, (*context)[i]);
                  }
              }
              if (!payload_bytes.empty()) {
                  std::memcpy(out.data() + layout.payload_at, payload_bytes.data(), payload_bytes.size());
              }
              if (!name_bytes.empty()) {
                  std::memcpy(out.data() + layout.name_at, name_bytes.data(), name_bytes.size());
              }
              return nb::bytes(reinterpret_cast<const char *>(out.data()), out.size());
          },
          nb::kw_only(), nb::arg("type") = nb::none(), nb::arg("name") = nb::none(),
          nb::arg("payload") = nb::none(), nb::arg("context") = nb::none(), nb::arg("words") = nb::none(),
          nb::arg("fixed_length") = nb::none(),
          "the bytes of one object: every word may be set, no arena gives any; fixed_length is the payload "
          "length the type gives (a value of a type that gives one has no length of its own)");

    m.def("decode",
          [](nb::bytes raw, std::optional<uint64_t> fixed_length) {
              const auto *read = reinterpret_cast<const object::object_t *>(raw.c_str());
              object::layout_t layout;
              check(read->layout(raw.size(), fixed_of(fixed_length), layout));
              return describe(reinterpret_cast<const uint8_t *>(raw.c_str()), layout);
          },
          nb::arg("raw"), nb::arg("fixed_length") = nb::none(),
          "what the object at the start of the bytes says; fixed_length is the payload length the type of the "
          "object gives, which only a value of such a type needs");
}

} // namespace pymergetic::rxf::bind
