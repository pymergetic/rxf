"""The credit band: a work's credits laid with the floor's doors (C1).

THE LAW (docs/specs/architecture/object/addressing/credit.md): an
AUTHOR is a Face + Impl (versionable like every type); a TEAM is an
object whose BAG holds the members (the tree's nesting law, like a
module — never inherit). A work's credits ride as the LIST seat of
``access.control.list`` (caps 3 bit 5): the word names a credit
object, a child under the work, whose payload is the pair list — a
count word, then (actor, role) pairs, 16 bytes each, the same
pair-list law ``inherit.bases`` follows. An edition-pinned credit
names the actor's Impl instead of its Face (the pair carries
(impl-id, role) — the bind walks up to the Face).

ATTRIBUTION IS NOT AUTHORIZATION: the credits say who made the work;
they grant no rights, and no door consults them to allow anything.

THE ACTORS LIVE IN THE SEED (round C1): the seed's tree holds
``pymergetic.rxf.actors.authors.rouven`` (Face + Impl) and
``pymergetic.rxf.actors.teams.core`` (the team module whose bag
names rouven's Face) — the seed builder lays them like every named
object. THIS module lays the WORKS' credits on top: two fresh works
(minted modules beside the seed), each carrying the list word from
birth and a credit child naming the seed's own actors. The credits
prove on a band built with the floor's own doors
(``make``/``band.write``/``save``), read back with the reader doors.
"""

from __future__ import annotations

import sys
from dataclasses import dataclass
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tests"))

from pymergetic.rxf.intrinsic.band import save as band_save
from pymergetic.rxf.intrinsic.band import write as band_write
from pymergetic.rxf.intrinsic.core import find, make, word_get, word_set
from pymergetic.rxf.intrinsic.index import mint

# the caps bits (types/object.h)
C2_ME = 0x01
C3_BAG_HEAD = 0x01
C3_BAG_COUNT = 0x02
C3_ITEM_PREV = 0x04
C3_ITEM_NEXT = 0x08
C3_LINK_PARENT = 0x10
C3_ACL = 0x20  # access.control.list — the list seat (acl.md)
C4_FACE_HEAD = 0x01
C4_FACE_COUNT = 0x02
C4_FACE_CURRENT = 0x04
C4_IMPL_PREV = 0x08
C4_IMPL_NEXT = 0x10
C4_IMPL_BIND = 0x20

# the role words of this image (credit.md): a pair's second word —
# the image's own small vocabulary, a word, not an id
ROLE_AUTHOR = 1
ROLE_MAINTAINER = 2

MODULE_FACE = 6  # pymergetic.rxf.types.module — every module object's type.face


@dataclass
class Actors:
    """The ids the credits resolve: the seed's actor objects and the
    two credit objects this builder lays under its works."""

    author_face: int
    author_impl: int
    team_face: int
    credit: int  # the credit object under the garden work (rouven — author)
    team_credit: int  # the credit object under the team garden (the team — author)


def _module(
    bb: bytearray, frontier: int, oid: int, name: bytes, parent: int
) -> tuple[int, int]:
    """Lay one empty module object — the me/item/link/bag words and
    the list seat (the acl word rides from birth: a word this
    builder's own objects carry, filled when the work's credit
    lands). Answers (offset, new frontier)."""
    obj = make(
        {
            "words": [
                (2, C2_ME, oid),
                (3, C3_ITEM_PREV, oid),
                (3, C3_ITEM_NEXT, oid),
                (3, C3_LINK_PARENT, parent),
                (3, C3_BAG_HEAD, 0),
                (3, C3_BAG_COUNT, 0),
                (3, C3_ACL, 0),
            ],
            "name": name,
        }
    )
    ans = band_write(bb, frontier, obj)
    assert ans is not None, "the module does not lay: no room"
    off, frontier = ans
    return off, frontier


