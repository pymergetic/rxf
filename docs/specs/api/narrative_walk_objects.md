# Walking objects

Walking objects: one object at a time, the frontier the bound. `band.walk` is the
reader of last resort: no index required, one object at a time, the frontier as its
bound. Everything faster builds on it — this chapter walks a user through a full scan
and then the faster doors that replace it.

**`MAX_NAME_BYTES` = 255** — Names carry no dot and are at most 255 bytes.

## The cursor

The walk carries a cursor — where the walk stands. Start at offset 0; each step answers
one object (its offset, its size and — when the object carries it — its id) and moves
on. The walk stops at the frontier or refuses a malformed object; it never guesses.

## The names — find

A dotted path names an object by where it hangs — pymergetic.rxf.intrinsic.core.find
turns the path into an offset by walking the tree — down by tree.bag.head, sideways by
tree.item.next, comparing names. Names carry no dot and are at most 255 bytes.

## The ids — lookup

An id is the second way an object is addressed. The id-to-offset tables — the alloc
pairs — answer it at once — pymergetic.rxf.intrinsic.index.lookup is the fast door.
When churn has moved objects, index.build collects the pairs again; index.next mints
the next fresh id.

## Reading what an object carries

Once the offset is known, the core doors read the object — the vocabulary of every
walker: measure answers the whole size (gate to end), word_get one word named by its
caps bit, len_get the 1- or 8-byte length fields, bytes_get the payload or the name as
bytes. Each has a write companion (word_set, bytes_set) under the caller's gate lock.

## The full law

The signatures, the semantics and the refusals of every door in this chapter live in
the reference pages: the core cluster (measure, find, word_get), the index cluster
(lookup), the band cluster (walk). The caps bits the words answer to live in the types
page.

## The doors of this chapter

- {doc}`core` — `from pymergetic.rxf.intrinsic.core import find, measure, word_get`.
- {doc}`cluster_index` — `from pymergetic.rxf.intrinsic.index import lookup`.

