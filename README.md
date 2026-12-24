# RXF — Reversible eXecutable Format

Self-describing objects in one byte band. The tree follows the live
architecture docs: the seed tree, the code story, the intrinsics list
and the build plan live under
[`docs/specs/architecture/`](docs/specs/architecture/index.md).

**The floor stands whole and self-hosting.** The doors, the reader,
the writer, the bootstrap, the compiler and the living band are real
units — `edition.make/move/release` (the ring law: the newest is head
→ prev, current is independent, release walks the reverse count),
`run.make/park/resume/grow/release` (the stack exception: the
continuation is a payload offset, park drops the pin, the grow is an
alloc that keeps the id), `alloc.make/free/compact/of` (the hole
search, the pull-together with the pinned law, the weight
arithmetic), `compress.pack/unpack` (the LZ4 block pair behind the
seal) and `compress.deflate/inflate` (raw DEFLATE — write simple,
read standard). The compiler emits for three arches: x86_64, aarch64
(the word-for-word llvm-mc check and the qemu execution) and wasm32
(the door bodies compile to real WASM modules with a memory section —
locals, while, if/else, the comparisons, the pointer doors' `at[i]`
on linear memory; all sixteen operator doors emit and execute like
they do on x86_64). Calls resolve through the band: `compiler.link`
lays the Source, the alias pairs and the binary pairs, the call
binds slot → Impl → binary with no address in the bytes.

**The selfhost axis is closed.** The translator's own sources ride
the band as `.rx` texts (`src/pymergetic/rxf/selfhost/` — lower,
print, writer), the composed translator lays real objects with no C
door in the loop, and the seed carries the family: **6026 objects**
(the 511-object tree, the 17 P2A tables and register, and the
5508-object family the floor door lowers once at build time — the
stdlib section's own content). Every band the seed answers
translates `.rx` text from within; `pow256` runs composed straight
from the seed band. The band carries its own weight ladder (the
bootstrap border at 240, the closing border at 0 — every border
names the room its own section wants), the per-section index tables,
the placeholder mint (the pool doors `index.mint_pool`/`fill`/`take`
draw ids without touching `world.mint`), and the authorship axis:
authors and teams as band objects
(`pymergetic.rxf.actors.{authors,teams}.<name>`), a work's credits
riding the `access.control.list` seat — attribution, never
authorization.

**The hot path is paid for.** The reader keeps its caches: the
halving probe on a saved table's sorted pairs, the run context's
caches, the executable page cache (~2.9x per op) and the path cache
(23.9x on the docs chapters' deep paths). The tier promotes a hot
composed body to native x86_64 — the step stream emitted as machine
control flow, the operator doors still native calls: **2.8x on the
hot path**, the answers byte-identical, the rollback the bind law's
own both-directions. The docs chapters ride the band as objects:
the API narratives are `.rx` sources lowered onto the seed band,
their pages render what the band says.

Proved on five seats: C11, C++20, nanobind, python and rust
(bindgen over the C faces — the crate at the package root, its
proof `cargo test`, held by the suite's bridge
`tests/test_rxf_rust.py`). The suite holds 326 tests.

## Layout

| Path | What |
|---|---|
| `docs/specs/architecture/` | Live Sphinx specs (object, caps, seed, code, intrinsics, flow, plan) |
| `src/pymergetic/rxf/` | The floor: `types`, `intrinsic` (10 clusters), `arch`, `selfhost`, `rs`, `tools` |
| `bind/` + `tools/build_ext.py` | Nanobind extension `pymergetic.rxf.core` |
| `tools/apidoc/`, `tools/viewer/` | Off-band host tools: the API pages generator, the band viewer |
| `tests/` | The scheme law, the python seat, the C seats, the rust bridge |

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

The C seats build on the fly with the compiler the suite finds
(`tests/rxf_c/*.c` compiled as C11 and C++20, `tests/seat.rs`
through cargo), from the same headers every seat reads.

## The rxf tool

```sh
make -C tools/rxf          # builds tools/rxf/rxf (units as C11, driver as C++20)
```

One driver, four groups — one per cluster, the same split the
seats prove:

```sh
rxf cc    emit door.c [--arch x86_64|aarch64|wasm32] [-o out.bin]
rxf cc    call door.c a=6 b=7                    # named (or positional) args -> 49
rxf band  genesis -o g.band                     # the minimal band (uint tree + 16 op doors)
rxf band  info g.band [--find pymergetic.rxf....]
rxf rx    compile mod.rx -b g.band -o t.band     # .rx text onto the band
rxf rx    print t.band main                     # the objects back as canonical .rx
rxf rx    run t.band main twice x=21            # -> 42
rxf image pack t.band --seat src/.../seat.c -o t.img
rxf image unpack t.img
```

Proved by the suite (`tests/test_rxf_cli.py` builds it and pins
every answer). The honest cuts: `cc call` runs slot-free units
(the host carries no alias table) and binds args by name or
position — the parser knows the spellings, the binary does not;
`rx run` binds params by name, `image pack` takes the seat text
(pack never reads the filesystem).
