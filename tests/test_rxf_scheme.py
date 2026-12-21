"""The names of the tree follow the path: python, C and C++ spell a module the same way.

The rule is docs/specs/architecture/module-layout.md and the leaf law of docs/specs/architecture/plan.md:
the package is a folder, the leaf is a file — a function is `<name>.c` + `<name>.h` beside the
`__init__` files, `__init__.h` / `__init__.c` / `__bind__.cpp` / `__init__.py` belong to the
package. These tests read the folders of `src/pymergetic/rxf/`, the headers, the bindings and
the extension module, and name what does not follow the rule.
"""

from __future__ import annotations

import importlib
import re
from pathlib import Path

import pytest

HERE = Path(__file__).resolve().parent
PACKAGE = HERE.parent / "src" / "pymergetic" / "rxf"
IGNORED = {
    "__pycache__",
}  # build artefacts; the extension module `core` is a file, not a folder
FIXED = {
    "__init__.h",
    "__init__.hpp",
    "__init__.py",
    "__init__.c",
    "__bind__.cpp",
    "__bind__.hpp",
    "__main__.py",
}
LEAF_SUFFIXES = (".h", ".hpp", ".c", ".cpp", ".py")


def folders() -> list[Path]:
    """Every folder of the tree that holds C or C++ sources: the modules."""
    found = []
    for path in sorted(PACKAGE.rglob("*")):
        if not path.is_dir() or any(
            part in IGNORED for part in path.relative_to(PACKAGE).parts
        ):
            continue
        if any(
            child.suffix in (".h", ".hpp", ".c", ".cpp") for child in path.iterdir()
        ):
            found.append(path)
    return found


def path_of(folder: Path) -> list[str]:
    return list(folder.relative_to(PACKAGE).parts)


def prefixes() -> set[str]:
    """The C prefix of every module of the tree: `pymergetic_rxf_intrinsic_core_`, ..."""
    return {"pymergetic_rxf_" + "_".join(path_of(folder)) + "_" for folder in folders()}


def sources(folder: Path, suffixes: tuple[str, ...]) -> list[Path]:
    return sorted(child for child in folder.iterdir() if child.suffix in suffixes)


def test_the_modules_of_the_tree_are_found() -> None:
    names = {"/".join(path_of(folder)) for folder in folders()}
    # the new tree grows per plan.md: no hardcoded module set —
    # whatever folders exist must follow the law
    assert "intrinsic/core" in names


def test_the_c_files_of_a_folder_are_leaf_units_or_the_package_unit() -> None:
    """The leaf law (plan.md): a leaf's unit is `<name>.c`, the package's unit is `__init__.c`."""
    for folder in folders():
        for source in sources(folder, (".c",)):
            assert source.stem in ("__init__",) or not source.stem.startswith("__"), (
                f"{source}: a C file is a leaf unit `<name>.c` or the package unit `__init__.c`"
            )


def test_a_leaf_pairs_with_its_header() -> None:
    """A leaf is `<name>.c` + `<name>.h`: the unit and the header of one function."""
    for folder in folders():
        for source in sources(folder, (".c",)):
            if source.stem.startswith("__"):
                continue
            assert (folder / f"{source.stem}.h").exists(), (
                f"{source}: a leaf unit has its header `<name>.h`"
            )
        for header in sources(folder, (".h",)):
            if header.stem.startswith("__"):
                continue
            assert (folder / f"{header.stem}.c").exists() or (
                folder / "__init__.h"
            ).exists(), (
                f"{header}: a header leaf has its unit (a type leaf sits on the package face)"
            )


def test_a_double_underscore_name_is_one_of_the_fixed_files() -> None:
    for folder in folders():
        for child in folder.iterdir():
            if child.name.startswith("__") and child.name.endswith(
                ("__.h", "__.hpp", "__.c", "__.cpp", "__.py")
            ):
                assert child.name in FIXED, f"{child}: not a file name of the rule"


def test_a_module_with_headers_has_its_c_face() -> None:
    for folder in folders():
        if sources(folder, (".h",)):
            assert (folder / "__init__.h").exists(), (
                f"{folder}: a module with headers has an __init__.h"
            )


def test_every_c_name_of_a_header_starts_with_the_prefix_of_a_module() -> None:
    """`pymergetic_rxf_form_` is no module of the tree (the module is `object`, its form is `object_form`)."""
    known = prefixes()
    wrong: list[str] = []
    for folder in folders():
        for header in sources(folder, (".h", ".hpp")):
            for name in set(
                re.findall(r"\bpymergetic_rxf_[a-z0-9_]+", header.read_text())
            ):
                if not any(name.startswith(prefix) for prefix in known):
                    wrong.append(f"{header.relative_to(PACKAGE)}: {name}")
    assert not wrong, "\n".join(sorted(wrong))


