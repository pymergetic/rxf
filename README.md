# RXF — Reversible eXecutable Format

Self-describing objects in one byte band. This tree is the **skeleton** plus the
**live architecture docs**. The C core still implements an older caps map
(hold / ring / context); the target model is under
[`docs/specs/architecture/object/`](docs/specs/architecture/object/index.md).

## Layout

| Path | What |
|---|---|
| `docs/specs/architecture/object/` | Live Sphinx specs (caps, body, tree, Face/Impl, …) |
| `src/pymergetic/rxf/` | Skeleton: `object`, `arena`, `ids`, `bootstrap`, `schema` |
| `bind/` + `tools/build_ext.py` | Nanobind extension `pymergetic.rxf.core` |
| `tests/test_rxf_*.py` | Proofs for the running OLD FORMAT |

## Docs

```sh
.venv/bin/pip install -e '.[docs]'
make -C docs/specs html
make -C docs/specs serve
```

## Build and test

```sh
python tools/build_ext.py
.venv/bin/python -m pytest tests/test_rxf_*.py
```
