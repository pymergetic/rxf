"""Round V1 — the band viewer: the off-band, reader-only window.

The laws this proof holds (the owner's round text):

* OFF-BAND, READER-ONLY: the viewer lives in ``tools/viewer/`` and
  consumes the python seat binding — the same faces
  ``tests/test_rxf_band_reader.py`` drives. Nothing hangs inside
  ``src/``.
* ONE FACE, MANY READERS: the API functions import and drive
  directly here (no socket); the page assets exist non-empty and
  every endpoint the page calls is grep-pinned in serve.py — no
  drift between the page and the server.
* A PACKED IMAGE OPENS VIA THE MAGIC SCAN: the viewer opens a
  ``[seat][band]`` image the way
  ``tests/test_rxf_pack_seated.py`` proves the loader does.

Round V2 — THE DOCS BROWSE: the band's own documentation (the D2
chapters, the docstrings, the notes — all band objects) reads in
place. The graph grows the docs decoder (``docs`` entries with
anchors), serve.py grows ``/api/band/<i>/docs``, the page grows
the docs pane and the object detail's docs block — both
directions navigate: doc → anchor object, object → its docs.

Round V3 — THE ID ROUTE & THE PLACEHOLDER CHIPS: the display path
of a child whose name is absent or collides within its parent
routes by id ('<parent-path>.#<id>', the hash marks the route);
``BandFile.find_path`` answers the display paths (the name walk,
the '@' face route, the '#id' route). The placeholder mint reads
whole (P2A): the owner word flags the series member, the
register's deep view answers its series as a chip row. The pins:
every object on the seed band (8212) resolves to EXACTLY ONE
display path; the colliding fold-frame names (rv1v/rv1l) route
by id; the docs anchors resolve on the routed tree; the chips
answer (graph decode + deep view + the page's own wiring).

The sample band here is the writer path of
``tests/test_rxf_bootstrap.py`` (build_init_band): root, border,
the module tree, a Face with its Impl and a Binary — laid with
``make`` + ``band.write``, frozen with ``setup``.
"""

from __future__ import annotations

import sys
from pathlib import Path

import pytest

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path.insert(0, str(ROOT))  # tools/viewer lives at the package root
sys.path.insert(0, str(HERE))  # the test helpers

from pymergetic.rxf.intrinsic.band import save as band_save
from pymergetic.rxf.intrinsic.bootstrap import pack, setup, unpack
from pymergetic.rxf.intrinsic.core import find, word_get
from tests.test_rxf_bootstrap import build_init_band
from tools.viewer.bands import BandRegistry
from tools.viewer.graph import BandFile

VIEWER = ROOT / "tools" / "viewer"
STATIC = VIEWER / "_static"
SERVE = (VIEWER / "serve.py").read_text()

CAPS6_BORDER_WEIGHT = 0x01
CAPS6_WORLD_MINT = 0x10
CAPS6_MAGIC_VALUE = 0x80
MAGIC = 0x216A6230667872


@pytest.fixture()
def band_path(tmp_path: Path) -> Path:
    """A real small band file: root, border, module tree, Face+Impl,
    a value — the writer path of tests/test_rxf_bootstrap.py, frozen."""
    band, frontier = build_init_band()
    assert setup(band, frontier, 0x40000000) is True
    out = tmp_path / "init.band"
    out.write_bytes(bytes(band[:frontier]))
    return out


# ---- (a) the API functions, driven directly (no socket) ----


def test_the_graph_opens_and_counts_the_objects(band_path: Path) -> None:
    """The band file opens through the python seat (band.open), the
    graph walks every object and the count matches the census (the
    world.mint word never counted the S6 arch objects — they lay
    with fixed ids beside the mint's answers)."""
    band = BandFile(band_path)
    assert band.opened["world_mint"] == 7  # root, 4 modules, impl, binary
    graph = band.graph()
    # 9: the seven the mint names + the two named arch objects (S6 —
    # the band carries the arch words for the emit's name law)
    assert len(graph["objects"]) == 9
    assert graph["quirks"] == []


def test_the_paths_resolve_against_the_find_face(band_path: Path) -> None:
    """Every dotted path the graph wires resolves on the C find door
    (the core ten) — one face, many readers: the viewer's paths are
    the reader's paths."""
    band = BandFile(band_path)
    graph = band.graph()
    buf = bytearray(band.band)
    checked = 0
    for obj in graph["objects"]:
        if not obj["name"]:
            continue  # the id-only leaves hang outside the name tree
        if "@" in obj["path"]:
            # S6: the init band's named arch objects lay flat (no
            # tree links — the test's own shape; the seed hangs
            # them under pymergetic.rxf.arch): the viewer spells
            # their path name@id, find needs the tree links
            continue
        hit = find(buf, obj["path"].encode())
        assert hit == obj["off"], f"find refuses {obj['path']}"
        checked += 1
    assert checked == 4  # pymergetic.rxf.intrinsic.init (the root is unnamed)


def test_the_caps_decode_to_labeled_family_words(band_path: Path) -> None:
    """The caps bits decode to the labeled family words of the bit
    map (types/object.h): the root carries world.* + magic.value
    (band.magic.value — the docs' full name; the decode spells
    (family, field), the group implicit), the Binary carries
    code.binary.arch, the Face carries version.face.current."""
    band = BandFile(band_path)
    graph = band.graph()
    by_kind = {o["kind"]: o for o in graph["objects"]}
    root = by_kind["root"]
    root_words = {(w["family"], w["field"]): w["value"] for w in root["words"]}
    assert root_words[("world", "mint")] == 7
    assert root_words[("border", "weight")] == 255
    assert root_words[("magic", "value")] == MAGIC
    face = by_kind["face"]
    face_words = {(w["family"], w["field"]): w["value"] for w in face["words"]}
    assert face_words[("version.face", "current")] == 5  # the live Impl
    binary = by_kind["binary"]
    bin_words = {(w["family"], w["field"]): w["value"] for w in binary["words"]}
    assert bin_words[("code", "binary.arch")] == 40  # x86_64
    # the impl the bootstrap path lays carries the binary pairs
    # (code.binary.count) — the edition words come with edition.make
    impl = next(o for o in graph["objects"] if o["id"] == 5)
    impl_words = {(w["family"], w["field"]): w["value"] for w in impl["words"]}
    assert impl_words[("code", "binary.count")] == 1

    # the same words through the core door: the viewer's decode
    # cross-checks word_get — the faces tests/test_rxf_band_reader.py drives
    buf = bytearray(band.band)
    root_off = by_kind["root"]["off"]
    assert word_get(buf, root_off, 6, CAPS6_WORLD_MINT) == root_words[("world", "mint")]
    assert word_get(buf, root_off, 6, CAPS6_MAGIC_VALUE) == MAGIC
    assert word_get(buf, root_off, 6, CAPS6_BORDER_WEIGHT) == 255


def test_the_deep_view_dumps_payload_and_resolves_refs(band_path: Path) -> None:
    """The deep view answers the payload hex dump and every id word
    resolves to the object it names (identity.me → the binary
    itself, code.binary.entry → the entry word)."""
    band = BandFile(band_path)
    graph = band.graph()
    binary = next(o for o in graph["objects"] if o["kind"] == "binary")
    deep = band.deep(binary["off"])
    assert deep["raw_dump"], "the raw object bytes dump"
    me_ref = next(
        r for r in deep["refs"] if r["family"] == "identity" and r["field"] == "me"
    )
    assert me_ref["target"]["id"] == binary["id"]
    arch_ref = next(r for r in deep["refs"] if r["field"] == "binary.arch")
    assert arch_ref["label"] == "x86_64"
    # the region map the page highlights
    assert deep["regions"]["words"][0] == deep["words_start"]


