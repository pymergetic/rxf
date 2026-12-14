# Architecture

RXF keeps all of its state in one band of bytes. Ids, names, free room and
code are objects in that band, and a reader that knows the object format can
walk the band from its start and tell what every stretch of bytes is.

The format is specified from the smallest piece outward. {doc}`object/index`
comes first: what one object is.

```{toctree}
:hidden:

object/index
module-layout
```
