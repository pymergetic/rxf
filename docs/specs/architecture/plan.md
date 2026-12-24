# Plan — the tree of the new floor

```{admonition} Status: the floor stands whole — the selfhost rides the band
The whole floor: the doors, the reader, the writer, the bootstrap,
the compiler, and the living band (edition make/move/release, run
make/park/resume/grow/release, alloc make/free/compact/of,
compress pack/unpack/deflate/inflate — the LZ4 and DEFLATE pairs
behind the seal). The compiler emits for three arches: x86_64,
aarch64 (proven by the word-for-word llvm-mc check and the qemu
execution) and wasm32 (real WASM modules — locals, while, if/else,
the comparisons, the memory section; all sixteen operator doors
emit and execute like they do on x86_64). The selfhost axis is
complete: the translator's own sources ride the band as `.rx`
texts (`selfhost` lower/print/writer), the composed translator
lays real objects with no C door in the loop, and the seed
carries the family — 4258 objects; the seed build lowers the
texts through the floor door once (the last external use), every
later band translates `.rx` text from within. The reader keeps
its caches (the halving probe on a saved table's sorted pairs,
the run context's caches, the executable page cache, the path
cache), the per-section index tables and the placeholder mint
stand, and the tier promotes a hot composed body to native
machine code (x86_64 and aarch64 — the arch fork; 2.8x on the
hot path, the fold's loop riding native control flow). The bootstrap border and the closing border bound the
weight ladder, the authorship axis (authors and teams, the
membership law) is live, and the docs chapters ride the band as
objects. Every cluster is real units, proved on all five seats:
C11, C++20, nanobind, python, rust (bindgen over the C faces —
the crate at the package root, its proof `cargo test`, held by
the suite's bridge `tests/test_rxf_rust.py`). The honest tail:
the composed print's full round trip and the lay doors' own band
wiring.
```

The old tree (arena/, object/, ids/ …) belongs to an
earlier architecture and is gone. What survives is the folder law of
{doc}`module-layout` and the leaf law of {doc}`code`
(*Filesystem and module path*): **the package is a folder, the leaf is
a file** — as in python. `__init__.c` / `__init__.h` are the texts of
a *package*, never of a function; a function is `init.c` + `init.h`
next to the `__init__` files, not a folder of its own. This page
proposes the tree the new floor grows into — module by module, file by
file — and how the small intrinsic units stay 100 % reusable in the
external C/C++/nanobind/python world.

## The law (unchanged)

| spelling | rule |
|---|---|
| python module | `pymergetic.rxf.<path with dots>` |
| C name | `pymergetic_rxf_<path with underscores>_<name>` |
| C include (package) | `pymergetic/rxf/<path>/__init__.h` |
| C include (leaf) | `pymergetic/rxf/<path>/<name>.h` |
| package files | `__init__.h` (C face) · `__init__.hpp` (C++ face) · `__init__.c` (the unit *of the package itself*) · `__bind__.cpp` (python binding) · `__init__.py` (python face) |
| leaf files | `<name>.h` (header of that function) · `<name>.c` (unit of that function) |

A leaf and a package never share a name in one folder (`init.c` and
`init/` exclude each other, like `init.py` and `init/` in python).
Source files map 1:1 onto band objects: `<name>.c` is the Source,
`<name>.h` is the Header of `pymergetic.rxf.<path>.<name>`.

## Proposed tree