def test_a_truncated_band_renders_what_parsed(band_path: Path) -> None:
    """The degrade law: a truncated tail is a quirk, not a crash —
    the objects that parse render, the rest is marked."""
    whole = band_path.read_bytes()
    cut = whole[: len(whole) - 24]  # the last object loses its tail
    truncated = band_path.with_name("truncated.band")
    truncated.write_bytes(cut)
    band = BandFile(truncated)
    graph = band.graph()
    # the band holds 9 objects (S6 added the two named arch objects
    # beside the init band's own — the walk's census); the cut
    # eats the LAST object's tail, the first 8 still parse
    assert len(graph["objects"]) < 9
    assert graph["objects"], "the head objects still parse"
    assert any("walk refused" in q or "unread" in q for q in graph["quirks"])


def test_a_file_without_a_band_refuses_with_an_error(band_path: Path) -> None:
    """A file that holds no band (no stamp, no packed image) shows up
    in the band list as refused — the page never crashes on it."""
    noise = band_path.with_name("noise.bin")
    noise.write_bytes(b"\xab" * 512)
    registry = BandRegistry([str(band_path), str(noise)])
    entries = registry.list()
    assert entries[0]["ok"] is True
    assert entries[1]["ok"] is False
    assert "no band inside" in entries[1]["error"]


# ---- (c) a packed image opens via the magic scan ----


def test_a_packed_image_opens_via_the_magic_scan(band_path: Path) -> None:
    """The packed [seat][band] image opens through the scan
    (tests/test_rxf_pack_seated.py — the law): the viewer serves the
    band behind the seat bytes, graph and all."""
    band = band_path.read_bytes()
    image = bytearray(len(band) + 64)
    image[:64] = b"\xab" * 64  # the seat bytes the loader runs
    assert pack(image, 64, band) == 64

    packed_path = band_path.with_name("packed.image")
    packed_path.write_bytes(bytes(image))
    assert unpack(image)["band_off"] == 64  # the scan answers

    viewer_band = BandFile(packed_path)
    assert viewer_band.band_off == 64
    graph = viewer_band.graph()
    # 9 objects: the init band's seven + the two named arch objects
    # (S6 — the band carries the arch words for the name law)
    assert len(graph["objects"]) == 9
    # the offsets the page shows are band-relative (behind the seat)
    assert graph["objects"][0]["off"] == 0


# ---- (b) the page assets and the endpoint pin (no drift) ----


def test_the_page_assets_exist_non_empty() -> None:
    for name in ("index.html", "viewer.js", "viewer.css"):
        path = STATIC / name
        assert path.exists(), f"{name}: the page asset"
        assert path.stat().st_size > 0, f"{name}: empty"
    html = (STATIC / "index.html").read_text()
    assert 'src="/viewer.js"' in html
    assert 'href="/viewer.css"' in html
    node = __import__("shutil", fromlist=["which"]).which("node")
    if node:  # the syntax check where node stands
        import subprocess

        done = subprocess.run(
            [node, "--check", str(STATIC / "viewer.js")],
            capture_output=True,
            text=True,
            check=False,
        )
        assert done.returncode == 0, done.stderr


def test_every_endpoint_the_page_calls_exists_in_serve() -> None:
    """The grep pin: every /api/... path viewer.js names, serve.py
    routes — no drift between the page and the server."""
    js = (STATIC / "viewer.js").read_text()
    # the page builds its URLs from the literals below; the pin
    # checks each literal against the router of serve.py
    assert '"/api/bands"' in js
    assert '"/api/band/" + i' in js
    assert '"/api/band/" + i + "/mtime"' in js
    assert '"/api/band/" + state.bi + "/object/" + o.off' in js
    # the server routes them
    assert 'parts[1] == "bands"' in SERVE
    assert "registry.list()" in SERVE
    assert "registry.open(i).graph()" in SERVE
    assert 'tail == "raw"' in SERVE
    assert "band.deep(int(parts[4]))" in SERVE
    assert 'tail == "mtime"' in SERVE
    assert "band.mtime()" in SERVE


def test_the_palette_law_holds() -> None:
    """The color law: the page css copies the canonical family
    palette of docs/specs/_static/caps.css and names the source in a
    comment; the caps-8 families (tier, placeholder — round D4) ride
    the same law; the section weights follow seed.md."""
    css = (STATIC / "viewer.css").read_text()
    assert "docs/specs/_static/caps.css" in css
    for var, hexv in (
        ("--caps-fam-type", "#3b82f6"),
        ("--caps-fam-version", "#ec4899"),
        ("--caps-fam-ring", "#818cf8"),
        ("--caps-fam-code", "#06b6d4"),
        ("--caps-fam-source", "#4f46e5"),
        ("--caps-fam-hold", "#38bdf8"),
        ("--caps-fam-border", "#0ea5e9"),
        ("--caps-fam-world", "#eab308"),
        ("--caps-fam-identity", "#14b8a6"),
        ("--caps-fam-index", "#22c55e"),
        ("--caps-fam-item", "#f59e0b"),
        ("--caps-fam-bag", "#a855f7"),
        ("--caps-fam-inherit", "#d946ef"),
        ("--caps-fam-layout", "#475569"),
        ("--caps-fam-tier", "#65a30d"),
        ("--caps-fam-placeholder", "#fb7185"),
    ):
        assert f"{var}: {hexv}" in css, f"{var} — the canonical palette"
    # the section weights (seed.md — The band of the seed; the
    # round-S3 anchors sit between core and original; round W1
    # joins the bootstrap border at 240 — the ninth swatch, a
    # cyan in the palette's style)
    for var, hexv in (
        ("--sec-bootstrap", "#22d3ee"),
        ("--sec-stdlib", "#14b8a6"),
        ("--sec-driver", "#f59e0b"),
        ("--sec-os", "#7c3aed"),
    ):
        assert f"{var}: {hexv}" in css, f"{var} — the section palette"
    assert "root 255" in css
    assert "bootstrap 240" in css
    assert "core 224" in css
    assert "stdlib 208" in css
    assert "driver 192" in css
    assert "os 184" in css
    assert "original 176" in css
    assert "state 144" in css
    assert "temp 80" in css
    assert "closing 0" in css  # round S4: the band's end border, a dark slate
    # the graph's section arithmetic answers the same nine plus the
    # closing floor — and follows the C of() door: a weight lands in
    # the section of
    # the NEXT HEAVIER border (tests/rxf_c/living_band.c proves
    # of(200) = 208 — stdlib; of(230) = 240 — bootstrap, round W1;
    # of(0) = 0 — the closing border names itself, round S4)
    from tools.viewer.graph import section_of_weight

    assert [
        section_of_weight(w) for w in (255, 240, 224, 208, 192, 184, 176, 144, 80)
    ] == [
        "root",
        "bootstrap",
        "core",
        "stdlib",
        "driver",
        "os",
        "original",
        "state",
        "temp",
    ]
    assert section_of_weight(0) == "closing"  # of(0) = 0, the round-S4 floor
    assert (
        section_of_weight(230) == "bootstrap"
    )  # of(230) = 240, the C seat's answer (round W1)
    assert section_of_weight(200) == "stdlib"  # of(200) = 208, the C seat's answer
    assert section_of_weight(190) == "driver"  # of(190) = 192, the C seat's answer
    assert section_of_weight(180) == "os"  # of(180) = 184, the C seat's answer
    assert section_of_weight(100) == "state"  # of(100) = 144, the C seat's answer
    assert section_of_weight(81) == "state"
    assert section_of_weight(1) == "temp"


