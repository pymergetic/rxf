/*
 * # Laying objects
 *
 * The writer side of the band: make the bytes, place them,
 * freeze the image. This chapter walks a user through the three
 * doors every builder calls, in order.
 *
 * ## make: the bytes
 *
 * `pymergetic.rxf.intrinsic.core.make` is the writer side of
 * measure: a spec says what the object carries, make writes the
 * bytes — the header (gate, extension, caps in number order),
 * the small fields, the words in bit order, then payload, name,
 * trash.
 *
 * The C face fills a spec struct (`make_t`); the python face
 * takes a dict and answers the object bytes:
 *
 * ```python
 * from pymergetic.rxf.intrinsic.core import make
 *
 * obj = make({"words": [(2, 0x01, 7)], "payload": b"hi", "payload_long": True})
 * ```
 *
 * The spec's words are `(caps_k, bit, value)` triples — the
 * same caps bits `core.word_get` answers to later. A spec with
 * both bits of a length pair, or too many words, refuses.
 *
 * ## write: the placement
 *
 * `pymergetic.rxf.intrinsic.band.write` lays a made object onto
 * fresh space at the frontier — the writer's primitive, what
 * builds a band from outside. The caller's frontier moves; the
 * index upkeep is the caller's.
 *
 * ```python
 * from pymergetic.rxf.intrinsic.band import write
 *
 * off, frontier = write(band, frontier, obj)
 * ```
 *
 * Placement between living objects — the hole search — is
 * `alloc.make`'s job, a later stage; see {doc}`alloc`.
 *
 * ## save: the freeze
 *
 * The last writer step: `pymergetic.rxf.intrinsic.band.save`
 * rebuilds the root's index pairs from a walk, rewrites
 * `world.size` and freezes the image — what a restart's `open`
 * reads back. The pairs must be in rising id order and fit the
 * root's table.
 *
 * ```python
 * from pymergetic.rxf.intrinsic.band import save
 *
 * assert save(band, frontier)
 * ```
 *
 * ## The full law
 *
 * The signatures, the semantics and the refusals of every door
 * in this chapter live in the reference: {doc}`core` (make),
 * {doc}`band` (write, save), {doc}`index` (the pairs
 * upkeep). The caps bit map — which bit switches which word —
 * is {doc}`types`.
 */
