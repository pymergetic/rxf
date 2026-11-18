"""pymergetic.rxf: the RXF object model, bytes that describe themselves.

An arena is plain space. The root is placed at its byte 0, every other object
is made with `Arena.make`, and `bootstrap.fill` is the first script that does
it: the modules and the types that exist from the start.
"""

from . import analyst
from .bootstrap import fill
from .rxf import Arena, ObjectError, caps, decode, encode, hold, identity, ids, ring

__all__ = [
    "Arena",
    "ObjectError",
    "analyst",
    "caps",
    "decode",
    "encode",
    "fill",
    "hold",
    "identity",
    "ids",
    "ring",
]