def test_the_caps_families_render_whole() -> None:
    """Round D4 — THE CAPS FAMILIES RENDER WHOLE: the naming law and
    the box law, grep-pinned on every seat that spells the names.

    - THE NAMING LAW (magic): the stamp is 3-part — band.magic.value,
      magic joins border and world as a band family. The docs' pages
      carry the full name; the decode seats (graph.py, viewer.js,
      caps-tips.js) spell (family, field), the group implicit — the
      convention border/world already set.
    - THE BOX LAW (tier, placeholder): every family box on a lane
      has its colour — the tier lane class rides the selector row,
      the placeholder family carries its own palette hue; the caps-8
      boxes spell their names the way the index box does (a group box
      wraps its families: tier → code → word, alloc → placeholder →
      owner).
    """
    specs = ROOT / "docs" / "specs"
    # the naming law: the docs spell the full 3-part name, the
    # 2-part spelling is gone from every page that names the stamp
    bit_map = (specs / "architecture" / "object" / "caps" / "bit-map.md").read_text()
    assert "band.magic.value" in bit_map
    assert "magic.value" not in bit_map.replace("band.magic.value", ""), (
        "bit-map.md: the stamp never rides its 2-part spelling"
    )
    for rel in (
        "architecture/object/caps/groups.md",
        "architecture/object/caps/magic.md",
        "architecture/object/addressing/id-index.md",
    ):
        text = (specs / rel).read_text()
        assert "band.magic.value" in text, f"{rel}: the stamp is 3-part"
        assert "standalone" not in text, (
            f"{rel}: magic is a band family, never standalone"
        )
    # the caps index page names the family inside band's prose
    caps_index = (specs / "architecture" / "object" / "caps" / "index.md").read_text()
    assert "the third family of" in caps_index
    assert "standalone" not in caps_index
    # the decode seats: the (family, field) convention, the group
    # implicit — and caps 8 named on the page's static copy (P2A
    # never shipped it: tier and placeholder rendered unnamed)
    js = (STATIC / "viewer.js").read_text()
    assert '"7":"magic.value"' in js  # family.field, the group implicit
    assert (
        '"8":{"0":"index.range.low","1":"index.range.high","2":"tier.code.word","3":"placeholder.owner"}'
        in js
    )
    assert "placeholder" in js.split("var FAMS")[1].split("]")[0]
    assert "tier" in js.split("var FAMS")[1].split("]")[0]
    # the tips: the hover names the full path
    tips = (specs / "_static" / "caps-tips.js").read_text()
    assert "band.magic.value — the stamp word" in tips
    assert "alloc.placeholder.owner —" in tips
    assert "tier.code.word — the tier mark" in tips
    # the box law: the tier lane class rides the selector row, the
    # placeholder family carries its own colour and selector row
    css = (specs / "_static" / "caps.css").read_text()
    assert ".caps-lane__fam--tier, .caps-shape__tag--tier, .fam--tier" in css
    assert "--caps-fam-placeholder: #fb7185" in css
    assert (
        ".caps-lane__fam--placeholder, .caps-shape__tag--placeholder, .fam--placeholder"
        in css
    )
    # the caps-8 lane boxes: a group box wraps each family, the index
    # box's own shape (tier → code → word, alloc → placeholder → owner)
    groups_md = (specs / "architecture" / "object" / "caps" / "groups.md").read_text()
    assert "caps-lane__group--tier" in groups_md
    assert "caps-lane__group--alloc caps-lane__group--span1" in groups_md
    assert ">placeholder</div>" in groups_md
    # the caps-6 lane: magic's box sits INSIDE the band group box (the
    # whole row between the band group and the next lane's label)
    band_row = groups_md[
        groups_md.index(
            "caps-lane__group--band caps-lane__group--span8"
        ) : groups_md.index('caps-lane__label--c7">caps 7')
    ]
    assert "caps-lane__fam--magic" in band_row, "magic rides inside the band box"


def test_the_sample_builder_names_the_serve_command() -> None:
    """The real target: build_sample.py writes a band a restart can
    open (save freezes world.size), and its doc names the viewer
    command the report repeats."""
    text = (VIEWER / "build_sample.py").read_text()
    assert "tools/viewer/build_sample.py <out.band>" in text
    assert "tools/viewer/serve.py" in text
    assert "python tools/viewer/serve.py <out.band>" in text


def test_the_sample_band_paths_stay_unique(tmp_path: Path) -> None:
    """Round V3 — THE ID ROUTE: the seed band the owner opens
    (8212 objects, seed.md's own census), every one wired with a
    display path that names EXACTLY ONE object. The named tree
    keeps its name routes (the C find face resolves them — one
    face, many readers), the Impls keep their '@' face routes
    (version.impl.bind — the edition label under the Face), the
    loose objects keep their own '@id' law (the P2A tables, the
    register, the placeholders), and the children whose name is
    absent or collides within their parent route by id —
    '<parent-path>.#<id>', the hash marks the route (never a
    name collision). ROUND 22's redecl law (the tail's tv/tl
    twins beside rv1v/rv1l) made every fold-frame name unique
    within its Impl, so the id route now wires only the family's
    unnamed doc/note/temp children (3576 — LX: the stubs' children
    retired with the bridge)."""
    import collections

    from tests.test_rxf_seed_band import build_seed

    band, _offsets = build_seed()
    bb = bytearray(band)
    assert band_save(bb, len(bb)) is True
    out = tmp_path / "seed.band"
    out.write_bytes(bb)
    bandfile = BandFile(out)
    graph = bandfile.graph()
    assert graph["world"]["world_mint"] == 8212
    assert len(graph["objects"]) == 8212
    paths = [o["path"] for o in graph["objects"]]
    assert None not in paths
    # THE UNIQUENESS PIN: every object resolves to exactly one
    # display path — the round's own law
    dupes = [p for p, c in collections.Counter(paths).items() if c > 1]
    assert dupes == []
    # the id route: the unnamed family members carry the '#id'
    # route under their parent
    routed = [o for o in graph["objects"] if o.get("id_routed")]
    assert routed, "the id route wires the family's unnamed children"
    for o in routed:
        assert o["path"].endswith(f".#{o['id']}"), o["path"]
        parent_path = o["path"].rsplit(f".#{o['id']}", 1)[0]
        assert parent_path.startswith("pymergetic.rxf.selfhost."), o["path"]
    # ROUND 22 — THE FOLD FRAMES RIDE NAME ROUTES: the redecl law
    # renamed the tail's second fold pair (tv/tl beside rv1v/
    # rv1l), so every fold local is unique within its Impl and
    # the door's frame names never collide — the eight frames
    # resolve by name under their fold Impl (no id route)
    frames = [o for o in graph["objects"] if o["name"] in ("rv1v", "rv1l", "tv", "tl")]
    assert sorted(o["id"] for o in frames) == [
        3063,
        3065,
        3095,
        3097,
        3161,
        3163,
        3179,
        3181,
    ]
    for o in frames:
        assert not o.get("id_routed"), o["path"]
        assert o["route_label"] is None  # name-routed: no label to carry
        assert o["path"] in (
            f"pymergetic.rxf.selfhost.lower.{p}@Impl.{n}"
            for p in ("field_write_tail", "decl_tail")
            for n in ("rv1v", "rv1l", "tv", "tl")
        )
    # the unnamed temps/notes: the kind label rides the tooltip
    # (route_label), the path routes by id — the family's own
    # census (3576 unnamed items, probe-honest; LX: the stubs'
    # children retired)
    unnamed_routed = [o for o in routed if not o["name"]]
    assert len(unnamed_routed) == 5304
    # the Impls keep the face route: no Impl is id-routed
    assert all(not o.get("id_routed") for o in graph["objects"] if o["kind"] == "impl")
    impl = next(o for o in graph["objects"] if o["kind"] == "impl")
    assert impl["path"].endswith("@Impl")  # the face route: <face path>@Impl
    # the named tree outside the family keeps its name routes —
    # the C find face resolves every path whose segments are all
    # plain names (the '@' face route and the '#id' route are the
    # viewer's display space; the find door walks names only)
    buf = bytearray(bandfile.band)
    checked = 0
    for obj in graph["objects"]:
        if obj.get("id_routed") or not obj["name"] or obj["kind"] in ("root", "impl"):
            continue  # the root has no name; the Impls ride the face route
        if "@" in obj["path"] or "#" in obj["path"]:
            continue  # under an Impl: the face route, beyond the name walk
        hit = find(buf, obj["path"].encode())
        assert hit == obj["off"], f"find refuses {obj['path']}"
        checked += 1
    assert checked == 500  # the name tree the find face answers whole (IN: the bases grammar grows the named family)
    # (the census: the seed's named modules/Faces/values outside
    # the Impl routes — the V1 pin answered 4 on the init band,
    # the seed's own tree names 436; round 22's redecl twins
    # (tv/tl) and the grown family's named leaves join it)
    # THE '#id' ROUTE RESOLVES: find_path answers every display
    # path — the whole band self-resolves
    for obj in graph["objects"]:
        hit = bandfile.find_path(obj["path"])
        assert hit is not None, f"find_path refuses {obj['path']}"
        assert hit["off"] == obj["off"], f"find_path misroutes {obj['path']}"


