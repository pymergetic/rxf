# Trash

Bits 4–5 of caps byte 1 — two fields, same rule as {doc}`type`:

```
bit 4   short    trash length in the prefix is 1 byte
bit 5   long     trash length in the prefix is 8 bytes
```

```
short  long
  0      0     no trash
  1      0     short length, then that many garbage bytes after the object
  0      1     long length, then that many garbage bytes after the object
  1      1     undefined (refused)
```

Walk and span count the trash; it is not payload. Shrink the length and slide
neighbours to clear it over time. A hole is an object with trash and no
payload. Below a chosen minimum hole size, only trash on a neighbour is used.
