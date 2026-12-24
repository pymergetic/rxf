/* pymergetic.rxf.intrinsic.flow — the python binding of the
 * composed-function runner.
 *
 * The binder fills the submodule pymergetic.rxf.core.intrinsic.
 * flow (the root __bind__.cpp hands it in); the __init__.py of
 * the package exports the names. The headers are plain C, no
 * wrapper needed (docs/specs/architecture/plan.md — Reuse).
 */
#include "pymergetic/rxf/intrinsic/flow/__bind__.hpp"

#include "pymergetic/rxf/intrinsic/flow/compose.h"
#include "pymergetic/rxf/intrinsic/flow/lower.h"
#include "pymergetic/rxf/intrinsic/flow/print.h"
#include "pymergetic/rxf/intrinsic/flow/run.h"
#include "pymergetic/rxf/intrinsic/flow/step.h"
#include "pymergetic/rxf/intrinsic/flow/value.h"

#include <nanobind/nanobind.h>

#include <Python.h>
#include <cstdint>
#include <cstdlib>

namespace nb = nanobind;

namespace pymergetic::rxf::intrinsic::flow {

/* the python answer stand-in (the compiler's bridge law): the
 * callable the caller hands rides a static holder; the trampoline
 * forwards the call step's target and arguments. One holder at a
 * time — the run call is synchronous. */
static nb::handle bridge_holder;

struct holder_ctx_t {
    int unused;
};
static holder_ctx_t holder_ctx;

static uint64_t pymergetic_rxf_intrinsic_flow_answer_trampoline(
    uint64_t target, const uint64_t *args, unsigned argc, void *ctx
) {
    (void)ctx;
    nb::object fn = nb::borrow(bridge_holder);
    nb::list argv;
    for (unsigned i = 0; i < argc; ++i) {
        argv.append(nb::int_(args[i]));
    }
    nb::object got = fn(nb::int_(target), argv);
    return nb::cast<uint64_t>(got);
}

void __bind__(nb::module_ &flow_m) {
    flow_m.doc() = "The composed-function runner of pymergetic.rxf: value, compose, step, run.";

    /* value.make: box a u64 as an object */
    flow_m.def(
        "value_make",
        [](nb::bytearray &band, nb::handle frontier, nb::handle v) -> nb::object {
            size_t front = static_cast<size_t>(nb::cast<uint64_t>(frontier));
            pymergetic_rxf_intrinsic_flow_value_made_t made;
            if (pymergetic_rxf_intrinsic_flow_value_make(
                    static_cast<uint8_t *>(band.data()), band.size(), &front,
                    nb::cast<uint64_t>(v), &made
                )
                != 0) {
                return nb::none();
            }
            nb::dict out;
            out["id"] = nb::int_(made.id);
            out["off"] = nb::int_(made.off);
            out["frontier"] = nb::int_(front);
            return out;
        },
        nb::arg("band"),
        nb::arg("frontier"),
        nb::arg("v"),
        "Box a u64 as an object: identity.me, the u64 as the one-word payload."
        " Answers {'id', 'off'}. None when the band lacks room."
    );

    /* compose.make: lay a Face + Impl whose payload is a step stream */
    flow_m.def(
        "compose_make",
        [](nb::bytearray &band, nb::handle frontier, nb::bytes &name,
           nb::list &steps) -> nb::object {
            size_t n = static_cast<size_t>(len(steps));
            if (n == 0) {
                return nb::none();
            }
            uint64_t *words = static_cast<uint64_t *>(malloc(n * sizeof(uint64_t)));
            if (words == nullptr) {
                return nb::none();
            }
            for (size_t i = 0; i < n; ++i) {
                words[i] = nb::cast<uint64_t>(steps[i]);
            }
            size_t front = static_cast<size_t>(nb::cast<uint64_t>(frontier));
            pymergetic_rxf_intrinsic_flow_composed_t made;
            int rc = pymergetic_rxf_intrinsic_flow_compose_make(
                static_cast<uint8_t *>(band.data()), band.size(), &front,
                reinterpret_cast<const uint8_t *>(name.data()), name.size(), words, n, &made
            );
            free(words);
            if (rc != 0) {
                return nb::none();
            }
            nb::dict d;
            d["face_id"] = nb::int_(made.face_id);
            d["face_off"] = nb::int_(made.face_off);
            d["impl_id"] = nb::int_(made.impl_id);
            d["impl_off"] = nb::int_(made.impl_off);
            d["frontier"] = nb::int_(front);
            return d;
        },
        nb::arg("band"),
        nb::arg("frontier"),
        nb::arg("name"),
        nb::arg("steps"),
        "Lay a composed function: a Face (the name) and its first Impl (the steps"
        " as payload, bound and current). Answers {'face_id', 'face_off', 'impl_id',"
        " 'impl_off'}. None when it fails."
    );

    /* step: execute one step, answer the next pc */
    flow_m.def(
        "step",
        [](nb::bytearray &band, nb::list &steps, nb::handle pc, nb::handle answer)
            -> nb::object {
            size_t n = static_cast<size_t>(len(steps));
            if (n == 0) {
                return nb::none();
            }
            uint64_t *words = static_cast<uint64_t *>(malloc(n * sizeof(uint64_t)));
            if (words == nullptr) {
                return nb::none();
            }
            for (size_t i = 0; i < n; ++i) {
                words[i] = nb::cast<uint64_t>(steps[i]);
            }
            pymergetic_rxf_intrinsic_flow_stepped_t out;
            int rc = pymergetic_rxf_intrinsic_flow_step(
                static_cast<uint8_t *>(band.data()), band.size(), words, n,
                static_cast<size_t>(nb::cast<uint64_t>(pc)), nb::cast<uint64_t>(answer), &out
            );
            free(words);
            if (rc != 0) {
                return nb::none();
            }
            nb::dict d;
            d["pc"] = nb::int_(out.pc);
            d["ended"] = nb::bool_(out.ended != 0);
            d["result"] = nb::int_(out.result);
            return d;
        },
        nb::arg("band"),
        nb::arg("steps"),
        nb::arg("pc"),
        nb::arg("answer") = nb::int_(0),
        "Execute one step of the stream at pc. Answers {'pc', 'ended', 'result'}."
        " None when the step is malformed."
    );

    /* step_cached: round D6 — the step cache rides the CALLER's
     * frame (the find_cached precedent — the door keeps no
     * state, the thread law); the binding holds the cache object,
     * one per stepping pass. */
    nb::class_<pymergetic_rxf_intrinsic_flow_step_cache_t>(
        flow_m, "StepCache"
    )
        .def(
            nb::init<>(),
            "A fresh empty step cache (round D6 — hold one per stepping pass,"
            " drop it when the pass ends; a writer between steps empties it."
        );
    flow_m.def(
        "step_cached",
        [](nb::bytearray &band, nb::list &steps, nb::handle pc, nb::handle answer,
           pymergetic_rxf_intrinsic_flow_step_cache_t &cache) -> nb::object {
            size_t n = static_cast<size_t>(len(steps));
            if (n == 0) {
                return nb::none();
            }
            uint64_t *words = static_cast<uint64_t *>(malloc(n * sizeof(uint64_t)));
            if (words == nullptr) {
                return nb::none();
            }
            for (size_t i = 0; i < n; ++i) {
                words[i] = nb::cast<uint64_t>(steps[i]);
            }
            pymergetic_rxf_intrinsic_flow_stepped_t out;
            int rc = pymergetic_rxf_intrinsic_flow_step_cached(
                static_cast<uint8_t *>(band.data()), band.size(), words, n,
                static_cast<size_t>(nb::cast<uint64_t>(pc)), nb::cast<uint64_t>(answer),
                &cache, &out
            );
            free(words);
            if (rc != 0) {
                return nb::none();
            }
            nb::dict d;
            d["pc"] = nb::int_(out.pc);
            d["ended"] = nb::bool_(out.ended != 0);
            d["result"] = nb::int_(out.result);
            return d;
        },
        nb::arg("band"),
        nb::arg("steps"),
        nb::arg("pc"),
        nb::arg("answer") = nb::int_(0),
        nb::arg("cache"),
        "Execute one step of the stream at pc through the caller's step cache"
        " (round D6): the id resolutions consult the cache first, the payload"
        " words stay fresh. Answers {'pc', 'ended', 'result'}. None when the"
        " step is malformed."
    );

    /* run: the runner loop over a stream */
    flow_m.def(
        "run",
        [](nb::bytearray &band, nb::list &steps, nb::object &answer_for,
           nb::handle max_steps) -> nb::object {
            size_t n = static_cast<size_t>(len(steps));
            if (n == 0) {
                return nb::none();
            }
            uint64_t *words = static_cast<uint64_t *>(malloc(n * sizeof(uint64_t)));
            if (words == nullptr) {
                return nb::none();
            }
            for (size_t i = 0; i < n; ++i) {
                words[i] = nb::cast<uint64_t>(steps[i]);
            }
            /* the bind law (run.h): answer_for None is the LIVE bind —
             * the call targets are Face ids, the door resolves them
             * through version.face.current; a Callable keeps the
             * round-11 stand-in (the python bridge) */
            int rc = 0;
            pymergetic_rxf_intrinsic_flow_ran_t out;
            if (answer_for.is_none()) {
                rc = pymergetic_rxf_intrinsic_flow_run(
                    static_cast<uint8_t *>(band.data()), band.size(), words, n,
                    nullptr, nullptr, static_cast<size_t>(nb::cast<uint64_t>(max_steps)), &out
                );
            } else {
                bridge_holder = answer_for;
                rc = pymergetic_rxf_intrinsic_flow_run(
                    static_cast<uint8_t *>(band.data()), band.size(), words, n,
                    pymergetic_rxf_intrinsic_flow_answer_trampoline, &holder_ctx,
                    static_cast<size_t>(nb::cast<uint64_t>(max_steps)), &out
                );
            }
            free(words);
            if (rc != 0) {
                return nb::none();
            }
            nb::dict d;
            d["steps_run"] = nb::int_(out.steps_run);
            d["ended"] = nb::bool_(out.ended != 0);
            d["last_word"] = nb::int_(out.last_word);
            return d;
        },
        nb::arg("band"),
        nb::arg("steps"),
        nb::arg("answer_for") = nb::none(),
        nb::arg("max_steps"),
        "Run the stream from pc 0. answer_for None is the live bind: every call"
        " target is a Face id resolved through version.face.current, and a composed"
        " callee's stream runs in the same loop (the continuation chain carries the"
        " caller's frame). A Callable keeps the stand-in: it answers the callee's"
        " word for (target, args). Answers {'steps_run', 'ended', 'last_word'}."
        " None on a malformed stream, the cap or the depth."
    );

    /* run_of: the lowered-program door — the Impl's payload IS
     * the stream, its alias table IS the top-level table */
    flow_m.def(
        "run_of",
        [](nb::bytearray &band, nb::handle impl_id, nb::object &answer_for,
           nb::handle max_steps, nb::handle arch) -> nb::object {
            int rc = 0;
            pymergetic_rxf_intrinsic_flow_ran_t out;
            if (answer_for.is_none()) {
                rc = pymergetic_rxf_intrinsic_flow_run_of(
                    static_cast<uint8_t *>(band.data()), band.size(),
                    nb::cast<uint64_t>(impl_id), nullptr, nullptr,
                    static_cast<size_t>(nb::cast<uint64_t>(max_steps)),
                    nb::cast<uint64_t>(arch), &out
                );
            } else {
                bridge_holder = answer_for;
                rc = pymergetic_rxf_intrinsic_flow_run_of(
                    static_cast<uint8_t *>(band.data()), band.size(),
                    nb::cast<uint64_t>(impl_id),
                    pymergetic_rxf_intrinsic_flow_answer_trampoline, &holder_ctx,
                    static_cast<size_t>(nb::cast<uint64_t>(max_steps)),
                    nb::cast<uint64_t>(arch), &out
                );
            }
            if (rc != 0) {
                return nb::none();
            }
            nb::dict d;
            d["steps_run"] = nb::int_(out.steps_run);
            d["ended"] = nb::bool_(out.ended != 0);
            d["last_word"] = nb::int_(out.last_word);
            return d;
        },
        nb::arg("band"),
        nb::arg("impl_id"),
        nb::arg("answer_for") = nb::none(),
        nb::arg("max_steps"),
        nb::arg("arch"),
        "Run a lowered function FROM THE BAND (round 15): the Impl's"
        " payload is the stream, its alias table the top-level table —"
        " the operator slots call their door's binary for the arch,"
        " the non-operator targets fall to answer_for. Answers"
        " {'steps_run', 'ended', 'last_word'}. None on a refusal."
    );

    /* promote: the tier's promotion driver — a hot composed Face
     * emits to x86_64, lays the native edition, moves current */
    flow_m.def(
        "promote",
        [](nb::bytearray &band, nb::handle frontier, nb::handle face_id,
           nb::handle arch) -> nb::object {
            size_t front = static_cast<size_t>(nb::cast<uint64_t>(frontier));
            pymergetic_rxf_intrinsic_flow_promoted_t out;
            if (pymergetic_rxf_intrinsic_flow_promote(
                    static_cast<uint8_t *>(band.data()), band.size(), &front,
                    nb::cast<uint64_t>(face_id), nb::cast<uint64_t>(arch), &out
                )
                != 0) {
                return nb::none();
            }
            nb::dict d;
            d["impl_id"] = nb::int_(out.impl_id);
            d["impl_off"] = nb::int_(out.impl_off);
            d["binary_id"] = nb::int_(out.binary_id);
            d["binary_off"] = nb::int_(out.binary_off);
            d["frontier"] = nb::int_(out.frontier);
            return d;
        },
        nb::arg("band"),
        nb::arg("frontier"),
        nb::arg("face_id"),
        nb::arg("arch"),
        "The tier's promotion driver (round T1 — flow.md — The tier): a HOT"
        " composed Face (code.use.count >= the threshold) emits its current"
        " Impl's stream to x86_64 machine code, lays the Binary, edition.makes"
        " a new Impl carrying the binary pair + tier.code.word 1, and moves"
        " version.face.current — the next run enters the promoted body."
        " Answers {'impl_id', 'impl_off', 'binary_id', 'binary_off',"
        " 'frontier'}. None when the Face is not hot, not composed, already"
        " promoted, or the band lacks room."
    );

    /* lower: the read door of the rxf language — text to objects */
    flow_m.def(
        "lower",
        [](nb::bytearray &band, nb::handle frontier, nb::handle module_id,
           nb::bytes &text) -> nb::object {
            size_t front = static_cast<size_t>(nb::cast<uint64_t>(frontier));
            pymergetic_rxf_intrinsic_flow_lowered_t out;
            if (pymergetic_rxf_intrinsic_flow_lower(
                    static_cast<uint8_t *>(band.data()), band.size(), &front,
                    nb::cast<uint64_t>(module_id),
                    static_cast<const uint8_t *>(text.data()), text.size(), &out
                )
                != 0) {
                return nb::none();
            }
            nb::dict d;
            d["nobjects"] = nb::int_(out.nobjects);
            d["refuse"] = nb::int_(out.refuse);
            d["doc_id"] = nb::int_(out.doc_id);
            d["struct_face_id"] = nb::int_(out.struct_face_id);
            d["struct_impl_id"] = nb::int_(out.struct_impl_id);
            d["first_fn_face_id"] = nb::int_(out.first_fn_face_id);
            d["first_fn_impl_id"] = nb::int_(out.first_fn_impl_id);
            d["frontier"] = nb::int_(out.frontier);
            return d;
        },
        nb::arg("band"),
        nb::arg("frontier"),
        nb::arg("module_id"),
        nb::arg("text"),
        "The read door (round 13): lower the .rx text onto the band under the"
        " module. Answers {'nobjects', 'refuse', 'doc_id', 'struct_face_id',"
        " 'struct_impl_id', 'first_fn_face_id', 'first_fn_impl_id', 'frontier'}."
        " refuse names the construct when the text steps outside the subset"
        " (nothing lays). None on malformed arguments."
    );

    /* print: the objects back to text (the canonical form) */
    flow_m.def(
        "print",
        [](nb::bytearray &band, nb::handle module_id, nb::handle room) -> nb::object {
            size_t room_n = static_cast<size_t>(nb::cast<uint64_t>(room));
            if (room_n == 0u || room_n > (1u << 20)) {
                return nb::none();
            }
            uint8_t *text = static_cast<uint8_t *>(malloc(room_n));
            if (text == nullptr) {
                return nb::none();
            }
            pymergetic_rxf_intrinsic_flow_printed_t out;
            int rc = pymergetic_rxf_intrinsic_flow_print(
                static_cast<const uint8_t *>(band.data()), band.size(),
                nb::cast<uint64_t>(module_id), text, room_n, &out
            );
            if (rc != 0) {
                free(text);
                return nb::none();
            }
            if (out.refuse != 0u) {
                free(text);
                nb::dict d;
                d["refuse"] = nb::int_(out.refuse);
                d["text"] = nb::none();
                return d;
            }
            nb::bytes printed(reinterpret_cast<const char *>(text), out.text_len);
            free(text);
            nb::dict d;
            d["refuse"] = nb::int_(out.refuse);
            d["text"] = printed;
            return d;
        },
        nb::arg("band"),
        nb::arg("module_id"),
        nb::arg("room") = nb::int_(8192),
        "The print door (round 14): the module's laid objects back to .rx"
        " text — the CANONICAL form (4-space indents, one blank line between"
        " top-level constructs, bag order). Answers {'refuse', 'text'}: text"
        " None on a refusal (the word names the construct). None on malformed"
        " arguments."
    );
}

} /* namespace pymergetic::rxf::intrinsic::flow */
