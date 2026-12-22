# Architecture

RXF keeps all of its state in one band of bytes. Ids, names, free room and
code are objects in that band, and a reader that knows the object format can
walk the band from its start and tell what every stretch of bytes is.

The format is specified from the smallest piece outward. {doc}`object/index`
comes first: what one object is. {doc}`seed` is the first image: every
named object, its first Impl, and the binaries of the functions.
{doc}`code` is how a function Impl holds source, headers and those
binaries, and how those texts sit on a filesystem.

The floor is proved on five seats — C11, C++20, nanobind, python
and rust — each building the same units from the same headers and
answering the same tour ({doc}`module-layout` holds the spelling
law of every seat).

```{toctree}
:hidden:

object/index
seed
code
intrinsics
flow
language
module-layout
plan
rust-seat
```
