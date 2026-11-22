"""The native code of the band: functions of the object library as objects that hold machine code.

A function of the library (`object/__impl__.c`) is built freestanding into flat bytes (`tools/snippet_blobs.py`):
no relocation, no data, so the bytes run at any address. This module puts those bytes into a band as
intrinsics and runs them from there. It is a step behind the bootstrap, like the image and the schema, and the
bootstrap does not know it.

    rxf
    `- native                 module
       `- x86_64              module, one per machine: everything of the machine is in it
          |- intrinsic        type, its base is the type `intrinsic` of the bootstrap: what its instances are
          |- caps_at          instance of the type `intrinsic` of the machine: the machine code is its payload
          |- layout           ...
          `- ...

The bytes are made by a build step and given to `fill`; nothing here compiles. Running needs the machine:
only `x86_64` on Linux can run them, other hosts can carry them.
"""

from __future__ import annotations

import ctypes
import mmap
import platform
import sys
from collections.abc import Callable, Mapping
from typing import Any

from .. import ids
from ..arena import Arena
from ..bootstrap import CORE_WEIGHT

MACHINE = "x86_64"
NATIVE = "native"
KIND = "intrinsic"  # the type of the code of a machine, in the module of the machine (its base is the bootstrap `intrinsic`)


_u = ctypes.c_void_p
# the C signatures of the snippets, by name: (return type, argument types)
ABI: dict[str, tuple[Any, tuple[Any, ...]]] = {
    "caps_at": (ctypes.c_void_p, (_u, ctypes.c_uint)),
    "caps_add_at": (ctypes.c_void_p, (_u, ctypes.c_uint)),
    "caps_2": (ctypes.c_void_p, (_u,)),
    "caps_bytes": (ctypes.c_uint, (_u,)),
    "place": (ctypes.c_void_p, (_u,)),
    "exists": (ctypes.c_int, (_u,)),
    "words_mask": (ctypes.c_uint64, (_u,)),
    "layout": (ctypes.c_int32, (_u, ctypes.c_uint64, ctypes.c_int64, _u)),
    "word_offset": (ctypes.c_uint64, (_u, ctypes.c_uint)),
    "word_set": (ctypes.c_int32, (_u, _u, ctypes.c_uint, ctypes.c_uint64)),
    "type_set": (ctypes.c_int32, (_u, _u, ctypes.c_uint64)),
    "weight_set": (ctypes.c_int32, (_u, _u, ctypes.c_uint64)),
    "form_init": (None, (_u,)),
    "form_bits": (None, (_u, ctypes.c_uint, ctypes.c_uint)),
    "form_word": (None, (_u, ctypes.c_uint)),
    "form_type": (None, (_u, ctypes.c_uint64)),
    "form_payload": (None, (_u, ctypes.c_uint64, ctypes.c_int64)),
    "form_name": (None, (_u, ctypes.c_uint8)),
    "form_context": (None, (_u, ctypes.c_uint8)),
    "form_size": (ctypes.c_int32, (_u, _u)),
    "form_make": (ctypes.c_int32, (_u, ctypes.c_uint64, _u, _u)),
}

_KEEP: list[
    Any
] = []  # an executable page lives as long as the process: a function may still be called


def can_run(machine: str = MACHINE) -> bool:
    """Can this host run the code of the machine."""
    return (
        machine == MACHINE
        and sys.platform == "linux"
        and platform.machine() == "x86_64"
    )


class Machine:
    """Machine code in an executable page, callable as a C function."""

    def __init__(self, code: bytes, restype: Any, *argtypes: Any) -> None:
        page = mmap.mmap(
            -1,
            max(len(code), 1),
            prot=mmap.PROT_READ | mmap.PROT_WRITE | mmap.PROT_EXEC,
        )
        page.write(code)
        anchor = ctypes.c_char.from_buffer(page)
        self.call: Callable[..., Any] = ctypes.CFUNCTYPE(restype, *argtypes)(
            ctypes.addressof(anchor)
        )
        _KEEP.extend([page, anchor, self.call])


def fill(
    arena: Arena,
    blobs: Mapping[str, bytes],
    machine: str = MACHINE,
    *,
    weight: int | None = CORE_WEIGHT,
) -> dict[str, int]:
    """Place the module `native`, the module of the machine with its type `intrinsic`, and one intrinsic per blob in
    it; the id of each intrinsic by name.

    The step runs behind the bootstrap and the image: what it makes takes the next ids. A second machine
    takes the module `native` that is there; one machine is filled once.

    The code belongs to the type library (`intrinsic` is a type of the bootstrap): it has the weight of the core,
    so it stands in the section that `core` ends, which grows for it. `weight` says another (a section of its
    own), or None (no weight: the end of the band).
    """
    words = {"alloc_weight": weight} if weight else None
    module = arena.find(ids.RXF, NATIVE)
    if module is None:
        module = arena.make(
            parent=ids.RXF, type=ids.MODULE, name=NATIVE, hold=True, words=words
        )
    elif arena.find(module, machine) is not None:
        raise ValueError(f"the arena has native code for {machine} already")
    holder = arena.make(
        parent=module, type=ids.MODULE, name=machine, hold=True, words=words
    )
    kind = arena.make(
        parent=holder,
        type=ids.TYPE,
        name=KIND,
        context=[1, ids.INTRINSIC],
        words=words,
    )
    return {
        name: arena.make(parent=holder, type=kind, name=name, payload=code, words=words)
        for name, code in blobs.items()
    }


def holder(arena: Arena, machine: str = MACHINE) -> int:
    """The module that holds the intrinsics of a machine."""
    native = arena.find(ids.RXF, NATIVE)
    found = None if native is None else arena.find(native, machine)
    if found is None:
        raise KeyError(f"the arena has no native code for {machine}")
    return found


def code(arena: Arena, name: str, machine: str = MACHINE) -> bytes:
    """The machine code of the intrinsic of that name."""
    found = arena.find(holder(arena, machine), name)
    view = None if found is None else arena.object(found)
    if view is None or view.payload is None:
        raise KeyError(f"no intrinsic {name} for {machine}")
    return view.payload


def names(arena: Arena, machine: str = MACHINE) -> list[str]:
    """The intrinsics of a machine, in the order of the ring (its type `intrinsic` is not one of them)."""
    where = holder(arena, machine)
    kind = arena.find(where, KIND)
    out: list[str] = []
    for child in arena.children(where):
        view = arena.object(child)
        if view is not None and view.name is not None and view.type == kind:
            out.append(view.name.decode())
    return out


def load(arena: Arena, machine: str = MACHINE) -> dict[str, Callable[..., Any]]:
    """The intrinsics of the machine as functions that can be called, run from a copy of their bytes.

    Only the intrinsics whose C signature is in `ABI` can be called. A host that cannot run the machine
    refuses.
    """
    if not can_run(machine):
        raise NotImplementedError(
            f"this host cannot run {machine} code ({sys.platform}, {platform.machine()})"
        )
    return {
        name: Machine(code(arena, name, machine), *_signature(name)).call
        for name in names(arena, machine)
        if name in ABI
    }


def _signature(name: str) -> tuple[Any, ...]:
    restype, argtypes = ABI[name]
    return (restype, *argtypes)