def test_the_id_route_resolves_through_find_path(tmp_path: Path) -> None:
    """Round V3 — THE '#id' ROUTE RESOLVES: the viewer's find/lookup
    law answers the display paths the graph wires — a name segment
    walks the parent's children by name (the C find door's own
    walk), a '#id' segment resolves by id under its parent, an '@'
    edition segment lands on the Face's bound Impl. The refusals
    stay honest: a path the band does not spell answers None."""
    from tests.test_rxf_seed_band import build_seed

    band, _offsets = build_seed()
    bb = bytearray(band)
    assert band_save(bb, len(bb)) is True
    out = tmp_path / "seed.band"
    out.write_bytes(bb)
    bandfile = BandFile(out)
    graph = bandfile.graph()
    by_id = {o["id"]: o for o in graph["objects"] if o["id"] is not None}

    # the name route: a module path resolves
    hit = bandfile.find_path("pymergetic.rxf.intrinsic.core")
    assert hit is not None and hit["kind"] == "module"
    # the '@' face route: the make Face's bound Impl
    hit = bandfile.find_path("pymergetic.rxf.intrinsic.core.make@Impl")
    assert hit is not None and hit["kind"] == "impl"
    assert hit["path"] == "pymergetic.rxf.intrinsic.core.make@Impl"
    # the '#id' route: an unnamed child under its Impl parent
    routed = next(o for o in graph["objects"] if o.get("id_routed") and not o["name"])
    hit = bandfile.find_path(routed["path"])
    assert hit is not None and hit["off"] == routed["off"]
    # the fold frames: the rv1v members resolve to their own
    # objects (round 22: the frames ride NAME routes under their
    # fold Impl — one rv1v per Impl, unique per parent)
    for oid in (2931, 3029):
        o = by_id[oid]
        hit = bandfile.find_path(o["path"])
        assert hit is not None and hit["id"] == oid
    # the refusals: a missing name, a foreign id (the id-routed
    # child hangs under its own parent — an id under the wrong
    # parent refuses), a dangling hash
    assert bandfile.find_path("pymergetic.rxf.nope") is None
    routed_any = next(o for o in graph["objects"] if o.get("id_routed"))
    foreign = bandfile.find_path(
        f"pymergetic.rxf.intrinsic.core.make.#{routed_any['id']}"
    )
    assert foreign is None  # the routed child hangs under its own Impl, not under make
    assert bandfile.find_path("pymergetic.rxf.intrinsic.core.make.#99999") is None
    # the root's own route: 'root' names the walk's start
    hit = bandfile.find_path("root")
    assert hit is not None and hit["kind"] == "root"


def test_the_docs_anchors_resolve_on_the_routed_tree(tmp_path: Path) -> None:
    """Round V3 — THE ANCHOR LAW RE-CHECKED: the docs pane names its
    entries' anchors by path; with the id route live every parent
    path is unique, so every anchor path resolves to exactly one
    object — find_path answers every anchor, every chapter, every
    import target the entries carry. The selfhost family's doc
    entries anchor at the family's Impls (2306 of them): their
    '@Impl' paths resolve whole."""
    from tests.test_rxf_seed_band import build_seed

    band, _offsets = build_seed()
    bb = bytearray(band)
    assert band_save(bb, len(bb)) is True
    out = tmp_path / "seed.band"
    out.write_bytes(bb)
    bandfile = BandFile(out)
    graph = bandfile.graph()
    docs = graph["docs"]
    assert len(docs) > 2400  # the seed carries the selfhost's own docs
    # every anchor resolves — through the display path the entry names
    for d in docs:
        anchor = d["anchor"]
        assert anchor is not None, f"doc {d['id']} carries no anchor"
        hit = bandfile.find_path(anchor["path"])
        assert hit is not None, f"the anchor path {anchor['path']!r} does not resolve"
        assert hit["off"] == anchor["off"]
        if d["chapter"] is not None:
            ch = bandfile.find_path(d["chapter"]["path"])
            assert ch is not None, (
                f"the chapter path {d['chapter']['path']!r} does not resolve"
            )
        for imp in d["imports"]:
            if imp["target"] is not None:
                t = bandfile.find_path(imp["target"]["path"])
                assert t is not None, (
                    f"the import target {imp['target']['path']!r} does not resolve"
                )
    # the deep view's reverse block agrees: the docs bound to an
    # anchor answer the same entries (the two-way law, re-pinned)
    impl_anchor = next(
        d
        for d in docs
        if d["kind"] == "docstring" and d["anchor"]["path"].endswith("@Impl")
    )
    deep = bandfile.deep(impl_anchor["anchor"]["off"])
    assert any(dd["id"] == impl_anchor["id"] for dd in deep["docs"])


def test_the_placeholder_chips_answer(tmp_path: Path) -> None:
    """Round V3 — THE PLACEHOLDER MINT READS WHOLE (P2A's decode,
    now with a face): the band carries a CPU register (temp, id
    502 — the proof register) and its 8-placeholder series (ids
    503-510). The graph decode flags every series member
    (placeholder: true, placeholder_owner: the register's id)
    from the owner word (alloc.placeholder.owner, caps 8 bit 3),
    and the register's series reads whole from its hold words
    (hold.inst.head/count — fill.c's own law, the ids' order IS
    the series' order). The deep view answers the chips: a
    placeholder's 'owned by register' target, the register's
    series row. The page carries the chip plumbing (the JS wires
    the chip rows; the CSS carries the placeholder family's own
    hue)."""
    from tests.test_rxf_seed_band import build_seed

    band, _offsets = build_seed()
    bb = bytearray(band)
    assert band_save(bb, len(bb)) is True
    out = tmp_path / "seed.band"
    out.write_bytes(bb)
    bandfile = BandFile(out)
    graph = bandfile.graph()
    by_id = {o["id"]: o for o in graph["objects"] if o["id"] is not None}

    # the register: hold.inst.head 503, count 8 — the series reads whole
    register = by_id[502]
    assert register["kind"] == "register"
    assert register["section"] == "temp"  # the proof register rides temp
    assert [s["id"] for s in register["series"]] == list(range(503, 511))
    for s in register["series"]:
        assert s["off"] is not None, f"series member {s['id']} does not resolve"

    # every placeholder: flagged by the owner word, the bilateral law
    placeholders = [by_id[i] for i in range(503, 511)]
    for ph in placeholders:
        assert ph["placeholder"] is True
        assert ph["placeholder_owner"] == 502
        # the mini object's own words: self-closed on the ring, the
        # owner word names the register (the deep view's raw truth)
        words = {f"{w['family']}.{w['field']}": w["value"] for w in ph["words"]}
        assert words["placeholder.owner"] == 502
        # round CH: the circle words thread in MINT order (the id
        # neighbours — the series continues into the selfhost tree,
        # id 510's next is 511); the ring self-words retired with
        # the diet
        assert words["identity.prev"] == (502 if ph["id"] == 503 else ph["id"] - 1)
        assert words["identity.next"] == ph["id"] + 1
        assert "ring.inst.prev" not in words and "ring.inst.next" not in words
        assert not ph["placeholder"] or ph["kind"] == "placeholder"
    # nothing outside the series carries the flag
    flagged = [o for o in graph["objects"] if o.get("placeholder")]
    assert [o["id"] for o in flagged] == list(range(503, 511))

    # the deep view: the placeholder's chip answers the owner
    ph = by_id[503]
    deep = bandfile.deep(ph["off"])
    assert deep["placeholder"] is True
    assert deep["placeholder_owner"] == 502
    assert deep["placeholder_owner_target"]["off"] == register["off"]
    assert deep["placeholder_owner_target"]["path"] == register["path"]
    # the register's deep view: the series chip row
    deep_reg = bandfile.deep(register["off"])
    assert [s["id"] for s in deep_reg["series"]] == list(range(503, 511))
    assert all(s["off"] == by_id[s["id"]]["off"] for s in deep_reg["series"])

    # the page plumbing: the chips wire in the JS, the CSS carries
    # the placeholder family's hue (the canonical palette)
    js = (STATIC / "viewer.js").read_text()
    assert "placeholder — owned by register " in js  # the chip's own words
    assert "placeholder-owner-chip" in js and "series-chip" in js
    assert "d.placeholder" in js and "d.series" in js  # the deep view drives the chips
    assert "o.placeholder" in js  # the tag rides the graph's flag
    assert '"placeholder-tag"' in js  # the row's kind tag
    css = (STATIC / "viewer.css").read_text()
    assert ".placeholder-owner-chip, .series-chip" in css
    assert ".placeholder-tag" in css
    assert (
        "rgba(251,113,133" in css
    )  # the placeholder family's hue (--caps-fam-placeholder #fb7185)