```
src/pymergetic/rxf/
  __init__.py
  __bind__.cpp
  __bind__.hpp

  types/                        # the type faces (band types, no code)
    __init__.h                  # canonical C faces: u8..u64, i8..i64, bool,
                                #   bytes, string, ref, none — the ABI
                                #   of every call border
    __init__.py
    object.h                    # types.object — an object, its words
    run.h                       # types.run — the stack exception
    # (each type a leaf: __init__.h + <name>.h, never a folder)

  intrinsic/core/__init__.h    # the package's C face: the snippet primitives
                                # (byte_get/byte_set, word_read/word_write,
                                #  bit_count, align_up, ptr_add) — static
                                # helpers, header law of *Intrinsic and function*

  intrinsic/                    # the floor package (10 cluster subpackages)
    __init__.h                  # the C face of intrinsic itself
    __init__.c                  # the unit of the package: cluster registry,
                                #   slot ids, shared door glue
    __init__.py
    __bind__.cpp                # binds pymergetic.rxf.intrinsic.<leaf>

    core/                        # the object doors (10 leaves)
      __init__.h                 # shared: door signatures, cluster glue
      __init__.c                 # unit of the package: static helpers all
                                 #   doors share (header law)
      __init__.py
      init.c    init.h          # each door: one .c + one .h
      call.c    call.h          # → pymergetic.rxf.intrinsic.core.call
      measure.c measure.h
      find.c    find.h
      word_get.c word_get.h
      word_set.c word_set.h
      len_get.c len_get.h
      bytes_get.c bytes_get.h
      bytes_set.c bytes_set.h
      make.c    make.h

    index/                       # id & index machinery (7)
      __init__.h  __init__.c  __init__.py
      next.c    next.h         # mint ids (band.world.mint)
      build.c   build.h
      lookup.c  lookup.h
      drop.c    drop.h
      fill.c    fill.h          # the placeholder series (pool_fill)
      mint_pool.c mint_pool.h   # draw ids from a CPU register's pool
      take.c    take.h          # the consume path: a placeholder's id

    band/                        # band reader & writer (4)
      __init__.h  __init__.c  __init__.py
      open.c    open.h
      walk.c    walk.h
      write.c   write.h
      save.c    save.h

    alloc/                       # allocation & sections (4)
      __init__.h  __init__.c  __init__.py
      make.c    make.h
      free.c    free.h
      compact.c compact.h
      of.c      of.h           # section weight arithmetic

    edition/                     # version & editions (3)
      __init__.h  __init__.c  __init__.py
      make.c    make.h
      move.c    move.h          # current_move
      release.c release.h

    compiler/                    # the compiler (6)
      __init__.h  __init__.c  __init__.py
      compile.c compile.h
      lex.c    lex.h
      parse.c  parse.h
      emit.c   emit.h           # x86_64, aarch64, wasm32 — the cross-emit
      link.c   link.h           # write the code Impl: Source, alias table,
                                #   binary pairs (the band-side wiring)
      tier.c   tier.h           # the step stream to PIC bytes (the tier's
                                #   emit back end)

    bootstrap/                   # seat & band build (4)
      __init__.h  __init__.c  __init__.py
      seat.c   seat.h           # the loader stub
      setup.c  setup.h
      pack.c   pack.h
      unpack.c unpack.h

    compress/                    # sealed bytes (4)
      __init__.h  __init__.c  __init__.py
      pack.c    pack.h          # LZ4
      unpack.c  unpack.h        # LZ4
      deflate.c deflate.h       # raw DEFLATE (RFC 1951, fixed-Huffman)
      inflate.c inflate.h      # raw DEFLATE (RFC 1951, full decoder)

    run/                         # the async runner (5)
      __init__.h  __init__.c  __init__.py
      make.c    make.h
      grow.c    grow.h
      park.c    park.h
      resume.c  resume.h
      release.c release.h

    flow/                        # the composed-function floor (6)
      __init__.h  __init__.c  __init__.py
      compose.c compose.h       # lay a composed function: Face + Impl,
                                #   the step stream as payload
      lower.c   lower.h         # the read door: .rx text to band objects
      print.c   print.h        # the mirror: band objects back to text
      run.c     run.h          # the runner loop (the bind law, the tier
                                #   recognition, the caches)
      step.c    step.h         # the proof door: one step at a time
      value.c   value.h        # box a u64 as a value object

    op/                          # the operator doors (16 — round 15)
      __init__.h  __init__.c  __init__.py  __bind__.cpp
      # ROUND 17 LANDED THE SEED WIRING: the op cluster sits in
      # the seed tree (seed.md — pymergetic.rxf.intrinsic.op with
      # the 16 door Faces, their Impls, Sources, Headers and one
      # binary per arch); the round-15 note — the doors wired by
      # the tests only — retired. The tour bands keep their own
      # hand wiring (the tour band carries only the types and
      # templates stubs plus the op doors it runs; the SEED is
      # the shipped image, not the test band).
      word_add.c word_add.h     # each door: one .c + one .h
      word_sub.c word_sub.h     # -> pymergetic.rxf.intrinsic.op.word_add
      word_mul.c word_mul.h
      word_div.c word_div.h
      word_mod.c word_mod.h
      word_lt.c   word_lt.h
      word_gt.c   word_gt.h
      word_le.c   word_le.h
      word_ge.c   word_ge.h
      word_eq.c   word_eq.h
      word_ne.c   word_ne.h
      word_not.c  word_not.h
      word_neg.c  word_neg.h
      field_get.c field_get.h   # the place doors: (at, width) /
      field_set.c field_set.h   # (at, width, v) — the body split
      value_copy.c value_copy.h

  arch/                          # arch objects (named leaves, no code)
    __init__.h                   # declares the Faces x86_64/aarch64/wasm32
    __init__.py

  tools/                         # host tools (not on the band)
    __init__.py
    apidoc/                      # the API pages generator: headers are
      __init__.py                #   the truth, the pages are generated
    viewer/                      # the band viewer: an off-band,
      __init__.py                #   reader-only window onto a band file
```

