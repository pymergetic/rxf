# Laying objects

Laying objects: make the bytes, place them, freeze the image. The writer side of the
band. This chapter walks a user through the three doors every builder calls, in order:
make writes the bytes, write places them, save freezes the image.

**`INDEX_PAIRS_MAX` = 512** — The root's index table room (id-index.md).

## make — the bytes

pymergetic.rxf.intrinsic.core.make is the writer side of measure: a spec says what the
object carries, make writes the bytes — the header (gate, extension, caps in number
order), the small fields, the words in bit order, then payload, name, trash. The C face
fills a spec struct; the python face takes a dict and answers the object bytes. The
spec's words are (caps_k, bit, value) triples — the same caps bits word_get answers to
later. A spec with both bits of a length pair, or too many words, refuses.

## write — the placement

pymergetic.rxf.intrinsic.band.write lays a made object onto fresh space at the frontier
— the writer's primitive, what builds a band from outside. The caller's frontier moves;
the index upkeep is the caller's. Placement between living objects — the hole search —
is the alloc cluster's job, a later stage.

## save — the freeze

The last writer step: pymergetic.rxf.intrinsic.band.save rebuilds the root's index
pairs from a walk, rewrites world.size and freezes the image — what a restart's open
reads back. The pairs must be in rising id order and fit the root's table.

## The full law

The signatures, the semantics and the refusals of every door in this chapter live in
the reference pages: the core cluster (make), the band cluster (write, save), the index
cluster (the pairs upkeep). The caps bit map — which bit switches which word — is the
types page.

## The doors of this chapter

- {doc}`band` — `from pymergetic.rxf.intrinsic.band import save, write`.
- {doc}`core` — `from pymergetic.rxf.intrinsic.core import make`.

