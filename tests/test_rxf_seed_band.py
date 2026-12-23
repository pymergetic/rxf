"""The seed band: the docs' tree as a real band.

The seed is the first RXF image (docs/specs/architecture/seed.md):
511 objects in walk order — the name tree (root, modules, Faces),
the Impls (the scalar ones carry layout.width), the Sources and
Headers (the floor's OWN texts — 40 units and 40 headers ship as
payloads), the Binaries (the placeholder signatures this round;
the floor's own compiler emits the real bytes in the self-host
round), the nine section borders (bootstrap 240, core 224,
stdlib 208, driver 192, os 184, original 176, state 144, temp 80
and the round-S4 closing border at weight 0 — the band's last
object, reserve 0 — rounds S1/B1/S3/W1/S4)
and the borders module that
holds them in the name tree (round S2 — the borders hang under
pymergetic.rxf.borders, their byte positions unchanged: each
stays the first object of its section; round S3 anchors stdlib,
driver, os between core and original — EMPTY sections, reserved
room, no re-bordering later; round W1 joins the bootstrap border
between root and core — the weight boundary: the boot chain's
minimal closure rides the 240 section, the tree/call/type laws
proven on every band the writer answers), the round-C1 actors
(the authorship axis — credit.md: the actors/authors/teams
modules, the team core module, the author Face and its
first-edition Impl), the round-P2A PER-SECTION INDEX TABLES
(id-index.md — one alloc object per section border carrying its
section's ids and the caps-8 range words), and the round-P2A
PLACEHOLDER MINT'S PROOF OBJECTS (id-index.md — one CPU register
and its 8-placeholder series in temp).

The builder lays every object with the tree words (bag/item/link
rings from the parent links), the version words (head/current
from the info fields), the code words on the Impls (source.text,
binary pairs after the last word), the layout words on the scalar
Impls (layout.width, caps 5), the border words (weight, caps 6 —
the extension byte), and proves the answer with the
floor's own reader: open finds the stamp, walk counts 511, find
resolves pymergetic.rxf.intrinsic.core.measure to its id, lookup
answers every id, the source of measure reads back as its own
unit's bytes.
"""

from __future__ import annotations

import re
from collections.abc import Callable
from pathlib import Path

import pytest

from pymergetic.rxf.intrinsic.band import open as band_open
from pymergetic.rxf.intrinsic.band import save as band_save
from pymergetic.rxf.intrinsic.band import walk as band_walk
from pymergetic.rxf.intrinsic.core import bytes_get, find, word_get
from pymergetic.rxf.intrinsic.index import lookup
from pymergetic.rxf.tools.writer.seed import (
    LAY_RANK,
    binary_bytes_of,
    check_weight_laws,
    header_bytes_of,
    parse_info,
    parse_seed,
    section_of,
    section_weight_of,
    source_bytes_of,
)

# the caps bits (types/object.h)
C2_ME = 0x01
C3_BAG_HEAD = 0x01
C3_BAG_COUNT = 0x02
C3_ITEM_PREV = 0x04
C3_ITEM_NEXT = 0x08
C3_LINK_PARENT = 0x10
C4_FACE_HEAD = 0x01
C4_FACE_COUNT = 0x02
C4_FACE_CURRENT = 0x04
C4_IMPL_PREV = 0x08
C4_IMPL_NEXT = 0x10
C4_IMPL_BIND = 0x20
C4_HOLD_INST_HEAD = 0x40
C4_HOLD_INST_COUNT = 0x80
C5_LAYOUT_WIDTH = 0x04  # types/object.h CAPS5_LAYOUT_WIDTH (language.md — the layout caps family)
C5_RING_INST_PREV = 0x01
C5_RING_INST_NEXT = 0x02
C6_BORDER_WEIGHT = 0x01
C6_BORDER_RESERVE = 0x02
C6_WORLD_END = 0x40
C6_WORLD_MINT = 0x10
C6_WORLD_SIZE = 0x08
C6_MAGIC = 0x80
C7_SOURCE_TEXT = 0x01
C7_INCLUDE_COUNT = 0x02
C7_BINARY_COUNT = 0x04
C7_BINARY_ARCH = 0x08
C7_BINARY_ENTRY = 0x10
C7_USE_COUNT = 0x40
C7_EDITION_BIND = 0x80
C8_INDEX_RANGE_LOW = 0x01  # caps 8 bit 0 (dafc8a9's reserved name, carried by the section tables)
C8_INDEX_RANGE_HIGH = 0x02  # caps 8 bit 1
C8_PLACEHOLDER_OWNER = 0x08  # caps 8 bit 3 — the placeholder names its register (P2A)

ARCH_X86_64 = 40
ARCH_AARCH64 = 41
ARCH_WASM32 = 42
ARCHS = {"x86_64": ARCH_X86_64, "aarch64": ARCH_AARCH64, "wasm32": ARCH_WASM32}
BINARY_FACE = 9
SOURCE_FACE = 10
HEADER_FACE = 11
MAGIC = 0x216A6230667872


def put_word(band: bytearray, off: int, value: int) -> None:
    band[off : off + 8] = int(value).to_bytes(8, "little")


def pad8(band: bytearray) -> None:
    while len(band) % 8:
        band.append(0)


def make_obj(
    name: bytes | None,
    words: list[tuple[int, int, int]],
    pairs: bytes = b"",
    payload: bytes | None = None,
    payload_long: bool = False,
) -> bytes:
    """One object: gate, caps, prefix (name_len), words in bit order, pairs, payload."""
    # collect the caps bytes
    caps: dict[int, int] = {}
    for caps_k, bit, _ in words:
        caps[caps_k] = caps.get(caps_k, 0) | bit
    has_name = name is not None
    if has_name:
        caps[2] = caps.get(2, 0) | 0x08  # name_len
    need_ext = bool(caps.get(6) or caps.get(7) or caps.get(8))
    gate = 0x01
    for k in (1, 2, 3, 4, 5):
        if caps.get(k):
            gate |= 1 << (k + 1)
    if need_ext:
        gate |= 0x80
    out = bytearray()
    out.append(gate)
    if need_ext:
        ext = 0x04 if caps.get(6) else 0
        ext |= 0x08 if caps.get(7) else 0
        ext |= 0x10 if caps.get(8) else 0  # ext bit 4 names caps 8 (header.md)
        out.append(ext)
    for k in range(1, 9):
        if caps.get(k):
            out.append(caps[k])
    # the small fields: name_len at the end of the prefix
    if has_name:
        out.append(len(name))
    pad8(out)
    # the words in bit order (caps byte, then bit)
    for caps_k, bit, value in sorted(words, key=lambda w: (w[0], w[1])):
        out.extend(int(value).to_bytes(8, "little"))
    out.extend(pairs)
    if payload is not None:
        out.extend(payload)
    # the name rides at the END (bit-map.md: the name bytes follow the
    # payload; the length sits in the prefix)
    if has_name:
        out.extend(name)
    pad8(out)
    return bytes(out)


def real_binary_bytes_of(
    impl_id: int, entries: list[dict], by_id: dict, info: dict
) -> bytes | None:
    """The REAL machine bytes for a binary the floor's compiler
    reads (round 12a — seed.md's self-host law). None when the unit
    is outside today's subset: the seed keeps the signature.

    The registries (round 12b/12c): the bridge stands in for the
    alias-table resolution (the seed's binaries carry the slot
    tables as Impl metadata — code.md; the run-time resolution is
    the flow rounds'), the member offsets and the type sizes are
    the layout_t truth the header walk spells."""
    from pymergetic.rxf.intrinsic.compiler import emit as compiler_emit

    arch = info.get("arch", 0)
    src = source_bytes_of(impl_id, entries, by_id)
    if not src:
        return None

    def bridge(_slot: int, *_args: int) -> int:
        return 0  # the alias-table stand-in: resolution is run time

    members = {
        "total_len": 192,
        "payload_bytes": 152,
        "payload_off": 144,
        "size_off": 0,
        "prefix_len": 0,
        "words_start": 0,
    }
    types = {"pymergetic_rxf_intrinsic_core_layout_t": 208}

    try:
        if arch == ARCH_X86_64:
            code = compiler_emit(src, 40, bridge, members, types)
        elif arch == ARCH_AARCH64:
            code = compiler_emit(src, 41, bridge, members, types)
        else:
            return None  # wasm32: the module form is a later round's payload law
    except Exception:  # noqa: BLE001 — the subset law: outside units keep the signature
        return None
    if code is None:
        return None
    return bytes(code)


