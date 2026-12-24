"""Round C1 — the authorship axis: actors, teams, and the credit lists.

THE LAW (docs/specs/architecture/object/addressing/credit.md):

- an AUTHOR is a Face + Impl (versionable like every type); a TEAM
  is an object whose BAG holds the members (the tree's nesting
  law — never inherit).
- a work's credits ride as the LIST seat of ``access.control.list``
  (caps 3 bit 5): the word names a credit object, a child under
  the work, whose payload is the pair list — a count word, then
  (actor, role) pairs, 16 bytes each (the pair-list law of
  bit-map.md, the same shape ``inherit.bases`` produces).
- ATTRIBUTION IS NOT AUTHORIZATION: the credits say who made the
  work; they grant no rights, and no door consults them to allow
  anything.

THE SEED HOLDS THE ACTORS (round C1): the seed's tree joins
``pymergetic.rxf.actors.authors.rouven`` (Face + Impl) and
``pymergetic.rxf.actors.teams.core`` (the team module whose bag
names rouven's Face) — the seed builder lays them like every
named object. Round C2 spells the plural: a module that holds
MANY is plural — authors, teams; the ids stay the mint's own
answers. Round C2's membership law: the team's bag entry is a
REFERENCE (rouven's link.parent names the authors module), never
a tree adoption — the tree shows rouven once, the team's deep
view carries the members chip row. THE WORKS' CREDITS ride the
demo band
(``tools/apidoc/credit_band.py``: the seed plus two credited work
modules, laid with the floor's own doors
``make``/``band.write``/``save``): the garden works carry the list
word from birth and credit children naming the seed's own actors.
The round trip holds: the band saves, opens, walks and ``find``
resolves every actor path.
"""

from __future__ import annotations

import sys
from pathlib import Path

import pytest

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
for extra in (str(ROOT / "tools"),):
    if extra not in sys.path:
        sys.path.insert(0, extra)

from pymergetic.rxf.intrinsic.band import open as band_open
from pymergetic.rxf.intrinsic.band import save as band_save
from pymergetic.rxf.intrinsic.band import walk as band_walk
from pymergetic.rxf.intrinsic.core import bytes_get, find, word_get
from pymergetic.rxf.intrinsic.index import lookup
from tools.apidoc.credit_band import (
    C3_ACL,
    C3_BAG_COUNT,
    C3_BAG_HEAD,
    C4_FACE_CURRENT,
    C4_IMPL_BIND,
    ROLE_AUTHOR,
    Actors,
    build_credit_band,
    credits_of,
)

C2_ME = 0x01


@pytest.fixture()
def credit_band() -> tuple[bytearray, Actors]:
    """The credit band: the seed plus the actors tree, saved."""
    bb, actors = build_credit_band()
    return bytearray(bb), actors


def test_the_actor_faces_resolve_by_find(credit_band: tuple[bytearray, Actors]) -> None:
    """identity.md's name law: the actors hang in the tree by their
    names and resolve by find — pymergetic.rxf.actors.authors.rouven
    and pymergetic.rxf.actors.teams.core are addressable objects."""
    bb, actors = credit_band
    for path, want_id in (
        (b"pymergetic.rxf.actors", None),
        (b"pymergetic.rxf.actors.authors", None),
        (b"pymergetic.rxf.actors.authors.rouven", actors.author_face),
        (b"pymergetic.rxf.actors.teams", None),
        (b"pymergetic.rxf.actors.teams.core", actors.team_face),
    ):
        off = find(bb, path)
        assert off is not None, f"{path.decode()} does not resolve"
        if want_id is not None:
            assert word_get(bb, off, 2, C2_ME) == want_id
            assert lookup(bb, want_id) == off, "find and lookup agree"


def test_the_author_is_a_face_and_impl(credit_band: tuple[bytearray, Actors]) -> None:
    """An author is versionable like every type: the Face keeps the
    name, the first-edition Impl binds back, the Face names the live
    edition — the same version words every Face carries."""
    bb, actors = credit_band
    face_off = lookup(bb, actors.author_face)
    assert face_off is not None
    assert word_get(bb, face_off, 4, C4_FACE_CURRENT) == actors.author_impl
    impl_off = lookup(bb, actors.author_impl)
    assert impl_off is not None
    assert word_get(bb, impl_off, 4, C4_IMPL_BIND) == actors.author_face


