"""The object doors (core ten): init, call, measure, find, word_get, word_set, len_get, bytes_get, bytes_set, make.

Stage 1 (docs/specs/architecture/plan.md — Build order) carried the
six byte/bit doors: measure, word_get, word_set, len_get,
bytes_get, bytes_set — pure byte/bit work on a band buffer,
testable against the docs. Stage 2 adds find (the name walk: a
path of names to the object that carries it). init, call and make
are Stage 3+ (they need the index, the bind, the seat).

The python face exports what the binding of this package has and
nothing else (tests/test_rxf_scheme.py holds the law): the
extension module `pymergetic.rxf.core` carries this package's
functions under its submodule path.
"""

from __future__ import annotations

import pymergetic.rxf.core as _extension

_core = _extension.intrinsic.core

bytes_get = _core.bytes_get
bytes_name = _core.bytes_name
bytes_payload = _core.bytes_payload
bytes_set = _core.bytes_set
bytes_set_name = _core.bytes_set_name
bytes_set_payload = _core.bytes_set_payload
find = _core.find
len_get = _core.len_get
len_name = _core.len_name
len_payload = _core.len_payload
len_size = _core.len_size
len_trash = _core.len_trash
measure = _core.measure
word_get = _core.word_get
word_set = _core.word_set

__all__ = [
    "bytes_get",
    "bytes_name",
    "bytes_payload",
    "bytes_set",
    "bytes_set_name",
    "bytes_set_payload",
    "find",
    "len_get",
    "len_name",
    "len_payload",
    "len_size",
    "len_trash",
    "measure",
    "word_get",
    "word_set",
]