def build_seed(
    seal: Callable[[bytes], bytes] | None = None,
) -> tuple[bytearray, dict]:
    """The seed band: 494 objects in walk order + the id→offset map.

    ``seal`` (round S1 — build_sample --lz4): a payload transform for
    the Source and Header payloads — the sealed bytes ride the band
    as the object's own payload (the length word names the sealed
    length, the honest shape). None: the plain seed every test pins.
    """
    entries = parse_seed()
    # THE WEIGHT BOUNDARY (round W1): the three laws refuse a tree
    # that breaks them before any byte is laid.
    check_weight_laws(entries)
    by_id = {e["id"]: e for e in entries}
    children: dict[int, list[dict]] = {}
    for e in entries:
        if e["parent"] is not None:
            children.setdefault(e["parent"], []).append(e)

    band = bytearray()
    offsets: dict[int, int] = {}

    def lay(obj: bytes, oid: int) -> int:
        off = len(band)
        band[off : off + len(obj)] = obj
        offsets[oid] = off
        return off

    # the section borders (seed.md — The band of the seed): the
    # closing border (round S4) stands behind temp's content as
    # the walk's LAST object, world.end names it. The borders
    # module (round S2 — seed.md's tree) lays through the generic
    # module path below: the parse answers its parent (rxf) and its
    # children (the nine borders); only its id (485, the mint's
    # next fresh answer) and its place in the bootstrap section
    # (round W1: the module holds the 240 border, so the tree law
    # holds — a child may not be heavier than its parent) differ
    # from the S1 shape. Round S3 anchors three borders between
    # core and original (stdlib 208, driver 192, os 184): their
    # sections ship EMPTY (like state), the borders reserve the
    # room a future image grows into without re-bordering. Round
    # W1 joins the bootstrap border (240) between root and core:
    # it opens the boot chain's section.
    borders = [e for e in entries if e["kind"] == "border"]
    by_section = {parse_info(e["info"])["band.border.weight"]: e for e in borders}
    bootstrap_border = by_section[240]
    core_border = by_section[224]
    stdlib_border = by_section[208]
    driver_border = by_section[192]
    os_border = by_section[184]
    original_border = by_section[176]
    state_border = by_section[144]
    temp_border = by_section[80]
    closing_border = by_section[0]  # round S4: the band's end object
    world_end = closing_border["id"]  # the LAST border (groups.md — the world words)

    # first pass: compute the tree rings (item prev/next per parent)
    # and the edition rings per face
    item_ring: dict[int, tuple[int, int]] = {}  # id -> (prev_id, next_id)
    for parent, kids in children.items():
        ids = [
            k["id"]
            for k in kids
            if k["kind"] in ("module", "face", "impl", "border")
        ]
        for i, kid in enumerate(ids):
            prev_k = ids[(i - 1) % len(ids)] if len(ids) > 1 else kid
            next_k = ids[(i + 1) % len(ids)] if len(ids) > 1 else kid
            item_ring[kid] = (prev_k, next_k)

    # second pass: lay every object in the BAND's walk order — the
    # section order (seed.md — The band of the seed): the root border
    # first, then the bootstrap border (round W1) opening the boot
    # chain (the marked objects, laid by the LAY LAW: dependency
    # depth — modules, faces, impls, unit texts, then the machine
    # code), then the core border opening the rest of the catalog
    # (modules, Faces, arches, Impls, Sources, Headers — the C1
    # actors close it, the tree's last named objects),
    # the stdlib/driver/os borders (round S3: three EMPTY sections
    # between core and original — each border still opens its
    # section, zero objects follow until the next border), the
    # original border opening the binaries, the binaries, the
    # state border (the state section ships empty), the temp border
    # opening the temp section, and the closing border (round S4,
    # weight 0) BEHIND temp's content — the walk's LAST object.
    # The IDS stay the tree's walk ids (the
    # borders are 478..484, 492 and 493, the module 485); the band's
    # byte order is the section order — the index pairs (band.save)
    # map every id to its offset, so the two orders may differ.
    def lay_rank(e: dict) -> int:
        """The dependency-depth rank of an object (seed.md — The
        lay law): containers first, then the type axis, the
        editions, the unit texts, the machine code — the same
        order the mint walks the tree, spelled as a rank."""
        return LAY_RANK.get(e["kind"], 5)

    def section_of_entry(e: dict) -> str:
        """The section an object lays in (round W1): the tree's
        marker (band.section → bootstrap) names the boot chain's
        objects; the kind law names the rest."""
        return section_of(e)

    marked = [
        e
        for e in entries
        if e["kind"] != "border" and e["kind"] != "root" and section_of_entry(e) == "bootstrap"
    ]
    rest = [
        e
        for e in entries
        if e["kind"] != "border" and e["kind"] != "root" and section_of_entry(e) != "bootstrap"
    ]
    bootstrap_objects = sorted(marked, key=lambda x: (lay_rank(x), x["id"]))
    catalog_rest = sorted(
        (e for e in rest if e["kind"] != "binary"),
        key=lambda x: x["id"],
    )
    binaries_rest = sorted(
        (e for e in rest if e["kind"] == "binary"),
        key=lambda x: x["id"],
    )
    lay_order: list[dict] = []  # filled below: the root, then the sections
    lay_order.append(entries[0])  # the root opens the band
    lay_order.append(bootstrap_border)  # round W1: the boot chain's border, right behind the root
    lay_order.extend(bootstrap_objects)
    lay_order.append(core_border)  # the core border opens the rest of the catalog
    lay_order.extend(catalog_rest)
    # the three anchors open their EMPTY sections right behind the
    # last catalog object (round S3): stdlib, driver, os — then
    # the original border opens the binaries. Every border still
    # opens its section.
    lay_order.append(stdlib_border)
    lay_order.append(driver_border)
    lay_order.append(os_border)
    lay_order.append(original_border)
    lay_order.extend(binaries_rest)
    lay_order.append(state_border)  # the state section ships empty
    lay_order.append(temp_border)  # the temp border opens the temp section
    lay_order.append(closing_border)  # round S4: the closing border, the walk's LAST object

    # ---- ROUND P2A — the mint census BEFORE the lay (id-index.md —
    # *The placeholder mint*, *The per-section tables*). The tree's
    # 494 objects hold ids 0..493; the new objects mint past them:
    # 494..501 the eight section tables (one per section border that
    # owns content: root, bootstrap, core, stdlib, driver, os,
    # original, state — temp's objects are transient and the closing
    # border owns nothing, so neither carries a table), then 502 the
    # CPU register and 503..510 its placeholder series (8 members).
    # The TABLES' ids mint FIRST (the section census needs them in
    # the counts); the byte order below places each table INSIDE its
    # own section (the owner's long-term law — id-index.md K1: "one
    # table behind each border — the section's own lookup room"),
    # the register and its series in temp, all before the closing
    # border (S4's law: the closing border stays the walk's LAST
    # object).
    register_id = 502
    series_ids = list(range(503, 511))
    table_ids = {
        name: 494 + i
        for i, name in enumerate(
            ("root", "bootstrap", "core", "stdlib", "driver", "os", "original", "state")
        )
    }

    # the section census over the TREE's lay order (the border walk —
    # the same arithmetic the viewer's section wiring spells); every
    # table's own id joins its section's census too (a table is an
    # object of its section like every other)
    from tools.viewer.graph import section_of_weight

    section_members: dict[str, list[int]] = {}
    walk_section = "root"
    for e in lay_order:
        if e["kind"] == "border":
            walk_section = section_of_weight(parse_info(e["info"])["band.border.weight"])
        section_members.setdefault(walk_section, []).append(e["id"])
    for name, tid in table_ids.items():
        section_members.setdefault(name, []).append(tid)
    section_members.setdefault("temp", []).append(register_id)
    section_members["temp"].extend(series_ids)

    # the synthesized entries: each carries the words the lay switch
    # below reads (kind "table", "register", "placeholder" — the
    # builder's own kinds; the tree's parse never sees them)
    def table_entry(name: str, tid: int) -> dict:
        ids_here = sorted(section_members[name])
        return {
            "kind": "table",
            "name": name,
            "id": tid,
            "info": "",
            "parent": None,
            "ids": ids_here,
        }

    table_entries = {
        "root": table_entry("root", table_ids["root"]),
        "bootstrap": table_entry("bootstrap", table_ids["bootstrap"]),
        "core": table_entry("core", table_ids["core"]),
        "stdlib": table_entry("stdlib", table_ids["stdlib"]),
        "driver": table_entry("driver", table_ids["driver"]),
        "os": table_entry("os", table_ids["os"]),
        "original": table_entry("original", table_ids["original"]),
        "state": table_entry("state", table_ids["state"]),
    }
    register_entry = {
        "kind": "register",
        "name": "register",
        "id": register_id,
        "info": "",
        "parent": None,
        "series": series_ids,
    }
    placeholder_entries = [
        {"kind": "placeholder", "name": f"placeholder{i}", "id": sid, "info": "", "parent": None}
        for i, sid in enumerate(series_ids)
    ]

    # re-lay the order with the P2A objects at their lawful places:
    # each section's table stands LAST in its section (the section's
    # own room behind its content), the register and its series in
    # temp — all before the closing border. The root's table stands
    # right behind the root itself (the root section holds only the
    # root, and the bootstrap border must stay the second object:
    # the table rides behind the root, inside the root section).
    p2a_lay_order: list[dict] = []
    for e in lay_order:
        # the tables stand at their sections' closes: the LAST object
        # before the next border opens the next section. The root's
        # table rides behind the root itself (the root section holds
        # only the root); the bootstrap table closes the bootstrap
        # section (before the core border); the core table closes the
        # core section (before the stdlib border); and so on — each
        # section's own room behind its content.
        if e["id"] == core_border["id"]:
            p2a_lay_order.append(table_entries["bootstrap"])
        elif e["id"] == stdlib_border["id"]:
            p2a_lay_order.append(table_entries["core"])
        elif e["id"] == driver_border["id"]:
            p2a_lay_order.append(table_entries["stdlib"])
        elif e["id"] == os_border["id"]:
            p2a_lay_order.append(table_entries["driver"])
        elif e["id"] == original_border["id"]:
            p2a_lay_order.append(table_entries["os"])
        elif e["id"] == state_border["id"]:
            p2a_lay_order.append(table_entries["original"])
        elif e["id"] == temp_border["id"]:
            p2a_lay_order.append(table_entries["state"])
        p2a_lay_order.append(e)
        if e["id"] == entries[0]["id"]:
            p2a_lay_order.append(table_entries["root"])
        elif e["id"] == temp_border["id"]:
            # the register and its series: temp's proof content,
            # between the temp border and the closing border
            p2a_lay_order.append(register_entry)
            p2a_lay_order.extend(placeholder_entries)
    lay_order = p2a_lay_order

    for e in lay_order:
        oid = e["id"]
        kind = e["kind"]
        info = parse_info(e["info"])
        parent = e["parent"]

        if kind == "root":
            # the root: identity, index (2048 pairs — the K1 amendment:
            # the root's own room, grown past round 17's 1024 stopgap;
            # the multi-table save (K1) carries the overflow past ANY
            # root size, the room is the root's own, never an
            # object-count law), bag, border, world, magic. The root's
            # reserve (round S4 — the reserve points inward): the room
            # the ROOT section wants behind its content — the root may
            # grow too (new alloc tables the save lays land there).
            # 512: small and lawful — the root section is nearly
            # static, one eighth of the growable sections' word.
            words = [
                (2, C2_ME, oid),
                (2, 0x10, 2048),  # index.size
                (2, 0x20, 0),  # index.count (filled by save)
                (2, 0x40, 0),  # index.prev
                (2, 0x80, 0),  # index.next
                (3, C3_BAG_HEAD, 1),  # pymergetic — the only root child
                # (round S2: the borders moved under pymergetic.rxf.borders)
                (3, C3_BAG_COUNT, 1),
                (6, C6_BORDER_WEIGHT, 255),
                (6, C6_BORDER_RESERVE, 512),
                (6, C6_WORLD_MINT, 511),  # rounds S4/P2A: the closing border + the tables/register/series join the mint
                (6, C6_WORLD_SIZE, 0),
                (6, C6_WORLD_END, world_end),
                (6, C6_MAGIC, MAGIC),
            ]
            payload = bytes(2048 * 16)  # the index table room
            obj = make_leaf(None, words, b"", payload)
            lay(obj, oid)
            continue

        # the name (every object but the root carries one)
        name = e["name"].encode() if e["name"] not in ("Impl",) else None
        if kind == "impl":
            name = None

        words: list[tuple[int, int, int]] = [(2, C2_ME, oid)]
        pairs = b""

        if kind in ("module", "face", "border"):
            prev_id, next_id = item_ring[oid]
            words += [
                (3, C3_ITEM_PREV, prev_id),
                (3, C3_ITEM_NEXT, next_id),
                (3, C3_LINK_PARENT, parent),
            ]
            kids = children.get(oid, [])
            # the bag: the tree's walk children — the borders module's bag
            # holds its border children too (round S2: the four borders
            # are the module's named members). A team module's members
            # are NOT its tree children (they hang elsewhere in the
            # tree): the info field names the bag the seed.md tree spells
            # (round C1 — credit.md's nesting law: a team's bag holds
            # ids, the same as a module's children; round C2's
            # membership law: the entry is a REFERENCE, its link.parent
            # names its own tree home — the viewer adopts only its own).
            kid_ids = [
                k["id"]
                for k in kids
                if k["kind"] in ("module", "face", "border")
            ]
            count = len(kid_ids)
            if "tree.bag.head" in info:
                # the seed.md info spells the bag honestly (the team law)
                kid_ids = [info["tree.bag.head"]]
                count = info.get("tree.bag.count", 1)
            words += [
                (3, C3_BAG_HEAD, kid_ids[0] if kid_ids else 0),
                (3, C3_BAG_COUNT, count),
            ]
            if kind == "border":
                # the border shape (groups.md): the border family only —
                # the weight word rides caps 6 (the extension byte);
                # the root's own border shape minus world/magic. The
                # reserve word (K1's amendment, the direction flipped
                # by round S4): the room the border's OWN section
                # wants BEHIND its content — the room its objects
                # grow into; alloc consults it when it places INTO
                # the section (id-index.md: "The word is the
                # intention. The ... bytes that are there are the
                # fact") — ~4 KiB for the growable sections, the
                # temp border ~10% of the band ahead of it, the
                # closing border (weight 0) exactly 0: behind the
                # band's end is nothing — the one place where 0 is
                # semantic, not missing.
                # The builder writes the words only: the physical gap
                # is alloc's placement, not the seed's lay.
                weight = info["band.border.weight"]
                reserve = 4096
                if weight == 80:
                    # the temp section's own room: ~10% ahead
                    # (of the seed's ~150 KiB, rounded to the word)
                    reserve = 16384
                elif weight == 0:
                    reserve = 0  # the closing border: nothing follows
                words += [
                    (6, C6_BORDER_WEIGHT, weight),
                    (6, C6_BORDER_RESERVE, reserve),
                ]
            if kind == "face":
                # the version words (version.md — Faces carry version.face.*):
                # head/count/current — the current names the live Impl. A
                # Face that holds NO edition carries none (the S5 arch
                # leaves: type.face names the arch Face, no Impl hangs
                # under them — the templates.option precedent, one Face
                # many children, the type does the naming)
                impl_kids = [k["id"] for k in kids if k["kind"] == "impl"]
                if impl_kids or "version.face.current" in info:
                    current = info.get("version.face.current", 0)
                    words += [
                        (4, C4_FACE_HEAD, impl_kids[0] if impl_kids else 0),
                        (4, C4_FACE_COUNT, len(impl_kids)),
                        (4, C4_FACE_CURRENT, current),
                    ]
        elif kind == "impl":
            # the edition ring: self (single edition), bind -> the Face
            face_id = parent
            words += [
                (3, C3_LINK_PARENT, 0),  # an Impl has no tree parent words? The
                # seed's Impls sit under the Face in the NAME tree but the impl
                # words are version.impl.*: prev/next/bind
                (3, 0x40, 0),  # inherit.bases.count
                (3, 0x80, 0),  # inherit.reverse.count
                (4, C4_IMPL_PREV, oid),  # self: single edition
                (4, C4_IMPL_NEXT, oid),
                (4, C4_IMPL_BIND, face_id),
            ]
            # the layout word (round S1 — language.md's layout caps family):
            # a scalar type Impl carries its width; the struct-ish catalog
            # Impls carry none (their layout is the catalog question)
            if "layout.width" in info:
                words.append((5, C5_LAYOUT_WIDTH, info["layout.width"]))
            # the code words: source.text + include.count + binary.count
            src_kids = [k for k in children.get(oid, []) if k["kind"] == "source"]
            hdr_kids = [k for k in children.get(oid, []) if k["kind"] == "header"]
            bin_kids = [k for k in children.get(oid, []) if k["kind"] == "binary"]
            if src_kids:
                words.append((7, C7_SOURCE_TEXT, src_kids[0]["id"]))
            if hdr_kids:
                words.append((7, C7_INCLUDE_COUNT, len(hdr_kids)))
            if bin_kids:
                words.append((7, C7_BINARY_COUNT, len(bin_kids)))
            # the pairs after the last word: include ids, then binary pairs
            pair_parts = []
            for h in hdr_kids:
                pair_parts.extend(int(h["id"]).to_bytes(8, "little"))
            for b in bin_kids:
                arch = ARCHS[b["name"]]
                pair_parts.extend(int(arch).to_bytes(8, "little"))
                pair_parts.extend(int(b["id"]).to_bytes(8, "little"))
            pairs = bytes(pair_parts)
        elif kind in ("source", "header", "binary"):
            # the leaf objects: identity + the tree words (they hang in the
            # Impl's name tree) + the binary words; the type face rides the
            # object's own type (the seed's info names it — the builder
            # records it in the offsets map for the test)
            prev_id, next_id = item_ring.get(oid, (oid, oid))
            words += [
                (3, C3_ITEM_PREV, prev_id),
                (3, C3_ITEM_NEXT, next_id),
                (3, C3_LINK_PARENT, parent),
            ]
            if kind == "binary":
                arch = info.get("arch", 0)
                words += [
                    (7, C7_BINARY_ARCH, arch),
                    (7, C7_BINARY_ENTRY, 0),
                    (7, C7_USE_COUNT, 0),
                    (7, C7_EDITION_BIND, parent),
                ]
        elif kind == "table":
            # ROUND P2A — the per-section index table: an alloc object
            # of its OWN section, holding the section's ids SORTED and
            # the caps-8 range words naming the span it serves. The
            # pairs ride the payload (filled by band.save the same
            # way the root's table fills — the pairs come from the
            # walk, sorted by id); the ring words stay 0 (the whole-
            # band ring's law: the section tables are NOT ring
            # members — the root's ring stays the compatibility
            # table, the range jump is what a reader uses to find
            # the section table it needs).
            ids_here: list[int] = e["ids"]
            pairs = b"".join(
                int(i).to_bytes(8, "little") + int(offsets[i]).to_bytes(8, "little")
                for i in ids_here
                if i in offsets
            )
            # the room: the ids the census named (some may not be
            # laid yet — the table lays inside its section, the
            # section's earlier objects already stand); size = the
            # census count so the save never overflows the room
            room = len(ids_here)
            words += [
                (2, 0x10, room),  # index.size: the room, one pair per census id
                (2, 0x20, len(ids_here)),  # index.count: the census, laid now
                (2, 0x40, 0),  # index.prev (not a ring member)
                (2, 0x80, 0),  # index.next (not a ring member)
                (8, C8_INDEX_RANGE_LOW, ids_here[0] if ids_here else 0),
                (8, C8_INDEX_RANGE_HIGH, ids_here[-1] if ids_here else 0),
            ]
            payload = pairs + bytes(16 * (room - len(ids_here)))
            obj = make_leaf(None, words, b"", payload)
            lay(obj, oid)
            continue
        elif kind == "register":
            # ROUND P2A — the CPU register: plain words on a
            # temp-section object. The holder's words name the
            # series (hold.inst.head the first placeholder's id,
            # hold.inst.count the length), the cursor (ring.inst
            # .next) points at the head (a fresh series — every
            # id undrawn). The mint's pool doors read exactly
            # these three words (index.mint_pool, index.fill).
            words += [
                (4, C4_HOLD_INST_HEAD, e["series"][0]),
                (4, C4_HOLD_INST_COUNT, len(e["series"])),
                (5, C5_RING_INST_NEXT, e["series"][0]),
            ]
        elif kind == "placeholder":
            # ROUND P2A — the series member: a mini object, real
            # (identity.me — the walk stays gate-to-gate, a
            # reserved id without an object would break the
            # no-gap law), self-closed on the ring words (the
            # batch's members are equal), and the caps-8
            # placeholder.owner word naming the register — the
            # ownership, legible to every seat.
            words += [
                (5, C5_RING_INST_PREV, oid),
                (5, C5_RING_INST_NEXT, oid),
                (8, C8_PLACEHOLDER_OWNER, register_id),
            ]

        # lay the object
        obj = make_obj(name, words, pairs=pairs)
        lay(obj, oid)

        # the payloads of source/header/binary: append after the object?
        # NO — the payload rides INSIDE the object. The make_obj above does not
        # carry payloads for leaves; the honest fix: rebuild with payload.
        if kind in ("source", "header", "binary"):
            if kind == "source":
                data = source_bytes_of(parent, entries, by_id)
            elif kind == "header":
                data = header_bytes_of(parent, entries, by_id)
            else:
                # the placeholder signature is door:arch — the door is
                # the FACE (the binary's tree grandparent: binary ->
                # Impl -> Face), the arch the object's own name; the
                # old code passed name twice and spelled
                # 'x86_64:x86_64' (round 12a's bug)
                impl = by_id.get(parent)
                face = by_id.get(impl["parent"]) if impl else None
                door = (face or {}).get("name") or e["name"]
                arch = e["name"]
                data = binary_bytes_of(door, arch)
                # round 12a: the REAL bytes for the units the floor's
                # own compiler reads today (seed.md: 'the real bytes
                # come from the floor's own compiler'); the rest keep
                # the signature until the compiler grows (round 10's
                # parse widening feeds this)
                real = real_binary_bytes_of(parent, entries, by_id, info)
                if real is not None:
                    data = real
            if data:
                # the seal (round S1): Source and Header payloads may
                # ride sealed (the S1 LZ4 seal — intrinsics.md); the
                # binaries keep their machine bytes (sealed code is a
                # later round's loader law)
                if seal is not None and kind in ("source", "header"):
                    data = seal(data)
                # rebuild the object with the payload: the payload length is
                # a PREFIX field (payload.short/long on caps 1) — make_leaf
                # writes it; re-lay over the bare object
                off = offsets[oid]
                del band[off:]
                obj = make_leaf(name, words, pairs, data)
                lay(obj, oid)

    return band, offsets



