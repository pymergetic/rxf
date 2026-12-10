# Trash

Bits 4–5 of caps byte 1 — two fields, same rule as {doc}`type`:

```
bit 4   short    trash length in the prefix is 1 byte
bit 5   long     trash length in the prefix is 8 bytes
```

```
short  long
  0      0     no trash
  1      0     1-byte length, then that many garbage bytes after the object
  0      1     8-byte length, then that many garbage bytes after the object
  1      1     undefined (refused)
```

The trash is part of the object's size: walking the band steps over it. It
is not payload. Shrinking the length and sliding neighbours clears trash over
time.

A hole is an object that has trash and no payload: its room is its trash. A
gap smaller than the smallest hole is trash on the object before it.
