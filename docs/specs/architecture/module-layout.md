# The layout of a module

```{admonition} Status: implemented
The rule holds for `src/pymergetic/rxf/`; the proof is `tests/test_rxf_scheme.py`.
```

## Problem

One thing has one name. A module of the tree is a folder, and it is also a python module, a C prefix and a C++
namespace. If the four spellings drift apart (`id` here, `ids` there; `form` in C and `object::form` in C++; an
extension module that is called like its package) nobody can find a thing from its name, and a rename touches names
that look unrelated.

## Decision

The path is the name. A module is the folder `src/pymergetic/rxf/<path>/`, and every spelling is that path:

| Spelling | Rule | Example (`object/words/header/caps`) |
|---|---|---|
| python module | `pymergetic.rxf.<path with dots>` | `pymergetic.rxf.object.words.header.caps` |
| C name | `pymergetic_rxf_<path with underscores>_<name>` | `pymergetic_rxf_object_words_header_caps_1_t` |
| C macro | the same, upper case | `PYMERGETIC_RXF_ARENA_REGISTER_WEIGHT` |
| C++ namespace | `pymergetic::rxf::<path with ::>` | `pymergetic::rxf::object::words::header::caps` |
| rust module | `pymergetic_rxf::<path with ::>` (the fifth seat: bindgen over the C faces, safe wrappers under `src/pymergetic/rxf/rs/`) | `pymergetic_rxf::rxf::intrinsic::core` |

A file of a folder takes the name of the folder, not of the file: `object/form.h` declares `pymergetic_rxf_object_form_*`
and its C++ view lives in `pymergetic::rxf::object::form`. A door reads as its path
(`pymergetic_rxf_arena_make` is `pymergetic.rxf.arena.make`).

The files of a module have fixed names ({doc}`plan` — the tree of the new floor; the leaf law of {doc}`code`):

| File | Is |
|---|---|
| `__init__.h` | the C face of the package |
| `__init__.hpp` | the C++ face |
| `__init__.c` | the unit *of the package itself* (a package without one is only headers) |
| `<name>.h` | the header of the leaf `<name>` — its ABI |
| `<name>.c` | the unit of the leaf `<name>` |
| `__bind__.cpp` | the python binding of the package: it binds the leaves |
| `__init__.py` | the python face: the names of that module, nothing more |

A leaf and a package never share a name in one folder (`object.h` and `object/` exclude
each other, like `object.py` and `object/` in python). Source files map 1:1 onto band
objects: `<name>.c` is the Source, `<name>.h` the Header of `pymergetic.rxf.<path>.<name>`.

The extension module is `pymergetic.rxf.core`. It never has the name of its package, and it is private: everybody imports
the module of the folder (`pymergetic.rxf.intrinsic.core`, `.types`), or the short names that `pymergetic.rxf` re-exports.
A module that is python only (`analyst`, `bootstrap`, `docs`, `gaps`, `native`, `schema`, `shared`, `stable`, `viewer`) is a
folder with an `__init__.py` as well, and has no C name; the parts of a module (the windows of the viewer, the `.rx` chapters
of `docs`) are files in its folder. The package itself holds no module as a file: there is no `pymergetic/rxf/analyst.py`.

## Reason

A name that is derived cannot be misremembered, and a check can hold it: a script reads the folders and the names and
says which one does not follow. The alternative, a free name for every spelling, was what the tree had before this page:
`id/` with `pymergetic_rxf_id_*` and a python module `ids`, and `object/form.h` with `pymergetic_rxf_form_*`.

## Proof

`tests/test_rxf_scheme.py` reads the tree. It fails when a `.c` file is not `__impl__.c`; when a header uses a C prefix
that is no folder of the tree; when the namespace of an `.hpp` is not the path; when a folder with a binding has no python
face, no submodule of the same name in the extension, or no stub for it; when the extension is called like its package; and
when the names a python face exports are not the names its submodule has; and when a module of the package is a file
instead of a folder.
