"""The seed band: the docs' tree as a real band.

The seed is the first RXF image (docs/specs/architecture/seed.md):
8259 objects in walk order — the name tree (root, modules, Faces),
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
the extension byte), the circle words (identity.prev/next — round
CH: the id circle identity.md promises, threaded in mint order
through every object the band names, the root closing it), and
proves the answer with the
floor's own reader: open finds the stamp, walk counts 8259, find
resolves pymergetic.rxf.intrinsic.core.measure to its id, lookup
answers every id, the source of measure reads back as its own
unit's bytes.

ROUND 21 — THE SELFHOST WIRING (rung 7, seed.md's round-21
paragraph): the tree gains pymergetic.rxf.selfhost (the module +
the lower/print/writer submodules + their three Sources, ids
511-517 — the tree holds 501 objects) and the builder lowers the
three .rx texts through the FLOOR door at build time
(lower_selfhost_family — seed.py's own build path): the family
(the entry defs' Faces + Impls whose payloads ARE the step
streams, the frames, the doc and note children) rides the STDLIB
section between the selfhost tree and the section's table. The
census: 8259 objects (539 pre-family + 7673 family (round IN: the bases grammar grew the sources — CX's composed constructs, then IN's inheritance wires); ROUND LX moved the start — the lay doors mint_pool/fill/take joined the tree (ids 518-538) and the writer's stub defs retired (three families fewer)) — the root's
index room grows 2048 → 8192 pairs (the K1 amendment's own law:
the room is the root's own) so the family's pairs ride the root
table whole, no mid-build ring growth. THE HONEST LAW: the seed
build uses the C door ONCE on .rx text (the last external use);
every later band lowers through the composed path (rung 6's
writer) — what retires is the RUNTIME external dependency.
"""

from __future__ import annotations

import re
from collections.abc import Callable
from pathlib import Path

import pytest

from pymergetic.rxf.intrinsic.band import open as band_open
from pymergetic.rxf.intrinsic.band import save as band_save
from pymergetic.rxf.intrinsic.band import walk as band_walk
from pymergetic.rxf.intrinsic.core import bytes_get, bytes_name, find, word_get
from pymergetic.rxf.intrinsic.index import lookup
from pymergetic.rxf.tools.writer.seed import (
    LAY_RANK,
    SELFHOST_FIRST_FAMILY_ID,
    SELFHOST_MODULE_ID,
    binary_bytes_of,
    check_weight_laws,
    header_bytes_of,
    lower_selfhost_family,
    parse_info,
    parse_seed,
    section_of,
    section_weight_of,
    source_bytes_of,
)