def test_the_tree_sidebar_shows_the_id_route() -> None:
    """Round V3 — THE TREE SIDEBAR: an id-routed child shows the id
    where the name would be (the '#id · label' spelling), the page
    wiring pinned — the tree label reads the route flag, the CSS
    carries the route's own class."""
    js = (STATIC / "viewer.js").read_text()
    assert "o.id_routed" in js  # the flag drives the label
    assert '"#" + o.id' in js  # the id where the name would be
    assert "route_label" in js  # the label the route replaced rides the tooltip
    assert '"tree-label"' in js
    css = (STATIC / "viewer.css").read_text()
    assert ".tree-label.id-routed" in css


def test_the_tree_adopts_not_a_membership_reference(tmp_path: Path) -> None:
    """Round C2 — the membership law (credit.md): the seed's team
    core (pymergetic.rxf.actors.teams.core) carries tree.bag.head
    489 + count 1 naming rouven's author Face, but rouven's
    link.parent names the AUTHORS module — the bag entry is a
    MEMBERSHIP REFERENCE, never a tree child. The tree pane shows
    rouven exactly ONCE (under authors); the team's deep view
    answers with the members chip row (a clickable target naming
    rouven)."""
    from tests.test_rxf_seed_band import build_seed

    band, _offsets = build_seed()
    bb = bytearray(band)
    assert band_save(bb, len(bb)) is True
    out = tmp_path / "seed.band"
    out.write_bytes(bb)
    bandfile = BandFile(out)
    graph = bandfile.graph()
    by_id = {o["id"]: o for o in graph["objects"] if o["id"] is not None}
    rouven = by_id[489]
    assert rouven["path"] == "pymergetic.rxf.actors.authors.rouven"
    # the tree shows rouven exactly ONCE — the authors module's own child
    adopters = [o["id"] for o in graph["objects"] if 489 in (o.get("children") or [])]
    assert adopters == [487], "the tree adopts rouven once (under authors)"
    # the team core: the reference rides members, never children
    team_core = by_id[490]
    assert team_core["path"] == "pymergetic.rxf.actors.teams.core"
    assert team_core["children"] == []
    assert team_core["members"] == [489]
    # the deep view's members chip answers — clickable, the same
    # target the tree shows once
    deep = bandfile.deep(team_core["off"])
    assert len(deep["members"]) == 1
    assert (
        deep["members"][0]["target"]["path"] == "pymergetic.rxf.actors.authors.rouven"
    )
    assert deep["members"][0]["target"]["off"] == rouven["off"]


def test_the_sample_band_names_the_eight_sections(tmp_path: Path) -> None:
    """Rounds B1/S2/S3/W1/S4: the seed sample's nine borders wire the
    ten sections (seed.md — The band of the seed): the root alone,
    the bootstrap section (round W1: the boot chain's minimal
    closure behind the 240 border), the core catalog (the round-S2
    borders module closes it), the three S3 anchors (stdlib, driver,
    os — empty sections, reserved room), the original binaries, the
    empty state, the temp section (round S4: the temp border OPENS
    it, the section ships empty), and the closing border (round
    S4: weight 0, reserve 0, the walk's last object — its own
    section name, opening nothing) — the same names the border
    weights spell (the C of() arithmetic)."""
    import collections

    from tests.test_rxf_seed_band import build_seed

    band, _offsets = build_seed()
    bb = bytearray(band)
    assert band_save(bb, len(bb)) is True
    out = tmp_path / "seed.band"
    out.write_bytes(bb)
    graph = BandFile(out).graph()
    sections = collections.Counter(o["section"] for o in graph["objects"])
    # round P2A: every section that owns content carries its own
    # index table (one more object per section), and temp holds the
    # placeholder mint's proof objects (the register + its series)
    assert sections["root"] == 2  # the root itself + its section table (P2A)
    assert (
        sections["bootstrap"] == 165
    )  # the border + the boot chain's 163 + the section table (P2A)
    assert sections["core"] == 233  # the border + the catalog (+ the LX doors' 12) + the section table (P2A)
    # ROUND 21/22/LX/IN — the stdlib anchor filled: the border + the
    # selfhost tree (7) + the family the floor door lowers (7673 —
    # IN: the bases grammar grew the sources; the census re-pinned)
    # + the section table (P2A)
    assert sections["stdlib"] == 1 + 7 + 7673 + 1
    assert sections["driver"] == 2  # the S3 anchor: the border + its table (P2A)
    assert sections["os"] == 2  # the S3 anchor: the border + its table (P2A)
    assert (
        sections["original"] == 113
    )  # the border + the binaries (+ the LX doors' nine) + the section table (P2A)
    assert sections["state"] == 2  # the state border + its table (P2A)
    assert (
        sections["temp"] == 10
    )  # the temp border + the register + the 8 placeholders (P2A)
    assert (
        sections["closing"] == 1
    )  # round S4: the closing border, the walk's LAST object
    # the borders themselves name their sections (the weights of seed.md)
    borders = {
        o["name"]: o["section"] for o in graph["objects"] if o["kind"] == "border"
    }
    assert borders == {
        "bootstrap": "bootstrap",
        "core": "core",
        "stdlib": "stdlib",
        "driver": "driver",
        "os": "os",
        "original": "original",
        "state": "state",
        "temp": "temp",
        "closing": "closing",
    }
    # round S2 — the borders hang under the borders module in the name
    # tree (parent word), their sections unchanged (byte order is
    # not identity): the tree pane reads link.parent, so the borders
    # show under the module node automatically. Round W1: the
    # bootstrap border (492) hangs under the module too, its place
    # in the BAND (first of its section) unchanged by the tree.
    by_id = {o["id"]: o for o in graph["objects"]}
    for name, oid in (
        ("bootstrap", 492),
        ("core", 478),
        ("stdlib", 479),
        ("driver", 480),
        ("os", 481),
        ("original", 482),
        ("state", 483),
        ("temp", 484),
        ("closing", 493),
    ):
        assert by_id[oid]["parent"] == 485
        assert by_id[oid]["path"] == f"pymergetic.rxf.borders.{name}"
    borders_mod = by_id[485]
    assert borders_mod["kind"] == "module"
    assert borders_mod["path"] == "pymergetic.rxf.borders"
    assert (
        by_id[485]["children"] == [492, 478, 479, 480, 481, 482, 483, 484, 493]
    )  # the bag in walk order (W1: the bootstrap border leads, S4: the closing border closes)
    # world.end names the last border (groups.md — the world words):
    # round S4 — the closing border, the band's end object
    assert graph["world"]["world_end"] == 493


