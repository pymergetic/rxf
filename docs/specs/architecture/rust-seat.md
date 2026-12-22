# The rust seat

```{admonition} Status: round 1 (R1)
The fifth seat stands: bindgen over the C faces, thin safe wrappers,
the tour proof in `cargo test`, the suite's bridge in
`tests/test_rxf_rust.py`. The wrapper set grows door by door —
the crate docs hold the TODO list.
```

## The seat

The rust seat is Rust over the same C faces the other seats build:
the same headers ({doc}`module-layout` — one tree, many spellings),
the same floor units (`build.rs` compiles the unit set of
`bind/CMakeLists.txt`'s `rxf_floor` with the same strict flags
`-Wall -Wextra -Werror -Wconversion -Wshadow -Wpedantic`), the
same tour proof. It follows the wasmmod precedent: `Cargo.toml`
in the package root beside `pyproject.toml`, `crate-type = rlib`,
sources under `src/pymergetic/rxf/rs/`.

The crate is ONE crate this round (`pymergetic-rxf`), not a
`-sys` split: the raw bindgen face (`ffi`) and the safe wrappers
(`intrinsic`) live beside each other, so one `cargo test` proves
the bindings and the wrappers together. The house will likely
want a `pymergetic-rxf-sys` crate the day a second crate links
the same floor; until then one crate keeps the seat simple.

## The bindgen law

`wrapper.h` (the package root) includes the cluster package faces
and the leaf headers — the same set the C++ seats include. bindgen
reads it as plain C and writes the FFI; the output is COMMITTED at
`src/pymergetic/rxf/rs/ffi.rs`:

- **Hermetic builds** — `cargo test` compiles against the committed
  file and needs no libclang on the machine.
- **The sync test** — `tests/ffi_sync.rs` re-runs bindgen and diffs
  the fresh output against the committed file; a header change
  without a regenerated commit fails the suite, never a silent
  stale binding.

## The error-mapping law

The floor's doors answer the house convention: `0` on success,
`-1` on refusal — and where the API's answer carries a refusal
WORD naming the construct (lower's `refuse`, print's `refuse`),
the word rides the error. The safe face maps:

- `0` → `Ok(answer)`
- `-1` → `Err(BandError { door, word })` — `door` is the C door's
  path spelling (`pymergetic.rxf.intrinsic.band.open`), `word` the
  refusal word where the door answers one.

Wrappers wrap, they never invent: every wrapper calls exactly one
C door; no wrapper re-tells a walk the floor already owns. The
header-inline helpers (the header walk of `core/__init__.h`, the
value-word helpers of `flow/__init__.h`) compile into every C unit
that needs them and have no symbol to link — the rust seat reaches
their answers through the doors (`measure`, `word_get`, `len_get`,
`bytes_get`, `lookup`), never a re-told walk.

## The proof

`cargo test` runs the seat's tour — the same text, the same
answers as the other seats:

- the band reader laws (`tests/test_rxf_band_reader.py`'s mirror):
  open answers the world words, refuses the wrong stamp, walk
  visits every object, find resolves the doc paths, measure holds
- a band built the doc way through the safe API itself
- the flow tour (`tests/test_rxf_lower.py`'s mirror): the echo
  subset lowers, prints back, round-trips on the objects, and
  swap runs PURE-BAND through the operator doors (`run_of`, the
  alias-pair law — no stand-in anywhere)
- the live bind (`tests/rxf_c/flow_live.c`'s mirror): a composed
  caller's call names the callee Face, a later edition answers
  differently on the next call, and the stream bytes never change

`tests/test_rxf_rust.py` is the suite's bridge: it runs
`cargo test` as a subprocess and asserts exit 0, skipping
honestly when cargo is absent — the fifth seat is a seat the
SUITE holds, not a side build.

## Known limits (the owner's list)

- `flow.lower` keeps its parse/build state in static buffers this
  round (round 16's committed shape), so two lowerings must not
  race inside one process; the seat's tests serialize their
  build+lower+run sequences with a lock. The reentrancy fix is
  the floor's, not the seat's.
- `compress.deflate` keeps its hash chain and token buffer in
  static room (round K1's committed shape) — the same law: the
  wrapper holds a lock around the DEFLATE doors
  (`compress.rs`), so parallel seats stay honest; the reentrancy
  fix is the floor's. `band.save` holds its working pairs on the
  stack (no cross-call state) — the K1 multi-table save races
  nothing.
- The wrapper set closed with round H1's nachzug and grew with
  K1's compress pair: every door with a linked C unit is wrapped
  (73 — the pin in `tests/ffi_sync.rs` holds the list); the
  honest exceptions are the static-inline snippets of the package
  faces (no symbol to link) — the crate docs name them.
