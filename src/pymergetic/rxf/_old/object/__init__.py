"""One object without an arena: its words, its form, and the refusals of the core.

The python face of object/__init__.h and its parts (the words, the form, the layout, the status). The module is the C
module `pymergetic.rxf.core.object`.
"""

from __future__ import annotations

from ..core.object import (
    EXT_MAX,
    GATE_EXT,
    GATE_LOCK,
    ROLE_EXT_FIRST,
    ROLE_LIMIT,
    BusyError,
    ObjectError,
    StaleViewError,
    decode,
    encode,
    form_size,
    status_name,
    words,
)

__all__ = [
    "EXT_MAX",
    "GATE_EXT",
    "GATE_LOCK",
    "ROLE_EXT_FIRST",
    "ROLE_LIMIT",
    "BusyError",
    "ObjectError",
    "StaleViewError",
    "decode",
    "encode",
    "form_size",
    "status_name",
    "words",
]
