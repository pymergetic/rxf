# The intrinsics

```{admonition} Status: draft
Written, not built. What exists is the library as snippets (21 functions of `object/__impl__.c`, see
{doc}`arena-bytes`, "Native code"). The levels, the source objects and the compiler below are the plan that follows from the
discussion with the user; what is not confirmed is marked.
```

## Problem

The image has to control two things, the memory and the processor, and a standard library has to stand on them
that is simple for a programmer. Everything above the machine is composed of functions; the machine itself is
reached by very few primitives. Today the band holds 21 intrinsic objects, and all of them are doors of the object
format (layout, words, form, make). None of them is a primitive of the machine, and the doors of the arena
(`make`, `move`, `release`, the growth of a section, the lock) are host C that the image cannot rebuild.

Two more things are missing. The bytes of an intrinsic lie in the band without their source, so the image cannot
say what they were made from. And nothing in the image can turn source into bytes, so it cannot change its own
muscle.

## Decision

### Three levels

| Level | What | In the band as | Count |
|---|---|---|---|
| 0, language | the operations the compiler lowers to instructions | nothing: the contract of the compiler | the operators of C |
| 1, machine | memory and processor, what C cannot say | the builtins and functions the compiler lowers, and an intrinsic object each where a caller needs an address | about 15, and 6 more for bare metal |
| 2, capability | the only line to the outside (files, sockets, UART, timer) | one primitive, `call_capability`, and a table of capabilities | 1 |
| library | the object format and the arena, written in the language of level 0 and 1 | one intrinsic object per function, with its source | 21 now |

A level 1 primitive is something the language cannot express or must not express as a library call (a snippet has
no library to call). Everything else is library: it is compiled from source and is no primitive, however low it
stands. The 21 snippets are library. Once the image compiles itself they are source objects like any other, and
`__impl__.c` is the bootstrap of a host build.

### Level 0: the language

The language is the C subset of the snippets (`object/__impl__.c`, first comment): fixed-width integers, structs
and bit-fields, enums, pointers, `if`, loops, `switch` with few cases, calls to snippet helpers. No library, no
globals, no string literals, no function pointers, no floating point, no varargs. The contract is the exact
meaning of the operations, not a map to mnemonics:

| Operation | Exact meaning |
|---|---|
| `+ - * ~ - (unary)` on unsigned types | wrapping, modulo 2^width |
| `& \| ^ !` | bit and, or, xor, logical not (0 or 1) |
| `<< >>` | the count is below the width: the subset refuses a count that is not (the library tests it first) |
| `== != < <= > >=` | the type decides signed or unsigned; the library compares unsigned |
| load, store of 8, 16, 32, 64 bits | through a pointer, zero extending, little endian on every host |
| `if`, `while`, `for`, `switch`, `return` | as C |
| calls | only to helpers that are built into the caller |

A signed overflow, a shift that is as wide as the type and a read through a pointer of another type are not part
of the subset. A test that holds the compiler to this table runs every operation against a Python model with edge
values (0, 1, max, max minus 1, the sign bit).

### Level 1: memory and processor

The C builtins that the subset already needs are the names; a primitive that C has no builtin for is a function of
the module `machine` (`pymergetic_rxf_machine_*`, the path is the name).

| Primitive | Meaning | Needed for |
|---|---|---|
| `copy(dst, src, n)` | memmove: the ranges may overlap | `move`, `compact`, growth of a section (a snippet may not call `memmove`) |
| `fill(dst, byte, n)` | memset | forms, clearing of holes and padding |
| `compare(a, b, n)` | unsigned bytewise, sign of the first difference | finding by name |
| `__atomic_load_n`, `__atomic_store_n` (relaxed, acquire, release) | atomic access of 8 and 64 bits | gate, epoch |
| `__atomic_fetch_add`, `_or`, `_and`, `__atomic_exchange_n` | read-modify-write, returns the old value | lock bit 6 of the gate, free-range counters |
| `__atomic_compare_exchange_n` | compare and swap, 64 bits | whatever a lock-free structure of the library needs |
| `__atomic_thread_fence` | the order | readers of the epoch |
| `machine_pause()` | spin hint | the wait of a writer (`busy`) |
| `machine_host()` | 0 `x86_64`, 1 `aarch64`, 2 `wasm32`: the machine that is running | choosing the code of the right machine from the tree |
| `machine_features()` | a bit set of what the processor can (only the bits the library asks for) | choosing between two codes of one machine |
| `machine_counter()`, `machine_counter_hz()` | a monotonic counter and its frequency | timeouts, the timer of a scheduler |
| `machine_icache_sync(p, n)` | make code that was just written visible to the fetch (a no-op on x86_64) | every compile in the image |
| `machine_mmio_load8..64`, `machine_mmio_store8..64` | an access that is neither merged nor reordered nor dropped | devices on bare metal |