def _credit(
    bb: bytearray, frontier: int, oid: int, parent: int, pairs: list[tuple[int, int]]
) -> tuple[int, int]:
    """Lay one credit object: a child of the work, the pair list as
    its payload — the count word, then (actor, role) pairs, 16 bytes
    each (credit.md — the pair-list law)."""
    payload = bytearray()
    payload.extend(len(pairs).to_bytes(8, "little"))
    for actor, role in pairs:
        payload.extend(int(actor).to_bytes(8, "little"))
        payload.extend(int(role).to_bytes(8, "little"))
    obj = make(
        {
            "words": [
                (2, C2_ME, oid),
                (3, C3_ITEM_PREV, oid),
                (3, C3_ITEM_NEXT, oid),
                (3, C3_LINK_PARENT, parent),
            ],
            "name": b"credit",
            "payload": bytes(payload),
            "payload_long": True,
        }
    )
    ans = band_write(bb, frontier, obj)
    assert ans is not None, "the credit does not lay: no room"
    off, frontier = ans
    return off, frontier


def _hang_child(
    bb: bytearray,
    parent_off: int,
    child: int,
    child_off: int,
    prev_last: int | None,
    frontier: int,
) -> None:
    """Hang a child LAST in the parent's bag: the head/count wiring
    and the item ring — a closed ring (the seed's law): last.next →
    the child, the child's prev/next → last/head, head.prev → the
    child. An empty bag takes the child as its head, the ring
    closing on itself. The pairs the child's own lookup needs are
    re-saved first (a minted id resolves only after a save)."""
    from pymergetic.rxf.intrinsic.index import lookup

    assert band_save(bb, frontier) is True, "the pairs know the fresh child"
    assert child_off == lookup(bb, child)
    head = word_get(bb, parent_off, 3, C3_BAG_HEAD)
    count = word_get(bb, parent_off, 3, C3_BAG_COUNT)
    if not head or not count:
        assert word_set(bb, parent_off, 3, C3_BAG_HEAD, child) is True
        assert word_set(bb, parent_off, 3, C3_BAG_COUNT, 1) is True
        assert word_set(bb, child_off, 3, C3_ITEM_PREV, child) is True
        assert word_set(bb, child_off, 3, C3_ITEM_NEXT, child) is True
        return
    last = prev_last if prev_last is not None else _last_of_ring(bb, parent_off)
    assert last is not None, "the splice needs the ring's last child"
    last_off = lookup(bb, last)
    assert last_off is not None
    assert word_set(bb, last_off, 3, C3_ITEM_NEXT, child) is True
    assert word_set(bb, child_off, 3, C3_ITEM_PREV, last) is True
    assert word_set(bb, child_off, 3, C3_ITEM_NEXT, head) is True
    head_off = lookup(bb, head)
    assert word_set(bb, head_off, 3, C3_ITEM_PREV, child) is True
    assert word_set(bb, parent_off, 3, C3_BAG_COUNT, count + 1) is True


def _last_of_ring(bb: bytearray, module_off: int) -> int | None:
    """The last child id of a bag (the item.next walk), None when
    empty. The seed's rings stay CLOSED (head.prev names the last):
    the walk still follows item.next until it hands the head back —
    the honest walk, never a trust of head.prev."""
    head = word_get(bb, module_off, 3, C3_BAG_HEAD)
    count = word_get(bb, module_off, 3, C3_BAG_COUNT)
    if head == 0 or count == 0:
        return None
    from pymergetic.rxf.intrinsic.index import lookup

    cur = head
    for _ in range(count):
        nxt = word_get(bb, lookup(bb, cur), 3, C3_ITEM_NEXT)
        if nxt == head:
            return cur
        cur = nxt
    return None


