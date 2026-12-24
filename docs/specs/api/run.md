# The `run` cluster

pymergetic.rxf.intrinsic.run — the C face of the async runner. The cluster
(docs/specs/architecture/intrinsics.md — The async runner;
docs/specs/architecture/code.md — One run per CPU): rxf is stackless; the run object is
the exception the floor needs — one persistent run per CPU, created in the temp section
(the lightest weight), its payload the machine stack of the call it carries. The
parking law (code.md — Parking): a long-lived run parks at every async wait — it writes
the continuation word (a payload offset, never an absolute address), drops the pin
(use.count -1) and returns to the event source; unpinned, compact may move it. The
resume is an ordinary call: bind, pin, enter at the continuation. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

## `pymergetic_rxf_intrinsic_run_made_t`

the run answers: where the run landed, its id, the payload place (the machine stack)
and the continuation word's place

| member | says |
|---|---|
| `run_off` | where band.write laid the run |
| `run_id` | the id minted for it |
| `stack_off` | the payload offset: the machine stack |
| `continuation_off` | the continuation word's place in the payload |

## `pymergetic.rxf.intrinsic.run.grow`

pymergetic.rxf.intrinsic.run.grow — a run that overflows is made anew: copy the live
frames, rebind. The job (docs/specs/architecture/intrinsics.md — The async runner;
code.md — Growth is an alloc): no slack word, no special growth rule — a bigger run is
made, the bytes copy, the run ring rebinds. This is the same law as every growth: what
does not fit where it stands is made anew. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_run_grow`

```c
int pymergetic_rxf_intrinsic_run_grow(uint8_t *band, size_t band_len, size_t *io_frontier, uint64_t run_id, size_t stack_bytes, pymergetic_rxf_intrinsic_run_made_t *out)
```

Grow the run (by id): make a new run with stack_bytes room (a size >= the old), copy
the old payload (the live frames) into the new, keep the id (the index stays — only the
place moves; the old bytes are the allocation's business). The new run lands on fresh
space. Returns 0 on success; -1 when the run does not resolve or the band lacks room.
out answers where the grown run landed.

**Refusals.** Returns 0 on success; -1 when the run does not resolve or the band lacks
room. out answers where the grown run landed.

**C++** — `pymergetic::rxf::intrinsic::run::grow`:

```cpp
static inline int grow(uint8_t *band, size_t band_len, size_t &frontier, uint64_t run_id, size_t stack_bytes, made_t &out)
```

**Python** — no binding this round: the cluster's doors work through the C, C++ and
firmware seats (a missing fill is a stub the prove names, not a dark port).

## `pymergetic.rxf.intrinsic.run.make`

pymergetic.rxf.intrinsic.run.make — create a run: the temp object with the machine
stack as payload. The job (docs/specs/architecture/intrinsics.md — The async runner):
one run per call — the exception of the stackless band. The run is an instance like any
other: identity.me, type.impl pinned at create (types/run), ring.inst.prev/next close
it into the Impl's run ring; the payload is the machine stack of this call, the
continuation word at its start (types/run.h: continuation at payload offset 0, empty
means a fresh call). Naming (docs/specs/architecture/module-layout.md): the file is the
path — every name below carries the prefix of this folder.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_run_make`

```c
int pymergetic_rxf_intrinsic_run_make(uint8_t *band, size_t band_len, size_t *io_frontier, uint64_t impl_id, size_t stack_bytes, pymergetic_rxf_intrinsic_run_made_t *out)
```