# the caps bits (types/object.h)
C2_ME = 0x01
C2_IDENTITY_PREV = 0x02  # caps 2 bit 1 — the circle (round CH)
C2_IDENTITY_NEXT = 0x04  # caps 2 bit 2 — the circle (round CH)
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
C5_LAYOUT_WIDTH = (
    0x04  # types/object.h CAPS5_LAYOUT_WIDTH (language.md — the layout caps family)
)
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
C7_ALIAS_COUNT = 0x20
C7_USE_COUNT = 0x40
C7_EDITION_BIND = 0x80
C8_INDEX_RANGE_LOW = (
    0x01  # caps 8 bit 0 (dafc8a9's reserved name, carried by the section tables)
)
C8_INDEX_RANGE_HIGH = 0x02  # caps 8 bit 1
C8_PLACEHOLDER_OWNER = 0x08  # caps 8 bit 3 — the placeholder names its register (P2A)
C8_DOOR_ARGV = 0x10  # caps 8 bit 4 — code.door.argv (DS)
C8_DOOR_ANSWER = 0x20  # caps 8 bit 5 — code.door.answer (DS)
C8_DOOR_SCRATCH = 0x40  # caps 8 bit 6 — code.door.scratch (DS)
C8_DOOR_INOUT = 0x80  # caps 8 bit 7 — code.door.inout (DS)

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

    The registries (round 12b/12c): the bridge resolves the CALL
    slots (round BX — the REAL bridge: each slot dispatches to the
    callee the unit's call table names, the door's own C ABI
    through ctypes — the emitted bytes bake only the trampoline
    address, the holder of the last emit call carries the live
    table), the member offsets and the type sizes are the
    layout_t truth the header walk spells."""
    from pymergetic.rxf.intrinsic.compiler import emit as compiler_emit
    from pymergetic.rxf.intrinsic.compiler import parse as compiler_parse
    from pymergetic.rxf.tools.writer.seed import real_bridge_of

    arch = info.get("arch", 0)
    src = source_bytes_of(impl_id, entries, by_id)
    if not src:
        return None

    # ROUND DS — THE SEAT TRAMPOLINES: take/save's real bodies are
    # outside the subset (the static helpers, the ring walks — they
    # do not parse); their x86 Binaries carry the seat's TRAMPOLINE
    # units instead — one function, one bridge call, the door's own
    # C ABI forwarded through the one baked bridge word. The
    # trampolines emit with a SLOT BASE so several units share one
    # bridge table: mint_pool's slots 0..2 stand beside take's 3 and
    # save's 4 (the python seat's one-holder law — the LAST emit call
    # holds the live table, the bridge's dispatch answers by the
    # baked slot).
    seat_base = 0
    if impl_id in (533,):  # take's Impl (532 the Face): slot 3
        src = (
            Path(__file__).resolve().parent.parent
            / "src" / "pymergetic" / "rxf" / "intrinsic" / "index" / "take_seat.c"
        ).read_bytes()
        seat_base = 3
    elif impl_id in (159,):  # save's Impl (64 the Face): slot 4
        src = (
            Path(__file__).resolve().parent.parent
            / "src" / "pymergetic" / "rxf" / "intrinsic" / "band" / "save_seat.c"
        ).read_bytes()
        seat_base = 4

    tree = compiler_parse(src)
    if tree is None:
        return None
    bridge = real_bridge_of(tree["calls"])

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
            code = compiler_emit(src, 40, bridge, members, types, slot_base=seat_base)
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
    """The seed band: 8259 objects in walk order + the id→offset map.

    ``seal`` (round S1 — build_sample --lz4): a payload transform for
    the Source and Header payloads — the sealed bytes ride the band
    as the object's own payload (the length word names the sealed
    length, the honest shape). None: the plain seed every test pins.

    ROUND 21 — the build's two phases: the TREE lays first (the
    501 entries, the P2A objects, the borders), then the FAMILY
    phase lowers the three .rx texts through the floor door
    (lower_selfhost_family — the door reads the pair tables, so
    a save names the tree first) and the stdlib table — the
    section's own room — lays BEHIND the family (the stdlib
    census: the border, the selfhost tree, the family, the
    table). The lay cursor answers the band's true end; the
    trailing build room is trimmed before the band returns.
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
    # the lay cursor: the band's objects end here. The family
    # phase (round 21) EXTENDS the band for the floor door's
    # writes, so len(band) is no longer the lay end once it runs —
    # the cursor is the truth; the final trim cuts the band at it.
    cursor = 0

    def lay(obj: bytes, oid: int) -> int:
        nonlocal cursor
        off = cursor
        if off + len(obj) > len(band):
            band.extend(b"\x00" * (off + len(obj) - len(band)))
        band[off : off + len(obj)] = obj
        offsets[oid] = off
        cursor = off + len(obj)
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
    for kids in children.values():
        ids = [
            k["id"] for k in kids if k["kind"] in ("module", "face", "impl", "border")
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
        if e["kind"] != "border"
        and e["kind"] != "root"
        and section_of_entry(e) == "bootstrap"
    ]
    rest = [
        e
        for e in entries
        if e["kind"] != "border"
        and e["kind"] != "root"
        and section_of_entry(e) != "bootstrap"
    ]
    bootstrap_objects = sorted(marked, key=lambda x: (lay_rank(x), x["id"]))
    # ROUND 21 — the selfhost tree (the stdlib-marked entries,
    # ids 511-517: the module, the submodules, the Sources) lays
    # INSIDE the stdlib section, right behind its border, before
    # the family the floor door lowers behind them
    selfhost_tree = sorted(
        (e for e in rest if section_of_entry(e) == "stdlib"),
        key=lambda x: x["id"],
    )
    catalog_rest = sorted(
        (e for e in rest if e["kind"] != "binary" and section_of_entry(e) != "stdlib"),
        key=lambda x: x["id"],
    )
    binaries_rest = sorted(
        (e for e in rest if e["kind"] == "binary"),
        key=lambda x: x["id"],
    )
    lay_order: list[dict] = []  # filled below: the root, then the sections
    lay_order.append(entries[0])  # the root opens the band
    lay_order.append(
        bootstrap_border
    )  # round W1: the boot chain's border, right behind the root
    lay_order.extend(bootstrap_objects)
    lay_order.append(core_border)  # the core border opens the rest of the catalog
    lay_order.extend(catalog_rest)
    # the stdlib border opens the selfhost (round 21): the tree
    # modules and their Sources first, the family the build lowers
    # behind them (the stdlib table closes the section AFTER the
    # family — it lays post-family below)
    lay_order.append(stdlib_border)
    lay_order.extend(selfhost_tree)
    # the two empty anchors (round S3) and the original border
    # open the binaries. Every border still opens its section.
    lay_order.append(driver_border)
    lay_order.append(os_border)
    lay_order.append(original_border)
    lay_order.extend(binaries_rest)
    lay_order.append(state_border)  # the state section ships empty
    lay_order.append(temp_border)  # the temp border opens the temp section
    lay_order.append(
        closing_border
    )  # round S4: the closing border, the walk's LAST object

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
            walk_section = section_of_weight(
                parse_info(e["info"])["band.border.weight"]
            )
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
        {
            "kind": "placeholder",
            "name": None,  # round CH: the doors lay placeholders UNNAMED (fill.c's law)
            "id": sid,
            "info": "",
            "parent": None,
        }
        for sid in series_ids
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

    def lay_entry(e: dict) -> None:
        """One entry's lay (the big switch below): the loop's body
        as a function so the family phase can run BETWEEN the
        stdlib tree's lay and the stdlib table's lay (round 21 —
        the family lands behind the tree, the table closes the
        section behind the family)."""
        oid = e["id"]
        kind = e["kind"]
        info = parse_info(e["info"])
        parent = e["parent"]

        # ROUND CH — the circle's thread (identity.md — *The
        # circle*: "prev and next close a circle through the
        # objects, in the order they were made, oldest first. The
        # root closes it"): the seed's ids ARE the mint order (the
        # builder mints as the tree walks), so the circle words
        # name the id neighbours — prev the id one below, next
        # the id one above, the last id's next the root. The family
        # ids (round 21, minted by the floor door past 539) join by
        # the same arithmetic once the family phase lays them; the
        # threading below runs AGAIN after the family (the words
        # of the objects already laid are rewritten through the
        # builder's own record — the same law the save's fill
        # follows, one writer, honest threading).
        if kind == "root":
            # the root: identity (the circle words included — the
            # root's prev names the NEWEST object, its next the
            # OLDEST, identity.md's own picture), index (8192 pairs
            # — the K1
            # amendment, grown by round 21 past round 17's 1024
            # stopgap and round K1's 2048: the family's pairs ride
            # the root whole, no mid-build ring growth; the
            # multi-table save (K1) carries the overflow past ANY
            # root size, the room is the root's own, never an
            # object-count law), bag, border, world, magic. The root's
            # reserve (round S4 — the reserve points inward): the room
            # the ROOT section wants behind its content — the root may
            # grow too (new alloc tables the save lays land there).
            # 512: small and lawful — the root section is nearly
            # static, one eighth of the growable sections' word.
            words = [
                (2, C2_ME, oid),
                (2, C2_IDENTITY_PREV, 0),  # the circle: threaded below (the newest)
                (2, C2_IDENTITY_NEXT, 0),  # the circle: threaded below (the oldest)
                (
                    2,
                    0x10,
                    16384,
                ),  # index.size (round CX: the composed constructs grew the family past 8192 —
                # the K1 law again: the room is the root's own, grown into exactly as intended)
                (2, 0x20, 0),  # index.count (filled by save)
                (2, 0x40, 0),  # index.prev
                (2, 0x80, 0),  # index.next
                (3, C3_BAG_HEAD, 1),  # pymergetic — the only root child
                # (round S2: the borders moved under pymergetic.rxf.borders)
                (3, C3_BAG_COUNT, 1),
                (6, C6_BORDER_WEIGHT, 255),
                (6, C6_BORDER_RESERVE, 512),
                # round 21: the tree's 518 objects (0..493 the old
                # tree, 494-510 the P2A, 511-517 the selfhost tree)
                # stand before the family; the floor door's mints
                # move the word as it lays the family (the final
                # save never touches it)
                (6, C6_WORLD_MINT, SELFHOST_FIRST_FAMILY_ID),
                (6, C6_WORLD_SIZE, 0),
                (6, C6_WORLD_END, world_end),
                (6, C6_MAGIC, MAGIC),
            ]
            payload = bytes(
                16384 * 16
            )  # the index table room (round CX: grown past 8192 — the composed constructs
            # doubled the family; the K1 law's own growth)
            obj = make_leaf(None, words, b"", payload)
            lay(obj, oid)
            return

        # the name (every object but the root carries one; the
        # placeholders carry none — round CH's diet, fill.c's law)
        name = e["name"].encode() if e["name"] and e["name"] != "Impl" else None
        if kind == "impl":
            name = None

        # the circle words: the id neighbours (mint order), laid
        # with the object's own words; the root's words close the
        # circle from both ends (thread_circle below rewrites the
        # ends once every object stands)
        prev_id = oid - 1 if oid > 0 else 0
        next_id = oid + 1
        words: list[tuple[int, int, int]] = [
            (2, C2_ME, oid),
            (2, C2_IDENTITY_PREV, prev_id),
            (2, C2_IDENTITY_NEXT, next_id),
        ]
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
                if k["kind"] in ("module", "face", "border", "source")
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
            # ROUND BX — THE ALIAS PAIRS (code.md — the alias table):
            # a subset unit's CALL nodes hold only slot numbers; the
            # Impl's pairs name the targets ((slot, Impl id), the
            # parse's call-table order — the real binary's callee
            # doors). The info field spells the edges
            # (code.alias.count → N, alias.<i> → Impl id); the word
            # and the pairs ride the Impl the bit order names
            # (include ids, binary pairs, then alias pairs).
            alias_pairs: list[tuple[int, int]] = []
            alias_count = info.get("code.alias.count")
            if isinstance(alias_count, int):
                for slot in range(alias_count):
                    target = info.get(f"alias.{slot}")
                    if isinstance(target, int):
                        alias_pairs.append((slot, target))
                if alias_pairs:
                    words.append((7, C7_ALIAS_COUNT, len(alias_pairs)))
            # ROUND DS — THE DOOR SHAPE (bit-map.md — The door shape):
            # a door Impl the composed writer CALLS carries the four
            # shape words on caps 8 (the door's own C ABI mapped onto
            # the CALL step; the info field spells them like the alias
            # lines do — code.door.argv → N ...). The doors' C ABIs
            # never change; the words only DESCRIBE them.
            door_argv = info.get("code.door.argv")
            if isinstance(door_argv, int):
                words.append((8, C8_DOOR_ARGV, door_argv))
                # answer/scratch/inout default 0/0/0 (absent = the
                # default) — the info names them when they differ
                words.append((8, C8_DOOR_ANSWER, int(info.get("code.door.answer", 0))))
                words.append((8, C8_DOOR_SCRATCH, int(info.get("code.door.scratch", 0))))
                words.append((8, C8_DOOR_INOUT, int(info.get("code.door.inout", 0))))
            # the pairs after the last word: include ids, then binary
            # pairs, then alias pairs (bit-map.md's bit order)
            pair_parts = []
            for h in hdr_kids:
                pair_parts.extend(int(h["id"]).to_bytes(8, "little"))
            for b in bin_kids:
                arch = ARCHS[b["name"]]
                pair_parts.extend(int(arch).to_bytes(8, "little"))
                pair_parts.extend(int(b["id"]).to_bytes(8, "little"))
            for slot, target in alias_pairs:
                pair_parts.extend(int(slot).to_bytes(8, "little"))
                pair_parts.extend(int(target).to_bytes(8, "little"))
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
            return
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
            # no-gap law), and the caps-8 placeholder.owner word
            # naming the register — the ownership, legible to
            # every seat. ROUND CH — THE DIET: the ring
            # self-words (ring.inst.prev/next) retire — the owner
            # word alone identifies a placeholder (take refuses
            # anything without caps 8 bit 3, the register's words
            # name the series), and nothing ever read the
            # self-words; the circle words (identity.prev/next,
            # threaded with every object) take their place — the
            # placeholder is a band citizen of the circle.
            words += [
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
                nonlocal cursor
                cursor = off
                obj = make_leaf(name, words, pairs, data)
                lay(obj, oid)

    # ROUND 21 — THE TWO-PHASE LAY: the head (everything through the
    # selfhost tree) lays first, then the FAMILY phase lowers the
    # three .rx texts through the floor door, then the stdlib table
    # (the section's own room, its census grown by the family) and
    # the tail (driver/os/original/state/temp, the binaries, the
    # register, the series, the closing border) lay behind it.
    split_at = next(i for i, e in enumerate(p2a_lay_order) if e is driver_border)
    for e in p2a_lay_order[:split_at]:
        lay_entry(e)

    # ---- THE FAMILY PHASE (round 21 — the seed build lowers the
    # selfhost ONCE through the floor door; seed.py's build path)
    FAMILY_ROOM = 8 * 1024 * 1024  # the door lays at the frontier
    band.extend(b"\x00" * FAMILY_ROOM)
    # ROUND CH — the circle's cursor names the tree's newest BEFORE
    # the family lays (lower.c reads it once at its start: the
    # family's first object threads its prev from the cursor)
    from pymergetic.rxf.intrinsic.core import word_set

    assert word_set(band, 0, 2, C2_IDENTITY_PREV, max(offsets)) is True
    submodule_ids = {e["name"]: e["id"] for e in selfhost_tree if e["kind"] == "module"}
    frontier, family_ids = lower_selfhost_family(band, cursor, submodule_ids)
    cursor = frontier
    # the family's offsets (the door appended the pairs itself):
    # the stdlib table's provisional payload and the tests' pins
    # read them
    for oid in family_ids:
        offsets[oid] = lookup(band, oid)
    # the stdlib census grows by the family; the table closes the
    # section BEHIND the family
    section_members["stdlib"].extend(family_ids)
    stdlib_table_entry = table_entry("stdlib", table_ids["stdlib"])
    for e in [stdlib_table_entry, *p2a_lay_order[split_at:]]:
        lay_entry(e)

    # ROUND CH — THE CIRCLE CLOSES (identity.md — *The circle*):
    # the family objects (laid by the floor door mid-build, when
    # the mint's cursor sat at the tree's newest-before-the-split)
    # and the tail tree objects behind them (laid after the
    # family) splice at the seam — the builder rethreads the WHOLE
    # circle from its own records once every object stands: every
    # object's prev/next name its id neighbours (the mint order),
    # the LAST member's next closes on the root, and the root's
    # two words name the ends: next the OLDEST member, prev the
    # NEWEST. One pass, word_set through the builder's offsets —
    # the same law fill.c threads a batch with.
    from pymergetic.rxf.intrinsic.core import word_set

    all_ids = sorted(offsets)
    for i, oid in enumerate(all_ids):
        want_prev = all_ids[i - 1] if i > 0 else all_ids[-1]
        want_next = all_ids[i + 1] if i + 1 < len(all_ids) else 0
        off = offsets[oid]
        assert word_set(band, off, 2, C2_IDENTITY_PREV, want_prev) is True
        assert word_set(band, off, 2, C2_IDENTITY_NEXT, want_next) is True
    # the root's words: prev the newest, next the oldest (id 1)
    assert word_set(band, 0, 2, C2_IDENTITY_PREV, all_ids[-1]) is True
    assert word_set(band, 0, 2, C2_IDENTITY_NEXT, all_ids[1]) is True

    # the band ends at the cursor: the build room trims away
    del band[cursor:]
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
    """The built seed band: 8259 objects, saved (the pairs follow the walk)."""
    band, offsets = build_seed()
    bb = bytearray(band)
    assert band_save(bb, len(bb)) is True
    return bb, offsets


def test_the_seed_holds_501_objects() -> None:
    """seed.md: 110 named objects before round 21 (the op cluster's
    module and 16 door Faces join; the round-S2 borders module
    rides the mint's last id; the three arch leaves count as
    Faces — round S5: the arch kind flattened, the FACE carries
    the type), 88 Impls (the 16 op door Impls join), 115 Sources
    and Headers (the op doors' units and the selfhost .rx texts
    join), 168 Binaries (the op doors' three per arch join), 9
    section borders (round W1: the bootstrap border 240 joins
    between root and core; round S3: stdlib, driver, os anchor
    between core and original; round S4: the closing border 0
    joins behind temp — the band's end object) — 487 objects;
    round C1 joins the ACTORS (credit.md): the
    actors/authors/teams modules, the team core module, rouven's
    author Face and its Impl — 6 more, 494 objects. ROUND 21
    joins the SELFHOST TREE: the module + the lower/print/writer
    submodules (4 modules, ids 511-514) and their three Sources
    (ids 515-517) — 7 more, 501 tree objects; the P2A objects
    (8 tables, the register, 8 placeholders) hold ids 494-510,
    the family (the build's own lay) mints from 539 (LX): 8259 objects
    in all."""
    entries = parse_seed()
    from collections import Counter

    kinds = Counter(e["kind"] for e in entries)
    assert "arch" not in kinds  # round S5: the arch kind retired
    assert kinds["root"] == 1
    assert (
        kinds["module"] == 27
    )  # + op, actors/authors/teams/core (C1), selfhost/lower/print/writer (21)
    # + the 16 op door Faces, + rouven (C1), + the three arch leaves (S5)
    assert kinds["face"] == 95  # + mint_pool/fill/take (LX)
    assert kinds["impl"] == 92  # + the 16 op door Impls, + rouven@V1 (C1), + the three lay-door Impls (LX)
    assert kinds["source"] == 62  # + the three selfhost .rx texts (21), + the three lay-door units (LX)
    assert kinds["header"] == 59  # + the three lay-door headers (LX)
    assert kinds["binary"] == 177  # + the three lay doors' nine (LX)
    assert kinds["border"] == 9  # round W1 (bootstrap) + round S4 (closing)
    assert len(entries) == 522  # the TREE holds 522 (501 + the three lay doors' 21, LX); the P2A objects (8 tables,
    # the register, 8 placeholders — the builder's own kinds, never
    # in seed.md's HTML) hold 494-510, the selfhost tree 511-517,
    # and the family the floor door lowers mints from 539: 8259
    # objects in all
    # S5: the three arch leaves are Faces whose type.face names the arch
    # Face (id 7) — the objects keep their ids, words and parents
    arch_kids = [e for e in entries if e["id"] in (40, 41, 42)]
    assert all(e["kind"] == "face" for e in arch_kids)
    assert all(parse_info(e["info"])["type.face"] == 7 for e in arch_kids)
    # ROUND 21: the selfhost tree — the ids, the parents, the stdlib marker
    sh = {e["id"]: e for e in entries if 511 <= e["id"] <= 517}
    assert len(sh) == 7
    assert sh[SELFHOST_MODULE_ID]["name"] == "selfhost"
    for oid, parent in (
        (512, 511),
        (513, 511),
        (514, 511),
        (515, 512),
        (516, 513),
        (517, 514),
    ):
        assert sh[oid]["parent"] == parent
    for e in sh.values():
        assert section_of(e) == "stdlib"  # the round-21 placement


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
    # flip: the same objects, the same offsets, the same
    # words — the S5 law proven (the kind spelling moved nothing).
    # ROUND T1: the seed ships the floor's CURRENT source texts
    # (code.md: the seed carries its own sources) — the tier's
    # new units and grown sources move the Source/Header payloads
    # and with them the offsets and world.size: the pin moves with
    # the tree it names. ROUND 21 moves it again: the selfhost
    # tree and the family join the band (the root's index room
    # grows 2048 → 8192, the stdlib section fills), the family's
    # own objects carry their door-laid words. The include-law
    # fix (save.c drops its two dead umbrella includes) and the
    # working-room comment ride the same law: save.c is a seed
    # source, its text moves the digest. ROUND 22 re-pinned the
    # census (4258 -> 8259, the grown selfhost sources; LX: 8259). ROUND S6
    # re-pins the digest once more: the emit reads the name —
    # emit.c/emit.h/tier.c/compile.c are SEED SOURCES, their grown
    # texts (the name resolution, the emit-target law) move the
    # Source payloads and with them the offsets. THE TRIPLE WAVE
    # moves it once more: LX (the lay doors' tree, the grown
    # writer), CH (the circle words thread through the whole
    # band — the format GREW honestly: every object's prev/next
    # now ride; the placeholder diet retired the ring self-words),
    # and W3 (tier.c's wasm32 back end). The pin rides the tree
    # it names.
    assert (
        h.hexdigest()
        == "0012ab1dcc39fb37c26668d5eacea40f6676d8fa39471233d9b05671a31ce3c6"
    )
    # ROUND CX re-pins the digest: the composed constructs' grown sources (the class family
    # walk, the ctor/copy/template rvalues, the import paths, the print's class spellers)
    # move the Source payloads, the family census (8259) and the root's index room
    # (8192->16384, the K1 law again). The pin rides the tree it names.
    # ROUND BX re-pins once more, last of the concurrent wave: the bitwise subset's
    # grown sources (parse.c's bit-and level and address-of-member, emit.c's three
    # arch arms, the mint_pool rewrite whose Impl now carries the door's real binary
    # and the alias pairs naming its callee doors) move the Source payloads and
    # mint_pool's Impl bytes — the census holds (7950), the pin rides the tree it
    # names (the concurrent save.c/selfhost21.c lint wave rides in it too).


def test_open_answers_the_world_words(seed: tuple[bytearray, dict]) -> None:
    bb, _ = seed
    opened = band_open(bb)
    assert isinstance(opened, dict)
    assert opened["root_off"] == 0
    assert (
        opened["world_mint"] == 8259
    )  # 522 tree + 17 P2A + 7411 family (rounds 21-LX; CX: the composed constructs grew the family)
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
    # the mint stays the mint: the round-21 census, the world words
    # unchanged by the actors' own round
    assert word_get(bb, 0, 6, 0x10) == 8259  # world.mint


def test_the_walk_counts_every_object(seed: tuple[bytearray, dict]) -> None:
    """The band opens and walks: 8259 steps, gate to gate."""
    bb, _ = seed
    steps = band_walk(bb, len(bb))
    assert isinstance(steps, list)
    assert len(steps) == 8259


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
    assert (
        matched == 62
    )  # every door's unit ships (the op doors + the selfhost .rx texts join)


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
    assert (
        matched == 59
    )  # every door's header ships (the op doors join; the selfhost carries none)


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
    borders_module = next(
        e for e in entries if e["kind"] == "module" and e["name"] == "borders"
    )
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
    borders_module = next(
        e for e in entries if e["kind"] == "module" and e["name"] == "borders"
    )
    assert (
        borders_module["id"] == 485
    )  # the mint's answer, the last id (the op cluster shifted the mint)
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
    assert (
        word_get(bb, rxf_off, 3, C3_BAG_COUNT) == 6
    )  # types, arch, intrinsic + borders + actors (C1) + selfhost (21)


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
    # the placeholders — the builder's own kinds) and the FAMILY
    # ids (round 21 — the door's own lay, never in seed.md's HTML):
    # their sections follow from the BORDER WALK alone, never from
    # the tree
    p2a_ids = {
        494,
        495,
        496,
        497,
        498,
        499,
        500,
        501,
        502,
        503,
        504,
        505,
        506,
        507,
        508,
        509,
        510,
    }
    family_ids = set(range(SELFHOST_FIRST_FAMILY_ID, 8259))
    synthetic = p2a_ids | family_ids
    section = "root"
    seen: dict[str, list[int]] = {}
    for step in walk:
        oid = int(step["id"])
        if oid in synthetic:
            seen.setdefault(section, []).append(oid)
            continue
        e = by_id[oid]
        if e["kind"] == "border":
            weight = parse_info(e["info"])["band.border.weight"]
            section = section_of_weight(weight)
        seen.setdefault(section, []).append(oid)
    assert seen["root"] == [0, 494]  # the root itself + its section table (P2A)
    assert (
        seen["bootstrap"][0] == 492
    )  # the bootstrap border opens the boot chain (round W1)
    assert (
        seen["bootstrap"][1] == 1
    )  # the lay law: the spine modules first (pymergetic)
    assert (
        seen["bootstrap"][-2] == 408
    )  # the machine code last (unpack's wasm32 binary)
    assert seen["bootstrap"][-1] == 495  # the bootstrap table closes the section (P2A)
    assert seen["core"][0] == 478  # the core border opens the core section
    assert (
        seen["core"][-2] == 535
    )  # the LX lay doors close the catalog's tree objects (mint_pool/fill/take — take's header, id 535; the actors no longer last)
    assert seen["core"][-1] == 496  # the core table closes the section (P2A)
    # ROUND 21 — the stdlib section: the border opens the selfhost
    # tree (ids 511-517), the family rides behind it (ids 518…,
    # the door's lay), the table closes the section
    assert seen["stdlib"][0] == 479  # the stdlib border opens the section
    assert seen["stdlib"][1:8] == [
        511,
        512,
        513,
        514,
        515,
        516,
        517,
    ]  # the selfhost tree
    assert seen["stdlib"][8] == SELFHOST_FIRST_FAMILY_ID  # the family opens at 539 (LX: the doors moved the start)
    assert (
        seen["stdlib"][-2] == 8258
    )  # the family closes at the mint's last answer (IN census: the bases grammar grew the sources)
    assert seen["stdlib"][-1] == 497  # the stdlib table (P2A) closes the section
    assert len(seen["stdlib"]) == 1 + 7 + 7720 + 1  # border + tree + family + table (DS: the writer grew — lay_one joins)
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
    assert seen["closing"] == [
        493
    ]  # round S4: the closing border, the walk's LAST object
    assert (
        int(walk[-1]["id"]) == 493
    )  # the walk order law: heaviest first, the 0-weight closes
    # round W1's move: the boot chain's 163 marked objects + the border
    # + the bootstrap table (P2A)
    assert len(seen["bootstrap"]) == 1 + 163 + 1
    # the core keeps the rest of the catalog: the border + 309 - 96
    # moved + the C1 actors (the borders module moved to bootstrap —
    # the tree law) + the core table (P2A)
    assert len(seen["core"]) == 1 + 309 - 96 + 6 + 12 + 1
    # the border + the binaries that stayed (66 moved to bootstrap)
    # + the original table (P2A)
    assert len(seen["original"]) == 1 + 168 - 66 + 9 + 1
    # the C law mirror: the border weights land the objects in the
    # nine sections plus the closing floor (the of() door's
    # arithmetic — living_band.c proves the C side), the ladder
    # monotone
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
    assert (
        section_of_weight(0) == "closing"
    )  # of(0) = 0, the round-S4 floor: the closing border names itself
    assert (
        section_of_weight(1) == "temp"
    )  # every positive weight below temp lands in temp, never behind the closing border
    assert (
        section_of_weight(230) == "bootstrap"
    )  # of(230) = 240, the C answer (round W1)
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
    assert (
        word_get(bb, off, 6, C6_BORDER_RESERVE) == 4096
    )  # growable: the boot chain grows
    assert word_get(bb, off, 3, C3_LINK_PARENT) == 485  # the borders module
    assert find(bb, b"pymergetic.rxf.borders.bootstrap") == off
    # the root's mint names the fresh count (round 21: the family joined)
    assert word_get(bb, 0, 6, C6_WORLD_MINT) == 8259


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
    assert (
        temp_pos == len(walk) - 11
    )  # temp's ten objects (border, register, series) + closing behind it
    # the mint names the fresh count (round 21 + LX: 8259 objects)
    assert word_get(bb, 0, 6, C6_WORLD_MINT) == 8259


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
        parse_info(e["info"])["band.border.weight"]: e
        for e in entries
        if e["kind"] == "border"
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
    # kinds and the family ids (round 21) the door's own lay — the
    # rank walk steps over both, never the tree's
    p2a_ids = set(range(494, 511)) | set(range(SELFHOST_FIRST_FAMILY_ID, 8259))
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
        "bootstrap/seat.c",
        "bootstrap/setup.c",
        "bootstrap/pack.c",
        "bootstrap/unpack.c",
        "core/init.c",
        "core/call.c",
        "core/find.c",
        "core/len_get.c",
        "core/word_get.c",
        "core/make.c",
        "core/bytes_get.c",
        "band/open.c",
        "band/save.c",
        "band/walk.c",
        "band/write.c",
        "index/next.c",
        "index/build.c",
        "index/lookup.c",
        "index/chain.c",
        "compiler/compile.c",
        "compiler/lex.c",
        "compiler/parse.c",
        "compiler/emit.c",
    }
    floor = (
        Path(__file__).resolve().parents[1] / "src" / "pymergetic" / "rxf" / "intrinsic"
    )
    for unit in sorted(moved_units):
        text = (floor / unit).read_text()
        for m in re.finditer(r"pymergetic_rxf_intrinsic_([a-z_0-9]+)\(", text):
            callee = m.group(1)
            # the header-inline helpers ride their cluster's headers:
            # core's inline grammar and the bootstrap scan are not
            # unit calls — the alias table's targets are the UNITS
            door = callee
            if door.startswith(
                (
                    "core_layout",
                    "core_caps",
                    "core_ptr",
                    "core_word",
                    "core_byte",
                    "core_align",
                    "core_is_word",
                    "core_make_measure",
                    "core_make_write",
                    "core_pairs",
                    "core_header",
                    "core_bit_count",
                )
            ):
                continue  # the header grammar (core/__init__.h), not a unit call
            if door.startswith("bootstrap_scan"):
                continue  # the bootstrap package's own header helper
            # find the defining file
            hits = [
                p
                for p in sorted(floor.rglob("*.c"))
                if re.search(
                    rf"\n(int|void|size_t|uint64_t|uint8_t|const uint8_t \*|int64_t)\s+\**\s*pymergetic_rxf_intrinsic_{door}\s*\(",
                    p.read_text(),
                )
            ]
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
    seat_impl = by_id[
        171
    ]  # seed.md: the seat Face 80's live Impl (the round-17 shift: the op Faces walked before the Impls)
    bin_kids = [
        k for k in entries if k["parent"] == seat_impl["id"] and k["kind"] == "binary"
    ]
    x86_bin = next(
        k for k in bin_kids if parse_info(k["info"]).get("arch") == ARCH_X86_64
    )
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


