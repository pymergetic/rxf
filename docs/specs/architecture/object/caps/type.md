# Type

Bits 0–1 of caps byte 1 — two fields:

```
bit 0   short    type id is 1 byte in the prefix
bit 1   long     type id is 8 bytes in the prefix
```

```
short  long
  0      0     no type
  1      0     short
  0      1     long
  1      1     undefined (refused)
```

Exactly one of them may be set, or neither. The value is the id of the
object's type, little endian.
