/*
 * # Walking objects
 *
 * `band.walk` is the reader of last resort: no index required,
 * one object at a time, the frontier as its bound. Everything
 * faster builds on it — this chapter walks a user through a
 * full scan and then the faster doors that replace it.
 *
 * ## The cursor
 *
 * The walk carries a cursor — where the walk stands. Start at
 * offset 0; each step answers one object and moves on:
 *
 * ```c
 * pymergetic_rxf_intrinsic_band_walk_t cursor = {0, band_len};
 * pymergetic_rxf_intrinsic_band_step_t step;
 * while (pymergetic_rxf_intrinsic_band_walk(band, band_len, &cursor, &step) == 1) {
 *     / * step.off, step.len, step.id: one object * /
 * }
 * ```
 *
 * The step answers the offset, the size and — when the object
 * carries it — the id. The walk stops at the frontier or
 * refuses a malformed object; it never guesses.
 *
 * ## The names: find
 *
 * A dotted path names an object by where it hangs:
 * `pymergetic.rxf.intrinsic.core.find` turns the path into an
 * offset by walking the tree — down by `tree.bag.head`,
 * sideways by `tree.item.next`, comparing names:
 *
 * ```c
 * size_t off = 0;
 * pymergetic_rxf_intrinsic_core_find(band, band_len,
 *                                    path, path_len, &off);
 * ```
 *
 * Names carry no dot and are at most 255 bytes. The python face
 * takes bytes and answers the offset:
 *
 * ```python
 * from pymergetic.rxf.intrinsic.core import find
 *
 * off = find(band, b"pymergetic.rxf.intrinsic.init")
 * ```
 *
 * ## The ids: lookup
 *
 * An id is the second way an object is addressed. The id→offset
 * tables — the alloc pairs — answer it at once:
 * `pymergetic.rxf.intrinsic.index.lookup` is the fast door.
 * When churn has moved objects, `index.build` collects the
 * pairs again; `index.next` mints the next fresh id.
 *
 * ## Reading what an object carries
 *
 * Once the offset is known, the core doors read the object —
 * the vocabulary of every walker:
 *
 * - `core.measure` — the whole size, gate to end.
 * - `core.word_get` — one word, named by its caps bit.
 * - `core.len_get` — the 1- or 8-byte length fields.
 * - `core.bytes_get` — the payload or the name as bytes.
 *
 * Each has a write companion (`word_set`, `bytes_set`) under
 * the caller's gate lock. The full signatures, semantics and
 * refusals live in {doc}`core`; the caps bits the words
 * answer to live in {doc}`types`.
 */
