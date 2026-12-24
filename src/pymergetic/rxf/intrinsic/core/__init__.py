"""The object doors (core ten): init, call, measure, find, word_get, word_set, len_get, bytes_get, bytes_set, make.

Stage 1 (docs/specs/architecture/plan.md — Build order) carried the
six byte/bit doors: measure, word_get, word_set, len_get,
bytes_get, bytes_set. Stage 2 added find (the name walk). Stage 3
added make and call (the bind with pin). Stage 4 adds init (the
seat hand-off: resolve the arch, name the binary, make the first
call — pinned once, never unpinned). Round P1 adds the PATH CACHE
(find_cached + FindCache — the caller-held remember-room of
resolved paths, the thread law's answer: the door keeps no state,
the reading pass owns the cache).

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
call_live = _core.call_live
call_pin = _core.call_pin
call_unpin = _core.call_unpin
find = _core.find
find_cached = _core.find_cached
FindCache = _core.FindCache
init = _core.init
len_get = _core.len_get
len_name = _core.len_name
len_payload = _core.len_payload
len_size = _core.len_size
len_trash = _core.len_trash
make = _core.make
measure = _core.measure
word_get = _core.word_get
word_set = _core.word_set

__all__ = [
    "FindCache",
    "bytes_get",
    "bytes_name",
    "bytes_payload",
    "bytes_set",
    "bytes_set_name",
    "bytes_set_payload",
    "call_live",
    "call_pin",
    "call_unpin",
    "find",
    "find_cached",
    "init",
    "len_get",
    "len_name",
    "len_payload",
    "len_size",
    "len_trash",
    "make",
    "measure",
    "word_get",
    "word_set",
]