For bare metal, and later: `machine_halt()`, `machine_irq_save()` and `machine_irq_restore(state)`,
`machine_vector_set(table)`, `machine_switch(from, to)` (save the registers and the stack pointer into `from`, load
them from `to`: the one primitive that processes and function stacks stand on), and the port access of x86_64.

Making a region executable is no primitive: on a host it is the capability of the host (`mmap`, `mprotect`), on
bare metal it is a table of the memory manager that is library. The first is level 2.

### Level 2: the capability line

One primitive, `machine_call(slot, a, b, c, d)` returning a 64-bit value, calls entry `slot` of the table of
capabilities. What a slot does is the business of the host: the unix program maps it to POSIX, the wasm module to a
JS import, bare metal to a driver that is library plus level 1. The table is part of the image, so what an image can
do to the outside is listed in it and nowhere else.

### Source in the world

Source stays text, in the language it is written in. For every intrinsic the world holds what it was made from,
and it holds all of it, or a rebuild from the objects is a guess:

```
rxf
`- native
   |- source             module: the text
   |  |- object/layout.h      source: lang c, the text is the payload, context lists the sources it includes
   |  |- object/form.h        ...
   |  `- object/__impl__.c    ...
   |- build              module: how bytes are made
   |  `- x86_64/object        build: the compiler, the flags, the sources in order, the machine
   `- x86_64             module: the machine code, as now
      `- layout                intrinsic: the code is the payload, context = [source id, build id, digest]
```

- **Every file of the closure is an object.** The headers are sources like the `.c`, and the include edges are ids in
  the context of the includer, so the closure can be walked from the objects alone. The headers of the freestanding
  compiler (`stdint.h`, `stddef.h`) are either objects too or replaced by one own header of fixed-width types in the
  tree; the build may not reach outside the band for them.
- **The build is an object.** It names the compiler (an object, see below), the flags as text, the machine, the
  sources in the order they are given, and the intrinsics it makes with the digest of each. Another machine adds
  another build that names the same sources.
- **The intrinsic points back.** Its context holds the source it was made from, the build, and the digest of its own
  bytes, so a reader can ask whether the code is what the source compiles to, and the viewer shows all three as
  links.
- **The compiler is an object.** On a host build it is a named, versioned foreign thing (`clang 18.1.3`, a digest of
  its binary where there is one); once the image has its own, it is an intrinsic like any other, built by a build.
  The provenance never says less than the truth.

### The compiler (the user's direction, not confirmed)

C stays the language of the library, so the compiler of the image is a small compiler for the C subset above. The
alternative, the older `.rxfs` dialect with its seed, would make every function a second time in another language;
a new muscle language replacing C is possible later and is a second step, not the first.

```
stage 0   host clang   compiles   cc (the subset compiler, written in the subset)      -> the trust base
stage 1   cc           compiles   the library, and cc itself                            -> in the image
stage 2   cc (stage 1) compiles   cc itself                                              -> must equal stage 1, byte for byte
```

- **What it needs:** a preprocessor for `#include`, `#define`, `#if` and include guards (the headers of the object
  library have a handful of them), declarations (`typedef`, `struct`, `enum`, bit-fields), the statements of the
  table, the builtins of level 1, and the freestanding build the snippets already need (no jump tables, no vector
  registers, flat bytes). It is written in the subset itself and allocates from a region the caller gives it.
- **What is proven:** bytes of `cc` are not the bytes of clang and need not be. The proof is the oracle the
  snippets have already: the compiled library gives the answers of the host build for every object of a band
  (`tests/test_rxf_native.py`), plus the self-reproduction of stage 1 and stage 2.
- **Not known:** how large the subset compiler is, and how bit-fields are laid out so that they match the host
  compilers. If bit-fields cost too much, the library may stop using them where the snippets use them.

### Machines

Only `x86_64` can run the code today (`native.can_run`); the others can carry it. A build is per machine, a source is
one for all: the three machines are three builds of the same sources.

## Reason

The line between primitive and library keeps level 1 short. Whatever the language can say is compiled from source
and can be read, proven and replaced; the few primitives are where trust has to sit, so they are listed with their
exact meaning and tested against a model. A complete closure (headers, flags, compiler) is what lets the image
rebuild its muscle from inside; one missing header is the whole difference between a rebuild and a guess.

## Proof

Planned, in this order:

- `tests/test_rxf_intrinsics_language.py`: every operation of level 0 on edge values against a Python model.
- `tests/test_rxf_intrinsics_machine.py`: every primitive of level 1 on the machines that can run, against a model
  (atomics also under two threads and under the thread sanitizer).
- `tests/test_rxf_source.py`: every intrinsic has a source and a build whose closure is complete, and its digest is
  the digest of its bytes.
- `tests/test_rxf_cc.py`: stage 1 and stage 2 are equal, and the library compiled by `cc` answers like the host
  build.

## Open

- The names of the `machine` module are a proposal.
- Whether `machine_features` and `machine_counter_hz` are needed before the first scheduler exists.
- The compiler: the subset, the size, bit-fields. The decision to write it is the user's direction; it is final when
  the size is known.