def test_the_team_bag_holds_the_members(credit_band: tuple[bytearray, Actors]) -> None:
    """The nesting law: a team's members ride its BAG — the team's
    head/count words name rouven's Face the way a module's bag
    names its doors. Never inherit: no base pair, no inherit word
    on the member. The membership is a REFERENCE (round C2): the
    member's own link.parent names its tree home (the authors
    module), and the bag only names him."""
    bb, actors = credit_band
    team_off = lookup(bb, actors.team_face)
    assert team_off is not None
    head = word_get(bb, team_off, 3, C3_BAG_HEAD)
    count = word_get(bb, team_off, 3, C3_BAG_COUNT)
    assert head == actors.author_face, "the team's bag holds rouven's Face"
    assert count == 1
    # the member carries NO inherit pair — a Face in a bag, the
    # module law; its link.parent names its own tree home (the
    # authors module), never the team (round C2's membership law)
    member_off = lookup(bb, actors.author_face)
    assert member_off is not None
    from tools.viewer.graph import layout_read

    lay = layout_read(bytes(bb), member_off)
    assert lay["words"].get((3, 0x40)) is None, "no inherit.bases on the member"
    assert lay["words"].get((3, 0x80)) is None, "no inherit.reverse on the member"


def test_a_credits_payload_names_the_actor_and_the_role(
    credit_band: tuple[bytearray, Actors],
) -> None:
    """The pair list: the credit object's payload holds a count word,
    then (actor, role) pairs — 16 bytes each, the actor id first,
    the role word second (bit-map.md's pair-list law, the same
    shape inherit.bases produces)."""
    bb, actors = credit_band
    garden_off = find(bb, b"pymergetic.rxf.actors.garden")
    assert garden_off is not None, "the credited work hangs in the tree"
    # the list seat names the credit object
    assert word_get(bb, garden_off, 3, C3_ACL) == actors.credit
    credit_off = lookup(bb, actors.credit)
    assert credit_off is not None
    raw = bytes_get(bb, credit_off, 0)
    assert raw is not None and len(raw) >= 24
    count = int.from_bytes(raw[:8], "little")
    assert count == 1
    actor = int.from_bytes(raw[8:16], "little")
    role = int.from_bytes(raw[16:24], "little")
    assert actor == actors.author_face, "the pair names rouven's Face"
    assert role == ROLE_AUTHOR, "the role word spells author"
    # the reader path answers the same pair
    assert credits_of(bb, garden_off) == [(actors.author_face, ROLE_AUTHOR)]


def test_the_round_trip_survives_save_open_walk(
    credit_band: tuple[bytearray, Actors],
) -> None:
    """The round trip: the credit band saves (the pairs follow the
    walk), opens (the world words answer), walks whole (every
    object gate to gate), and every actor path still resolves
    after the freeze — the credits are band truth, born with the
    objects and still there when the band is a file."""
    bb, actors = credit_band
    world_size = word_get(bb, 0, 6, 0x08)
    assert world_size is not None and world_size > 0
    opened = band_open(bb)
    assert isinstance(opened, dict)
    assert opened["world_size"] == world_size
    steps = band_walk(bb, world_size)
    assert isinstance(steps, list)
    # the seed's census (round 21/LX: 6008 — the selfhost family
    # joins the stdlib section, the writer's stubs retired with the
    # bridge and the lay doors joined the tree; rounds S4/P2A
    # before it) + the demo band's two works + their two credits
    seed_count = 6008
    assert len(steps) == seed_count + 4
    for path in (
        b"pymergetic.rxf.actors.authors.rouven",
        b"pymergetic.rxf.actors.teams.core",
        b"pymergetic.rxf.actors.garden",
        b"pymergetic.rxf.actors.teams.garden",
    ):
        assert find(bb, path) is not None, f"{path.decode()} survives the freeze"
    # the credits still resolve end to end
    team_garden_off = find(bb, b"pymergetic.rxf.actors.teams.garden")
    assert team_garden_off is not None
    assert credits_of(bb, team_garden_off) == [(actors.team_face, ROLE_AUTHOR)]


def test_the_edition_pin_names_the_impl(credit_band: tuple[bytearray, Actors]) -> None:
    """credit.md's edition law: a credit may pin the actor's EDITION —
    the pair's actor word names the Impl (rouven@V1) instead of the
    Face; the Impl's bind walks up to the Face when the name is
    asked. The proof lays a pinned credit on the live band: a fresh
    credit object whose pair names the author's Impl."""
    from pymergetic.rxf.intrinsic.index import mint
    from tools.apidoc.credit_band import _credit

    bb, actors = credit_band
    frontier = word_get(bb, 0, 6, 0x08)
    bb.extend(b"\x00" * 4096)
    pinned_id = mint(bb)
    garden_off = find(bb, b"pymergetic.rxf.actors.garden")
    assert garden_off is not None
    _off, frontier = _credit(
        bb, frontier, pinned_id, actors.author_face, [(actors.author_impl, ROLE_AUTHOR)]
    )
    assert word_set_ok(bb, garden_off, 3, C3_ACL, pinned_id)
    assert band_save(bb, frontier) is True
    pairs = credits_of(bb, garden_off)
    assert pairs == [(actors.author_impl, ROLE_AUTHOR)], (
        "the pinned pair names the Impl — the edition is part of the credit"
    )
    # the Impl resolves, and its bind walks up to the Face
    impl_off = lookup(bb, actors.author_impl)
    assert impl_off is not None
    assert word_get(bb, impl_off, 4, C4_IMPL_BIND) == actors.author_face


