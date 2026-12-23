/* pymergetic.rxf.intrinsic.core — the python binding of the core
 * doors.
 *
 * The binder fills the submodule pymergetic.rxf.core.intrinsic.core
 * (the root __bind__.cpp hands it in); the __init__.py of the
 * package exports the names. The headers are plain C, no wrapper
 * needed (docs/specs/architecture/plan.md — Reuse).
 *
 * The bytes law: an object travels as a bytearray (a pointer into
 * the band, never a copy), answers as plain values — the canonical
 * types of the call border (docs/specs/architecture/intrinsics.md
 * — Canonical types).
 */
#include "pymergetic/rxf/intrinsic/core/__bind__.hpp"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/bytes_get.h"
#include "pymergetic/rxf/intrinsic/core/call.h"
#include "pymergetic/rxf/intrinsic/core/find.h"
#include "pymergetic/rxf/intrinsic/core/init.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/core/bytes_set.h"
#include "pymergetic/rxf/intrinsic/core/len_get.h"
#include "pymergetic/rxf/intrinsic/core/measure.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/core/word_set.h"

#include <nanobind/nanobind.h>

#include <cstdint>
#include <cstring>

namespace nb = nanobind;

namespace pymergetic::rxf::intrinsic::core {

/* The door argument: a pointer into the band. The bytearray keeps
 * its own bytes — the binding reads and writes them in place, the
 * way the doors read the band. */
static uint8_t *obj_at(nb::bytearray &band, size_t off) {
    if (off >= band.size()) {
        throw nb::index_error("object offset past the end of the band");
    }
    return static_cast<uint8_t *>(band.data()) + off;
}

static size_t to_size(nb::handle h) {
    return static_cast<size_t>(nb::cast<uint64_t>(h));
}

void __bind__(nb::module_ &core_m) {
    core_m.doc() =
        "The core doors of pymergetic.rxf: measure, word_get, word_set, len_get, bytes_get, bytes_set, find.";

    /* the which-constants of the doors — the same names the C and
     * the C++ face carry (len_get.h, bytes_get.h, bytes_set.h) */
    core_m.attr("len_size") = (uint64_t)pymergetic_rxf_intrinsic_core_len_size;
    core_m.attr("len_payload") = (uint64_t)pymergetic_rxf_intrinsic_core_len_payload;
    core_m.attr("len_trash") = (uint64_t)pymergetic_rxf_intrinsic_core_len_trash;
    core_m.attr("len_name") = (uint64_t)pymergetic_rxf_intrinsic_core_len_name;
    core_m.attr("bytes_payload") = (uint64_t)pymergetic_rxf_intrinsic_core_bytes_payload;
    core_m.attr("bytes_name") = (uint64_t)pymergetic_rxf_intrinsic_core_bytes_name;
    core_m.attr("bytes_set_payload") = (uint64_t)pymergetic_rxf_intrinsic_core_bytes_set_payload;
    core_m.attr("bytes_set_name") = (uint64_t)pymergetic_rxf_intrinsic_core_bytes_set_name;

    /* measure: the whole-object size arithmetic */
    core_m.def(
        "measure",
        [](nb::bytearray &band, nb::handle off) -> nb::object {
            uint64_t size = 0;
            if (pymergetic_rxf_intrinsic_core_measure(obj_at(band, to_size(off)), &size) != 0) {
                return nb::none();
            }
            return nb::int_(size);
        },
        nb::arg("band"),
        nb::arg("off"),
        "The size of the object at off: gate to end, padded to 8. None on a malformed header."
    );

    /* word_get: one word by its caps bit */
    core_m.def(
        "word_get",
        [](nb::bytearray &band, nb::handle off, nb::handle caps_k, nb::handle bit) -> nb::object {
            uint64_t value = 0;
            if (pymergetic_rxf_intrinsic_core_word_get(
                    obj_at(band, to_size(off)),
                    static_cast<uint8_t>(to_size(caps_k)),
                    static_cast<uint8_t>(to_size(bit)),
                    &value
                )
                != 0) {
                return nb::none();
            }
            return nb::int_(value);
        },
        nb::arg("band"),
        nb::arg("off"),
        nb::arg("caps_k"),
        nb::arg("bit"),
        "The word the caps bit (caps byte caps_k, mask bit) switches on. None when the bit is clear."
    );

    /* word_set: the write side */
    core_m.def(
        "word_set",
        [](nb::bytearray &band, nb::handle off, nb::handle caps_k, nb::handle bit, nb::handle value)
            -> bool {
            return pymergetic_rxf_intrinsic_core_word_set(
                       obj_at(band, to_size(off)),
                       static_cast<uint8_t>(to_size(caps_k)),
                       static_cast<uint8_t>(to_size(bit)),
                       nb::cast<uint64_t>(value)
                   )
                == 0;
        },
        nb::arg("band"),
        nb::arg("off"),
        nb::arg("caps_k"),
        nb::arg("bit"),
        nb::arg("value"),
        "Write the word the caps bit switches on. False on a malformed header or a clear bit."
    );

    /* len_get: the small length fields */
    core_m.def(
        "len_get",
        [](nb::bytearray &band, nb::handle off, nb::handle which) -> nb::object {
            uint64_t value = 0;
            if (pymergetic_rxf_intrinsic_core_len_get(
                    obj_at(band, to_size(off)),
                    static_cast<pymergetic_rxf_intrinsic_core_len_which_t>(to_size(which)),
                    &value
                )
                != 0) {
                return nb::none();
            }
            return nb::int_(value);
        },
        nb::arg("band"),
        nb::arg("off"),
        nb::arg("which"),
        "A length field: 0 size, 1 payload, 2 trash, 3 name. None when the field is off."
    );

    /* bytes_get: a byte range out. The length first (the walk is
     * cheap), then one copy into a fresh bytearray. */
    core_m.def(
        "bytes_get",
        [](nb::bytearray &band, nb::handle off, nb::handle which) -> nb::object {
            uint8_t *obj = obj_at(band, to_size(off));
            pymergetic_rxf_intrinsic_core_layout_t lay;
            if (pymergetic_rxf_intrinsic_core_layout_read(obj, &lay) != 0) {
                return nb::none();
            }
            size_t len = (to_size(which) == 0u) ? lay.payload_bytes : lay.name_bytes;
            if (len > band.size()) { /* a length past the band: malformed */
                return nb::none();
            }
            nb::bytearray out(nullptr, len);
            if (len != 0u) {
                if (pymergetic_rxf_intrinsic_core_bytes_get(
                        obj,
                        static_cast<pymergetic_rxf_intrinsic_core_bytes_which_t>(to_size(which)),
                        static_cast<uint8_t *>(out.data()),
                        len
                    )
                    < 0) {
                    return nb::none();
                }
            }
            return nb::bytes(out.data(), out.size());
        },
        nb::arg("band"),
        nb::arg("off"),
        nb::arg("which"),
        "A byte range as bytes: 0 payload, 1 name. None on a malformed header."
    );

    /* bytes_set: a byte range in */
    core_m.def(
        "bytes_set",
        [](nb::bytearray &band, nb::handle off, nb::handle which, nb::bytes &src) -> nb::object {
            int64_t n = pymergetic_rxf_intrinsic_core_bytes_set(
                obj_at(band, to_size(off)),
                static_cast<pymergetic_rxf_intrinsic_core_bytes_set_which_t>(to_size(which)),
                reinterpret_cast<const uint8_t *>(src.data()),
                src.size()
            );
            if (n < 0) {
                return nb::none();
            }
            return nb::int_(n);
        },
        nb::arg("band"),
        nb::arg("off"),
        nb::arg("which"),
        nb::arg("src"),
        "Copy src into the range: 0 payload, 1 name. The range must have the room. None on a malformed header."
    );

    /* find: the name walk */
    core_m.def(
        "find",
        [](nb::bytearray &band, nb::bytes &path) -> nb::object {
            size_t off = 0;
            if (pymergetic_rxf_intrinsic_core_find(
                    static_cast<const uint8_t *>(band.data()),
                    band.size(),
                    reinterpret_cast<const uint8_t *>(path.data()),
                    path.size(),
                    &off
                )
                != 0) {
                return nb::none();
            }
            return nb::int_(off);
        },
        nb::arg("band"),
        nb::arg("path"),
        "The band offset of the object a dotted path names, None when a name has no match."
    );

    /* find_cached: round P1 — the path cache rides the CALLER's
     * frame (the thread law — the door keeps no state); the
     * binding holds the cache object, one per reading pass. */
    nb::class_<pymergetic_rxf_intrinsic_core_find_cache_t>(
        core_m, "FindCache"
    )
        .def(
            nb::init<>(),
            "A fresh empty path cache (round P1 — hold one per reading pass,"
            " drop it when the pass ends; a writer between finds empties it."
        );
    core_m.def(
        "find_cached",
        [](nb::bytearray &band, nb::bytes &path,
           pymergetic_rxf_intrinsic_core_find_cache_t &cache) -> nb::object {
            size_t off = 0;
            if (pymergetic_rxf_intrinsic_core_find_cached(
                    static_cast<const uint8_t *>(band.data()),
                    band.size(),
                    reinterpret_cast<const uint8_t *>(path.data()),
                    path.size(),
                    &cache,
                    &off
                )
                != 0) {
                return nb::none();
            }
            return nb::int_(off);
        },
        nb::arg("band"),
        nb::arg("path"),
        nb::arg("cache"),
        "The band offset of a dotted path through the caller's cache (round P1):"
        " a hit answers the remembered offset, a miss walks and remembers."
        " None when a name has no match (a miss is never remembered)."
    );

    /* call: the bind — a dotted path to the binary for an arch */
    core_m.def(
        "call_live",
        [](nb::bytearray &band, nb::bytes &path, nb::handle arch_id) -> nb::object {
            pymergetic_rxf_intrinsic_core_call_t bind;
            if (pymergetic_rxf_intrinsic_core_call_live(
                    static_cast<const uint8_t *>(band.data()), band.size(),
                    reinterpret_cast<const uint8_t *>(path.data()), path.size(),
                    nb::cast<uint64_t>(arch_id), &bind
                )
                != 0) {
                return nb::none();
            }
            nb::dict out;
            out["impl_id"] = nb::int_(bind.impl_id);
            out["binary_id"] = nb::int_(bind.binary_id);
            out["arch_id"] = nb::int_(bind.arch_id);
            out["entry"] = nb::int_(bind.entry);
            return out;
        },
        nb::arg("band"),
        nb::arg("path"),
        nb::arg("arch_id"),
        "Bind live: a dotted path -> Face -> current -> Impl -> the binary for the arch."
        " None when a step fails."
    );

    /* pin/unpin: the run count on a Binary (use.md) */
    core_m.def(
        "call_pin",
        [](nb::bytearray &band, nb::handle binary_id) -> nb::object {
            uint64_t count = 0;
            if (pymergetic_rxf_intrinsic_core_call_pin(
                    static_cast<uint8_t *>(band.data()), band.size(),
                    nb::cast<uint64_t>(binary_id), &count
                )
                != 0) {
                return nb::none();
            }
            return nb::int_(count);
        },
        nb::arg("band"),
        nb::arg("binary_id"),
        "Pin a Binary: code.use.count +1 (the pin comes before the jump). None on a malformed object."
    );
    core_m.def(
        "call_unpin",
        [](nb::bytearray &band, nb::handle binary_id) -> nb::object {
            uint64_t count = 0;
            if (pymergetic_rxf_intrinsic_core_call_unpin(
                    static_cast<uint8_t *>(band.data()), band.size(),
                    nb::cast<uint64_t>(binary_id), &count
                )
                != 0) {
                return nb::none();
            }
            return nb::int_(count);
        },
        nb::arg("band"),
        nb::arg("binary_id"),
        "Unpin a Binary: code.use.count -1 (the way back). None when the pin is not there."
    );

    /* init: the seat hand-off — bind pymergetic.rxf.intrinsic.init
     * for the arch and pin it once */
    core_m.def(
        "init",
        [](nb::bytearray &band, nb::handle arch_id) -> nb::object {
            pymergetic_rxf_intrinsic_core_call_t bind;
            uint64_t pin = 0;
            if (pymergetic_rxf_intrinsic_core_init(
                    static_cast<uint8_t *>(band.data()), band.size(),
                    nb::cast<uint64_t>(arch_id), &bind, &pin
                )
                != 0) {
                return nb::none();
            }
            nb::dict out;
            out["impl_id"] = nb::int_(bind.impl_id);
            out["binary_id"] = nb::int_(bind.binary_id);
            out["arch_id"] = nb::int_(bind.arch_id);
            out["entry"] = nb::int_(bind.entry);
            out["pin"] = nb::int_(pin);
            return out;
        },
        nb::arg("band"),
        nb::arg("arch_id"),
        "The seat hand-off: bind pymergetic.rxf.intrinsic.init for the arch, pin it once."
        " None when the path does not resolve."
    );

    /* make: write an object from a spec.
     * The spec travels as a dict: {"face": id?, "impl": id?,
     * "words": [[caps_k, bit, value], ...], "name": bytes?,
     * "payload": bytes?, "payload_long": bool?, "pairs": bytes?}.
     * Answers the object bytes. */
    core_m.def(
        "make",
        [](nb::dict &spec) -> nb::object {
            pymergetic_rxf_intrinsic_core_make_t s;
            std::memset(&s, 0, sizeof(s));
            if (spec.contains("face") && !spec["face"].is_none()) {
                s.len.face_is_set = 1;
                s.len.type_face = nb::cast<uint64_t>(spec["face"]);
            }
            if (spec.contains("impl") && !spec["impl"].is_none()) {
                s.len.impl_is_set = 1;
                s.len.type_impl = nb::cast<uint64_t>(spec["impl"]);
            }
            if (spec.contains("name") && !spec["name"].is_none()) {
                nb::bytes name = nb::cast<nb::bytes>(spec["name"]);
                s.len.name_len_is_set = 1;
                s.len.name = reinterpret_cast<const uint8_t *>(name.data());
                s.len.name_bytes = name.size();
            }
            if (spec.contains("payload") && !spec["payload"].is_none()) {
                nb::bytes payload = nb::cast<nb::bytes>(spec["payload"]);
                if (spec.contains("payload_long") && nb::cast<bool>(spec["payload_long"])) {
                    s.len.payload_long = 1;
                } else {
                    s.len.payload_short = 1;
                }
                s.len.payload = reinterpret_cast<const uint8_t *>(payload.data());
                s.len.payload_bytes = payload.size();
            }
            if (spec.contains("pairs") && !spec["pairs"].is_none()) {
                nb::bytes pairs = nb::cast<nb::bytes>(spec["pairs"]);
                s.pairs = reinterpret_cast<const uint8_t *>(pairs.data());
                s.pairs_bytes = pairs.size();
            }
            if (spec.contains("words") && !spec["words"].is_none()) {
                nb::list words = nb::cast<nb::list>(spec["words"]);
                for (auto item : words) {
                    nb::tuple t = nb::cast<nb::tuple>(item);
                    if (s.nwords >= PYMERGETIC_RXF_INTRINSIC_CORE_MAKE_MAX_WORDS) {
                        return nb::none();
                    }
                    s.words[s.nwords].caps_k = static_cast<unsigned>(nb::cast<uint64_t>(t[0]));
                    s.words[s.nwords].bit = static_cast<uint8_t>(nb::cast<uint64_t>(t[1]));
                    s.words[s.nwords].value = nb::cast<uint64_t>(t[2]);
                    ++s.nwords;
                }
            }
            size_t want = 0;
            if (pymergetic_rxf_intrinsic_core_make_measure(&s, &want) != 0) {
                return nb::none();
            }
            nb::bytearray out(nullptr, want);
            if (pymergetic_rxf_intrinsic_core_make_write(
                    &s, static_cast<uint8_t *>(out.data()), want
                )
                != 0) {
                return nb::none();
            }
            return nb::bytes(out.data(), out.size());
        },
        nb::arg("spec"),
        "Write an object from a spec dict; answers the object bytes. None on an invalid spec."
    );
}

} /* namespace pymergetic::rxf::intrinsic::core */