# ----------------------------------------------------------------------
# ROUND 21 — THE SELFHOST RUNG 7: the seed carries the translator
# ----------------------------------------------------------------------

C4_FACE_CURRENT_R21 = 0x04  # version.face.current (the live Impl)


def _find_composed_def_r21(band: bytearray, module_id: int, name: bytes) -> int:
    """The composed def's Impl id on the SEED band: the module's Face
    child by name, its version.face.current (test_rxf_selfhost18's
    find_composed_def — the seed band carries the family now)."""
    moff = lookup(band, module_id)
    cur = word_get(band, moff, 3, C3_BAG_HEAD)
    for _ in range(word_get(band, moff, 3, C3_BAG_COUNT)):
        coff = lookup(band, cur)
        if bytes_get(band, coff, bytes_name) == name:
            return word_get(band, coff, 4, C4_FACE_CURRENT_R21)
        cur = word_get(band, coff, 3, C3_ITEM_NEXT)
    raise AssertionError(f"the composed def {name!r} does not hang under the module")


def _bind_params_r21(band: bytearray, impl: int, values: dict[bytes, int]) -> None:
    """Write the param frames' payload words (the argv bind by hand —
    test_rxf_selfhost18's bind_params, the seed band's own frames)."""
    ioff = lookup(band, impl)
    cur = word_get(band, ioff, 3, C3_BAG_HEAD)
    for _ in range(word_get(band, ioff, 3, C3_BAG_COUNT)):
        coff = lookup(band, cur)
        if bytes_get(band, coff, bytes_name) in values:
            at = coff + _payload_off_of(band, coff)
            band[at : at + 8] = values[bytes_get(band, coff, bytes_name)].to_bytes(
                8, "little"
            )
        cur = word_get(band, coff, 3, C3_ITEM_NEXT)


