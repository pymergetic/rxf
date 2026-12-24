# RXF — Reversible eXecutable Format

Self-describing objects in one byte band. The tree follows the live
architecture docs: the seed tree, the code story, the intrinsics list
and the build plan live under
[`docs/specs/architecture/`](docs/specs/architecture/index.md).

**The whole floor is implemented (Stage 0–6)**: the doors, the
reader, the writer, the bootstrap, the compiler (three rounds:
expressions, the door-body subset, the call through slots), and
the living band — `edition.make/move/release` (the ring law: the
newest is head → prev, current is independent, release walks the
reverse count), `run.make/park/resume/grow/release` (the stack
exception: the continuation is a payload offset, park drops the
pin, the grow is an alloc that keeps the id), `alloc.make/free/
compact/of` (the hole search, the pull-together with the pinned
law, the weight arithmetic), `compress.pack/unpack` (the LZ4 block
pair behind the seal, a full round trip).
Round 2 grew the subset to what a real door body needs: local
variables, while, if/else, comparisons, byte loads/stores — the
copy loop of `band.write` and the scan shape of `find` compile
and run as proof. Round 3 added **the call** (the alias-table law, the re-point
proof), round 4 the **band-side link** (`compiler.link`: Source,
Impl with the alias pairs and the binary pair, Binary — the call
resolves THROUGH THE BAND), round 5 the **wasm32 cross-emit**:
the door bodies compile to real WASM modules (locals, while,
if/else, the comparisons — the PIC law by construction) and node
executes them. Round W2 grew the module its **memory section**:
one memory, min 1 page, the pointer doors' `at[i]` lowers to
`i32.load8_u`/`i32.store8` on linear memory (a pointer's wasm
meaning is an i32 offset), and all 16 operator doors — the
field doors included — emit and execute on wasm32 like they do
on x86_64 and aarch64. The seed band lands too: 4258 objects from the
docs' tree (round 21 — the seed carries the selfhost: the
translator's own .rx sources and the family the floor door
lowers at build time ride the stdlib section, and pow256 runs
composed straight from the seed band; the round-17 op
cluster's module and 16 door Faces
with their Impls, Sources, Headers and three binaries per arch
join the 370 of round S2, round S3 anchors stdlib, driver, os
between core and original — empty sections, reserved room; round
W1 joins the bootstrap border at weight 240 — the weight boundary:
the boot chain's own section between root and core, the tree/call/
type laws proven on every band the writer answers; round S4 joins
the closing border at weight 0 — the band's end object, reserve 0,
and the reserve words point inward: every border names the room
its OWN section wants; round P2A joins the per-section index
tables — one alloc object per section border carrying its
section's ids and the caps-8 range words — and the placeholder
mint's proof objects: a CPU register and its 8-placeholder series
in temp, the pool doors `index.mint_pool`/`fill`/`take` drawing
ids without touching `world.mint`), every
Source ships the floor's own unit
text —
`find` walks `pymergetic.rxf.intrinsic.core.measure` on the real
band, the sources read back as the real `.c` bytes. Round C1 adds
the **authorship axis**
(`docs/specs/architecture/object/addressing/credit.md`): authors
and teams as band objects
(`pymergetic.rxf.actors.{authors,teams}.<name>` — round C2's
plural law: a module that holds many is plural), a work's credits
riding the `access.control.list` seat — attribution, never
authorization. The prologue spills the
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