Create a run of the Impl (its binary runs on this stack): mint the id, write the object
(identity.me, ring.inst.prev/next self-closed for round 1 — the Impl's run ring is a
later round's insert), zero the continuation word at the payload start, lay it on fresh
space. stack_bytes names the stack room (the payload size). Returns 0 on success; -1
when the Impl does not resolve or the band lacks room.

**Refusals.** Returns 0 on success; -1 when the Impl does not resolve or the band lacks
room.

**C++** — `pymergetic::rxf::intrinsic::run::make`:

```cpp
static inline int make(uint8_t *band, size_t band_len, size_t &frontier, uint64_t impl_id, size_t stack_bytes, made_t &out)
```

**Python** — no binding this round: the cluster's doors work through the C, C++ and
firmware seats (a missing fill is a stub the prove names, not a dark port).

## `pymergetic.rxf.intrinsic.run.park`

pymergetic.rxf.intrinsic.run.park — write the continuation word, drop the pin, return
to the event source. The job (docs/specs/architecture/intrinsics.md — The async runner;
code.md — Parking): a long-lived run parks at every async wait. park writes the
continuation (a payload OFFSET, never an absolute address — the law) and drops the use
pin (the companion resume re-pins). Unpinned, compact may move the run; the bytes
travel with the object. Naming (docs/specs/architecture/module-layout.md): the file is
the path — every name below carries the prefix of this folder.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_run_park`

```c
int pymergetic_rxf_intrinsic_run_park(uint8_t *band, size_t band_len, uint64_t run_id, uint64_t binary_id, size_t continuation_off, uint64_t *out_count)
```

Park the run (by id): write the continuation offset into the continuation word (payload
offset 0, types/run.h) and drop the pin on the Binary (use.count -1; the companion of
call_pin). The caller holds the run's lock. Returns 0 on success; -1 when the run does
not resolve, the continuation sits outside the payload, or the Binary carries no pin.
out_count answers the Binary's use count after the drop.

**Refusals.** Returns 0 on success; -1 when the run does not resolve, the continuation
sits outside the payload, or the Binary carries no pin. out_count answers the Binary's
use count after the drop.

**C++** — `pymergetic::rxf::intrinsic::run::park`:

```cpp
static inline int park(uint8_t *band, size_t band_len, uint64_t run_id, uint64_t binary_id, size_t continuation_off, uint64_t &out_count)
```

**Python** — no binding this round: the cluster's doors work through the C, C++ and
firmware seats (a missing fill is a stub the prove names, not a dark port).

## `pymergetic.rxf.intrinsic.run.release`

pymergetic.rxf.intrinsic.run.release — free a volatile run (foreign calls); a runner's
run dies with the CPU. The job (docs/specs/architecture/intrinsics.md — The async
runner): the end of a run's life. The run is temp in both senses: the lightest section
and the shortest life. release unlinks it from the Impl's run ring; the bytes are the
allocation's business (alloc.free, the same law). Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_run_release`

```c
int pymergetic_rxf_intrinsic_run_release(uint8_t *band, size_t band_len, uint64_t run_id, size_t *out_off)
```

Release the run (by id): answer its offset (the caller frees the bytes through the
allocation's law). Round 1 does not unlink a ring (the runs of round 1 are
self-closed); the answer is the place. Returns 0 on success; -1 when the run does not
resolve. out_off answers where the run sits.

**Refusals.** Returns 0 on success; -1 when the run does not resolve. out_off answers
where the run sits.

**C++** — `pymergetic::rxf::intrinsic::run::release`:

```cpp
static inline int release(uint8_t *band, size_t band_len, uint64_t run_id, size_t &out_off)
```

**Python** — no binding this round: the cluster's doors work through the C, C++ and
firmware seats (a missing fill is a stub the prove names, not a dark port).

## `pymergetic.rxf.intrinsic.run.resume`

pymergetic.rxf.intrinsic.run.resume — the ordinary call: bind, pin, enter at the
continuation. The job (docs/specs/architecture/intrinsics.md — The async runner;
code.md — Parking): the next caller resolves the Impl through the slot as with any
call, +1s the run, enters at the entry with a fresh sp read from the run object. The
entry checks the continuation word: empty means a fresh call, an offset means jump to
the resume point — at whatever place the run sits now. The host seat answers the bind:
the continuation word and the pin; the machine jump is the firmware seat's. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_run_resume`

```c
int pymergetic_rxf_intrinsic_run_resume(uint8_t *band, size_t band_len, uint64_t run_id, uint64_t binary_id, size_t *out_continuation, uint64_t *out_count)
```

Resume the run (by id): read the continuation word (0: a fresh call), pin the Binary
(use.count +1, the companion of park's drop). out_continuation answers where the entry
jumps to (payload offset), out_count the Binary's use count after the pin. Returns 0 on
success; -1 when the run or the Binary does not resolve.

**Refusals.** Returns 0 on success; -1 when the run or the Binary does not resolve.

**C++** — `pymergetic::rxf::intrinsic::run::resume`:

```cpp
static inline int resume(uint8_t *band, size_t band_len, uint64_t run_id, uint64_t binary_id, size_t &out_continuation, uint64_t &out_count)
```

**Python** — no binding this round: the cluster's doors work through the C, C++ and
firmware seats (a missing fill is a stub the prove names, not a dark port).