## Reuse: small intrinsic units, 100 % reusable outside

The doors are tiny compilation units — but each `<name>.c` includes
only `<name>.h` (its own ABI) and the headers it calls. That makes
each door reusable in **every** world without touching its source:

| world | how it reuses the same `<name>.c` |
|---|---|
| **band** | `compile` reads `init.c`, writes Source/Header objects, emits PIC |
| **C program** | the build compiles `init.c` + its headers into a host binary — the compiler-as-a-program *is* this, plus the tools |
| **C++ / nanobind** | each package's `__bind__.cpp` includes the leaf headers directly (`#include "pymergetic/rxf/intrinsic/core/find.h"`), no C wrapper needed — the headers are plain C |
| **python** | `__bind__.cpp` fills `pymergetic.rxf.intrinsic.core.<leaf>`, the `__init__.py` exports the names |
| **rust** | bindgen reads the same leaf headers and generates the FFI; the thin safe wrappers (`src/pymergetic/rxf/rs/`) ride over the C faces — the crate at the package root, its proof `cargo test` ({doc}`rust-seat`) |

The door sources never know which world includes them, because:

1. **The header is the ABI** ({doc}`intrinsics` — *canonical types*): a
   door's `<name>.h` declares its signature in the canonical types and
   nothing else. No world-specific includes inside.
2. **Slot numbers, not addresses**: inside the band, a door calls its
   neighbours through slots (the alias table on its Impl). Outside the
   band, the same door is linked with the host's symbol resolution.
   The *source* is identical — only the binding differs (band alias
   table vs. host linker), exactly the two binds of {doc}`code`.
3. **`intrinsic/core/__init__.h` is world-free**: the five snippet primitives are
   arithmetic, no libc, no builtins — they compile in a freestanding
   firmware build as well as in a host shared library.
4. **One unit per leaf** keeps the compile small: the host toolchain
   compiles exactly the door it needs; the band compiler compiles
   exactly the door it packages. No leaf drags another leaf in —
   what a door calls sits in its *header includes*, and those are
   the ABI headers of its callees, not their units.

The package's `__init__.c` is the **only** unit with cluster glue
(static helpers every door shares). A door that does not need the glue
never includes it — a package whose doors are all snippet-small may
omit `__init__.c` entirely and the law still holds.

## Build order — how the floor comes together

The floor builds itself in dependency order: each stage is the
compiler of the next. Nothing below stage 3 needs a working compiler;
stages 4 and 5 use the one just built.

