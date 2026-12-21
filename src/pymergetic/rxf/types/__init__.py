"""The type faces — layout, no code.

Each type leaf is a header (``<name>.h``) that declares the layout
face — the canonical ABI types (``__init__.h``), the object bit map
(``object.h``), the run layout (``run.h``). A type Impl holds layout
and never becomes a binary (docs/specs/architecture/code.md). A type
is a header, never a folder: ``types/object`` is the file
``object.h``, not a package (docs/specs/architecture/plan.md).
"""
