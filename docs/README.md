# RXF: the documentation

An object is self-describing bytes. Byte 0 (the gate) names the caps bytes, the caps bits switch the fields, and one
reader finds everything from there. Objects stand in one band of bytes, the arena, in the order of their weight, and
the band is the whole state: nothing lives outside it.

This page is a map. What is decided is written in the specs; what is not decided is not written down as if it were.

## Where things are

| What | Where |
|---|---|
| The decided design, with the proof of each page | [`specs/`](specs/index.md): [the layer map](specs/architecture/index.md), [the band, byte by byte](specs/architecture/arena-bytes.md), [locks](specs/architecture/locks.md), [code in the band](specs/architecture/code.md), [the layout of a module](specs/architecture/module-layout.md), [the viewer](specs/architecture/viewer.md) |
| The log of what was decided and why, in the order it happened | [`night-decisions.md`](night-decisions.md) |
| The code | `src/pymergetic/rxf/`: the C core (`object/`, `arena/`), the C++ views, the nanobind faces (`core`), and the python modules (`bootstrap`, `schema`, `native`, `analyst`, `shared`, `viewer`, ...) |
| The proof in code | `tests/test_rxf_*.py`, `tests/rxf_c/` (the fuzzer and the C races), `tests/rxf_model.py` (a second reading of the format that shares no code with the core) |
| The first build, its stories and drafts | `attic/` (see `attic/README.md`) |

The older design notes and the word grid, the first format of the band, were set aside in `attic/docs/` on 2026-11-23.
The drafts of a language of our own (`docs/37`, `docs/38`, `l0/`, `editors/rx-draft`) lie on the branches
`w7-followups` and `l0-headers`; they are not part of this tree and are not decided.

`docs/integrations/` and `docs/images/` belong to the first build and were not looked at again.

## Build and run

```sh
python tools/build_ext.py                                 # the python module pymergetic.rxf.core (nanobind)
.venv/bin/python -m pytest tests/test_rxf_*.py -n 88      # the proof
RXF_SEEDS=300 .venv/bin/python -m pytest tests/test_rxf_*.py -n 88          # more seeds for the random tests
RXF_FUZZ_SEEDS=300 .venv/bin/python -m pytest tests/test_rxf_sanitized.py -n 88   # the fuzzer under the sanitizers
.venv/bin/python -m pymergetic.rxf.viewer BAND.rxf        # a window on a band (extra `viewer`)
```

## How a spec is written

Problem, decision, reason, proof; English; no story ([conventions](specs/conventions.md)). The numbers on a spec page
(sizes, positions, the end of the band) are held by tests.
