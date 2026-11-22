"""pymergetic.rxf: the object model of the byte band.

An object is self-describing bytes: byte 0 names the caps bytes, the caps name
the fields, and one reader finds everything from there. The core is C11 (its
doors are also machine code, see object/__impl__.c), the C++ views are thin,
and this package is the python face:

One module per folder of the tree, named like it (`arena/`, `object/`, `ids/`), and the names most used are also here:

- `arena`: `Arena`, `Object`: plain space with the band in it, and views of its objects
- `object`: `encode`, `decode`, `form_size`, the words, and the refusals (`ObjectError`, `BusyError`, `StaleViewError`)
- `ids`: the ids of the objects that exist from the start

and the modules that are python only:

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
    from . import (
        analyst,
        arena,
        bootstrap,
        gaps,
        ids,
        native,
        object,
        schema,
        shared,
        stable,
    )
    from .arena import FIXED_IDS, Arena, Object
    from .object import (
        BusyError,
        ObjectError,
        StaleViewError,
        decode,
        encode,
        form_size,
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
    "arena",
    "bootstrap",
    "decode",
    "encode",
    "form_size",
    "gaps",
    "ids",
    "native",
    "object",
    "schema",
    "shared",
    "stable",
    "status_name",
    "words",
]
