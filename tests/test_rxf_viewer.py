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
    graph walks every object and the count matches world.mint."""
    band = BandFile(band_path)
    assert band.opened["world_mint"] == 7  # root, 4 modules, impl, binary
    graph = band.graph()
    assert len(graph["objects"]) == 7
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
        hit = find(buf, obj["path"].encode())
        assert hit == obj["off"], f"find refuses {obj['path']}"
        checked += 1
    assert checked == 4  # pymergetic.rxf.intrinsic.init (the root is unnamed)


def test_the_caps_decode_to_labeled_family_words(band_path: Path) -> None:
    """The caps bits decode to the labeled family words of the bit
    map (types/object.h): the root carries world.* + magic.value,
    the Binary carries code.binary.arch, the Face carries
    version.face.current."""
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
    me_ref = next(r for r in deep["refs"] if r["family"] == "identity" and r["field"] == "me")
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
    assert len(graph["objects"]) < 7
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
    assert len(graph["objects"]) == 7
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
    comment; the section weights follow seed.md."""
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
    # the graph's section arithmetic answers the same nine — and
    # follows the C of() door: a weight lands in the section of
    # the NEXT HEAVIER border (tests/rxf_c/living_band.c proves
    # of(200) = 208 — stdlib; of(230) = 240 — bootstrap, round W1)
    from tools.viewer.graph import section_of_weight

    assert [section_of_weight(w) for w in (255, 240, 224, 208, 192, 184, 176, 144, 80)] == [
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
    assert section_of_weight(230) == "bootstrap"  # of(230) = 240, the C seat's answer (round W1)
    assert section_of_weight(200) == "stdlib"  # of(200) = 208, the C seat's answer
    assert section_of_weight(190) == "driver"  # of(190) = 192, the C seat's answer
    assert section_of_weight(180) == "os"  # of(180) = 184, the C seat's answer
    assert section_of_weight(100) == "state"  # of(100) = 144, the C seat's answer
    assert section_of_weight(81) == "state"
    assert section_of_weight(1) == "temp"


def test_the_sample_builder_names_the_serve_command() -> None:
    """The real target: build_sample.py writes a band a restart can
    open (save freezes world.size), and its doc names the viewer
    command the report repeats."""
    text = (VIEWER / "build_sample.py").read_text()
    assert "tools/viewer/build_sample.py <out.band>" in text
    assert "tools/viewer/serve.py" in text
    assert "python tools/viewer/serve.py <out.band>" in text


def test_the_sample_band_paths_stay_unique(tmp_path: Path) -> None:
    """The seed band the owner opens: 493 objects (round W1: the
    bootstrap border joins the seed — the count follows
    seed.md's own census, never a position), every one wired
    with a display path, and no two objects share a path — the
    seed hangs 72 unnamed Impls under the root, so the viewer
    routes each Impl through its bound Face (version.impl.bind)
    instead of colliding on ``root.Impl``."""
    import collections

    from tests.test_rxf_seed_band import build_seed

    band, _offsets = build_seed()
    bb = bytearray(band)
    assert band_save(bb, len(bb)) is True
    out = tmp_path / "seed.band"
    out.write_bytes(bb)
    graph = BandFile(out).graph()
    assert graph["world"]["world_mint"] == 493
    assert len(graph["objects"]) == 493
    paths = [o["path"] for o in graph["objects"]]
    assert None not in paths
    dupes = [p for p, c in collections.Counter(paths).items() if c > 1]
    assert dupes == []
    impl = next(o for o in graph["objects"] if o["kind"] == "impl")
    assert impl["path"].endswith("@Impl")  # the face route: <face path>@Impl


def test_the_sample_band_names_the_eight_sections(tmp_path: Path) -> None:
    """Rounds B1/S2/S3/W1: the seed sample's eight borders wire the
    nine sections (seed.md — The band of the seed): the root alone,
    the bootstrap section (round W1: the boot chain's minimal
    closure behind the 240 border), the core catalog (the round-S2
    borders module closes it), the three S3 anchors (stdlib, driver,
    os — empty sections, reserved room), the original binaries, the
    empty state, the closing temp border — the same names the border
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
    assert sections["root"] == 1  # the root itself
    assert sections["bootstrap"] == 164  # round W1: the bootstrap border + the boot chain's 163 objects
    assert sections["core"] == 220  # the core border + the catalog the bootstrap section did not take
    assert sections["stdlib"] == 1  # the S3 anchor: the border alone, the section ships empty
    assert sections["driver"] == 1  # the S3 anchor: the border alone, the section ships empty
    assert sections["os"] == 1  # the S3 anchor: the border alone, the section ships empty
    assert sections["original"] == 103  # the original border + the binaries the bootstrap section did not take
    assert sections["state"] == 1  # the state border: the section ships empty
    assert sections["temp"] == 1  # the closing temp border
    # the borders themselves name their sections (the weights of seed.md)
    borders = {o["name"]: o["section"] for o in graph["objects"] if o["kind"] == "border"}
    assert borders == {
        "bootstrap": "bootstrap",
        "core": "core",
        "stdlib": "stdlib",
        "driver": "driver",
        "os": "os",
        "original": "original",
        "state": "state",
        "temp": "temp",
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
    ):
        assert by_id[oid]["parent"] == 485
        assert by_id[oid]["path"] == f"pymergetic.rxf.borders.{name}"
    borders_mod = by_id[485]
    assert borders_mod["kind"] == "module"
    assert borders_mod["path"] == "pymergetic.rxf.borders"
    assert by_id[485]["children"] == [492, 478, 479, 480, 481, 482, 483, 484]  # the bag in walk order (W1: the bootstrap border leads)
    # world.end names the last border (groups.md — the world words)
    assert graph["world"]["world_end"] == 484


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
    assert len(lg["objects"]) == 493  # round W1: the bootstrap border joins the seed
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
        assert dfl_count > 60  # the fat payloads seal (the seed ships 112 source/header pairs)
        assert lz4_count > 60  # the same law's honest count (the two
        # laws' save-nothing cutoffs differ: LZ4's cheaper stream
        # seals payloads deflate's header does not pay for)
    finally:
        seal.close()

    # the sections survive the seal: the borders wire the same nine
    # (round W1: the bootstrap section joins between root and core)
    sections = collections.Counter(o["section"] for o in lg["objects"])
    assert sections["bootstrap"] == 164 and sections["core"] == 220 and sections["original"] == 103
    assert sections["stdlib"] == 1 and sections["driver"] == 1 and sections["os"] == 1