def test_s5_the_arch_tint_rides_the_type_not_the_kind(tmp_path: Path) -> None:
    """Round S5 — THE ARCH KIND FLATTENS: the three arch leaves
    (x86_64 40, aarch64 41, wasm32 42) carry kind "module" in the
    band (the bag words spell it — the bytes never moved); the
    arch COLOR and the architecture TAG ride the graph's own
    detection: type.face resolving to the arch Face
    (pymergetic.rxf.types.arch), the seed's leaves reached through
    the arch tree the compiler resolves (pymergetic.rxf.arch). The
    page tints them as architecture; no kind string says "arch"."""
    from tests.test_rxf_seed_band import build_seed

    band, _offsets = build_seed()
    bb = bytearray(band)
    assert band_save(bb, len(bb)) is True
    out = tmp_path / "seed.band"
    out.write_bytes(bb)
    graph = BandFile(out).graph()
    by_id = {o["id"]: o for o in graph["objects"] if o["id"] is not None}

    # exactly the three arch leaves tag — no more, no less
    tagged = sorted(o["id"] for o in graph["objects"] if o.get("arch"))
    assert tagged == [40, 41, 42]
    names = {40: "x86_64", 41: "aarch64", 42: "wasm32"}
    for oid in (40, 41, 42):
        assert by_id[oid]["kind"] == "module"  # the band's own words spell the kind
        assert by_id[oid]["path"] == f"pymergetic.rxf.arch.{names[oid]}"
        assert by_id[oid]["arch"] is True

    # the arch Face itself (the type axis) does NOT tag — it is
    # the TYPE, not an instance of itself; the arch module tags
    # only through its leaves
    assert by_id[7]["path"] == "pymergetic.rxf.types.arch"
    assert not by_id[7].get("arch")
    assert by_id[39]["path"] == "pymergetic.rxf.arch"
    assert not by_id[39].get("arch")

    # the page plumbing: the tint constant, the legend swatch and
    # the tag chip exist; no kind string says "arch"
    js = (STATIC / "viewer.js").read_text()
    assert "ARCH_COLOR" in js and '"architecture"' in js
    assert "o.arch" in js  # the detection flag drives the tint
    css = (STATIC / "viewer.css").read_text()
    assert "--arch" in css and "architecture" in css


def test_the_lz4_sample_seals_the_fat_payloads(tmp_path: Path) -> None:
    """Rounds S1/K1 (intrinsics.md — Compression): build_sample
    seals the fat Source/Header payloads — the DEFAULT (no flag)
    rides the DEFLATE law (magic RXFDFLT_, the raw RFC 1951
    stream), ``--lz4`` rides the LZ4 law (magic RXFLZ4__). Both
    samples open as bytes, quirks clean, and every sealed payload
    unseals back to the SAME original bytes through the C doors
    (the compressor is never a second implementation)."""
    import collections

    from tools.viewer.build_sample import DEFLATE_MAGIC, LZ4_MAGIC, Seal, sealed_is
    from tools.viewer.build_sample import main as build_main

    # the default sample (the owner's law: deflate, no flag)
    dfl_path = tmp_path / "deflate.band"
    assert build_main([str(dfl_path)]) == 0
    # the lz4 sample (the S1 seal, kept)
    lz4_path = tmp_path / "lz4.band"
    assert build_main(["--lz4", str(lz4_path)]) == 0
    assert lz4_path.stat().st_size > dfl_path.stat().st_size, (
        "deflate carries the sources denser than lz4: the default sample is smaller"
    )

    dfl = BandFile(dfl_path)
    lz4 = BandFile(lz4_path)
    dg = dfl.graph()
    lg = lz4.graph()
    assert lg["quirks"] == []  # the viewer reads sealed bytes as bytes
    assert (
        len(lg["objects"]) == 8212
    )  # rounds W1/S4/P2A/21: the borders, the tables, the register + series, the selfhost family join the seed
    lby = {o["id"]: o for o in lg["objects"]}

    # the code objects (the Sources and Headers — the kind filter
    # walks the graph's own objects): every fat payload rides
    # sealed under ITS OWN law, and both laws unseal to the same
    # original bytes
    seal = Seal()
    try:
        dfl_count = 0
        lz4_count = 0
        for o in dg["objects"]:
            if o.get("kind") not in ("source", "header"):
                continue
            do = o
            lo = lby[o["id"]]
            d0, d1 = do["regions"]["payload"]
            l0, l1 = lo["regions"]["payload"]
            d_payload = bytes(dfl.band[do["off"] + d0 : do["off"] + d1])
            l_payload = bytes(lz4.band[lo["off"] + l0 : lo["off"] + l1])
            if sealed_is(d_payload):
                dfl_count += 1
                assert d_payload[:8] == DEFLATE_MAGIC
            if sealed_is(l_payload):
                lz4_count += 1
                assert l_payload[:8] == LZ4_MAGIC
            # both laws open to the same original bytes
            assert seal.unseal(d_payload) == seal.unseal(l_payload), (
                f"payload {o['id']}: the two laws answer different originals"
            )
        assert (
            dfl_count > 60
        )  # the fat payloads seal (the seed ships 112 source/header pairs)
        assert lz4_count > 60  # the same law's honest count (the two
        # laws' save-nothing cutoffs differ: LZ4's cheaper stream
        # seals payloads deflate's header does not pay for)
    finally:
        seal.close()

    # the sections survive the seal: the borders wire the same nine
    # plus the closing floor (rounds W1/S4: the bootstrap section
    # joins between root and core; the closing border ends the band)
    sections = collections.Counter(o["section"] for o in lg["objects"])
    assert (
        sections["bootstrap"] == 165
        and sections["core"] == 233
        and sections["original"] == 113
    )
    # round 21/22/IN: the stdlib anchor carries the selfhost (the
    # tree + the family — the IN census); driver and os stay
    # the empty anchors
    assert (
        sections["stdlib"] == 7682 and sections["driver"] == 2 and sections["os"] == 2
    )
    assert sections["closing"] == 1  # round S4: the band's end object


# ---------------------------------------------------------------------------
# round V2 — the docs browse: the band's documentation reads in place
# ---------------------------------------------------------------------------


@pytest.fixture()
def chapter_band(tmp_path: Path) -> tuple[Path, dict]:
    """A real chapter band: the D2 path (lower_chapters builds the
    demo band of one narrative chapter — the seed plus the docs
    tree, the chapter lowered onto it), written to disk the way
    serve.py would open it. Answers (the path, the lowering's
    answer dict — the doc id rides it; ids follow the mint, never
    a position)."""
    from pymergetic.rxf.intrinsic.flow import lower
    from tools.apidoc.lower_chapters import CHAPTERS_DIR, build_chapter_band

    bb, chapter_id = build_chapter_band("open_a_band")
    frontier = word_get(bb, 0, 6, 0x08)  # world.size: where the save froze
    text = (CHAPTERS_DIR / "open_a_band.rx").read_bytes()
    made = lower(bb, frontier, chapter_id, text)
    assert made is not None and made["refuse"] == 0
    assert band_save(bb, made["frontier"]) is True
    out = tmp_path / "chapter.band"
    out.write_bytes(bytes(bb[: made["frontier"]]))
    return out, dict(made)


