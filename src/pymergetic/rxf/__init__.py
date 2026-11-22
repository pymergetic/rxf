"""pymergetic.rxf: the object model of the byte band.

An object is self-describing bytes: byte 0 names the caps bytes, the caps name
the fields, and one reader finds everything from there. The core is C11 (its
doors are also machine code, see object/__impl__.c), the C++ views are thin,
and this package is the python face:

- `Arena`, `Object`: plain space with the band in it, and views of its objects
- `encode`, `decode`, `form_size`: one object without an arena
- `bootstrap`: the objects that exist from the start
- `gaps`: the ids that were given and are free again
- `schema`: the fields of a type, as objects, and the context words by name
- `native`: machine code in the band, the snippets of the library as intrinsics
- `shared`: an arena in shared memory, used where it is by every process that maps it
- `viewer`: a desktop window on a band (needs the extra `viewer`: `python -m pymergetic.rxf.viewer`)
- `analyst`: the laws of the band, checked on a whole arena

The extension module is built with `tools/build_ext.py`.
"""

from __future__ import annotations

try:
    from . import analyst, bootstrap, gaps, native, schema, shared, stable
    from .core import (
        FIXED_IDS,
        Arena,
        BusyError,
        Object,
        ObjectError,
        StaleViewError,
        decode,
        encode,
        form_size,
        ids,
        status_name,
        words,
    )
except (
    ImportError
) as missing:  # pragma: no cover - only when the extension was never built
    raise ImportError(
        "pymergetic.rxf needs its extension module: python tools/build_ext.py (in packages/rxf)"
    ) from missing

__all__ = [
    "FIXED_IDS",
    "Arena",
    "BusyError",
    "Object",
    "ObjectError",
    "StaleViewError",
    "analyst",
    "bootstrap",
    "decode",
    "encode",
    "form_size",
    "gaps",
    "ids",
    "native",
    "schema",
    "shared",
    "stable",
    "status_name",
    "words",
]
