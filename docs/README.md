# RXF: the documentation

Live specification: [`specs/architecture/object/`](specs/architecture/object/index.md).

The running C skeleton still uses an older caps map; that law lives in
`src/pymergetic/rxf/object/` and `tests/rxf_model.py` until the rewrite.

## Build

```sh
cd packages/rxf
.venv/bin/pip install -e '.[docs]'
make -C docs/specs html
make -C docs/specs serve
```
