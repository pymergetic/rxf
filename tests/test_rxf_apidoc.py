"""The apidoc sync test — the doc cannot drift from the headers.

THE LAW (round D1): the generated pages under docs/specs/api/
are the headers' own words, regenerated deterministically. This
test regenerates them into memory and diffs the committed tree:

- every page matches byte for byte — a header changed without
  regenerating fails the test (the honest sync)
- every public header of the tree appears on its cluster page
- every declared function appears with its signature
- no page names a function the headers do not declare (the doc
  cannot invent)
- the .rx chapters of docs/api_src/ lower and print back through
  the python seat's flow doors — the two-way law of band-born
  documentation: lower -> print -> lower lays the same objects
"""

from __future__ import annotations

import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path.insert(0, str(HERE))  # the test helpers
sys.path.insert(0, str(ROOT / "tools"))

from tools.apidoc.generate import (
    API_DIR,
    API_SRC,
    CLUSTERS,
    cluster_page_name,
    generate,
    thin_headers,
)
from tools.apidoc.parse import read_tree

PACKAGE = ROOT / "src" / "pymergetic" / "rxf"
SRC_ROOT = ROOT / "src"


def test_the_pages_match_the_headers() -> None:
    """The committed pages ARE the headers' words — regenerate and diff."""
    pages = generate()
    committed = sorted(API_DIR.glob("*.md"))
    assert {p.name for p in committed} == set(pages.keys()), (
        "the committed pages and the generated set differ — "
        "regenerate with `python -m tools.apidoc`"
    )
    for name, text in pages.items():
        assert (API_DIR / name).read_text() == text, (
            f"{name}: the header changed without regenerating — "
            "run `python -m tools.apidoc` and commit the pages"
        )


def test_every_public_header_is_covered() -> None:
    """Every header of the tree appears on a generated page."""
    tree = read_tree(PACKAGE, SRC_ROOT)
    pages = generate()
    cluster_pages = [pages[f"{cluster_page_name(c)}.md"] for c in CLUSTERS]
    body = "".join(cluster_pages) + pages["types.md"]
    for header in tree:
        if header.path.name == "__init__.h":
            continue  # the package face opens the page, the leaves are sections
        assert header.module in body, f"{header.path.name}: no section on its page"


def test_every_declared_function_appears() -> None:
    """Every function a header declares appears with its signature."""
    tree = read_tree(PACKAGE, SRC_ROOT)
    pages = generate()
    body = "".join(pages.values())
    for header in tree:
        for fn in header.functions:
            assert f"`{fn.name}`" in body, f"{header.path.name}: {fn.name} missing"
            assert fn.signature in body, (
                f"{header.path.name}: {fn.name} — the signature drifted"
            )


def test_no_page_names_a_function_that_does_not_exist() -> None:
    """The doc cannot invent: every pymergetic_rxf_* name on a page
    is a name the tree declares (a function, a typedef, a constant
    or an enum member)."""
    tree = read_tree(PACKAGE, SRC_ROOT)
    declared: set[str] = set()
    for header in tree:
        declared.update(f.name for f in header.functions)
        declared.update(t.name for t in header.typedefs)
        declared.update(d.name for d in header.defines)
        for typedef in header.typedefs:
            declared.update(name for name, _comment in typedef.fields)
        # the C++ wrapper names count (the wrapper IS the face)
        if header.cxx is not None:
            declared.update(name for name, _sig in header.cxx.wrappers)
            declared.update(name for name, _v in header.cxx.constants)
    pages = generate()
    wrong = []
    for name, page in pages.items():
        # only code spans are declarations; prose may spell the
        # dotted path or a bare prefix of the module
        for found in re.findall(r"`(pymergetic_rxf_[a-z0-9_]+)`", page):
            if found not in declared and found.rstrip("_") not in declared:
                wrong.append(f"{name}: {found}")
    assert not wrong, "\n".join(sorted(set(wrong)))


def test_thin_headers_are_reported_not_padded() -> None:
    """The extractor never invents semantics: a thin header stays thin.

    The thin set is pinned here — a header comment that gained
    semantics must leave the set (and a thinned one must join it).
    """
    tree = read_tree(PACKAGE, SRC_ROOT)
    thin = thin_headers(tree)
    assert thin == [
        "__init__.h: pymergetic_rxf_intrinsic_core_byte_set",
        "__init__.h: pymergetic_rxf_intrinsic_core_word_write",
        "word_sub.h: pymergetic_rxf_intrinsic_op_word_sub",
    ], "the thin set changed — update this pin and the report"


def test_the_determinism_same_tree_same_pages() -> None:
    """IDEAL deterministic: two runs of the extractor make equal pages."""
    assert generate() == generate()


def test_the_rx_chapters_round_trip() -> None:
    """The .rx chapters lower and print back — the two-way law.

    lower -> print -> lower lays the SAME objects (the strong
    proof of print.h): the printed text, lowered again, answers
    the same fingerprints. The chapters stay to the constructs
    lower supports today: docstrings, ## notes, imports, consts,
    structs, defs.
    """
    from test_rxf_lower import build_lower_band

    from pymergetic.rxf.intrinsic.flow import lower
    from pymergetic.rxf.intrinsic.flow import print as fprint

    chapters = sorted(API_SRC.glob("*.rx"))
    assert chapters, "docs/api_src/ carries the .rx chapters"

    for chapter in chapters:
        text = chapter.read_bytes()

        band, frontier, module_id, _ = build_lower_band()
        made = lower(band, frontier, module_id, text)
        assert made is not None, f"{chapter.name}: the chapter lowers"
        assert made["refuse"] == 0, (
            f"{chapter.name}: the chapter stays in the subset — refuse word "
            f"{made['refuse']}"
        )

        printed = fprint(band, module_id)
        assert printed is not None and printed["refuse"] == 0, (
            f"{chapter.name}: the chapter prints"
        )

        # lower(print(O)) == O: the same objects lay again
        band2, frontier2, module_id2, _ = build_lower_band()
        made2 = lower(band2, frontier2, module_id2, printed["text"])
        assert made2 is not None and made2["refuse"] == 0, (
            f"{chapter.name}: the printed text lowers back"
        )
        fp1 = _fingerprint(band, made)
        fp2 = _fingerprint(band2, made2)
        assert fp1 == fp2, f"{chapter.name}: lower(print(O)) != O"


def _fingerprint(band: bytearray, made: dict) -> list:
    """The laid constructs' identity: the ids the lowering answers.

    The ids are deterministic into the same band state (lower.h
    — the writer's law), so the fingerprint holds the round trip.
    """
    return [
        made["nobjects"],
        made["doc_id"],
        made["struct_face_id"],
        made["struct_impl_id"],
        made["first_fn_face_id"],
        made["first_fn_impl_id"],
    ]