```
Stage 0: intrinsic/core/__init__.h + types/          the snippet primitives, the ABI faces
                                    (pure headers — nothing to compile) ✓

Stage 1: core doors                  measure, word_get/set, len_get,
                                    bytes_get/set — the object vocabulary
                                    (no band knowledge: pure byte/bit work
                                    on a buffer, testable against the docs) ✓

Stage 2: band reader                  band.open, band.walk, find
                                    (reads a band file, walks objects,
                                    resolves names — needs the core doors) ✓

Stage 3: writer                       make, call, band.write, band.save,
                                    index.build/lookup/next
                                    (writes objects, builds the index,
                                    saves a complete image; call joins
                                    here — it binds slot → Impl →
                                    binary, which needs the index) ✓

       ─── a band exists that carries its own sources ───

Stage 4: bootstrap                    init, setup, pack, unpack, seat
                                    (packs a host tool's work into an
                                    image; seat = pre-built stub; setup
                                    re-roots the image self-sufficiently;
                                    init is the hand-off the chain ends in) ✓

Stage 5: compiler                     lex, parse, emit, compile, link, tier
                                    (compiled EXTERNALLY first — cross-emit
                                    for x86_64/aarch64/wasm32 — then the
                                    same sources run from the band as
                                    intrinsics; setup compiles the floor
                                    from band objects) ✓ (round 1: the
                                    expression subset, x86_64 emit; round 2:
                                    locals, while, if/else, comparisons,
                                    byte loads/stores — the door-body
                                    shapes; round 3: the call through
                                    slots (the alias-table law, the
                                    re-point proof), && || ! / % neg;
                                    round 4: compiler.link — the
                                    band-side wiring (Source object,
                                    Impl with the alias pairs and the
                                    binary pair after the last word,
                                    Binary), the call resolves
                                    THROUGH THE BAND and the re-point
                                    moves a slot with the bytes
                                    unchanged; round 5: the wasm32
                                    cross-emit — the door bodies
                                    compile to real WASM modules
                                    (locals, while, if/else, the
                                    comparisons; PIC by construction),
                                    node executes the proof;
                                    aarch64 is proven too: the
                                    word-for-word llvm-mc check
                                    and the qemu execution
                                    (round 6)). ROUND 18 — THE
                                    SELFHOST: the translator's own
                                    read and print doors exist as
                                    .rx sources
                                    (src/pymergetic/rxf/selfhost/
                                    {lower,print}.rx — rungs 1-3);
                                    they lower onto the seed band
                                    through the floor door (the
                                    last external use), their
                                    entry defs run as step
                                    streams. ROUNDS 19-20 grew
                                    the def-body records and the
                                    COMPOSED WRITER (rungs 4-6:
                                    the staging law retired — a
                                    band that carries lower.rx +
                                    writer.rx translates .rx text
                                    into real objects with no C
                                    door in the loop). RUNG 7 —
                                    ROUND 21, THE SEED WIRING:
                                    the seed tree carries the
                                    selfhost (pymergetic.rxf.
                                    selfhost + the lower/print/
                                    writer submodules + their
                                    Sources, the builder lowers
                                    the texts through the floor
                                    door ONCE at build time, the
                                    family rides the stdlib
                                    section) — the selfhost axis's
                                    wiring is CLOSED (the honest
                                    remainder: the composed
                                    print's full round trip, the
                                    lay doors' own band wiring). ROUNDS 19-20
                                    walk the def bodies end to
                                    end and retire the staging
                                    law (the composed writer lays
                                    real objects); ROUND 21 —
                                    RUNG 7 closes the axis: the
                                    seed tree carries the
                                    selfhost as first-class
                                    objects (the module + the
                                    three submodules + their
                                    Sources, the family the
                                    build lowers once through
                                    the floor door riding the
                                    stdlib section — seed.md's
                                    round-21 paragraph), so every
                                    band the seed answers
                                    translates .rx text from
                                    within; the lay doors' band
                                    wiring and the composed
                                    print's full round trip
                                    remain the honest tail. The tier
                                    (T1) joins here: a hot composed
                                    body promotes to native machine
                                    code (compiler.tier — the step
                                    stream to PIC bytes; T3 grew the
                                    aarch64 back end), 2.8x on the
                                    hot path

Stage 6: the living band              edition, alloc (make, free, compact,
                                    of), compress, run, flow (compose,
                                    lower, print, run, step, value — the
                                    composed-function floor) — the machinery
                                    a band needs once it lives
```

