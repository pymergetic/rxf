"""The arena: space with a band in it, and views of its objects.

The python face of arena/__init__.h. The module is the C module `pymergetic.rxf.core.arena`.
"""

from __future__ import annotations

from ..core.arena import (
    FIELD_ID,
    FIELD_NO_RUN,
    FIELD_NUMBER,
    FIXED_IDS,
    INDEX_WEIGHT,
    REGISTER_WEIGHT,
    Arena,
    Object,
)

__all__ = [
    "FIELD_ID",
    "FIELD_NO_RUN",
    "FIELD_NUMBER",
    "FIXED_IDS",
    "INDEX_WEIGHT",
    "REGISTER_WEIGHT",
    "Arena",
    "Object",
]