def test_a_header_defines_its_names_under_the_prefix_of_its_own_folder() -> None:
    """The names a header declares (a typedef, a struct, an enumerator, a function) carry the path of its folder."""
    wrong: list[str] = []
    declaration = re.compile(
        # a declaration starts a line with a type word (never with
        # whitespace — an indented call is no declaration — and
        # never with a call keyword: `return name(` calls, it
        # does not declare)
        r"^(?:typedef\s+\w[\w\s\*]*\s+"
        r"|\}\s*"
        r"|enum\s+\{?\s*"
        r"|(?:static\s+inline\s+)?(?!return\b|if\b|for\b|while\b|switch\b)[A-Za-z_][\w\s\*]*?[\s\*]+\s*)"
        r"(pymergetic_rxf_[a-z0-9_]+)\s*(?:;|\(|=|,)",
        re.MULTILINE,
    )
    for folder in folders():
        own = "pymergetic_rxf_" + "_".join(path_of(folder)) + "_"
        for header in sources(folder, (".h",)):
            text = re.sub(r"/\*.*?\*/", "", header.read_text(), flags=re.DOTALL)
            for match in declaration.finditer(text):
                name = match.group(1)
                if not name.startswith(own):
                    wrong.append(
                        f"{header.relative_to(PACKAGE)}: {name} (the prefix of its folder is {own})"
                    )
    assert not wrong, "\n".join(sorted(set(wrong)))


def test_the_namespace_of_a_cpp_face_is_the_path_of_its_folder() -> None:
    wrong: list[str] = []
    for folder in folders():
        expected = "::".join(["pymergetic", "rxf", *path_of(folder)])
        for header in sources(folder, (".hpp",)):
            for found in re.findall(
                r"^namespace\s+([\w:]+)\s*\{", header.read_text(), re.MULTILINE
            ):
                if not (found == expected or found.startswith(expected + "::")):
                    wrong.append(
                        f"{header.relative_to(PACKAGE)}: namespace {found}, expected {expected}"
                    )
    assert not wrong, "\n".join(wrong)


def bound() -> list[Path]:
    """The folders that have a binding: their python face is a module of the package."""
    return [folder for folder in folders() if (folder / "__bind__.cpp").exists()]


def core_module():
    """The extension module of the package: pymergetic.rxf.core (built by tools/build_ext.py).

    The stub `core.pyi` names its face for the type checker; the
    module itself is the built extension.
    """
    from pymergetic.rxf import core  # type: ignore[attr-defined]

    return core


def binding_of(folder: Path):
    """The submodule of the extension that carries a folder's binding: the path of the folder."""
    module = core_module()
    for part in path_of(folder):
        module = getattr(module, part)
    return module


def test_a_folder_with_a_binding_has_a_python_face_and_its_functions() -> None:
    for folder in bound():
        assert (folder / "__init__.py").exists(), f"{folder}: the python face"
        binding_of(folder)  # the extension carries the package's submodule


@pytest.mark.parametrize("folder", bound())
def test_a_python_face_exports_what_its_binding_has_and_nothing_else(
    folder: Path,
) -> None:
    face = importlib.import_module(".".join(["pymergetic", "rxf", *path_of(folder)]))
    submodule = binding_of(folder)
    have = {attr for attr in dir(submodule) if not attr.startswith("_")}
    assert set(face.__all__) == have, set(face.__all__) ^ have
    for exported in face.__all__:
        assert getattr(face, exported) is getattr(submodule, exported)


def test_every_module_of_the_package_is_a_folder_with_an_init() -> None:
    """The package holds no module as a file (`analyst.py`): a module is a folder, python only or not."""
    loose = sorted(
        child.name for child in PACKAGE.glob("*.py") if child.name != "__init__.py"
    )
    assert not loose, f"files in the package that are modules: {loose}"
    for child in sorted(PACKAGE.iterdir()):
        if (
            child.is_dir()
            and child.name not in ("__pycache__", "core")
            and any(child.glob("*.py"))
        ):
            assert (child / "__init__.py").exists(), (
                f"{child.name}: a python module has an __init__.py"
            )


def test_a_type_leaf_is_a_header_never_a_folder() -> None:
    """plan.md: `types/object` is the file `object.h`, not a package."""
    for leaf in ("object", "run"):
        assert (PACKAGE / "types" / f"{leaf}.h").exists(), (
            f"types/{leaf}.h: the type leaf"
        )
        assert not (PACKAGE / "types" / leaf).exists(), (
            f"types/{leaf}/: a type is not a folder"
        )
