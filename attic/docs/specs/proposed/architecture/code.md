# Code in the band

```{admonition} Status: draft
A proposal, written on 2026-11-23 from what the band has today. Nothing on this page is built except what the
tables below list as existing, and nothing is agreed. Every rule marked *proposal* is the owner's to accept or change.
```

## Problem

The band holds objects, and it holds 21 objects of the type `intrinsic` whose payload is machine code (see "Native
code" in {doc}`arena-bytes`). That is all there is of code. Four things are not said anywhere:

- how a function is **found**, by a name a person writes or by an id the band stores, and how long that stays true;
- what an **intrinsic** has to satisfy so that the same bytes run at any address and on many carriers at once;
- what a **call** is, and whether an intrinsic may call another;
- which **primitives of the machine** the code may use, and where each is used today.

This page decides only these. It does **not** decide the source language, the compiler, an interpreter, or what the
body of a function that is not an intrinsic is. Whatever language comes will be mapped onto this page; the page does
not bend to a language.

## What exists

| Fact | Where it is held |
|---|---|
| An intrinsic is an instance of the type `intrinsic` of a machine; its payload is flat code (no relocation, no data section, no call into a library) | `object/__impl__.c`, `tests/test_rxf_snippets.py` |
| The code stands in the module of its machine: `pymergetic.rxf.native.x86_64.layout` | `native/__init__.py`, `tests/test_rxf_native.py` |
| Today only a python shim runs them: it copies the bytes into an executable page and calls them as C functions, on x86_64 Linux only. That is the limit of the shim, not of the band: nothing in the band says the code could not run where it lies, or on another machine | `native.load`, `native.can_run` |
| A name has no dot, so a dotted path is unambiguous; `find` gives the child of a holder by its name | `make`, the law `names`, `pymergetic_rxf_arena_find` |
| Ids are stable until the object is released and are then given again, lowest first; positions are void after every door that writes | `arena-bytes.md`, "Free ids", "A section grows" |
| Today a door that writes takes one lock (the lock of the root) and moves one epoch; a door that reads takes no lock, reads the epoch before and after, and answers `busy` when it moved. That is how the band is made today, not a rule this page relies on: the writers run one at a time, and every write makes every read retry | `stable`, `pymergetic_rxf_object_status_busy`, "The structure under many hands" |
| The statuses of a door | `object/status.h` |

## Decision

### Names (proposal)

1. A path is the names from the root, joined with dots, written as a python module is: `pymergetic.rxf.types.uint.u8`.
   The empty path is the root.
2. **Resolving** a path takes its names one by one: the first is a child of the root, each next one a child of the
   one before (`find`). The answer is an id, or `missing` at the first name that is not there. Resolving writes
   nothing and takes no lock; it is a read and follows the rules of a read.
3. The path is what a person or a source writes. The id is what the band stores. A path is never stored in a way
   that stops a move.

### Keeping an id (proposal)

4. A caller may keep the id it resolved while no object of the tree was **released or moved**. Making an object
   changes no existing resolution: a new child stands last in its ring.
5. The band says so with one world word, `tree`: it counts the releases and the moves, nothing else. A caller keeps
   the value it saw with the id, and the id is good while the word is the same. This is the one change of the
   format that this page asks for (the root gets another world word).
6. The positions of objects are never kept; they are found again with the id (`locate`).

### The contract of an intrinsic (proposal; the first four are what the owner asked for)

7. **Position independent.** The bytes run at any address. Held today by the flat check of the blobs (no relocation).
8. **No state of its own.** No global, no static local, no thread local, no writable data, no code that changes
   itself. Held today by the same check: it refuses a blob that has any section but its own code, so no data and no
   helper is left behind.
9. **Parallel.** The same bytes may run on any number of carriers at once. This follows from 8 and from two rules:
   it writes only through the pointers it was given, and a write into the band is made only by the doors, which
   synchronize themselves. How they do it (today one lock of the root; finer locks are open, see below) is not part
   of this contract, and an intrinsic may not depend on it.
10. **Its data comes from outside.** What it works on arrives as arguments: addresses, or ids that it resolves. It
    does not know where the band is except by an argument.
11. **A read is valid only if what it read did not change meanwhile.** An intrinsic that reads the band checks
    that, as every door that reads does (today by the epoch before and after; a finer word may say it later), and
    answers `busy` when it did. The caller reads again. No new status is needed.
12. **The stack.** An intrinsic never calls itself, and the native stack it needs is a bound that the build can
    measure. Whether it needs no stack at all, because a region is handed to it for its locals, is open (see below).

### Calls (proposal)

13. A call from **outside the band** (a host program, a driver) is: resolve the path to an id, enter it (rules 16
    to 21), call the code at the position that enter returned, with the arguments, read the status, and leave. Today
    `native` does it with a copy outside the band for each name.
14. For now an intrinsic is a **leaf**: it calls no other intrinsic. A helper that two intrinsics share is built into
    each of them when the blob is made, as it is today. A way for one intrinsic to call another is added only when a
    use needs it, and it is then one gate that takes an id and arguments, checks the id as in rule 5, and has a depth
    that is counted. Nothing in 7 to 12 changes when it is added.

### The primitives of the machine (proposal)

15. The code uses only the primitives of this table. A primitive is added when a piece of code needs it, with the test
    that shows it, and not before. The table is what the core uses today.

| Primitive | Meaning | Used for, today |
|---|---|---|
| `__atomic_load_n` (relaxed, acquire) | read a word that others may write | the gate of an object (`object/__init__.h`), the epoch (`arena/__impl__.c`) |
| `__atomic_store_n` (release) | write such a word | the epoch |
| `__atomic_fetch_add` (acquire-release) | add and read the old value | the epoch (`epoch_touch`), the version word of a ring (`version_move`) |
| `__atomic_fetch_or`, `__atomic_fetch_and` | set and clear bits, read the old value | the lock bit of the gate (`try_lock`, `unlock`) |
| `__atomic_thread_fence` (acquire) | order what other carriers wrote | a reader of the structure that checks the epoch |
| `__builtin_ia32_pause` | a spin hint | the wait of a writer that finds the structure busy; x86 only |

Not in the table, and not needed by anything today: copy, fill and compare (the arena moves bytes with its own
loops), compare-and-swap, a clock, a cache flush for code that was just written, device access, interrupts, a
context switch, and a way to tell which machine is running. Each of them comes with its first user.

### Running code (proposal; the owner's design of 2026-11-23)

16. **The original does not run.** An intrinsic object, the *original* `O`, is never executed. It is a holder, and its
    children are its *instances*: copies of its code made to run. So `O` can always be moved or have its code
    replaced like any object, and it is released only when no instance of it is in use.
17. **An instance** is a child of `O`: a copy of its code in the section `temp`, under a new id. Its path is the path of
    `O` and a name without a dot (a running number): `pymergetic.rxf.native.x86_64.layout.7`. It has two words:
    `use_count`, how many runs are inside (atomic), and `successor`, the id of a newer instance (0 while there is
    none). Its link back to `O` is its parent. A word is one bit of the caps; free bits exist for both.
18. **A used instance stands still.** While `use_count` is above 0, no door moves it (the growth of a section,
    `compact`) and none releases it or moves it in the tree. A mover treats it as a wall: it takes another hole to grow
    into, or answers `busy` when there is none. So the code runs where it stands, and nothing has to be copied out of
    the band: on a host the pages of the band must be executable, on the bare machine there is nothing to map. An
    instance with `use_count` 0 is a cache: it may be moved, and released when memory is short.
19. **Versions.** When the code of `O` is replaced, the next enter makes a new instance, and the older one gets
    `successor` set to it and goes on with the runs it has. A carrier that keeps an instance looks at `successor`
    when it leaves a call, and enters the successor when it is set. The old instance is released when its
    `use_count` is 0. The children of `O` are its open versions; there is no other map of them.
20. **The newest.** `O` has a word `current`: the id of its newest complete instance (0 while there is none), so that
    a new run does not walk the ring. An instance is complete when it is visible, because it is made by one `make`
    with its payload. Besides `current`, `O` carries the words of a holder (`hold_head`, `hold_count`,
    `version_current`).
21. **Enter and leave.** *Enter* is a door: it resolves `O`, takes `current` (or makes an instance when there is
    none), raises `use_count` and gives back the position. *Leave* lowers `use_count`; it needs no lock, because the
    instance cannot move while the count is above 0. Enter takes the lock of the structure for its short time
    (today the lock of the root), because it raises the count at a position that is good only while nothing moves.
    A carrier that keeps its instance over many calls pays it once, not at every call.
22. **A dead run.** A run that dies inside leaves `use_count` above 0 and the instance fixed. The analyst names an
    instance that has a count in a band nobody works on (as it does a lock, the law `locks`), and `recover` sets
    such counts to 0.

## Reason

The band already has the parts: names, ids, a lock, an epoch, and objects that hold code. What is missing are the
rules that connect them, and each rule above is the smallest one that the four requests need. Keeping the language
and the compiler out keeps this page true whichever way they go. Calling a leaf first, and adding the gate later,
costs nothing now and removes nothing later; deciding the gate now would decide a context, a table and a depth
budget for a use that does not exist yet.

Running a copy under a counter, and never the original, keeps the original free to move and to be replaced, makes the
open versions the children of the original, and lets a used instance be the only thing that stands still. The cost is
one copy per version in use, a few hundred bytes for the intrinsics of today.

The `tree` word is chosen over the two alternatives because a check at every use is slower and a change of the epoch
is too coarse: the epoch moves at every write, so a cache that follows it would never hold. The word changes at the
two events that can change what a path means.

## Proof

Nothing below exists yet unless it is said so.

- **Names:** a table of paths against the band (`pymergetic.rxf.types.uint.u8`, the root, a missing name in the
  middle, a path that ends on a leaf), and a random band in which every object is found by the path it has
  (`tests/test_rxf_resolve.py`).
- **Keeping an id:** the word `tree` changes at a release and at a move and at nothing else, in a random band with
  random makes, releases and moves (`tests/test_rxf_resolve.py`); the fuzzer holds it too.
- **The contract:** rules 7 and 8 are held by `tests/test_rxf_snippets.py` today (`test_every_snippet_is_flat`: no
  relocation, nothing but the code of each function). That the same bytes give the same answers at two addresses is
  not tested yet and would be added there. Rule 9 needs a test that runs one blob on several threads against one shared band under the
  thread sanitizer (`tests/test_rxf_native_parallel.py`, new). Rule 11 needs a test that changes what a running
  intrinsic reads (today: moves the epoch) and sees `busy`. Rules 16 to 22 need: an instance with a count that
  growth and `compact` leave where it is, in a random band with random makes, releases and runs; a release of an
  instance that is in use is refused; enter and leave on many threads against one band (the thread sanitizer); a
  replaced intrinsic that gets a successor while old runs go on; and the analyst and `recover` on a dead run.
- **The primitives:** a primitive that compiles to a call into a library needs a relocation, and the flat check
  refuses it today (`tests/test_rxf_snippets.py`). A builtin that compiles to an inline instruction is not stopped
  by that check; the table is kept by review until a test lists the instructions of the blobs.

## Open

These are not decided, and nothing above depends on them.

- **The source language and its compiler.** What it looks like, what file it lives in, and whether a reference
  compiler in another language may stand beside the one in the band (the rule `one-defining-lang` says one muscle
  language).
- **What the body of a function that is not an intrinsic is,** and how a call of it is stored: an instance per call,
  allocated by the caller, or something else. The owner has said, in the talk of 2026-11-02, that there is no
  function stack and that a call is an instance; that is an input to this question and not an answer.
- **How lifetime is kept** for such instances: a count, a weak reference, or the ring and `release` as today. The band
  has no count word and no marker bits for it; free bits exist (byte 2: 6 and 7, byte 3: 6, byte 4: 6 and 7,
  byte 5: 4 to 7).
- **The entry of an intrinsic:** one form for all (status, and the result through a pointer), or the signature the C
  function has. Today the signature is the C one and a table (`native.ABI`) says it.
- **The stack:** a bound, as rule 12 says, or a region handed in so that no run owns a stack.
- **Calls between intrinsics,** as rule 14 leaves them.
- **Choosing the code of the machine that runs:** by naming the machine in the path, as today, or by a segment that
  stands for the running machine.
- **What an intrinsic was made from.** The band holds bytes and no source. Source objects, a build object and a
  digest on the intrinsic would let the band say it; whether and how is not decided.
- **Whether ids are counted only.** {doc}`locks` proposes that giving an id is counting `next` forward, with no
  register of free ids. Within the life of a band a kept id then needs no counter (a dead id is `missing`); after
  the counter has turned round that quiet stretch ends, and that is inevitable, not a promise. Then `tree` (rule 5)
  is needed only for a kept *path*, and counts only the moves in the tree.
- **How fine the locks are.** Today one lock of the root and one epoch serialize the writers and make every read
  retry at every write ("The structure under many hands" names this cost). Whether the lock is split by what is
  shared (the allocation step, the ring of a holder, one object) and a read checks only what it read, is open. The
  rules above do not depend on it. A proposal for it is {doc}`locks`.
- **How enter is protected without the lock of the structure.** The lock of the parent does not protect a move: the
  rings hold ids, never positions, so a move does not touch the ring of the parent. What has to be kept out is the
  mover. Ways: the short lock of the structure (rule 21); or the current instance held in place by being current,
  with a grace period before a replaced one may move (no lock, but subtle).
- **Whether a bit `ready` is needed** besides `current`, for an instance that is made in more than one step.
- **The names of the instances** (a running number is assumed in rule 17).
- **The names of the base types** (`u8` or `uint8_t`).