def make_leaf(
    name: bytes | None, words: list[tuple[int, int, int]], pairs: bytes, payload: bytes
) -> bytes:
    """A leaf object with a payload: the length rides the prefix."""
    caps: dict[int, int] = {}
    for caps_k, bit, _ in words:
        caps[caps_k] = caps.get(caps_k, 0) | bit
    has_name = name is not None
    if has_name:
        caps[2] = caps.get(2, 0) | 0x08
    long = len(payload) >= 256
    caps[1] = caps.get(1, 0) | (0x20 if long else 0x10)  # payload.long / short
    need_ext = bool(caps.get(6) or caps.get(7) or caps.get(8))
    gate = 0x01
    for k in (1, 2, 3, 4, 5):
        if caps.get(k):
            gate |= 1 << (k + 1)
    if need_ext:
        gate |= 0x80
    out = bytearray()
    out.append(gate)
    if need_ext:
        ext = 0x04 if caps.get(6) else 0
        ext |= 0x08 if caps.get(7) else 0
        ext |= 0x10 if caps.get(8) else 0  # ext bit 4 names caps 8 (header.md)
        out.append(ext)
    for k in range(1, 9):
        if caps.get(k):
            out.append(caps[k])
    # the prefix walk order: type ids, size, payload len, trash len —
    # name_len LAST (bit-map.md: caps 2 bit 3 rides behind the body ends)
    if long:
        out.extend(len(payload).to_bytes(8, "little"))
    else:
        out.append(len(payload))
    if has_name:
        out.append(len(name))
    pad8(out)
    for caps_k, bit, value in sorted(words, key=lambda w: (w[0], w[1])):
        out.extend(int(value).to_bytes(8, "little"))
    out.extend(pairs)
    out.extend(payload)
    # the name rides at the END (after the payload)
    if has_name:
        out.extend(name)
    pad8(out)
    return bytes(out)