def test_the_docs_decoder_answers_chapters_and_notes(
    chapter_band: tuple[Path, dict],
) -> None:
    """The graph's docs entries: the chapter's intro docstring, its
    notes in bag order, the const's docstring bound to the const
    — every entry with its anchor, its chapter, its import links.
    The ids resolve by CONTENT (the lowering's doc_id answer), never
    by mint position — the mint moves with the seed."""
    path, made = chapter_band
    graph = BandFile(path).graph()
    # ROUND 21 — the band carries TWO doc families: the seed's own
    # (the selfhost sources' docstrings and ## notes — the family
    # the floor door lowered) and the chapter's. The pins below
    # read the CHAPTER's entries (the anchor names the chapter
    # module); the selfhost's entries answer their own anchors
    docs = [
        d
        for d in graph["docs"]
        if (d.get("chapter") or {})
        .get("path", "")
        .startswith("pymergetic.rxf.docs.api.")
    ]
    assert docs, "the chapter band carries docs entries"
    kinds = [d["kind"] for d in docs]
    assert "docstring" in kinds and "note" in kinds

    # the intro docstring: anchored to the chapter module, the
    # chapter field agrees, the text is the docstring's own prose
    intro = next(d for d in docs if d["id"] == made["doc_id"])
    assert intro["kind"] == "docstring"
    assert intro["anchor"]["path"] == "pymergetic.rxf.docs.api.open_a_band"
    assert intro["chapter"]["path"] == "pymergetic.rxf.docs.api.open_a_band"
    assert intro["text"].startswith("Opening a band: the reader's first door.")

    # the notes: bag order, all anchored to the chapter module —
    # one note object per ## line (language.md's note law: every
    # ## line is ONE note child; the page joins them into
    # sections — the viewer shows the objects as they lay)
    notes = [d for d in docs if d["kind"] == "note"]
    assert len(notes) == 27  # the chapter's ## lines in bag order
    assert notes[0]["text"] == "The magic first:"
    for n in notes:
        assert n["anchor"]["path"] == "pymergetic.rxf.docs.api.open_a_band"

    # the const's docstring binds to the CONST (the pending-const
    # law: the doc follows the value child in the module's bag)
    const_doc = next(
        d
        for d in docs
        if d["kind"] == "docstring"
        and d["anchor"]["path"].endswith(".BORDER_WEIGHT_ROOT")
    )
    assert const_doc["text"] == "The weight word of the root border (groups.md)."

    # the chapter's door links ride the entries (the import
    # children's type.face targets — refers, never a copy)
    imports = intro["imports"]
    assert [(i["name"], i["target"]["path"]) for i in imports] == [
        ("open", "pymergetic.rxf.intrinsic.band.open"),
        ("walk", "pymergetic.rxf.intrinsic.band.walk"),
        ("u16", "pymergetic.rxf.types.uint.u16"),
        ("BORDER_WEIGHT_ROOT", "pymergetic.rxf.types.uint.u16"),
    ]


def test_the_docs_anchors_resolve_both_ways(chapter_band: tuple[Path, dict]) -> None:
    """Doc → anchor object and object → its docs: the anchor id the
    entry carries opens the object's deep view, and the deep view's
    docs block names the entry back (the two-way law)."""
    path, made = chapter_band
    band = BandFile(path)
    graph = band.graph()
    # ROUND 21 — the docs list carries the seed's own selfhost
    # entries beside the chapter's; the chapter's are the ones the
    # anchor law reads (the chapter module's own children)
    docs = [
        d
        for d in graph["docs"]
        if (d.get("chapter") or {})
        .get("path", "")
        .startswith("pymergetic.rxf.docs.api.")
    ]
    intro = next(d for d in docs if d["id"] == made["doc_id"])

    # doc -> anchor: the anchor resolves through the deep view
    deep = band.deep(intro["anchor"]["off"])
    assert deep["path"] == intro["anchor"]["path"]
    # anchor -> docs: the chapter module's docs block names the
    # intro, the notes, the const doc — every entry it anchors
    bound = deep["docs"]
    assert any(d["id"] == intro["id"] for d in bound)
    notes = [d for d in docs if d["kind"] == "note"]
    assert all(any(d["id"] == n["id"] for d in bound) for n in notes)

    # the reverse direction through an IMPORTED door: band.open's
    # deep view lists the chapter's docs (the type.face anchor)
    open_face = next(
        o for o in graph["objects"] if o["path"] == "pymergetic.rxf.intrinsic.band.open"
    )
    door_docs = band.deep(open_face["off"])["docs"]
    assert door_docs, "the door's docs block names the chapters that import it"
    assert all(
        d["chapter"]["path"] == "pymergetic.rxf.docs.api.open_a_band" for d in door_docs
    )

    # the const answers back too: its deep view names its docstring
    const = next(o for o in graph["objects"] if o["name"] == "BORDER_WEIGHT_ROOT")
    const_docs = band.deep(const["off"])["docs"]
    assert len(const_docs) == 1
    assert const_docs[0]["text"] == "The weight word of the root border (groups.md)."


def test_a_sealed_doc_entry_unseals(tmp_path: Path) -> None:
    """A sealed doc payload (the seal law: magic + original len +
    the law's stream) unseals in the docs entry — the chip names
    the law, the text is the original bytes (the floor's own
    compress doors, never a second implementation)."""
    from pymergetic.rxf.intrinsic.band import write as band_write
    from pymergetic.rxf.intrinsic.core import make
    from tools.viewer.build_sample import Seal

    # the caps bits (types/object.h)
    C2_ME = 0x01
    C2_INDEX_SIZE = 0x10
    C2_INDEX_COUNT = 0x20
    C3_BAG_HEAD = 0x01
    C3_BAG_COUNT = 0x02
    C3_ITEM_PREV = 0x04
    C3_ITEM_NEXT = 0x08
    C3_LINK_PARENT = 0x10
    C6_BORDER_WEIGHT = 0x01
    C6_WORLD_OFFSET = 0x04
    C6_WORLD_SIZE = 0x08
    C6_WORLD_MINT = 0x10
    C6_MAGIC = 0x80

    intro = (
        "Opening a band: the reader's first door.\n\n"
        "Every RXF program starts the same way: bytes arrive, and "
        "the first question is whether those bytes are a band. A "
        "band is self-describing: its root object stands at the very "
        "start, and the root carries a magic stamp. This chapter "
        "walks a library user through the opening sequence — the "
        "doors of the band cluster in their natural order — and "
        "names the C, C++ and python faces of each step."
    ).encode()

    seal = Seal()
    try:
        sealed = seal.seal(intro, "lz4")
        assert len(sealed) < len(intro), "the seal pays for itself"
        band = bytearray(8192)
        frontier = 0
        root = make(
            {
                "words": [
                    (2, C2_ME, 0),
                    (2, C2_INDEX_SIZE, 8),
                    (2, C2_INDEX_COUNT, 0),
                    (3, C3_BAG_HEAD, 1),
                    (3, C3_BAG_COUNT, 1),
                    (6, C6_BORDER_WEIGHT, 255),
                    (6, C6_WORLD_OFFSET, 0),
                    (6, C6_WORLD_MINT, 2),
                    (6, C6_WORLD_SIZE, 0),
                    (6, C6_MAGIC, 0x216A6230667872),
                ],
                "payload": b"\x00" * (8 * 16),
                "payload_long": True,
            }
        )
        _, frontier = band_write(band, frontier, root)
        # S6: the named arch object — the setup resolves the id 40
        # to this object's NAME
        _, frontier = band_write(
            band, frontier, make({"name": b"x86_64", "words": [(2, C2_ME, 40)]})
        )
        _, frontier = band_write(
            band,
            frontier,
            make(
                {
                    "words": [
                        (2, C2_ME, 1),
                        (3, C3_ITEM_PREV, 1),
                        (3, C3_ITEM_NEXT, 1),
                        (3, C3_LINK_PARENT, 0),
                        (3, C3_BAG_HEAD, 2),
                        (3, C3_BAG_COUNT, 1),
                    ],
                    "name": b"docs",
                }
            ),
        )
        _, frontier = band_write(
            band,
            frontier,
            make(
                {
                    "words": [
                        (2, C2_ME, 2),
                        (3, C3_ITEM_PREV, 2),
                        (3, C3_ITEM_NEXT, 2),
                        (3, C3_LINK_PARENT, 1),
                    ],
                    "name": b"doc",
                    "payload": sealed,
                    "payload_long": True,
                }
            ),
        )
        assert setup(band, frontier, 0x40000000) is True
        out = tmp_path / "sealed_doc.band"
        out.write_bytes(bytes(band[:frontier]))

        docs = BandFile(out).graph()["docs"]
        assert len(docs) == 1
        d = docs[0]
        assert d["kind"] == "docstring"
        assert d["sealed"]["law"] == "lz4"
        assert d["sealed"]["sealed_len"] == len(sealed)
        assert d["sealed"]["original_len"] == len(intro)
        assert d["text"] == intro.decode()  # UNSEALED — the original bytes
    finally:
        seal.close()