def _payload_off_of(band: bytearray, off: int) -> int:
    """The payload start of the object at off — test_rxf_lower's own
    helper (the proven reader; the seed band's proofs ride it)."""
    import sys
    from pathlib import Path

    sys.path.insert(0, str(Path(__file__).resolve().parent))
    from test_rxf_lower import _payload_off_of as _lower_payload_off_of

    return _lower_payload_off_of(band, off)


def test_r21_the_selfhost_modules_resolve_by_find(seed: tuple[bytearray, dict]) -> None:
    """RUNG 7's tree proof: the selfhost modules, their Sources and
    the entry defs resolve BY PATH on the SEED band — the translator
    is a first-class tree citizen (seed.md's round-21 paragraph),
    not a test-time lay."""
    bb, _ = seed
    for path in (
        b"pymergetic.rxf.selfhost",
        b"pymergetic.rxf.selfhost.lower",
        b"pymergetic.rxf.selfhost.print",
        b"pymergetic.rxf.selfhost.writer",
        b"pymergetic.rxf.selfhost.lower.source",
        b"pymergetic.rxf.selfhost.print.source",
        b"pymergetic.rxf.selfhost.writer.source",
    ):
        off = find(bb, path)
        assert off is not None, f"{path.decode()} resolves on the seed band"
    # the entry defs (the composed Faces) resolve too
    for path in (
        b"pymergetic.rxf.selfhost.lower.lower",
        b"pymergetic.rxf.selfhost.print.print",
        b"pymergetic.rxf.selfhost.writer.writer",
        b"pymergetic.rxf.selfhost.lower.pow256",
    ):
        off = find(bb, path)
        assert off is not None, f"{path.decode()} resolves on the seed band"