@pytest.fixture()
def seed() -> tuple[bytearray, dict]:
    """The built seed band: 494 objects, saved (the pairs follow the walk)."""
    band, offsets = build_seed()
    bb = bytearray(band)
    assert band_save(bb, len(bb)) is True
    return bb, offsets


def test_the_seed_holds_494_objects() -> None:
    """seed.md: 110 named objects (the op cluster's module and 16
    door Faces join; the round-S2 borders module rides the mint's
    last id; the three arch leaves count as Faces — round S5: the
    arch kind flattened, the FACE carries the type), 88 Impls (the
    16 op door Impls join), 112 Sources and
    Headers (the op doors' units join), 168 Binaries (the op doors'
    three per arch join), 9 section borders (round W1: the bootstrap
    border 240 joins between root and core; round S3: stdlib,
    driver, os anchor between core and original; round S4: the
    closing border 0 joins behind temp — the band's end object) —
    487 objects; round C1 joins the ACTORS (credit.md): the
    actors/authors/teams modules, the team core module, rouven's
    author Face and its Impl — 6 more, 494 objects."""
    entries = parse_seed()
    from collections import Counter

    kinds = Counter(e["kind"] for e in entries)
    assert "arch" not in kinds  # round S5: the arch kind retired
    assert kinds["root"] == 1
    assert kinds["module"] == 23  # + op, actors/authors/teams/core (C1)
    # + the 16 op door Faces, + rouven (C1), + the three arch leaves (S5)
    assert kinds["face"] == 92
    assert kinds["impl"] == 89  # + the 16 op door Impls, + rouven@V1 (C1)
    assert kinds["source"] == 56
    assert kinds["header"] == 56
    assert kinds["binary"] == 168
    assert kinds["border"] == 9  # round W1 (bootstrap) + round S4 (closing)
    assert len(entries) == 494  # the TREE holds 494; the P2A objects (8 tables,
    # the register, 8 placeholders — the builder's own kinds, never
    # in seed.md's HTML) mint past them: 511 objects in all
    # S5: the three arch leaves are Faces whose type.face names the arch
    # Face (id 7) — the objects keep their ids, words and parents
    arch_kids = [e for e in entries if e["id"] in (40, 41, 42)]
    assert all(e["kind"] == "face" for e in arch_kids)
    assert all(parse_info(e["info"])["type.face"] == 7 for e in arch_kids)


