"""ctypes mirrors of the structs of the object library: what the machine code of a snippet is handed."""

from __future__ import annotations

import ctypes


class Form(ctypes.Structure):
    """pymergetic_rxf_object_form_t (object/form.h)."""

    _fields_ = [
        ("caps", ctypes.c_uint8 * 16),
        ("type", ctypes.c_uint64),
        ("payload_len", ctypes.c_uint64),
        ("fixed", ctypes.c_int64),
        ("name_len", ctypes.c_uint8),
        ("context_len", ctypes.c_uint8),
    ]


class Layout(ctypes.Structure):
    """pymergetic_rxf_object_layout_t (object/layout.h)."""

    _fields_ = [
        ("type", ctypes.c_uint64),
        ("payload_len", ctypes.c_uint64),
        ("words_at", ctypes.c_uint64),
        ("context_at", ctypes.c_uint64),
        ("payload_at", ctypes.c_uint64),
        ("name_at", ctypes.c_uint64),
        ("size", ctypes.c_uint64),
        ("words_mask", ctypes.c_uint64),
        ("caps_len", ctypes.c_uint8),
        ("type_width", ctypes.c_uint8),
        ("payload_width", ctypes.c_uint8),
        ("name_len", ctypes.c_uint8),
        ("context_len", ctypes.c_uint8),
        ("has_payload", ctypes.c_uint8),
        ("has_name", ctypes.c_uint8),
        ("has_context", ctypes.c_uint8),
        ("has_weight", ctypes.c_uint8),
        ("weight_at", ctypes.c_uint8),
        ("weight", ctypes.c_uint8),
    ]
