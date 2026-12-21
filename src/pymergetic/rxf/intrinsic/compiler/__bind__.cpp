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
#include <cstring>

namespace nb = nanobind;

namespace pymergetic::rxf::intrinsic::compiler {

/* the python bridge (round 7): the callable the test hands rides
 * a static holder; the trampoline forwards the slot and the
 * arguments. One bridge at a time — the emit call is synchronous. */
static nb::handle bridge_holder;

static uint64_t pymergetic_rxf_intrinsic_compiler_bridge_trampoline(
    uint64_t slot, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6
) {
    /* the GIL: the emitted code runs through ctypes/mmap without
     * it — the python call needs it held */
    PyGILState_STATE gil = PyGILState_Ensure();
    nb::object fn = nb::borrow(bridge_holder);
    nb::object got = fn(slot, a1, a2, a3, a4, a5, a6);
    uint64_t answer = nb::cast<uint64_t>(got);
    PyGILState_Release(gil);
    return answer;
}

void __bind__(nb::module_ &cmp_m) {
    cmp_m.doc() = "The compiler of pymergetic.rxf: lex, parse, emit, compile.";

    /* the arch ids of the seed */
    cmp_m.attr("arch_x86_64") = (uint64_t)PYMERGETIC_RXF_INTRINSIC_COMPILER_ARCH_X86_64;
    cmp_m.attr("arch_aarch64") = (uint64_t)PYMERGETIC_RXF_INTRINSIC_COMPILER_ARCH_AARCH64;
    cmp_m.attr("arch_wasm32") = (uint64_t)PYMERGETIC_RXF_INTRINSIC_COMPILER_ARCH_WASM32;

    /* parse: the tree of one function of the subset */
    cmp_m.def(
        "parse",
        [](nb::bytes &text) -> nb::object {
            pymergetic_rxf_intrinsic_compiler_function_t fn;
            if (pymergetic_rxf_intrinsic_compiler_parse(
                    reinterpret_cast<const uint8_t *>(text.data()), text.size(), &fn
                )
                != 0) {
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
        " None on a syntax error."
    );

    /* emit: the tree to PIC bytes for an arch. The bridge carries
     * the calls (round 7): a python Callable resolves every slot —
     * bridge(slot, a1..a5) answers the callee's u64. Without one a
     * unit that calls refuses (code.md — the binary holds only the
     * slot number, the bridge resolves it). */
    cmp_m.def(
        "emit",
        [](nb::bytes &text, nb::handle arch_id, nb::handle bridge) -> nb::object {
            pymergetic_rxf_intrinsic_compiler_function_t fn;
            if (pymergetic_rxf_intrinsic_compiler_parse(
                    reinterpret_cast<const uint8_t *>(text.data()), text.size(), &fn
                )
                != 0) {
                return nb::none();
            }
            pymergetic_rxf_intrinsic_compiler_bridge_t cb = 0;
            if (!bridge.is_none()) {
                if (!PyCallable_Check(bridge.ptr())) {
                    return nb::none(); /* the bridge must be callable */
                }
                bridge_holder = bridge;
                cb = pymergetic_rxf_intrinsic_compiler_bridge_trampoline;
            }
            pymergetic_rxf_intrinsic_compiler_emitted_t emitted;
            if (pymergetic_rxf_intrinsic_compiler_emit(
                    nb::cast<uint64_t>(arch_id), &fn, cb, &emitted
                )
                != 0) {
                return nb::none();
            }
            return nb::bytes(emitted.code, emitted.code_len);
        },
        nb::arg("text"),
        nb::arg("arch_id"),
        nb::arg("bridge") = nb::none(),
        "The PIC bytes of one function for an arch. The bridge (a Callable) resolves"
        " the slots of a calling unit: bridge(slot, a1..a5) answers the callee's u64."
        " None when the arch is not known, the text does not parse or a calling unit"
        " has no bridge."
    );

    /* compile: the one-shot — lay the Binary onto the band */
    cmp_m.def(
        "compile",
        [](nb::bytearray &band, nb::handle frontier, nb::handle arch_id, nb::bytes &text)
            -> nb::object {
            size_t at = static_cast<size_t>(nb::cast<uint64_t>(frontier));
            pymergetic_rxf_intrinsic_compiler_compiled_t compiled;
            if (pymergetic_rxf_intrinsic_compiler_compile(
                    static_cast<uint8_t *>(band.data()), band.size(), &at,
                    nb::cast<uint64_t>(arch_id),
                    reinterpret_cast<const uint8_t *>(text.data()), text.size(), &compiled
                )
                != 0) {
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
        nb::arg("band"),
        nb::arg("frontier"),
        nb::arg("arch_id"),
        nb::arg("text"),
        "The one-shot: parse + emit + make + write — the Binary lands on the band."
        " Answers (binary_off, binary_id, entry, code_len, frontier). None when it fails."
    );
}

} /* namespace pymergetic::rxf::intrinsic::compiler */
