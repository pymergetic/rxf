# API reference

```{admonition} Generated — do not edit
The cluster pages of this section are GENERATED from the floor's
headers (`src/pymergetic/rxf/**/*.h`). The header comments are the
single truth; edit a header, then regenerate with
`python -m tools.apidoc` (run from the package root) and commit the
pages. The test `tests/test_rxf_apidoc.py` fails when a header
changed without regenerating — the doc cannot drift.
```

This section is the user-facing reference of the RXF API: the
object doors, the band reader and writer, the allocation machinery,
the edition and bootstrap chains, the compiler, the runner, the
operator doors — each door's C signature, semantics, refusals, and
its C++ and python faces. The architecture pages
({doc}`../architecture/index`) specify the band; these pages tell a
library user how to call it.

The section holds three forms:

1. **The cluster pages** — one page per cluster, every door a
   section: signature, semantics, refusals, the C++ wrapper, the
   python name. The types page carries the canonical types and
   the caps bit map (the ABI vocabulary).
2. **The narratives** — the user journey in prose: opening a band,
   walking objects, laying objects, the boot chain, running
   composed functions, the lower/print loop. The chapters are
   BAND OBJECTS (round D2): their sources are `.rx` files in
   `src/pymergetic/rxf/docs/api/`, lowered at build onto the
   seed band — the page renders the lowered objects (the doc
   child's prose, the note children's sections, the import
   children's door links).
3. **The .rx chapters** — the D1 chapters (band, doors, flow)
   written as `.rx` files: lowered and printed through the
   python seat's `flow.lower` and `flow.print`; the test proves
   the round trip. They stay in `docs/api_src/` this round; a
   later round may merge them into the docs tree
   ({doc}`rx_chapters`).

## The clusters

| cluster | page | doors |
|---|---|---|
| `core` | {doc}`core` | 10 |
| `index` | {doc}`cluster_index` | 8 |
| `band` | {doc}`band` | 4 |
| `alloc` | {doc}`alloc` | 4 |
| `edition` | {doc}`edition` | 3 |
| `compiler` | {doc}`compiler` | 6 |
| `bootstrap` | {doc}`bootstrap` | 4 |
| `compress` | {doc}`compress` | 4 |
| `run` | {doc}`run` | 5 |
| `flow` | {doc}`flow` | 6 |
| `op` | {doc}`op` | 16 |
| `types` | {doc}`types` | 2 |

```{toctree}
:hidden:

core
cluster_index
band
alloc
edition
compiler
bootstrap
compress
run
flow
op
types
narrative_open_a_band
narrative_walk_objects
narrative_lay_objects
narrative_boot_chain
narrative_run_composed
narrative_lower_print
rx_chapters
```

