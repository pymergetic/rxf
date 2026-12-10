# Bit map

Every named bit of the five gate caps bytes:

```
byte 1   bit 0  type.short          bit 4  trash.short
         bit 1  type.long           bit 5  trash.long
         bit 2  payload.short       bit 6  meta.magic
         bit 3  payload.long        bit 7  meta.context

         type / payload / trash: neither → off; exactly one → short (1 byte)
         or long (8 bytes) in the prefix; both → undefined (refused)

byte 2   bit 0  alloc.weight        bit 4  alloc.reserve
         bit 1  alloc.span          bit 5  free
         bit 2  alloc.prev          bit 6  acl.allow
         bit 3  alloc.next          bit 7  acl.deny

byte 3   bit 0  identity.me         bit 4  version.current
         bit 1  identity.prev       bit 5  version.back
         bit 2  identity.next       bit 6  version.prev
         bit 3  identity.name_len   bit 7  version.next

byte 4   bit 0  ring.parent         bit 4  hold.head
         bit 1  ring.prev           bit 5  hold.count
         bit 2  ring.next           bit 6  free
         bit 3  free                bit 7  free

byte 5   all free — must be 0 if the byte is present
```

A free bit must be 0. Caps bytes past 5 (gate extension) have size only;
their bits are not named here.