def word_set_ok(bb: bytearray, off: int, caps_k: int, bit: int, value: int) -> bool:
    """word_set through the door (the test stays on the faces)."""
    from pymergetic.rxf.intrinsic.core import word_set

    return bool(word_set(bb, off, caps_k, bit, value))


# ---------------------------------------------------------------------------
# the viewer's credits block (the detail pane)


def test_the_viewer_deep_view_resolves_the_credits(tmp_path: Path) -> None:
    """The viewer's CREDITS block: the deep view of a credited work
    resolves the pairs — the actor as a clickable target (name,
    path, offset), the role as the image's word ('author'), a
    dangling credit rendered as the quirk it is. The graph side
    (the tree pane) shows the actors module automatically: the
    parent-word law."""
    from tools.viewer.graph import BandFile

    bb, _actors = build_credit_band()
    out = tmp_path / "credit.band"
    # the file ships the frozen band (world.size bytes); the room the
    # builder reserved behind the frontier is scratch, not the band
    out.write_bytes(bytes(bb[: word_get(bb, 0, 6, 0x08)]))
    band = BandFile(out)
    graph = band.graph()
    assert graph["quirks"] == []
    # the actors show in the tree: rxf's bag grew the actors module
    # (the parent-word law — the seed holds the actors now)
    by_id = {o["id"]: o for o in graph["objects"] if o["id"] is not None}
    rxf = next(o for o in graph["objects"] if o["path"] == "pymergetic.rxf")
    kids = [by_id[c]["path"] for c in rxf.get("children", []) if c in by_id]
    assert "pymergetic.rxf.actors" in kids, (
        "the actors module hangs in the tree (the parent-word law)"
    )
    garden_obj = next(
        o for o in graph["objects"] if o["path"] == "pymergetic.rxf.actors.garden"
    )
    deep = band.deep(garden_obj["off"])
    assert deep["credits"], "the deep view carries the credits block"
    chip = deep["credits"][0]
    assert chip["actor_name"] == "rouven"
    assert chip["role_word"] == "author"
    assert chip["target"]["path"] == "pymergetic.rxf.actors.authors.rouven"
    # the team garden: its credit names the team (the chip 'core')
    team_garden = next(
        o for o in graph["objects"] if o["path"] == "pymergetic.rxf.actors.teams.garden"
    )
    team_deep = band.deep(team_garden["off"])
    assert team_deep["credits"][0]["actor_name"] == "core"
    assert team_deep["credits"][0]["role_word"] == "author"
    # an uncredited work answers no credits — the block is not padding
    seed_obj = next(o for o in graph["objects"] if o["path"] == "pymergetic.rxf.types")
    assert band.deep(seed_obj["off"])["credits"] is None


def test_the_viewer_page_pins_the_credits_block() -> None:
    """The grep pin (the viewer test's own law): the page renders the
    credits block — the h3, the chips, the jump — and the deep view
    carries them; no drift between the page and the server."""
    static = ROOT / "tools" / "viewer" / "_static"
    js = (static / "viewer.js").read_text()
    assert '"credits"' in js
    assert '"credits"' in js and "credit-chip" in js
    assert 'el("h3", null, "credits")' in js
    css = (static / "viewer.css").read_text()
    assert ".dcredits" in css
    assert ".credit-chip" in css
    serve = (ROOT / "tools" / "viewer" / "serve.py").read_text()
    assert "band.deep(int(parts[4]))" in serve, "the deep view serves the credits"


# ---------------------------------------------------------------------------
# round C2 — the membership: a bag entry is a reference, never an adoption
# ---------------------------------------------------------------------------


