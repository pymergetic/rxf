# RXF: the documentation

An object is self-describing bytes. The live specification is under
`specs/architecture/object/`. Older drafts and the first build live in
`attic/`.

## Where things are

| What | Where |
|---|---|
| The live specs (Sphinx) | [`specs/`](specs/index.md) — [object header](specs/architecture/object/header.md) and [caps map](specs/architecture/object/caps/index.md) |
| Module naming rule | [`specs/architecture/module-layout.md`](specs/architecture/module-layout.md) |
| Old format the C core still implements | [`attic/.../arena-bytes.md`](../attic/docs/specs/proposed/architecture/arena-bytes.md) (not the target model) |
| Parked drafts / first build | [`attic/`](../attic/README.md) |
| The code | `src/pymergetic/rxf/` |
| The proof in code | `tests/test_rxf_*.py`, `tests/rxf_c/`, `tests/rxf_model.py` |

## Build the docs

From `packages/rxf` (not the os-sdk root):

```sh
cd packages/rxf
.venv/bin/pip install -e '.[docs]'
make -C docs/specs html          # open docs/specs/_build/html/index.html
make -C docs/specs serve         # http://127.0.0.1:8000
make -C docs/specs latexpdf      # needs a LaTeX install; PDF under _build/latex/
```

## Build and run the code

```sh
python tools/build_ext.py
.venv/bin/python -m pytest tests/test_rxf_*.py -n 88
.venv/bin/python -m pymergetic.rxf.viewer BAND.rxf
```

## How a live page is written

English. Short sections on request — not whole documents, not
problem/decision/reason/proof. That shape is parked with the other drafts.
