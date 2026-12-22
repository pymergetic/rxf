/*
 * # Opening a band
 *
 * Every RXF program starts the same way: bytes arrive, and the
 * first question is whether those bytes are a band. This chapter
 * walks a library user through the opening sequence — the doors
 * of the {doc}`band` cluster in their natural order — and
 * names the C, C++ and python faces of each step.
 *
 * ## The magic first
 *
 * A band is self-describing: its root object stands at the very
 * start, and the root carries a magic stamp (the word `rxf0bj!`,
 * little endian) in its caps 6. The reader's first door,
 * `pymergetic.rxf.intrinsic.band.open`, checks exactly that:
 *
 * ```c
 * pymergetic_rxf_intrinsic_band_opened_t opened;
 * int rc = pymergetic_rxf_intrinsic_band_open(band, band_len, &opened);
 * ```
 *
 * The answer — `opened` — carries everything a reader needs
 * before it walks: where the root stands, the world words
 * (`band.world.offset`, `.size`, `.mint`, `.end`), the border
 * weight. A byte array that fails the check is not a band; the
 * door refuses it. There is no partial trust.
 *
 * ## The python seat
 *
 * The same door through the python face:
 *
 * ```python
 * from pymergetic.rxf.intrinsic.band import open
 *
 * opened = open(band)  # None when the stamp is wrong
 * ```
 *
 * The binding keeps the band as a bytearray — a pointer into
 * the bytes, never a copy — and answers plain values, the
 * canonical types of the call border.
 *
 * ## Packed images
 *
 * A shipped image is loader bytes in front of the band —
 * `[seat binary][band]`. The bootstrap scan finds the band
 * inside the image: `pymergetic.rxf.intrinsic.bootstrap.unpack`
 * walks the 8-aligned candidates, validates each root shape
 * and checks the magic. That door is the seat's first read; see
 * {doc}`bootstrap` for the whole chain.
 *
 * ## Where to go next
 *
 * - {doc}`band` — the reader and writer doors, each with
 *   its full signature and refusal semantics.
 * - {doc}`narrative_walk_objects` — the next chapter: stepping object
 *   by object through what open answered.
 */
