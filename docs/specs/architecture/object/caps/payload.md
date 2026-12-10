# Payload

Bits 2–3 of caps byte 1 — two fields, same rule as {doc}`type`:

```
bit 2   short    payload length in the prefix is 1 byte
bit 3   long     payload length in the prefix is 8 bytes
```

```
short  long
  0      0     no payload
  1      0     short length, then that many payload bytes at the end
  0      1     long length, then that many payload bytes at the end
  1      1     undefined (refused)
```

Exactly one of them may be set, or neither. There is no separate caps byte
for the length width anymore.
