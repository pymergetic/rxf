# attic

Not built, not linted, not imported. Do **not** treat anything here as the
live specification. Agents: prefer `docs/specs/architecture/object/`.

## First build (C / hold·ring)

The first byte-band build: C core, C++ views, nanobind faces, python surface,
tests and tools. The rebuilt skeleton under `src/pymergetic/rxf/` replaced
head, spec, make, root, identity, ring and hold. Files here are only the old
reading of those ideas. Full first build also: commit `106e62b`.

What the rebuilt core still does not have from the first build:

- band analyst CLI (`tools/band_analyst.py`)
- bootstrap sampler (`tools/sample_bootstrap.py`)

To bring a file back: `git mv` to the same path without `attic/` and port it.

## Docs parked here

| Path | What |
|---|---|
| `docs/ideas/` | Story docs 01–32 |
| `docs/night-decisions.md` | Old decision log (context / weight era) |
| `docs/specs/proposed/` | Entire former `docs/specs/proposed/` tree, including **arena-bytes.md** (OLD FORMAT the running C core still matches) |
| `docs/specs/architecture/arena-words.md` | Word-grid format |
| `docs/specs/architecture/intrinsics.md` | Intrinsics draft |
| `docs/night-decisions-intrinsics.md` | Intrinsics night notes |

**Live target:** `docs/specs/architecture/object/`.  
**Module naming:** `docs/specs/architecture/module-layout.md`.  
**Running core bitmap:** `attic/docs/specs/proposed/architecture/arena-bytes.md`.