def test_s5_the_arch_kind_moves_no_band_bytes() -> None:
    """Round S5 — THE BYTE-IDENTICAL PIN: the arch kind is tree
    metadata, never format. Flipping the three arch leaves' kind
    spelling (arch → face) moves NO band byte: the objects keep
    their ids (40-42), their words, their parents, their byte
    offsets. The proof pins the band's STRUCTURE — every object's
    id, offset, length and every present word — because the raw
    bytes also carry the floor's REAL machine code (round 12a's
    self-host law), whose call-immediates vary with the process's
    own load addresses (a property of every build, HEAD included:
    two HEAD builds in two processes differ the same way — the
    structural pin is the honest proof)."""
    import hashlib

    band, _offsets = build_seed()
    bb = bytearray(band)
    assert band_save(bb, len(bb)) is True
    steps = band_walk(bb, len(bb))
    h = hashlib.sha256()
    for step in steps:
        off = int(step["off"])
        h.update(f"{step['id']}|{step['off']}|{step['len']}".encode())
        for caps_k in range(2, 9):
            for bit in (0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80):
                try:
                    value = word_get(bb, off, caps_k, bit)
                except Exception:  # noqa: BLE001, S112 — the bit is absent: the door refuses
                    continue
                h.update(f"{caps_k}:{bit}={value}".encode())
    # the structural digest the HEAD tree answered before the
    # flip: the same 511 objects, the same offsets, the same
    # words — the S5 law proven (the kind spelling moved nothing).
    # ROUND T1: the seed ships the floor's CURRENT source texts
    # (code.md: the seed carries its own sources) — the tier's
    # new units and grown sources move the Source/Header payloads
    # and with them the offsets and world.size: the pin moves with
    # the tree it names.
    assert h.hexdigest() == "6660922dc401947bf5f8806f25fc312b1b9318ddc7dff69a0262c7897769fa3a"


def test_open_answers_the_world_words(seed: tuple[bytearray, dict]) -> None:
    bb, _ = seed
    opened = band_open(bb)
    assert isinstance(opened, dict)
    assert opened["root_off"] == 0
    assert opened["world_mint"] == 511  # 494 tree objects + 17 P2A objects (round P2A)
    assert opened["world_size"] == len(bb)
    assert opened["border_weight"] == 255


def test_the_actors_speak_the_plural(seed: tuple[bytearray, dict]) -> None:
    """Round C2's plural law (credit.md): a module that holds MANY
    is plural — the actors tree names its clusters authors (487)
    and teams (488); the same objects, the same ids (a rename, not
    a re-layout). The membership law rides beside it: the team
    core's bag names rouven's Face (head 489, count 1) while
    rouven's link.parent names the AUTHORS module — the bag entry
    is a reference, never an adoption."""
    bb, _ = seed
    # the plural paths resolve; the singular spelling is gone
    for path, want_id in (
        (b"pymergetic.rxf.actors.authors", 487),
        (b"pymergetic.rxf.actors.authors.rouven", 489),
        (b"pymergetic.rxf.actors.teams", 488),
        (b"pymergetic.rxf.actors.teams.core", 490),
    ):
        off = find(bb, path)
        assert off is not None, f"{path.decode()} does not resolve"
        assert word_get(bb, off, 2, C2_ME) == want_id
        assert lookup(bb, want_id) == off
    assert find(bb, b"pymergetic.rxf.actors.author.rouven") is None
    assert find(bb, b"pymergetic.rxf.actors.team.core") is None
    # the membership: the team's bag names rouven, his parent names home
    team_off = lookup(bb, 490)
    assert team_off is not None
    assert word_get(bb, team_off, 3, C3_BAG_HEAD) == 489
    assert word_get(bb, team_off, 3, C3_BAG_COUNT) == 1
    rouven_off = lookup(bb, 489)
    assert rouven_off is not None
    assert word_get(bb, rouven_off, 3, C3_LINK_PARENT) == 487
    # the mint stays the mint: 511 objects, the world words unchanged
    assert word_get(bb, 0, 6, 0x10) == 511  # world.mint


def test_the_walk_counts_every_object(seed: tuple[bytearray, dict]) -> None:
    """The band opens and walks: 511 steps, gate to gate."""
    bb, _ = seed
    steps = band_walk(bb, len(bb))
    assert isinstance(steps, list)
    assert len(steps) == 511


def test_find_resolves_the_doors(seed: tuple[bytearray, dict]) -> None:
    """The name tree: the doors resolve by their dotted paths."""
    bb, _ = seed
    for path in [
        b"pymergetic",
        b"pymergetic.rxf",
        b"pymergetic.rxf.intrinsic.core.measure",
        b"pymergetic.rxf.intrinsic.compiler.emit",
        b"pymergetic.rxf.types.object",
        b"pymergetic.rxf.arch",
    ]:
        off = find(bb, path)
        assert off is not None, f"{path!r} does not resolve"


def test_lookup_answers_every_id(seed: tuple[bytearray, dict]) -> None:
    """Every id of the seed resolves to its band offset."""
    bb, offsets = seed
    for oid, off in offsets.items():
        got = lookup(bb, oid)
        assert got == off, f"id {oid}: lookup answers {got}, laid at {off}"


def test_the_sources_ship_the_floor(seed: tuple[bytearray, dict]) -> None:
    """code.md: the Source of a door holds its own unit text — the seed
    carries its own sources, a rebuild from inside needs no filesystem."""
    bb, _ = seed
    entries = parse_seed()
    by_id = {e["id"]: e for e in entries}
    matched = 0
    for src in [e for e in entries if e["kind"] == "source"]:
        data = source_bytes_of(src["parent"], entries, by_id)
        if not data:
            continue
        off = lookup(bb, src["id"])
        text = bytes_get(bb, off, 0)
        assert text == data, f"source {src['id']} does not match its unit"
        matched += 1
    assert matched == 56  # every door's unit ships (the op doors join)


def test_the_headers_ship_the_floor(seed: tuple[bytearray, dict]) -> None:
    """The Header objects hold the doors' header texts."""
    bb, _ = seed
    entries = parse_seed()
    by_id = {e["id"]: e for e in entries}
    matched = 0
    for hdr in [e for e in entries if e["kind"] == "header"]:
        data = header_bytes_of(hdr["parent"], entries, by_id)
        if not data:
            continue
        off = lookup(bb, hdr["id"])
        text = bytes_get(bb, off, 0)
        assert text == data, f"header {hdr['id']} does not match its text"
        matched += 1
    assert matched == 56  # every door's header ships (the op doors join)


def test_the_impls_wire_their_world(seed: tuple[bytearray, dict]) -> None:
    """code.md — Function Impl: the words on the Impl (bind, source.text,
    the binary pairs after the last word). The op cluster shifts the
    mint order (round 17): measure's Impl is 144 now (the 16 op
    Faces walked before the Impls), its source 200."""
    bb, _ = seed
    impl_off = lookup(bb, 144)
    assert impl_off is not None
    assert word_get(bb, impl_off, 4, C4_IMPL_BIND) == 47
    assert word_get(bb, impl_off, 7, C7_SOURCE_TEXT) == 202
    assert word_get(bb, impl_off, 7, C7_BINARY_COUNT) == 3
    face_off = lookup(bb, 47)
    assert word_get(bb, face_off, 4, C4_FACE_CURRENT) == 144


def test_the_binaries_name_their_archs(seed: tuple[bytearray, dict]) -> None:
    """The Binary objects: code.binary.arch names x86_64/aarch64/wasm32."""
    bb, _ = seed
    entries = parse_seed()
    for b in [e for e in entries if e["kind"] == "binary"][:12]:
        off = lookup(bb, b["id"])
        info = parse_info(b["info"])
        assert word_get(bb, off, 7, C7_BINARY_ARCH) == info["arch"]
        assert word_get(bb, off, 7, C7_EDITION_BIND) == b["parent"]


def test_the_scalar_impls_carry_their_widths(seed: tuple[bytearray, dict]) -> None:
    """Round S1 (language.md — the layout caps family): every scalar
    type Impl carries layout.width (caps 5 bit 2) with its width in
    bytes; the struct-ish catalog Impls carry NO layout words — their
    layout is the catalog question, not a width."""
    bb, _ = seed
    entries = parse_seed()
    scalars = 0
    for e in [x for x in entries if x["kind"] == "impl"]:
        info = parse_info(e["info"])
        off = lookup(bb, e["id"])
        if "layout.width" in info:
            assert word_get(bb, off, 5, C5_LAYOUT_WIDTH) == info["layout.width"], (
                f"impl {e['id']} does not carry its layout.width"
            )
            scalars += 1
        else:
            # the catalog Impls: no layout word may ride caps 5
            assert word_get(bb, off, 5, C5_LAYOUT_WIDTH) is None, (
                f"catalog impl {e['id']} carries a layout word"
            )
    assert scalars == 11  # u8..u64, i8..i64, f32, f64, bool


