# attic

The first build of the byte band: the C core, the C++ views, the nanobind
faces, the python surface, the tests and the tools. It is not built, not
linted and not imported.

The object model was rebuilt small on the new format (see
`docs/specs/proposed/architecture/arena-bytes.md`). The rebuilt core replaces the
first build's head, spec, make, root, identity, ring and hold code, and its
tests and analyst, and it has the release of objects and the lookup of a child
by its name again; the files here are only the old reading of the same ideas.
What the rebuilt core does not have yet, and the first build had:

- the band analyst as a command-line tool (`tools/band_analyst.py`) and the
  bootstrap sampler (`tools/sample_bootstrap.py`)

Every file keeps its path below `attic/`. To bring one back, `git mv` it to
the same path without `attic/` and port it to the new doors. The full first
build is also the commit `106e62b`.

## docs

On 2026-11-23 the old stories and two drafts were set aside with `git mv`, keeping their history:

- `attic/docs/ideas/`: the stories of the first build (the starter, `.rxfs`, the seed compiler, self-hosting, the
  native port, ...).
- `attic/docs/specs/architecture/arena-words.md`: the word grid, the first format of the band.
- `attic/docs/specs/architecture/intrinsics.md` and `attic/docs/night-decisions-intrinsics.md`: a draft of the intrinsics
  and the compiler that mixed earlier plans and is not a decision.

The language drafts `docs/37` and `docs/38`, with `l0/` and `editors/rx-draft`, are not here: they lie on the branches
`w7-followups` and `l0-headers`.