def test_the_tree_shows_rouven_once(credit_band: tuple[bytearray, Actors]) -> None:
    """Round C2's membership law (credit.md): the team's bag names
    rouven's Face, but rouven's link.parent names the AUTHORS
    module — the bag entry is a MEMBERSHIP REFERENCE, not a tree
    child. The words on the band say it: the member's parent is
    its own home, and the team's bag only points."""
    from pymergetic.rxf.intrinsic.core import word_get as wg

    bb, actors = credit_band
    member_off = lookup(bb, actors.author_face)
    assert member_off is not None
    team_off = lookup(bb, actors.team_face)
    assert team_off is not None
    authors_off = find(bb, b"pymergetic.rxf.actors.authors")
    assert authors_off is not None
    authors_id = wg(bb, authors_off, 2, C2_ME)
    # the member's own parent names the authors module (487), not the team
    assert wg(bb, member_off, 3, 0x10) == authors_id, (
        "rouven's link.parent names the authors module — his tree home"
    )
    # the team's bag names him anyway (the reference): head + count
    assert wg(bb, team_off, 3, C3_BAG_HEAD) == actors.author_face
    assert wg(bb, team_off, 3, C3_BAG_COUNT) == 1


def test_the_viewer_tree_adopts_only_its_own(tmp_path: Path) -> None:
    """The viewer's tree pane under the membership law: rouven shows
    EXACTLY ONCE (under authors); the team's deep view carries the
    members chip row (a clickable target naming rouven's Face) —
    the bag entry renders as a reference, never a duplicate
    child. The mirror test: the tree and the chip name the same
    member."""
    from tools.viewer.graph import BandFile

    bb, _actors = build_credit_band()
    out = tmp_path / "credit.band"
    out.write_bytes(bytes(bb[: word_get(bb, 0, 6, 0x08)]))
    band = BandFile(out)
    graph = band.graph()
    assert graph["quirks"] == []
    by_id = {o["id"]: o for o in graph["objects"] if o["id"] is not None}
    rouven = next(o for o in graph["objects"] if o["name"] == "rouven")
    # the tree shows rouven exactly ONCE: only the authors module's
    # children name him
    adopters = [
        o["id"]
        for o in graph["objects"]
        if rouven["id"] in (o.get("children") or [])
    ]
    assert adopters == [487], "the tree adopts rouven once (under authors)"
    # the team core (490): no children, the members carry the reference
    team_core = by_id[490]
    assert team_core["children"] == [], "the team adopts no member as a child"
    assert team_core["members"] == [rouven["id"]], "the team's bag names rouven"
    # the deep view: the members chip answers — clickable, naming
    # rouven's Face (the same target the tree shows once)
    deep = band.deep(team_core["off"])
    assert len(deep["members"]) == 1
    chip = deep["members"][0]
    assert chip["id"] == rouven["id"]
    assert chip["target"]["path"] == "pymergetic.rxf.actors.authors.rouven"
    assert chip["target"]["off"] == rouven["off"]


def test_the_viewer_page_pins_the_members_block() -> None:
    """The page pin (the no-drift law): the deep view renders the
    members block — the h3, the chip row, the jump — and the css
    carries the chip's own class (the docs chips' geometry, the
    bag family's colour)."""
    static = ROOT / "tools" / "viewer" / "_static"
    js = (static / "viewer.js").read_text()
    assert 'd.members && d.members.length' in js  # the members block in renderDeep
    assert '"member-chip"' in js
    assert '"members — " + fmt(d.members.length)' in js
    css = (static / "viewer.css").read_text()
    assert ".member-chip" in css
    assert ".member-chip:hover" in css


def test_the_plural_law_spells_the_tree(credit_band: tuple[bytearray, Actors]) -> None:
    """Round C2's plural law: a module that holds MANY is plural —
    the actors tree names its clusters authors and teams. Same
    objects, same ids, same counts (a rename, not a re-layout):
    the paths answer find, the ids answer lookup, and the team's
    bag still names rouven's Face id."""
    bb, actors = credit_band
    # the paths resolve (find) — the plural spelling
    for path, want_id in (
        (b"pymergetic.rxf.actors.authors", 487),
        (b"pymergetic.rxf.actors.authors.rouven", actors.author_face),
        (b"pymergetic.rxf.actors.teams", 488),
        (b"pymergetic.rxf.actors.teams.core", actors.team_face),
    ):
        off = find(bb, path)
        assert off is not None, f"{path.decode()} does not resolve"
        got = word_get(bb, off, 2, C2_ME)
        assert got == want_id, f"{path.decode()}: id {got}, want {want_id}"
        assert lookup(bb, want_id) == off
    # the singular spelling is gone — the tree speaks the plural
    assert find(bb, b"pymergetic.rxf.actors.author.rouven") is None
    assert find(bb, b"pymergetic.rxf.actors.team.core") is None
    # the ids stay the mint's own answers (a rename, not a re-layout)
    assert actors.author_face == 489
    assert actors.author_impl == 491
    assert actors.team_face == 490