def test_the_sections_exist_as_borders(seed: tuple[bytearray, dict]) -> None:
    """Round B1/S2/S3/W1/S4 (seed.md — The band of the seed): the ten
    borders stand as border objects in walk order — root 255 first,
    then bootstrap 240 (round W1: the weight boundary, the boot
    chain's border between root and core), core
    224, stdlib 208, driver 192, os 184 (round S3: the three anchors
    ship empty, the borders reserve the room), original 176, state 144,
    temp 80 opening the temp section, and the closing border 0
    (round S4) as the walk's LAST object — the band's end, reserve
    exactly 0; every
    border carries its weight word (caps 6, the extension byte) and
    hangs in the tree under the borders module (round S2 — the
    name-tree move changes zero band physics: each border still
    opens its section in the byte order)."""
    bb, _ = seed
    entries = parse_seed()
    borders = [e for e in entries if e["kind"] == "border"]
    by_id = {e["id"]: e for e in entries}
    borders_module = next(e for e in entries if e["kind"] == "module" and e["name"] == "borders")
    # the walk order the tree spells (the borders module's bag):
    # bootstrap 240 (round W1, the mint's fresh id) first, then the
    # S3 ids continue the border sequence, the closing border (493,
    # round S4) closes the bag: id ≠ position
    assert [e["id"] for e in borders] == [492, 478, 479, 480, 481, 482, 483, 484, 493]
    for e in borders:
        info = parse_info(e["info"])
        off = lookup(bb, e["id"])
        assert off is not None
        assert word_get(bb, off, 6, C6_BORDER_WEIGHT) == info["band.border.weight"]
        # the reserve word (round K1's amendment, the direction
        # flipped by round S4 — id-index.md: the room the border's
        # OWN section wants BEHIND its content): a POLICY word alloc
        # consults when it places INTO the section — ~4 KiB for
        # the growable sections (the S3 anchors are THE growable
        # sections par excellence — the empty sections a future
        # image fills), ~10% of the band for the temp section's
        # own room, exactly 0 on the closing border (round S4:
        # behind the band's end is nothing — the one place where 0
        # is semantic, not missing). The physical gap is alloc's
        # placement, not the seed's lay — the word names the
        # intention.
        if info["band.border.weight"] == 80:
            want_reserve = 16384
        elif info["band.border.weight"] == 0:
            want_reserve = 0
        else:
            want_reserve = 4096
        assert word_get(bb, off, 6, C6_BORDER_RESERVE) == want_reserve, (
            f"border {e['id']} carries its reserve word"
        )
        # the parent word names the borders module (round S2), not the root
        assert word_get(bb, off, 3, C3_LINK_PARENT) == borders_module["id"]
        assert by_id[e["id"]]["parent"] == borders_module["id"]
        # the border's dotted path answers find (the bare name no longer
        # hangs in the root's bag — round S2 moved it under the module)
        assert find(bb, f"pymergetic.rxf.borders.{e['name']}".encode()) == off
    # the root's reserve (round S4 — the reserve points inward): the
    # root section may grow too (new alloc tables the save lays land
    # there); 512 — small and lawful, the root section is nearly static
    assert word_get(bb, 0, 6, C6_BORDER_RESERVE) == 512


def test_the_borders_module_holds_the_borders(seed: tuple[bytearray, dict]) -> None:
    """Round S2/S4 (seed.md — the borders module): the nine section borders
    live under pymergetic.rxf.borders in the NAME tree — a module object
    under rxf (id 485, the mint's answer — after the borders and past the op cluster's ids), holding the
    nine borders in its bag in walk order (bootstrap, core, stdlib,
    driver, os, original, state, temp, closing — round W1 joins the bootstrap
    border at the head, round S4 joins the closing border last); the dotted paths resolve
    (the payoff: the borders are addressable), while the byte positions
    stay the S1 law (each border still the first object of its
    section — the owner's correction: id ≠ position)."""
    bb, _ = seed
    entries = parse_seed()
    borders_module = next(e for e in entries if e["kind"] == "module" and e["name"] == "borders")
    assert borders_module["id"] == 485  # the mint's answer, the last id (the op cluster shifted the mint)
    assert borders_module["parent"] == 2  # under rxf: pymergetic.rxf.borders

    mod_off = find(bb, b"pymergetic.rxf.borders")
    assert mod_off is not None
    assert mod_off == lookup(bb, borders_module["id"])

    # the bag: the nine borders in walk order (bootstrap, core,
    # stdlib, driver, os, original, state, temp, closing)
    assert word_get(bb, mod_off, 3, C3_BAG_HEAD) == 492
    assert word_get(bb, mod_off, 3, C3_BAG_COUNT) == 9

    # the dotted paths resolve: pymergetic.rxf.borders.{bootstrap,...}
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
        off = find(bb, f"pymergetic.rxf.borders.{name}".encode())
        assert off is not None, f"pymergetic.rxf.borders.{name} does not resolve"
        assert off == lookup(bb, oid)
        # the parent word names the module (the name tree), while the
        # section law stays: the border still opens its section
        assert word_get(bb, off, 3, C3_LINK_PARENT) == 485

    # the root's bag holds one child (pymergetic); rxf's bag grew by
    # the borders module (the round-S2 tree arrangement)
    root_off = 0
    assert word_get(bb, root_off, 3, C3_BAG_HEAD) == 1
    assert word_get(bb, root_off, 3, C3_BAG_COUNT) == 1
    rxf_off = find(bb, b"pymergetic.rxf")
    assert rxf_off is not None
    assert word_get(bb, rxf_off, 3, C3_BAG_COUNT) == 5  # types, arch, intrinsic + borders + actors (C1)


def test_the_objects_land_in_their_sections(seed: tuple[bytearray, dict]) -> None:
    """The walk names every object's section from the border weights
    (seed.md's nine sections plus the closing border — rounds
    W1/S4): the root section
    before the bootstrap border, the boot chain (round W1: the
    marked spine, doors and code objects) before the core border,
    core
    before the stdlib border, stdlib/driver/os (the S3 anchors,
    empty), original before the state border,
    state before the temp border, temp before the closing border
    (round S4: the walk's LAST object, behind it is nothing) —
    the viewer's section arithmetic
    mirrors the C alloc/of() door (tests/rxf_c/living_band.c pins
    of(200) = 208; of(0) = 0, the round-S4 floor)."""
    from tools.viewer.graph import section_of_weight

    bb, _offsets = seed
    entries = parse_seed()
    by_id = {e["id"]: e for e in entries}
    # the band's WALK order (byte order — the viewer's section wiring
    # reads the borders in this order): root, bootstrap border
    # (round W1) + the boot chain (the lay law: modules, faces,
    # impls, unit texts, binaries), core border, the rest of the
    # catalog (the C1 actors close it), stdlib border,
    # driver border, os border (round S3: three empty sections),
    # original border, binaries, state border, temp border,
    # closing border (round S4 — the walk's last object)
    walk = band_walk(bb, len(bb))
    assert isinstance(walk, list)
    # the P2A ids the tree does not name (the tables, the register,
    # the placeholders — the builder's own kinds): their sections
    # follow from the BORDER WALK alone, never from the tree
    p2a_ids = {494, 495, 496, 497, 498, 499, 500, 501, 502,
               503, 504, 505, 506, 507, 508, 509, 510}
    section = "root"
    seen: dict[str, list[int]] = {}
    for step in walk:
        oid = int(step["id"])
        if oid in p2a_ids:
            seen.setdefault(section, []).append(oid)
            continue
        e = by_id[oid]
        if e["kind"] == "border":
            weight = parse_info(e["info"])["band.border.weight"]
            section = section_of_weight(weight)
        seen.setdefault(section, []).append(oid)
    assert seen["root"] == [0, 494]  # the root itself + its section table (P2A)
    assert seen["bootstrap"][0] == 492  # the bootstrap border opens the boot chain (round W1)
    assert seen["bootstrap"][1] == 1  # the lay law: the spine modules first (pymergetic)
    assert seen["bootstrap"][-2] == 408  # the machine code last (unpack's wasm32 binary)
    assert seen["bootstrap"][-1] == 495  # the bootstrap table closes the section (P2A)
    assert seen["core"][0] == 478  # the core border opens the core section
    assert seen["core"][-2] == 491  # the actors close the catalog's tree objects (round C1)
    assert seen["core"][-1] == 496  # the core table closes the section (P2A)
    # the S3 anchors' sections hold their borders + their own tables
    assert seen["stdlib"] == [479, 497]  # the border + its table (P2A)
    assert seen["driver"] == [480, 498]  # the border + its table (P2A)
    assert seen["os"] == [481, 499]  # the border + its table (P2A)
    assert seen["original"][0] == 482
    assert seen["original"][-1] == 500  # the original table closes the binaries (P2A)
    assert seen["state"] == [483, 501]  # the border + its table (P2A)
    # the bootstrap/core tables close their sections (the bootstrap
    # table before the core border, the core table before the stdlib
    # border — each section's own room behind its content)
    assert seen["bootstrap"][-1] == 495  # the bootstrap table (P2A)
    assert seen["core"][-1] == 496  # the core table (P2A)
    # round P2A: temp holds its border, the register, the series — the
    # proof objects of the placeholder mint
    assert seen["temp"] == [484, 502, 503, 504, 505, 506, 507, 508, 509, 510]
    assert seen["closing"] == [493]  # round S4: the closing border, the walk's LAST object
    assert int(walk[-1]["id"]) == 493  # the walk order law: heaviest first, the 0-weight closes
    # round W1's move: the boot chain's 163 marked objects + the border
    # + the bootstrap table (P2A)
    assert len(seen["bootstrap"]) == 1 + 163 + 1
    # the core keeps the rest of the catalog: the border + 309 - 96
    # moved + the C1 actors (the borders module moved to bootstrap —
    # the tree law) + the core table (P2A)
    assert len(seen["core"]) == 1 + 309 - 96 + 6 + 1
    # the border + the binaries that stayed (66 moved to bootstrap)
    # + the original table (P2A)
    assert len(seen["original"]) == 1 + 168 - 66 + 1
    # the C law mirror: the border weights land the objects in the
    # nine sections plus the closing floor (the of() door's
    # arithmetic — living_band.c proves the C side), the ladder
    # monotone
    assert [section_of_weight(w) for w in (255, 240, 224, 208, 192, 184, 176, 144, 80)] == [
        "root", "bootstrap", "core", "stdlib", "driver", "os", "original", "state", "temp",
    ]
    assert section_of_weight(0) == "closing"  # of(0) = 0, the round-S4 floor: the closing border names itself
    assert section_of_weight(1) == "temp"  # every positive weight below temp lands in temp, never behind the closing border
    assert section_of_weight(230) == "bootstrap"  # of(230) = 240, the C answer (round W1)
    assert section_of_weight(200) == "stdlib"  # of(200) = 208, the C answer
    assert section_of_weight(190) == "driver"  # of(190) = 192, the C answer
    assert section_of_weight(180) == "os"  # of(180) = 184, the C answer


