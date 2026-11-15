"""pymergetic.rxf: the RXF object model's python seat.

THE RAW BUILDING BLOCKS: the root and its words. The tree grows from
here, one ready thing at a time."""

from ._reexport import Arena, identity, ring  # noqa: F401

def __getattr__(name):
    from . import rxf as _rxf
    return getattr(_rxf, name)