def test_r21_the_sources_read_back_byte_for_byte(seed: tuple[bytearray, dict]) -> None:
    """code.md's source law on the selfhost: the three Source objects
    read back as their own .rx texts, byte for byte — the seed
    carries the translator's sources like every source."""
    bb, _ = seed
    from pathlib import Path

    src_root = (
        Path(__file__).resolve().parents[1] / "src" / "pymergetic" / "rxf" / "selfhost"
    )
    for name, sid in (("lower", 515), ("print", 516), ("writer", 517)):
        off = lookup(bb, sid)
        assert off is not None
        text = bytes_get(bb, off, 0)
        want = (src_root / f"{name}.rx").read_bytes()
        assert text == want, f"the {name}.rx source does not read back as its own bytes"


def test_r21_the_pow256_piecework_runs_from_the_seed_band(
    seed: tuple[bytearray, dict],
) -> None:
    """RUNG 7's run proof: the SEED band carries a composed def whose
    stream the runner can run — pow256(3) answers 256^3 with NO C
    door in the loop (flow.run_of walks the family's own Impl; the
    frames, the stream and the def Face all ride the seed band).
    The round-18 test laid the family at TEST time; this rung's law
    is stronger: the family IS the seed."""
    from pymergetic.rxf.intrinsic.compiler import arch_x86_64
    from pymergetic.rxf.intrinsic.flow import run_of

    bb, _ = seed
    lo_module = word_get(bb, find(bb, b"pymergetic.rxf.selfhost.lower"), 2, C2_ME)
    impl = _find_composed_def_r21(bb, lo_module, b"pow256")
    assert impl != 0, "pow256's Impl resolves on the seed band"
    _bind_params_r21(bb, impl, {b"i": 3})
    ran = run_of(bb, impl, None, 5000, arch_x86_64)
    assert ran is not None and ran["ended"], "pow256 runs composed from the SEED band"
    assert ran["last_word"] == 16777216, "pow256(3) answers 256^3"