def test_world_end_names_the_closing_border(seed: tuple[bytearray, dict]) -> None:
    """groups.md — the world words: world.end names the id of the LAST
    border. Round S4: the closing border (0, the floor) stands
    behind temp's content as the seed's walk's last object — the
    band's end; behind it is nothing."""
    bb, _ = seed
    opened = band_open(bb)
    assert isinstance(opened, dict)
    # the root's own word: caps 6 bit 6
    assert word_get(bb, 0, 6, C6_WORLD_END) == 493
    closing_off = lookup(bb, 493)
    assert closing_off is not None
    assert word_get(bb, closing_off, 6, C6_BORDER_WEIGHT) == 0
    assert word_get(bb, closing_off, 6, C6_BORDER_RESERVE) == 0  # the one semantic 0
    assert opened["world_end"] == 493


def test_the_bootstrap_border_opens_the_chain(seed: tuple[bytearray, dict]) -> None:
    """Round W1 (seed.md — *The bootstrap section*): the bootstrap
    border (weight 240, id 492 — the mint's next fresh answer after
    the actors) stands right behind the root and opens the boot
    chain; its reserve word rides the growable-section law (~4
    KiB, like core); its parent word names the borders module; the
    dotted path resolves."""
    bb, _ = seed
    entries = parse_seed()
    by_id = {e["id"]: e for e in entries}
    border = by_id[492]
    assert border["kind"] == "border"
    assert border["name"] == "bootstrap"
    off = lookup(bb, 492)
    assert off is not None
    assert word_get(bb, off, 6, C6_BORDER_WEIGHT) == 240
    assert word_get(bb, off, 6, C6_BORDER_RESERVE) == 4096  # growable: the boot chain grows
    assert word_get(bb, off, 3, C3_LINK_PARENT) == 485  # the borders module
    assert find(bb, b"pymergetic.rxf.borders.bootstrap") == off
    # the root's mint names the fresh count
    assert word_get(bb, 0, 6, C6_WORLD_MINT) == 511


def test_the_closing_border_ends_the_band(seed: tuple[bytearray, dict]) -> None:
    """Round S4 (seed.md — *The reserve words*, the direction flipped):
    the CLOSING border — weight 0, reserve 0, id 493 (the mint's
    next fresh answer after the bootstrap border) — stands BEHIND
    temp's content as the walk's LAST object: the band's end, the
    one place where reserve 0 is semantic, not missing (behind it
    is nothing). It hangs under the borders module like every
    border (the name tree), opens NO section, and world.end names
    it."""
    bb, _ = seed
    entries = parse_seed()
    by_id = {e["id"]: e for e in entries}
    border = by_id[493]
    assert border["kind"] == "border"
    assert border["name"] == "closing"
    # the band words: weight 0, reserve exactly 0
    off = lookup(bb, 493)
    assert off is not None
    assert word_get(bb, off, 6, C6_BORDER_WEIGHT) == 0
    assert word_get(bb, off, 6, C6_BORDER_RESERVE) == 0
    # the tree words: under the borders module, the path resolves
    assert word_get(bb, off, 3, C3_LINK_PARENT) == 485
    assert find(bb, b"pymergetic.rxf.borders.closing") == off
    # the WALK order law (seed.md): heaviest first, the 0-weight
    # closes — the closing border is the walk's LAST object
    # (round P2A: the register and its series stand in temp BEFORE
    # it, the law unchanged)
    walk = band_walk(bb, len(bb))
    assert int(walk[-1]["id"]) == 493
    # and it stands behind the temp border (the temp border OPENS
    # the temp section; the closing border ends the band) — temp's
    # P2A content (the register, the series) rides between them:
    # the temp border + the register + 8 placeholders + the closing
    # border = the walk's last 10 objects
    temp_pos = next(i for i, s in enumerate(walk) if int(s["id"]) == 484)
    assert temp_pos == len(walk) - 11  # temp's ten objects (border, register, series) + closing behind it
    # the mint names the fresh count (511 objects)
    assert word_get(bb, 0, 6, C6_WORLD_MINT) == 511


def test_the_reserve_words_point_inward(seed: tuple[bytearray, dict]) -> None:
    """Round S4 (id-index.md — *A border: weight and reserve*, the
    direction): every border's reserve word names the room its OWN
    section wants BEHIND its content — the room its objects grow
    into; alloc consults the reserve of the section it places
    INTO. The pin: the root carries a real value (the root section
    may grow too — 512, small and lawful: nearly static), the
    growable sections 4096, temp ~10% of the band (16384), the
    closing border exactly 0."""
    bb, _ = seed
    entries = parse_seed()
    by_weight = {
        parse_info(e["info"])["band.border.weight"]: e for e in entries if e["kind"] == "border"
    }
    # the root border (the root object itself): a REAL reserve now
    assert word_get(bb, 0, 6, C6_BORDER_RESERVE) == 512
    # the section borders: the growable sections 4096 ...
    for weight in (240, 224, 208, 192, 184, 176, 144):
        off = lookup(bb, by_weight[weight]["id"])
        assert word_get(bb, off, 6, C6_BORDER_RESERVE) == 4096, (
            f"the border {weight} names its own section's room"
        )
    # ... temp ~10% of the band ahead of it ...
    temp_off = lookup(bb, by_weight[80]["id"])
    assert word_get(bb, temp_off, 6, C6_BORDER_RESERVE) == 16384
    # ... and the closing border exactly 0 (semantic, not missing)
    closing_off = lookup(bb, by_weight[0]["id"])
    assert word_get(bb, closing_off, 6, C6_BORDER_RESERVE) == 0


def test_the_weight_laws_hold_on_the_seed() -> None:
    """Round W1 (seed.md — *The weight boundary*): the three laws —
    the tree law (children same-or-lower weight than the parent),
    the call law (calls resolve only toward heavier-or-equal
    sections) and the type law (field types resolve only toward
    heavier-or-equal sections) — hold on the seed's own tree; the
    writer refuses a build whose tree breaks any of them."""
    entries = parse_seed()
    # the lawful band passes (the builder's own gate)
    check_weight_laws(entries)
    # every moved door sits at 240 with its parent chain at >= 240
    by_id = {e["id"]: e for e in entries}
    for e in entries:
        if section_of(e) != "bootstrap" or e["parent"] is None:
            continue
        parent = by_id[e["parent"]]
        assert section_weight_of(e) <= section_weight_of(parent), (
            f"the tree law: {e['id']} heavier than its parent"
        )


