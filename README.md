# RXF — Reversible eXecutable Format

Self-describing objects in one byte band. The tree follows the live
architecture docs: the seed tree, the code story, the intrinsics list
and the build plan live under
[`docs/specs/architecture/`](docs/specs/architecture/index.md).

**Stage 5 is implemented** (round 1): the doors, the reader, the
writer, the bootstrap and the compiler — `lex` (text to tokens),
`parse` (tokens to the tree), `emit` (the tree to **real x86_64
machine code**, PIC bytes the tests execute), `compile` (the
one-shot: the Binary lands on the band, minted and walked back).
Round 2 grew the subset to what a real door body needs: local
variables, while, if/else, comparisons, byte loads/stores — the
copy loop of `band.write` and the scan shape of `find` compile
and run as proof. Round 3 adds **the call** (code.md — the alias
table: the unit calls SLOTS, the binary holds only slot
numbers, the bridge resolves them — and the re-point proof moves
a slot to another target and the SAME BYTES answer differently),
plus && || ! / % and the unary minus. The prologue spills the
SysV argument registers into frame slots. aarch64 and wasm32 are
the cross-emit rounds to come. Proved on four seats: C11, C++20,
nanobind and python.

## Layout

| Path | What |
|---|---|
| `docs/specs/architecture/` | Live Sphinx specs (object, caps, seed, code, intrinsics, plan) |
| `src/pymergetic/rxf/` | The new floor: `types`, `intrinsic` (9 clusters), `arch`, `tools` |
| `bind/` + `tools/build_ext.py` | Nanobind extension `pymergetic.rxf.core` |
| `tests/` | The scheme law, the python seat, the C seats |

## Docs

```sh
.venv/bin/pip install -e '.[docs]'
make -C docs/specs html
make -C docs/specs serve
```

## Build and test

```sh
.venv/bin/python tools/build_ext.py
.venv/bin/python -m pytest tests
```

The C seats build on the fly from the same doc samples
(`tests/rxf_c/core_doors.{c,cpp}`, `band_reader.{c,cpp}`,
`band_writer.{c,cpp}`).