**Why this order works:**

- **Stages 0–3 are the boot-strapping minimum**: with them a host writer
  builds a band from scratch — the seed tree, the
  objects, the index — and a reader walks it back.
  No compiler needed. This is where the first tests run: the docs
  describe the band, the writer produces it, the reader walks it.
- **Stage 4 packages**: with the reader/writer done, `pack` and
  `unpack` are small wrappers around them — `pack` writes
  `[seat][band]` for a target arch, `unpack` finds the magic and
  answers the band. The `seat` stub is cross-compiled with the
  external toolchain (the one chicken-and-egg exception — the pre-built
  stub shipped in the image, everything above it rebuilds itself).
- **Stage 5 compiles**: the compiler runs as a host program first
  (it compiles the door sources — its own included — into binaries
  per arch), then the same sources are band objects and `setup`
  re-runs the whole floor from the band. From this point the
  bootstrap chain works: `unpack → setup → init`.
- **Stage 6 completes**: the remaining clusters (edition, alloc's
  placement half, compress, run) are the living-band machinery —
  they need the full reader/writer/index to work and are built last.
  Two of them are what the **second compiler round** needs: a
  rebuild in a living band writes a new Impl beside the old
  (`edition.make`) and places it between objects that already stand
  (`alloc.make`) — the first round against a fresh band needs
  neither, because the seed ships every Impl once and `band.write`
  lays onto fresh space.

**The first build cycle** (from an empty tree to a self-hosting image):

```
1. write intrinsic/core/__init__.h + types/__init__.h + the core door sources
2. write the host writer (a host program: uses the doors as C functions —
   the seed build lives in tests/test_rxf_seed_band.py, the
   python seat's writer face)
3. the writer builds the seed band: module tree, Faces, Impls,
   Sources, Headers, Binaries (cross-compiled with the host toolchain)
4. write the reader (a host program: walks the band, verifies)
5. reader + writer pass against the docs (the seed is the test case)
6. compiler sources written; compiled externally; binaries injected
7. pack produces the image; seat cross-compiled; unpack opens it
8. setup compiles the floor from band objects; init continues
9. the band now builds itself — and from here every rebuild is a
   LIVING-band round: edition.make writes the new Impl beside the
   old, alloc.make places it, the index rebinds, current moves;
   the external toolchain retires
```

Each step is verifiable against the spec: the seed tree is the
expected object count (4258 after the selfhost family joins),
`band_save` produces the image, `band_open`
finds it back, and the bootstrap chain proves the whole floor.

## Rules of placement

1. **Package = folder, leaf = file.** `intrinsic/core/` is a package;
   `intrinsic/core/find.c` is a leaf. `__init__.*` belongs to the
   package, `<name>.*` to the leaf. A leaf never gets its own folder.
2. **Door files map 1:1 onto band objects.** `find.c` is the Source,
   `find.h` the Header of `pymergetic.rxf.intrinsic.core.find`.
3. **`types/` has no code.** A type leaf is a header (`object.h`,
   `run.h`) that declares the layout face — no `.c`, no binary, ever.
4. **`intrinsic/core/__init__.h` is the package C face.** No band object, no
   binding; included by every unit that touches bytes.
5. **The old tree dies.** `arena/`, `object/`, `ids/`, `bootstrap/`
   and `schema/` are gone; the built `core.*.so` beside the sources
   is the nanobind extension of the new tree, not old code.
6. **`tools/` is off-band.** Python-only host utilities; they read and
   write images from outside and are not part of the band's world.
7. **`arch/` has no code.** The arch objects are named leaves of the
   band; the package declares their Faces, nothing more.
