# attic

The first build of the byte band: the C core, the C++ views, the nanobind
faces, the python surface, the tests and the tools. It is not built, not
linted and not imported.

The object model was rebuilt small on the new format (see
`docs/specs/architecture/arena-bytes.md`). The rebuilt core replaces the
first build's head, spec, make, root, identity, ring and hold code, and its
tests and analyst, and it has the release of objects and the lookup of a child
by its name again; the files here are only the old reading of the same ideas.
What the rebuilt core does not have yet, and the first build had:

- the band analyst as a command-line tool (`tools/band_analyst.py`) and the
  bootstrap sampler (`tools/sample_bootstrap.py`)

Every file keeps its path below `attic/`. To bring one back, `git mv` it to
the same path without `attic/` and port it to the new doors. The full first
build is also the commit `106e62b`.
