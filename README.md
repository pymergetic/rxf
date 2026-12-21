# RXF — Reversible eXecutable Format

Self-describing objects in one byte band. The tree follows the live
architecture docs: the seed tree, the code story, the intrinsics list
and the build plan live under
[`docs/specs/architecture/`](docs/specs/architecture/index.md).

**Stage 2 is implemented**: the six core doors — `measure`,
`word_get`, `word_set`, `len_get`, `bytes_get`, `bytes_set` — and
the band reader — `band.open` (magic, world words),
`band.walk` (the scan under everything), `find` (a dotted path to
the object) — proved on four seats: C11, C++20, nanobind and python.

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
(`tests/rxf_c/core_doors.c` as C11, `core_doors.cpp` as C++20,
`band_reader.c`/`.cpp` for the reader).
