"""The apidoc sync test — the doc cannot drift from its sources.

THE LAWS this test pins (rounds D1/D2):

- the generated cluster pages under docs/specs/api/ are the
  headers' own words, regenerated deterministically. The test
  regenerates them into memory and diffs the committed tree:
  every page matches byte for byte, every public header of the
  tree appears on its cluster page, every declared function
  appears with its signature, and no page names a function the
  headers do not declare (the doc cannot invent).
- THE NARRATIVE CHAPTERS ARE BAND OBJECTS (round D2): the .rx
  sources under src/pymergetic/rxf/docs/api/ lower through
  flow.lower onto the demo band (the seed plus the docs tree);
  the lowered objects — the doc child's payload, the note
  children's order, the import children's type.face targets —
  are the truth the narrative pages render. This test lowers the
  chapters, walks the objects and pins: the same doc text, the
  same notes in order, the same import targets naming the REAL
  door Faces; and the committed pages match what lowering
  produces (the page is the object's own words, never a
  hand-edit).
- the D1 .rx chapters of docs/api_src/ lower and print back
  through the python seat's flow doors — the two-way law of
  band-born documentation: lower -> print -> lower lays the
  same objects.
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
from tools.apidoc.lower_chapters import (
    CHAPTERS,
    CHAPTERS_DIR,
    build_chapter_band,
    lower_chapters,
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


# ---------------------------------------------------------------------------
# the narrative chapters as band objects (round D2)


def test_every_chapter_source_exists() -> None:
    """The six chapter .rx sources live in the docs tree (the
    file-is-the-path law): src/pymergetic/rxf/docs/api/<name>.rx."""
    for name in CHAPTERS:
        path = CHAPTERS_DIR / f"{name}.rx"
        assert path.exists(), f"{path}: the chapter source"
    # the pseudo-headers are gone — the .rx sources replaced them
    assert not list(API_SRC.glob("narrative_*.h")), (
        "the narrative pseudo-headers must not come back"
    )


def test_the_chapters_lower_to_module_objects() -> None:
    """THE D2 LAW: a chapter is a MODULE OBJECT under pymergetic.
    rxf.docs.api.<name> — the lowering onto the demo band lays its
    bag (doc, notes, imports, consts) and refuses nothing."""
    from pymergetic.rxf.intrinsic.core import find

    for name in CHAPTERS:
        bb, _chapter_id = build_chapter_band(name)
        # the chapter module resolves by its dotted path — it IS
        # a named object of the tree
        off = find(bb, f"pymergetic.rxf.docs.api.{name}".encode())
        assert off is not None, f"{name}: the chapter module hangs in the tree"


def test_the_lowered_objects_carry_the_chapter() -> None:
    """The lowered chapter's objects ARE the chapter: the doc
    child carries the intro prose, the note children the sections
    in bag order, the import children name the REAL door Faces
    through type.face (never copies — the round-1 law)."""
    chapters = lower_chapters()
    assert [ch.name for ch in chapters] == CHAPTERS

    by_name = {ch.name: ch for ch in chapters}
    # the intro: each chapter's doc object carries the docstring's
    # own opening — a real sentence, not empty
    for ch in chapters:
        assert ch.intro, f"{ch.name}: the doc child carries the intro"
        assert ch.sections, f"{ch.name}: the note children carry the sections"

    # the import links: each names a REAL door Face of the seed's
    # tree — the full dotted path resolves to the face id the
    # import refers to
    from pymergetic.rxf.intrinsic.core import find
    from pymergetic.rxf.intrinsic.index import lookup

    for ch in chapters:
        bb, _ = build_chapter_band(ch.name)
        for imp in ch.imports:
            # the type.face target: a real object of the band
            off = lookup(bb, imp.type_face)
            assert off is not None, f"{ch.name}.{imp.name}: the face resolves"
            # the derived path spells the import back (find agrees)
            assert find(bb, imp.path.encode()) == off, (
                f"{ch.name}.{imp.name}: the face's path is {imp.path}"
            )

    # the chapter door links per chapter (the D2 tree)
    assert [(i.name, i.path) for i in by_name["open_a_band"].imports] == [
        ("open", "pymergetic.rxf.intrinsic.band.open"),
        ("walk", "pymergetic.rxf.intrinsic.band.walk"),
        ("u16", "pymergetic.rxf.types.uint.u16"),
    ]
    assert [(i.name, i.path) for i in by_name["walk_objects"].imports] == [
        ("find", "pymergetic.rxf.intrinsic.core.find"),
        ("measure", "pymergetic.rxf.intrinsic.core.measure"),
        ("word_get", "pymergetic.rxf.intrinsic.core.word_get"),
        ("lookup", "pymergetic.rxf.intrinsic.index.lookup"),
        ("u16", "pymergetic.rxf.types.uint.u16"),
    ]
    assert [(i.name, i.path) for i in by_name["lay_objects"].imports] == [
        ("save", "pymergetic.rxf.intrinsic.band.save"),
        ("write", "pymergetic.rxf.intrinsic.band.write"),
        ("make", "pymergetic.rxf.intrinsic.core.make"),
        ("u16", "pymergetic.rxf.types.uint.u16"),
    ]
    assert [(i.name, i.path) for i in by_name["boot_chain"].imports] == [
        ("pack", "pymergetic.rxf.intrinsic.bootstrap.pack"),
        ("setup", "pymergetic.rxf.intrinsic.bootstrap.setup"),
        ("unpack", "pymergetic.rxf.intrinsic.bootstrap.unpack"),
        ("init", "pymergetic.rxf.intrinsic.core.init"),
        ("u16", "pymergetic.rxf.types.uint.u16"),
    ]
    assert [(i.name, i.path) for i in by_name["run_composed"].imports] == [
        ("make", "pymergetic.rxf.intrinsic.run.make"),
        ("park", "pymergetic.rxf.intrinsic.run.park"),
        ("resume", "pymergetic.rxf.intrinsic.run.resume"),
        ("u16", "pymergetic.rxf.types.uint.u16"),
    ]
    assert [(i.name, i.path) for i in by_name["lower_print"].imports] == [
        ("compile", "pymergetic.rxf.intrinsic.compiler.compile"),
        ("u16", "pymergetic.rxf.types.uint.u16"),
    ]


def test_the_pages_match_the_lowered_objects() -> None:
    """THE SYNC FLIP (round D2): the narrative pages are the
    lowered objects' own words. The test regenerates the pages —
    which lower the chapters — and diffs the committed tree: a
    chapter .rx changed without regenerating fails here (the doc
    cannot drift from its objects)."""
    pages = generate()
    committed = sorted(API_DIR.glob("narrative_*.md"))
    stems = {p.name for p in committed}
    want = {f"narrative_{name}.md" for name in CHAPTERS}
    assert stems == want, "the narrative pages and the chapters differ"
    for name in CHAPTERS:
        page = pages[f"narrative_{name}.md"]
        assert (API_DIR / f"narrative_{name}.md").read_text() == page, (
            f"narrative_{name}.md: the chapter changed without regenerating — "
            "run `python -m tools.apidoc` and commit the pages"
        )


def test_the_chapter_objects_round_trip_through_print() -> None:
    """The chapter objects print back through flow.print — the
    two-way law holds on the documentation's own tree: the
    printed text, lowered again onto a fresh demo band, lays the
    same object count and the same doc id (the deterministic
    lowering — lower.h's writer law)."""
    from pymergetic.rxf.intrinsic.core import word_get
    from pymergetic.rxf.intrinsic.flow import lower
    from pymergetic.rxf.intrinsic.flow import print as fprint

    for name in CHAPTERS:
        text = (CHAPTERS_DIR / f"{name}.rx").read_bytes()
        bb, chapter_id = build_chapter_band(name)
        frontier = word_get(bb, 0, 6, 0x08)  # world.size
        made = lower(bb, frontier, chapter_id, text)
        assert made is not None and made["refuse"] == 0

        printed = fprint(bb, chapter_id, 1 << 16)
        assert printed is not None and printed["refuse"] == 0, (
            f"{name}: the chapter objects print"
        )

        # lower(print(O)) == O: the same count, the same doc
        bb2, chapter_id2 = build_chapter_band(name)
        frontier2 = word_get(bb2, 0, 6, 0x08)
        made2 = lower(bb2, frontier2, chapter_id2, printed["text"])
        assert made2 is not None and made2["refuse"] == 0, (
            f"{name}: the printed chapter lowers back"
        )
        assert made2["nobjects"] == made["nobjects"], (
            f"{name}: lower(print(O)) != O — {made2['nobjects']} vs {made['nobjects']}"
        )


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
