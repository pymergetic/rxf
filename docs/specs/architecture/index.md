# Architecture

RXF keeps all of its state in one band of bytes. Ids, names, free room and
code are objects in that band, and a reader that knows the object format can
walk the band from its start and tell what every stretch of bytes is.

The format is specified from the smallest piece outward. {doc}`object/index`
comes first: what one object is. {doc}`seed` is the first image: every
named object, its first Impl, and the binaries of the functions.
{doc}`code` is how a function Impl holds source, headers and those
binaries, and how those texts sit on a filesystem.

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
```
