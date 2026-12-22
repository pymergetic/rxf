"""The operator doors: word.add … value.copy (round 15).

One intrinsic per operator of the rxf language
(docs/specs/architecture/language.md — the operator doors). The
translator lowers every operator to a call step with a SLOT
INDEX; the composed Impl carries the alias pairs
(code.alias.count) that name these doors' Impls, and the runner
resolves the slot to the door's binary for the running arch and
calls it.

THE BODY SPLIT (the cluster's law): the word doors take operand
words; the field doors take the resolved place (the field's
first byte inside the instance payload) and the width — the
runner resolves ids and offsets, the doors do the word
arithmetic. Every body is one pass over canonical u64s, no libc,
inside the floor compiler's subset: each door's own .c text is
what parse + emit turn into its binary.

The python face exports what the binding of this package has and
nothing else (tests/test_rxf_scheme.py holds the law).
"""

from __future__ import annotations

import pymergetic.rxf.core as _extension

_op = _extension.intrinsic.op

name_of = _op.name_of
field_get = _op.field_get
field_set = _op.field_set
value_copy = _op.value_copy
word_add = _op.word_add
word_div = _op.word_div
word_eq = _op.word_eq
word_ge = _op.word_ge
word_gt = _op.word_gt
word_le = _op.word_le
word_lt = _op.word_lt
word_mod = _op.word_mod
word_mul = _op.word_mul
word_ne = _op.word_ne
word_neg = _op.word_neg
word_not = _op.word_not
word_sub = _op.word_sub

__all__ = [
    "field_get",
    "field_set",
    "name_of",
    "value_copy",
    "word_add",
    "word_div",
    "word_eq",
    "word_ge",
    "word_gt",
    "word_le",
    "word_lt",
    "word_mod",
    "word_mul",
    "word_ne",
    "word_neg",
    "word_not",
    "word_sub",
]
