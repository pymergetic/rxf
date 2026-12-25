/* pymergetic.rxf.intrinsic.compiler — the python binding of the
 * compiler.
 *
 * The binder fills the submodule pymergetic.rxf.core.intrinsic.
 * compiler (the root __bind__.cpp hands it in); the __init__.py
 * of the package exports the names. The headers are plain C, no
 * wrapper needed (docs/specs/architecture/plan.md — Reuse).
 */
#include "pymergetic/rxf/intrinsic/compiler/__bind__.hpp"

#include "pymergetic/rxf/intrinsic/compiler/compile.h"
#include "pymergetic/rxf/intrinsic/compiler/emit.h"
#include "pymergetic/rxf/intrinsic/compiler/lex.h"
#include "pymergetic/rxf/intrinsic/compiler/parse.h"

#include <nanobind/nanobind.h>

#include <Python.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>

namespace nb = nanobind;

namespace pymergetic::rxf::intrinsic::compiler {

/* the python bridge (round 7): the callable the test hands rides
 * a static holder; the trampoline forwards the slot and the
 * arguments. One bridge at a time — the emit call is synchronous.
 *
 * Round 10 fixes the holder's ownership: a raw PyObject* with an
 * OWNED reference. A borrowed handle dangles the moment the
 * caller's temporary (a lambda built in the emit call) dies at
 * return — the emitted bytes outlive the call that built them,
 * so the holder keeps the callable alive as long as the code may
 * run through it. The reference is raw, not nb::object: a static
 * C++ object's destructor would Py_DECREF after the interpreter
 * finalized (a segfault at process exit), so the last reference
 * leaks on shutdown — bounded (one bridge) and freed with the
 * process; the swap decrefs the previous bridge under the GIL
 * the emit call already holds. */
static PyObject *bridge_holder = nullptr;

static uint64_t pymergetic_rxf_intrinsic_compiler_bridge_trampoline(uint64_t slot, uint64_t a1,
                                                                    uint64_t a2, uint64_t a3,
                                                                    uint64_t a4, uint64_t a5,
                                                                    uint64_t a6) {
    /* the GIL: the emitted code runs through ctypes/mmap without
     * it — the python call needs it held. The bridge answers
     * u64s: the words ride as Python ints; an exception inside
     * the callable is a broken bridge — the honest answer is 0
     * with the error cleared (the emit call is synchronous, the
     * test sees the mismatch, never a crash under the mmap
     * seat). */
    PyGILState_STATE gil = PyGILState_Ensure();
    uint64_t answer = 0u;
    PyObject *args =
        Py_BuildValue("(KKKKKKK)", (unsigned long long)slot, (unsigned long long)a1,
                      (unsigned long long)a2, (unsigned long long)a3, (unsigned long long)a4,
                      (unsigned long long)a5, (unsigned long long)a6);
    if (args != nullptr) {
        PyObject *got = PyObject_CallObject(bridge_holder, args);
        Py_DECREF(args);
        if (got != nullptr) {
            answer = PyLong_AsUnsignedLongLong(got);
            if (PyErr_Occurred() != nullptr) {
                PyErr_Clear();
                answer = 0u;
            }
            Py_DECREF(got);
        } else {
            PyErr_Clear(); /* a broken bridge: refuse, never crash */
        }
    } else {
        PyErr_Clear();
    }
    PyGILState_Release(gil);
    return answer;
}

void __bind__(nb::module_ &cmp_m) {
    cmp_m.doc() = "The compiler of pymergetic.rxf: lex, parse, emit, compile.";

    /* ROUND S6 — THE EMIT READS THE NAME: the arch ids stay the
     * SEED band's own words (40/41/42 name the seed's arch
     * objects — the band-side doors compile/promote/run resolve
     * them to the objects' names); the emit targets are the
     * abstract branches (0/1/2/3 — emit.h). Both ride the face:
     * the ids for the band words, the targets for the emit. */
    cmp_m.attr("arch_x86_64") = (uint64_t)40;
    cmp_m.attr("arch_aarch64") = (uint64_t)41;
    cmp_m.attr("arch_wasm32") = (uint64_t)42;
    cmp_m.attr("emit_target_none") = (uint64_t)PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_NONE;
    cmp_m.attr("emit_target_x86_64") =
        (uint64_t)PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_X86_64;
    cmp_m.attr("emit_target_aarch64") =
        (uint64_t)PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_AARCH64;
    cmp_m.attr("emit_target_wasm32") =
        (uint64_t)PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_WASM32;

    /* THE ONE NAME->BRANCH MAPPING (S6): the door the dispatch
     * reads. Answers the emit target for an arch name — the
     * spellings the arch objects carry as identity.name; every
     * other name answers emit_target_none. */
    cmp_m.def(
        "emit_target_of_name",
        [](nb::bytes &name) -> int {
            return pymergetic_rxf_intrinsic_compiler_emit_target_of_name(
                reinterpret_cast<const uint8_t *>(name.data()), name.size());
        },
        nb::arg("name"),
        "The emit target an arch name spells (S6: the NAME decides): x86_64, aarch64,"
        " wasm32 answer their targets; every other name answers emit_target_none.");

    /* parse: the tree of one function of the subset */
    cmp_m.def(
        "parse",
        [](nb::bytes &text) -> nb::object {
            pymergetic_rxf_intrinsic_compiler_function_t fn;
            if (pymergetic_rxf_intrinsic_compiler_parse(
                    reinterpret_cast<const uint8_t *>(text.data()), text.size(), &fn) != 0) {
                return nb::none();
            }
            nb::dict out;
            out["name"] = nb::str(fn.name);
            nb::list params;
            for (unsigned i = 0; i < fn.nparams; ++i) {
                params.append(nb::str(fn.params[i]));
            }
            out["params"] = params;
            nb::list locals;
            for (unsigned i = 0; i < fn.nlocals; ++i) {
                locals.append(nb::str(fn.locals[i]));
            }
            out["locals"] = locals;
            nb::list calls;
            for (unsigned i = 0; i < fn.ncalls; ++i) {
                calls.append(nb::str(fn.calls[i]));
            }
            out["calls"] = calls;
            /* the member-name table (round 10): the field
             * spellings the tree read — a MEMBER node's `number`
             * names its index here. The names, never the offsets:
             * the offsets are header knowledge the compiler never
             * reads (code.md); the layout-aware round registers
             * them beside the alias pairs. */
            nb::list members;
            for (unsigned i = 0; i < fn.nmembers; ++i) {
                members.append(nb::str(fn.members[i]));
            }
            out["members"] = members;
            out["nstmts"] = (uint64_t)fn.nstmts;
            nb::list nodes;
            for (unsigned i = 0; i < fn.nnodes; ++i) {
                nb::dict n;
                n["kind"] = (uint64_t)fn.nodes[i].kind;
                n["param"] = (uint64_t)fn.nodes[i].param;
                n["number"] = fn.nodes[i].number;
                nodes.append(n);
            }
            out["nodes"] = nodes;
            return out;
        },
        nb::arg("text"),
        "The tree of one function of the subset: name, params, the post-order nodes."
        " None on a syntax error.");

    /* emit: the tree to PIC bytes for an arch (S6 — the emit reads
     * the name). The bridge carries the calls (round 7): a python
     * Callable resolves every slot — bridge(slot, a1..a5) answers
     * the callee's u64. Without one a unit that calls refuses
     * (code.md — the binary holds only the slot number, the bridge
     * resolves it).
     *
     * The arch argument answers THREE spellings, one law: an arch
     * NAME (str/bytes — "x86_64", the identity.name the arch
     * objects carry), a SEED ARCH ID (int — 40/41/42, the seed
     * band's own words, resolved to their names through the seed
     * table below), or an EMIT TARGET (int — emit_target_*, the
     * abstract branch). Every spelling resolves to the ONE
     * name->target mapping (emit.c — emit_target_of_name); an
     * unknown name or id refuses with None. */
    static const struct {
        uint64_t id;
        const char *name;
    } seed_archs[3] = {
        {40u, "x86_64"},
        {41u, "aarch64"},
        {42u, "wasm32"},
    };
    cmp_m.def(
        "emit",
        [](nb::bytes &text, nb::handle arch, nb::handle bridge, nb::object members,
           nb::object types, nb::handle slot_base) -> nb::object {
            pymergetic_rxf_intrinsic_compiler_function_t fn;
            if (pymergetic_rxf_intrinsic_compiler_parse(
                    reinterpret_cast<const uint8_t *>(text.data()), text.size(), &fn) != 0) {
                return nb::none();
            }
            /* S6: resolve the spelling to the emit target — the
             * NAME decides, the id is a seed word, the target is
             * the branch. One mapping: emit_target_of_name. */
            uint64_t emit_target = PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_NONE;
            if (PyUnicode_Check(arch.ptr())) {
                const char *name = PyUnicode_AsUTF8(arch.ptr());
                if (name == nullptr) {
                    return nb::none();
                }
                size_t len = strlen(name);
                emit_target = (uint64_t)pymergetic_rxf_intrinsic_compiler_emit_target_of_name(
                    reinterpret_cast<const uint8_t *>(name), len);
            } else if (PyBytes_Check(arch.ptr())) {
                const char *raw = PyBytes_AsString(arch.ptr());
                if (raw == nullptr) {
                    return nb::none();
                }
                Py_ssize_t len = PyBytes_Size(arch.ptr());
                emit_target = (uint64_t)pymergetic_rxf_intrinsic_compiler_emit_target_of_name(
                    reinterpret_cast<const uint8_t *>(raw), (size_t)len);
            } else if (PyLong_Check(arch.ptr())) {
                uint64_t word = PyLong_AsUnsignedLongLong(arch.ptr());
                if (PyErr_Occurred() != nullptr) {
                    PyErr_Clear();
                    return nb::none();
                }
                if (word == PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_X86_64 ||
                    word == PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_AARCH64 ||
                    word == PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_WASM32) {
                    emit_target = word; /* an abstract target handed as the branch */
                } else {
                    int found = 0;
                    for (unsigned i = 0u; i < 3u; ++i) { /* the seed's arch words */
                        if (word == seed_archs[i].id) {
                            size_t len = strlen(seed_archs[i].name);
                            emit_target =
                                (uint64_t)pymergetic_rxf_intrinsic_compiler_emit_target_of_name(
                                    reinterpret_cast<const uint8_t *>(seed_archs[i].name), len);
                            found = 1;
                            break;
                        }
                    }
                    if (found == 0) {
                        return nb::none(); /* the arch is not known (no such id) */
                    }
                }
            } else {
                return nb::none(); /* the arch spelling is neither name nor word */
            }
            if (emit_target == PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_NONE) {
                return nb::none(); /* the arch is not known: <name> */
            }
            pymergetic_rxf_intrinsic_compiler_bridge_t cb = 0;
            if (!bridge.is_none()) {
                if (!PyCallable_Check(bridge.ptr())) {
                    return nb::none(); /* the bridge must be callable */
                }
                /* the owned swap: incref the new bridge, decref
                 * the previous one — the holder keeps the
                 * callable alive past the emit call (the bytes
                 * outlive it), the previous one may die here */
                Py_INCREF(bridge.ptr());
                PyObject *prev = bridge_holder;
                bridge_holder = bridge.ptr();
                if (prev != nullptr) {
                    Py_DECREF(prev);
                }
                cb = pymergetic_rxf_intrinsic_compiler_bridge_trampoline;
            }
            /* the member registry (round 12b): a dict of field name
             * -> byte offset; the Binary law forbids baking a guess,
             * so a member-reading unit emits only against the
             * registered table */
            pymergetic_rxf_intrinsic_compiler_member_t members_table[32];
            size_t members_len = 0u;
            if (!members.is_none()) {
                nb::dict md = nb::cast<nb::dict>(members);
                for (auto key : md.keys()) {
                    if (members_len >= 32u) {
                        return nb::none();
                    }
                    /* the key rides as a str; the offset as an int */
                    if (!PyUnicode_Check(key.ptr())) {
                        return nb::none();
                    }
                    Py_ssize_t size = 0;
                    const char *name = PyUnicode_AsUTF8AndSize(key.ptr(), &size);
                    if (name == nullptr || size < 0 ||
                        (size_t)size >= PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_MAX) {
                        return nb::none();
                    }
                    members_table[members_len].name = strdup(name);
                    members_table[members_len].offset = nb::cast<uint32_t>(md[key]);
                    ++members_len;
                }
            }
            /* the type-size registry (round 12c — the room round):
             * a dict of typedef name -> struct size; a struct local
             * reserves its type's room in the frame */
            pymergetic_rxf_intrinsic_compiler_type_t types_table[32];
            size_t types_len = 0u;
            if (!types.is_none()) {
                nb::dict td = nb::cast<nb::dict>(types);
                for (auto key : td.keys()) {
                    if (types_len >= 32u) {
                        return nb::none();
                    }
                    if (!PyUnicode_Check(key.ptr())) {
                        return nb::none();
                    }
                    Py_ssize_t size = 0;
                    const char *name = PyUnicode_AsUTF8AndSize(key.ptr(), &size);
                    if (name == nullptr || size < 0 ||
                        (size_t)size >= PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_MAX) {
                        return nb::none();
                    }
                    types_table[types_len].name = strdup(name);
                    types_table[types_len].size = nb::cast<uint32_t>(td[key]);
                    ++types_len;
                }
            }
            /* ROUND DS — the slot base: the bridge table's base the
             * caller names (0 the plain slots — the old law); several
             * units share one bridge table, their slots baked as
             * base + index. */
            unsigned base = 0u;
            if (!slot_base.is_none()) {
                base = nb::cast<unsigned>(slot_base);
            }
            pymergetic_rxf_intrinsic_compiler_emitted_t emitted;
            int rc = pymergetic_rxf_intrinsic_compiler_emit_base(
                emit_target, &fn, cb, base, (members_len != 0u) ? members_table : nullptr,
                members_len, (types_len != 0u) ? types_table : nullptr, types_len, &emitted);
            for (size_t i = 0u; i < types_len; ++i) {
                free(const_cast<char *>(types_table[i].name));
            }
            for (size_t i = 0u; i < members_len; ++i) {
                free(const_cast<char *>(members_table[i].name));
            }
            if (rc != 0) {
                return nb::none();
            }
            return nb::bytes(emitted.code, emitted.code_len);
        },
        nb::arg("text"), nb::arg("arch"), nb::arg("bridge") = nb::none(),
        nb::arg("members") = nb::none(), nb::arg("types") = nb::none(),
        nb::arg("slot_base") = nb::none(),
        "The PIC bytes of one function for an arch (S6: the NAME decides). The arch"
        " answers an arch name (str/bytes: x86_64, aarch64, wasm32), a seed arch id"
        " (40/41/42) or an emit target (emit_target_*); unknown spellings refuse"
        " with None. The bridge (a Callable) resolves the slots of a calling unit:"
        " bridge(slot, a1..a5) answers the callee's u64. None when the arch is not"
        " known, the text does not parse or a calling unit has no bridge.");

    /* compile: the one-shot — lay the Binary onto the band */
    cmp_m.def(
        "compile",
        [](nb::bytearray &band, nb::handle frontier, nb::handle arch_id,
           nb::bytes &text) -> nb::object {
            size_t at = static_cast<size_t>(nb::cast<uint64_t>(frontier));
            pymergetic_rxf_intrinsic_compiler_compiled_t compiled;
            if (pymergetic_rxf_intrinsic_compiler_compile(
                    static_cast<uint8_t *>(band.data()), band.size(), &at,
                    nb::cast<uint64_t>(arch_id), reinterpret_cast<const uint8_t *>(text.data()),
                    text.size(), &compiled) != 0) {
                return nb::none();
            }
            nb::dict out;
            out["binary_off"] = nb::int_(compiled.binary_off);
            out["binary_id"] = nb::int_(compiled.binary_id);
            out["entry"] = nb::int_(compiled.entry);
            out["code_len"] = nb::int_(compiled.code_len);
            out["frontier"] = nb::int_(at);
            return out;
        },
        nb::arg("band"), nb::arg("frontier"), nb::arg("arch_id"), nb::arg("text"),
        "The one-shot: parse + emit + make + write — the Binary lands on the band."
        " Answers (binary_off, binary_id, entry, code_len, frontier). None when it fails.");
}

} /* namespace pymergetic::rxf::intrinsic::compiler */