def test_the_law_scan_refuses_a_doctored_band() -> None:
    """Round W1's proof shape: a DOCTORED tree that violates each
    law refuses the build — the scan names the offender. Three
    doctorings: (a) a moved door without its spine module (a 240
    child under a 224 parent), (b) an alias pair that calls toward
    lighter, (c) a field type that names a lighter Face."""
    import copy

    import pytest

    entries = parse_seed()

    # (a) the tree law: unmark the rxf module (id 2) — the marked
    # doors under it (240) become children of a core parent (224)
    doctored = copy.deepcopy(entries)
    d2 = next(e for e in doctored if e["id"] == 2)
    d2["info"] = d2["info"].replace(" · band.section → bootstrap", "")
    with pytest.raises(ValueError, match="the tree law"):
        check_weight_laws(doctored)

    # (b) the call law: an impl in bootstrap (240) carries an alias
    # pair naming a core-staying Impl (224) — a call toward lighter
    doctored = copy.deepcopy(entries)
    setup_impl = next(e for e in doctored if e["id"] == 172)  # bootstrap.setup's Impl
    # the word_set Face (id 50) stays in core — its door is 224;
    # the alias pair names its Impl (147)
    setup_impl["info"] += " · code.alias.count → 1 · alias.0 → 147"
    with pytest.raises(ValueError, match="the call law"):
        check_weight_laws(doctored)

    # (c) the type law: an impl in bootstrap names a field type in
    # a lighter section (a 240 struct with a 224 field type)
    doctored = copy.deepcopy(entries)
    setup_impl = next(e for e in doctored if e["id"] == 172)
    setup_impl["info"] += " · layout.ref.face → 50"  # word_set's Face stays in core
    with pytest.raises(ValueError, match="the type law"):
        check_weight_laws(doctored)

    # the lawful tree still passes after the doctorings elsewhere
    check_weight_laws(entries)


def test_the_lay_law_orders_by_dependency_depth(seed: tuple[bytearray, dict]) -> None:
    """Round W1 (seed.md — *The lay law*): within the bootstrap
    section the writer lays by dependency depth — the containers
    (modules) first, then the type axis (Faces), then the editions
    (Impls), then the unit texts (Sources, Headers), then the
    machine code (Binaries); the border opens the section. The
    band's byte order proves it: each rank's objects stand before
    the next rank's."""
    bb, _ = seed
    entries = parse_seed()
    by_id = {e["id"]: e for e in entries}
    walk = band_walk(bb, len(bb))
    # the bootstrap section's members in byte order (past the border);
    # the P2A ids (the bootstrap table 495) are the builder's own
    # kinds — the rank walk steps over them, never the tree's
    p2a_ids = set(range(494, 511))
    in_bootstrap = False
    ranks: list[tuple[int, int]] = []  # (rank, id) in byte order
    for step in walk:
        oid = int(step["id"])
        if oid in p2a_ids:
            continue
        e = by_id[oid]
        if e["kind"] == "border":
            in_bootstrap = parse_info(e["info"])["band.border.weight"] == 240
            continue
        if in_bootstrap and section_of(e) == "bootstrap":
            ranks.append((LAY_RANK[e["kind"]], oid))
    # the ranks never fall as the walk goes: monotone by dependency depth
    for i in range(1, len(ranks)):
        assert ranks[i][0] >= ranks[i - 1][0], (
            f"the lay law: rank fell at id {ranks[i][1]} (after {ranks[i - 1][1]})"
        )
    # the ranks present: 0 (modules), 1 (faces), 2 (impls), 3 (texts), 4 (binaries)
    present = sorted({r for r, _ in ranks})
    assert present == [0, 1, 2, 3, 4]


def test_the_chain_calls_stay_in_bootstrap() -> None:
    """Round W1 (seed.md — *The bootstrap section*): the boot chain
    is call-closed — every door the chain calls sits in the
    bootstrap section (heavier-or-equal), the doors that stay in
    core are NOT called by the chain. The proof walks the C
    sources' own call graph (the units the seed ships): every
    call edge from a moved unit lands on a moved unit."""
    entries = parse_seed()
    assert entries  # the tree parses
    moved_units = {
        "bootstrap/seat.c", "bootstrap/setup.c", "bootstrap/pack.c", "bootstrap/unpack.c",
        "core/init.c", "core/call.c", "core/find.c", "core/len_get.c",
        "core/word_get.c", "core/make.c", "core/bytes_get.c",
        "band/open.c", "band/save.c", "band/walk.c", "band/write.c",
        "index/next.c", "index/build.c", "index/lookup.c",
        "compiler/compile.c", "compiler/lex.c", "compiler/parse.c", "compiler/emit.c",
    }
    floor = Path(__file__).resolve().parents[1] / "src" / "pymergetic" / "rxf" / "intrinsic"
    for unit in sorted(moved_units):
        text = (floor / unit).read_text()
        for m in re.finditer(r"pymergetic_rxf_intrinsic_([a-z_0-9]+)\(", text):
            callee = m.group(1)
            # the header-inline helpers ride their cluster's headers:
            # core's inline grammar and the bootstrap scan are not
            # unit calls — the alias table's targets are the UNITS
            door = callee
            if door.startswith(("core_layout", "core_caps", "core_ptr", "core_word",
                                "core_byte", "core_align", "core_is_word", "core_make_measure",
                                "core_make_write", "core_pairs", "core_header", "core_bit_count")):
                continue  # the header grammar (core/__init__.h), not a unit call
            if door.startswith("bootstrap_scan"):
                continue  # the bootstrap package's own header helper
            # find the defining file
            hits = [p for p in sorted(floor.rglob("*.c")) if re.search(
                rf"\n(int|void|size_t|uint64_t|uint8_t|const uint8_t \*|int64_t)\s+\**\s*pymergetic_rxf_intrinsic_{door}\s*\(", p.read_text())]
            if not hits:
                continue  # a header snippet (static inline): no unit to move
            rel = str(hits[0].relative_to(floor))
            assert rel in moved_units, (
                f"the call law: the chain's unit {unit} calls {callee} "
                f"({rel}) which stayed outside the bootstrap section"
            )


def test_the_seed_ships_real_binaries() -> None:
    """Round 12a (seed.md: 'the real bytes come from the floor's own
    compiler — the self-host round'): every binary the compiler
    reads today carries REAL machine bytes, not the signature. The
    proof: the seed's seat binary (the floor's loader stub) EXECUTES
    from the band and finds a packed band inside an image."""
    import ctypes

    bb, _offsets = build_seed()

    # the SEAT's binary leaf: seed.md's tree names it (the seat Face
    # 80, its Impl 171 (round 17's shift), the binaries under it — the x86_64 one). A
    # calling unit's payload would bake the trampoline address (the
    # resolution is run time); the SEAT calls nothing — its bytes
    # stand alone. Look the id up and execute exactly it.
    import pymergetic.rxf.core as _ext

    entries = parse_seed()
    by_id = {e["id"]: e for e in entries}
    seat_impl = by_id[171]  # seed.md: the seat Face 80's live Impl (the round-17 shift: the op Faces walked before the Impls)
    bin_kids = [
        k for k in entries
        if k["parent"] == seat_impl["id"] and k["kind"] == "binary"
    ]
    x86_bin = next(k for k in bin_kids if parse_info(k["info"]).get("arch") == ARCH_X86_64)
    # the save builds the root's pair table (the lookup reads it)
    from pymergetic.rxf.intrinsic.bootstrap import setup as band_setup

    assert band_setup(bb, len(bb), 0x40000000), "the save names every object"
    off = lookup(bb, x86_bin["id"])
    assert off is not None, "the seat's x86 binary is in the band"
    # the object's honest length (the measure door) — the payload
    # rides inside; a fixed slice would cut the code mid-stream
    obj_len = _ext.intrinsic.core.measure(bb, off)
    assert obj_len is not None and obj_len > 0
    obj = bytes(bb[off : off + obj_len])
    marker = obj.find(b"\x55\x48\x89\xe5")
    assert marker >= 0, "the seat binary holds real x86 code"
    seat_code = obj[marker:]

    # the packed image: seat bytes in front, the band behind
    import sys
    from pathlib import Path

    sys.path.insert(0, str(Path(__file__).resolve().parent))
    from test_rxf_bootstrap import build_init_band

    band, frontier, *_ = build_init_band()
    image = bytearray(4096)
    image[:64] = b"\xab" * 64
    image[64 : 64 + frontier] = band[:frontier]

    libc = ctypes.CDLL(None)
    libc.mmap.restype = ctypes.c_void_p
    addr = libc.mmap(
        ctypes.c_void_p(0),
        ctypes.c_size_t(8192),
        ctypes.c_int(7),
        ctypes.c_int(0x22),
        ctypes.c_int(-1),
        ctypes.c_size_t(0),
    )
    assert addr, "the executable page maps"
    ctypes.memmove(addr, seat_code, len(seat_code))
    fn = ctypes.CFUNCTYPE(
        ctypes.c_int, ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)
    )(addr)
    out = ctypes.c_size_t(0)
    rc = fn(bytes(image), len(image), ctypes.byref(out))
    assert rc == 0, "the seed's seat binary answers the find"
    assert out.value == 64, f"the band sits behind the loader bytes, got {out.value}"