def test_the_docs_endpoint_answers(tmp_path: Path) -> None:
    """The wiring pin: serve.py routes /api/band/<i>/docs (the
    pane's fetch), the page calls it by that literal, and the
    endpoint's answer is the graph's docs entries — no drift
    between the page, the server and the decoder."""
    # the endpoint routes (the grep pin — the V1 law extended)
    assert 'tail == "docs"' in SERVE
    assert 'band.graph()["docs"]' in SERVE
    # the page asks for the pane's data through the graph (the
    # docs ride the graph JSON the page already fetched — the
    # endpoint exists for the direct browse)
    js = (STATIC / "viewer.js").read_text()
    assert "g.docs" in js  # the graph fetch carries the entries
    assert '"/api/band/" + i + "/mtime"' in js  # the V1 pins hold

    # the endpoint's answer shape: the registry's band graph docs
    # are the same list (driven directly — one face, many readers)
    import json
    import urllib.request
    from http.server import ThreadingHTTPServer

    # build a tiny band with one doc (the same writer path as above)
    from pymergetic.rxf.intrinsic.band import write as band_write
    from pymergetic.rxf.intrinsic.core import make
    from tools.viewer.serve import make_handler

    C2_ME = 0x01
    C3_BAG_HEAD = 0x01
    C3_BAG_COUNT = 0x02
    C3_ITEM_PREV = 0x04
    C3_ITEM_NEXT = 0x08
    C3_LINK_PARENT = 0x10
    C6_BORDER_WEIGHT = 0x01
    C6_WORLD_OFFSET = 0x04
    C6_WORLD_SIZE = 0x08
    C6_WORLD_MINT = 0x10
    C6_MAGIC = 0x80

    band = bytearray(4096)
    frontier = 0
    root = make(
        {
            "words": [
                (2, C2_ME, 0),
                (2, 0x10, 8),
                (2, 0x20, 0),
                (3, C3_BAG_HEAD, 1),
                (3, C3_BAG_COUNT, 1),
                (6, C6_BORDER_WEIGHT, 255),
                (6, C6_WORLD_OFFSET, 0),
                (6, C6_WORLD_MINT, 2),
                (6, C6_WORLD_SIZE, 0),
                (6, C6_MAGIC, 0x216A6230667872),
            ],
            "payload": b"\x00" * (8 * 16),
            "payload_long": True,
        }
    )
    _, frontier = band_write(band, frontier, root)
    # S6: the named arch object — the setup resolves the id 40
    # to this object's NAME
    _, frontier = band_write(
        band, frontier, make({"name": b"x86_64", "words": [(2, C2_ME, 40)]})
    )
    _, frontier = band_write(
        band,
        frontier,
        make(
            {
                "words": [
                    (2, C2_ME, 1),
                    (3, C3_ITEM_PREV, 1),
                    (3, C3_ITEM_NEXT, 1),
                    (3, C3_LINK_PARENT, 0),
                    (3, C3_BAG_HEAD, 2),
                    (3, C3_BAG_COUNT, 1),
                ],
                "name": b"docs",
            }
        ),
    )
    _, frontier = band_write(
        band,
        frontier,
        make(
            {
                "words": [
                    (2, C2_ME, 2),
                    (3, C3_ITEM_PREV, 2),
                    (3, C3_ITEM_NEXT, 2),
                    (3, C3_LINK_PARENT, 1),
                ],
                "name": b"doc",
                "payload": b"The sealed-payload-free doc text.",
                "payload_long": True,
            }
        ),
    )
    assert setup(band, frontier, 0x40000000) is True
    band_path = tmp_path / "tiny.band"
    band_path.write_bytes(bytes(band[:frontier]))

    registry = BandRegistry([str(band_path)])
    handler = make_handler(registry)
    server = ThreadingHTTPServer(("127.0.0.1", 0), handler)
    port = server.server_address[1]
    import threading

    thread = threading.Thread(target=server.serve_forever, daemon=True)
    thread.start()
    try:
        with urllib.request.urlopen(f"http://127.0.0.1:{port}/api/band/0/docs") as r:
            ans = json.loads(r.read())
        assert set(ans.keys()) == {"docs"}
        assert len(ans["docs"]) == 1
        assert ans["docs"][0]["kind"] == "docstring"
        assert ans["docs"][0]["text"] == "The sealed-payload-free doc text."
        # the graph endpoint carries the same entries (the page's path)
        with urllib.request.urlopen(f"http://127.0.0.1:{port}/api/band/0") as r:
            graph = json.loads(r.read())
        assert [d["id"] for d in graph["docs"]] == [d["id"] for d in ans["docs"]]
    finally:
        server.shutdown()
        server.server_close()


def test_the_docs_pane_assets_and_the_reverse_block() -> None:
    """The page's docs surface: the pane's DOM ids the JS wires
    (docsPane, docsList, docsbtn, docsClose), the object detail's
    docs block reads the deep view's docs field, and the CSS
    carries the pane's classes — no drift between the three."""
    html = (STATIC / "index.html").read_text()
    for needle in ('id="docsPane"', 'id="docsList"', 'id="docsbtn"', 'id="docsClose"'):
        assert needle in html, f"{needle}: the docs pane's DOM"
    js = (STATIC / "viewer.js").read_text()
    assert "renderDocs" in js
    assert "openDoc" in js
    assert "d.docs && d.docs.length" in js  # the reverse block in renderDeep
    css = (STATIC / "viewer.css").read_text()
    for cls in (".docs-pane", ".doc-row", ".doc-chip", ".doctext"):
        assert cls in css, f"{cls}: the docs pane's style"


def test_the_seed_band_carries_no_docs(tmp_path: Path) -> None:
    """ROUND 21 retires the old premise (the seed carried no
    documentation objects): the seed band now carries the
    selfhost's OWN docs — the family the floor door lowered spells
    its docstrings and ## notes as band objects, every entry
    anchored inside the selfhost tree. The empty-state law keeps
    its proof on a hand-built bare band (the pane shows its empty
    state, never a guess)."""
    from tests.test_rxf_seed_band import build_seed

    band, _offsets = build_seed()
    bb = bytearray(band)
    assert band_save(bb, len(bb)) is True
    out = tmp_path / "seed.band"
    out.write_bytes(bb)
    docs = BandFile(out).graph()["docs"]
    # the seed's docs are the selfhost's own: every entry's
    # chapter/anchor names the selfhost tree
    assert docs, "round 21: the seed carries the selfhost's docs"
    for d in docs:
        stem = (d.get("chapter") or d.get("anchor") or {}).get("path", "")
        assert stem.startswith("pymergetic.rxf.selfhost."), (
            f"the seed's doc {d['id']} anchors outside the selfhost: {stem}"
        )

    # the empty-state law on a bare band: no doc children, the
    # pane answers an empty list
    from pymergetic.rxf.intrinsic.core import make as core_make

    root = core_make(
        {
            "words": [
                (2, 0x01, 0),
                (2, 0x10, 4),
                (2, 0x20, 0),
                (3, 0x01, 0),
                (3, 0x02, 0),
                (6, 0x01, 255),
                (6, 0x10, 1),
                (6, 0x08, 0),
                (6, 0x80, 0x216A6230667872),
            ],
            "payload": b"\x00" * (4 * 16),
            "payload_long": True,
        }
    )
    bare = bytearray(4096)
    bare[: len(root)] = root
    bare_path = tmp_path / "bare.band"
    bare_path.write_bytes(bare)
    assert BandFile(bare_path).graph()["docs"] == []