def build_credit_band() -> tuple[bytearray, Actors]:
    """The credit band: the seed (its actors already in the tree)
    plus two credited works, laid with the floor's own doors.

    The seed holds the actors (round C1):
    ``pymergetic.rxf.actors.authors.rouven`` (Face + Impl) and
    ``pymergetic.rxf.actors.teams.core`` (the team module whose bag
    names rouven's Face). THIS builder lays the WORKS:

    - ``pymergetic.rxf.actors.garden`` — a fresh work module under
      the actors module, carrying the list word from birth; its
      credit child names rouven (author)
    - ``pymergetic.rxf.actors.teams.garden`` — a fresh work module
      under the teams module; its credit child names the team
      module itself (author — the team as the actor)
    """
    from tests.test_rxf_seed_band import build_seed

    band, _offsets = build_seed()
    bb = bytearray(band)
    assert band_save(bb, len(bb)) is True
    frontier = len(bb)
    bb.extend(b"\x00" * 65536)  # the works' room behind the frontier

    from pymergetic.rxf.intrinsic.index import lookup

    # the seed's actors — find resolves them (the identity law)
    author_off = find(bb, b"pymergetic.rxf.actors.authors.rouven")
    assert author_off is not None, "the seed holds rouven's Face"
    author_face = word_get(bb, author_off, 2, C2_ME)
    author_impl = word_get(bb, author_off, 4, C4_FACE_CURRENT)
    team_off = find(bb, b"pymergetic.rxf.actors.teams.core")
    assert team_off is not None, "the seed holds the core team"
    team_face = word_get(bb, team_off, 2, C2_ME)
    actors_off = find(bb, b"pymergetic.rxf.actors")
    assert actors_off is not None
    actors_id = word_get(bb, actors_off, 2, C2_ME)
    team_mod_off = find(bb, b"pymergetic.rxf.actors.teams")
    assert team_mod_off is not None
    team_mod_id = word_get(bb, team_mod_off, 2, C2_ME)

    # the garden — a work under the actors module, credited to rouven
    garden_id = mint(bb)
    garden_off, frontier = _module(bb, frontier, garden_id, b"garden", actors_id)
    _hang_child(bb, actors_off, garden_id, garden_off, None, frontier)
    credit_id = mint(bb)
    _credit_off, frontier = _credit(
        bb, frontier, credit_id, garden_id, [(author_face, ROLE_AUTHOR)]
    )
    assert word_set(bb, garden_off, 3, C3_ACL, credit_id) is True

    # the team's garden — a work under the teams module, credited to the team
    team_garden_id = mint(bb)
    team_garden_off, frontier = _module(
        bb, frontier, team_garden_id, b"garden", team_mod_id
    )
    _hang_child(bb, team_mod_off, team_garden_id, team_garden_off, None, frontier)
    team_credit_id = mint(bb)
    _team_credit_off, frontier = _credit(
        bb, frontier, team_credit_id, team_garden_id, [(team_face, ROLE_AUTHOR)]
    )
    assert word_set(bb, team_garden_off, 3, C3_ACL, team_credit_id) is True

    assert band_save(bb, frontier) is True
    assert lookup(bb, credit_id) is not None
    assert lookup(bb, team_credit_id) is not None
    return bb, Actors(
        author_face=author_face,
        author_impl=author_impl,
        team_face=team_face,
        credit=credit_id,
        team_credit=team_credit_id,
    )


def credits_of(bb: bytearray, work_off: int) -> list[tuple[int, int]] | None:
    """The (actor, role) pairs a work's credit object holds — None
    when the work carries no list word. The reader path of the
    credit law: the word names the credit object, the credit
    object's payload holds the pairs."""
    from pymergetic.rxf.intrinsic.core import bytes_get, word_get
    from pymergetic.rxf.intrinsic.index import lookup

    credit_id = word_get(bb, work_off, 3, C3_ACL)
    if credit_id is None:
        return None
    credit_off = lookup(bb, credit_id)
    if credit_off is None:
        return None
    raw = bytes_get(bb, credit_off, 0)  # payload bytes
    if raw is None or len(raw) < 8:
        return None
    count = int.from_bytes(raw[:8], "little")
    pairs: list[tuple[int, int]] = []
    for i in range(count):
        at = 8 + 16 * i
        actor = int.from_bytes(raw[at : at + 8], "little")
        role = int.from_bytes(raw[at + 8 : at + 16], "little")
        pairs.append((actor, role))
    return pairs