def test_r21_the_family_lands_in_stdlib_and_the_laws_hold(
    seed: tuple[bytearray, dict],
) -> None:
    """RUNG 7's placement proof: the family lands INSIDE the stdlib
    section (the border walk names every member's section) and the
    weight laws hold on the band's own words — the tree law (the
    family's Faces hang under the selfhost submodules, children
    same-or-lower weight), the call law (the streams' operator
    slots resolve through the alias pairs to the op doors' Impls,
    core 224 ≥ stdlib 208 — calls resolve toward heavier) and the
    type law (the Node struct's field objects name the u64 Face,
    core 224 ≥ 208)."""
    bb, _ = seed
    walk = band_walk(bb, len(bb))
    # the border walk names every member's section: the family ids
    # sit between the stdlib border (479) and the stdlib table (497)
    ids = [int(step["id"]) for step in walk]
    stdlib_at = ids.index(479)
    stdlib_end = ids.index(497)
    family = set(range(SELFHOST_FIRST_FAMILY_ID, 8259))
    members = set(ids[stdlib_at : stdlib_end + 1])
    assert family <= members, "every family object lands inside the stdlib section"
    # the stdlib table's own census names the family (the table's
    # range words span it: low 479, high 8258 — the CX census (the
    # composed constructs grew the sources))
    tbl_off = lookup(bb, 497)
    assert word_get(bb, tbl_off, 8, C8_INDEX_RANGE_LOW) == 479
    assert word_get(bb, tbl_off, 8, C8_INDEX_RANGE_HIGH) == 8258
    # the tree law: the family's own Faces hang under the submodules
    lo_off = find(bb, b"pymergetic.rxf.selfhost.lower")
    lo_id = word_get(bb, lo_off, 2, C2_ME)
    impl = _find_composed_def_r21(bb, lo_id, b"pow256")
    ioff = lookup(bb, impl)
    assert word_get(bb, ioff, 4, C4_IMPL_BIND) != 0
    # the entry def's Face hangs under the lower module (the door's
    # own lay — child 208 ≤ parent 208, the tree law's own words)
    face_id = word_get(bb, ioff, 4, C4_IMPL_BIND)
    foff = lookup(bb, face_id)
    assert word_get(bb, foff, 3, C3_LINK_PARENT) == lo_id
