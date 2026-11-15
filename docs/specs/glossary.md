# Glossary

The one vocabulary of the specifications. A spec cites a term; it never
redefines one. A term that is not here is defined where it is introduced and
then added here in the same change.

```{glossary}
arena
  The one memory region the objects live in. The word belongs to the memory
  layer; the identity layer has no claim on it.

object
  A span of words in the arena: one header word (the caps) followed by the
  body words its caps name, in bit order. Everything in the arena is an
  object; nothing outside it is.

caps
  The header word of an object: 64 bits, one bit per body word, in the order
  the words follow the header. The bit 0 is the header itself.

form
  The template of an object: a C struct that lays the header and the body
  words out together, with the caps constant that names them. A form is a
  template; the ready-made thing is a separate file in `object/`.

door
  A named operation of a module, spelled as its full path:
  `pymergetic_rxf_object_header_value_of` reads as
  `pymergetic.rxf.object.header.value.of`.

id
  An object's identity: one flat 64-bit word, never split, never reused. The
  id is a logical thing above the allocator; it resolves through the
  allocator's word offsets, never inside it.

word
  The eight bytes everything in the arena is counted in. Sizes, positions,
  and the caps are all in words.

band
  The arena seen as one linear strip of words, from byte 0 to the limit:
  the packer's terrain. A spatial neighbour is a band neighbour.

packer
  The gravitating compactor of the band: stable, long-lived objects drift
  forward, young and short-lived ones back; gaps close, and a little room
  stays free behind the stable front. The `object.alloc.*` words are its
  inventory.
```
