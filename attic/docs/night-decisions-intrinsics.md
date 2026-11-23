# Entries of the night log about the intrinsics and the compiler (set aside)

These two entries were written in a talk on 2026-11-23 and set aside the same day: they mixed the plan with
earlier drafts (`docs/37`, `docs/38` and `l0/` on the branches `w7-followups` and `l0-headers`). The page they
refer to, `intrinsics.md`, lies next to them in `attic/docs/specs/architecture/`.

### Chosen in the talk: the intrinsics in three levels, source as objects, C as the language (not final)

The user saw three intrinsics in the viewer: that was the demo band (`caps_at`, `layout`, `form_make`). A real
`native.fill` makes 21, and all 21 are doors of the object format, not primitives of the machine. Written down in
`docs/specs/architecture/intrinsics.md` (nothing built):

- **Three levels:** the operations of the language (the contract of the compiler), the primitives of memory and
  processor (atomics, copy and fill, `host()`, the counter, the cache sync, MMIO; for bare metal halt, interrupts,
  the vector and the context switch), and one capability call as the only line to the outside.
- **Source as objects, complete:** every file of the include closure (the headers too) is a `source` object, a
  `build` object names the compiler, the flags, the sources and the machine, and the intrinsic points back with
  `[source, build, digest]`. The user's question was whether the headers must be objects: yes, or a rebuild is a guess.
- **C stays the language, and the compiler of the image is a C-subset compiler:** the user's direction (any other
  language would be a second implementation of the library, and a C compiler is the simplest thing that makes bytes
  from text). Not final until the size of the subset compiler is known (preprocessor, bit-fields). The proof is the
  differential oracle that exists plus stage 1 equal to stage 2; bytes equal to clang's are not expected.

### Changed in the talk: a language of our own instead of a C compiler in the image (a direction, not final)

The entry above made a C-subset compiler the direction. The user dropped it: not `.rxfs` again, not C, but **a language
of our own** (Python syntax, C++-strict static types), with a **reference compiler in Python** on the Python face of the
band (the `ast` module reads the source; the types come from the type objects of the band) and, later, a second compiler
written in the language that writes the same bytes. `@intrinsic` marks flat machine code; everything else becomes
function objects and variables in the world, by name. Open: the language, the extension, the body of a function object
(program, glue or code), calls between intrinsics, and whether the Python compiler beside the one in the image is an
exception to `one-defining-lang` (the user's to decide). First the format of the band has to be certain.
