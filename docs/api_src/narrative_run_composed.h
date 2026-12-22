/*
 * # Running composed functions
 *
 * Everything above the floor is composition: a composed
 * function has no binary and no stack; its body is call steps
 * in the payload of its Impl. This chapter walks a user through
 * the {doc}`op`-adjacent flow doors — value, compose, step,
 * run, run_of — the runner of composed code.
 *
 * ## A variable is an object
 *
 * `pymergetic.rxf.intrinsic.flow.value` boxes a u64 as an
 * object: identity, one payload word. Literals, call results,
 * branch conditions — they are all value objects:
 *
 * ```python
 * from pymergetic.rxf.intrinsic.flow import value_make
 *
 * made = value_make(band, frontier, 42)  # {'id', 'off'}
 * ```
 *
 * ## Laying a composed function
 *
 * `flow.compose` lays the two objects a composed function is: a
 * Face (the name's carrier) and its first Impl, bound and
 * current, with the step stream as the Impl's payload. The
 * steps are caller-owned words — four kinds, no more: call,
 * branch, jump, return.
 *
 * ```python
 * from pymergetic.rxf.intrinsic.flow import compose_make
 *
 * made = compose_make(band, frontier, b"double", steps)
 * ```
 *
 * ## One step at a time
 *
 * `flow.step` executes exactly one step and answers the next
 * pc — the proof door: proving the step is proving the loop's
 * body. `flow.run` is the same door in a circle: the runner
 * loop over a stream, with a step cap that keeps a malformed
 * stream from spinning forever.
 *
 * ## The live bind
 *
 * A call target that resolves as a composed Face runs THROUGH
 * the band — the same runner call, no nesting of runners; the
 * continuation chain carries the caller's frame. A target the
 * current Impl's alias table carries as a SLOT runs through the
 * operator door's binary: `flow.run_of` is the whole-program
 * door — the Impl's payload IS the stream, its alias table IS
 * the top-level table, the operator slots call their door's
 * binary for the arch.
 *
 * ```python
 * from pymergetic.rxf.intrinsic.flow import run_of
 *
 * ran = run_of(band, impl_id, None, 10_000, arch_x86_64)
 * ```
 *
 * ## The op doors
 *
 * The operator doors — {doc}`op` — are the slot targets:
 * `word.add` … `value.copy`, one intrinsic per operator. The
 * doors do PLACE arithmetic, the runner does ID arithmetic —
 * the body split that keeps every door body inside the
 * compilable subset. `op.name_of` answers the door spelling a
 * slot names; the runner wires the rest.
 *
 * The full signatures, semantics and refusals of every door in
 * this chapter live in {doc}`op` and the flow sections of
 * the reference pages; the step stream format lives in
 * {doc}`../architecture/flow`.
 */
