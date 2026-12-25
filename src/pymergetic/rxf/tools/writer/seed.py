"""Build the seed band from the docs' tree.

The seed is the first RXF image (docs/specs/architecture/seed.md):
511 objects — the tree's 494 before round 21 (110 named — the op
cluster's module and 16 door Faces join them, and the round-S2
borders module), 88
Impls (the scalar ones carry layout.width; the 16 op door Impls
join), 112 Sources and Headers before round 21 (the op doors'
units join), 168
Binaries
(the op doors' three per arch join), 9 section borders
(bootstrap, core, stdlib, driver, os, original, state, temp and
the round-S4 closing border at weight 0 — the band's last object,
reserve 0;
round W1 joins the bootstrap border at weight 240 between root
and core; the three S3 anchors between core and original ship
empty, the borders reserve the room), and the round-C1 actors
(the authorship
axis: the actors/authors/teams modules, the team core module,
rouven's author Face and its Impl — credit.md; round C2 spells
the tree the plural law: authors and teams, the same ids). Round
P2A joins the PER-SECTION INDEX TABLES (id-index.md — *The
per-section tables*): one alloc object per section border
(root, bootstrap, core, stdlib, driver, os, original, state —
temp's objects are transient and the closing border owns
nothing, so they carry no table), each holding its section's
ids SORTED and the caps-8 range words
(alloc.index.range.low/high — dafc8a9's reserved names, now
carried by real objects) naming the id span it serves; the
whole-band root table stays (compatibility and id-range
queries), and the lookup walk's range jump skips a table whose
range does not hold the id. Round P2A joins the PLACEHOLDER
MINT'S PROOF OBJECTS (id-index.md — *The placeholder mint*):
one CPU register (temp, weight 80: a proof register — the async
runners create theirs at run start) and its placeholder series
(8 members, each carrying the caps-8 placeholder.owner word
naming the register) — every
intrinsic carries its unit, its
header and one binary per architecture. The tree sits in
``seed.md`` as HTML; the writer parses it, lays every object in
walk order (id order) and answers the band.

ROUND 21 — THE SELFHOST WIRING (rung 7 — seed.md's round-21
paragraph): the tree's selfhost module
(``pymergetic.rxf.selfhost`` with the lower/print/writer
submodules and their Sources, ids 511-517) joins the STDLIB
section (weight 208 — "composed programs the image ships as
content", the anchor room round S3 reserved), and the builder
LOWERS THE THREE .rx TEXTS through the floor door
(``intrinsic.flow.lower``) at build time: the family the door
lays (the entry defs' Faces + Impls whose payloads ARE the step
streams, the frame value objects, the doc/note children) rides
the band as the submodules' own children — the seed carries the
translator, and the band it answers can lower, print and lay
.rx text entirely from within. THE HONEST LAW (seed.md): the
seed build uses the C door ONCE on .rx text — the last external
use; every LATER band (editions, upgrades) lowers through the
composed path (rung 6's writer). The census grows past the
mint's 511 by the family the door lays; the tests pin the exact
count (``test_rxf_seed_band.py``).

The sources ship the floor's own texts: the Source object of
``intrinsic.core.measure`` holds the bytes of
``src/pymergetic/rxf/intrinsic/core/measure.c`` — the seed
carries its own sources, so a rebuild from inside needs no
filesystem (code.md — Compiler). The op doors' Sources ship
their own unit texts the same way (``intrinsic/op/<door>.c``).

The binaries: the units the floor's own compiler reads carry
REAL bytes (round 12a's law — the op door bodies are inside the
compiler subset); the rest keep the signature placeholders until
the compiler grows.

THE WEIGHT BOUNDARY (round W1 — seed.md — *The weight
boundary*): the objects the tree marks ``band.section →
bootstrap`` (the boot chain's minimal closure — the spine
modules, the chain's doors, their code objects) lay in the
bootstrap section (weight 240, the border between root and
core). Three laws hold on the answer and ``check_weight_laws``
proves them from the band's own words: the tree law (a
module-tree child is same-or-lower weight than its parent), the
call law (a call resolves only toward heavier-or-equal
sections) and the type law (a struct's field types resolve only
toward heavier-or-equal sections).
"""

from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[5]
SEED_MD = ROOT / "docs" / "specs" / "architecture" / "seed.md"
FLOOR = ROOT / "src" / "pymergetic" / "rxf" / "intrinsic"
SELFHOST = ROOT / "src" / "pymergetic" / "rxf" / "selfhost"

# ROUND 21 — the selfhost's seed ids (seed.md's round-21 paragraph):
# the tree's selfhost objects take the mint's next fresh answers
# past the P2A census (511 the module, 512-514 the submodules,
# 515-517 the Sources); the family the floor door lays mints from
# 539 (ROUND LX moved the start: the lay doors mint_pool/fill/
# take joined the tree first, ids 518-538 — the door reads
# world.mint — the builder lays the tree's objects first, saves,
# then lowers; the ids rise deterministically: the same tree and
# the same texts lay the same band).
SELFHOST_MODULE_ID = 511
SELFHOST_SOURCE_IDS = {"lower": 515, "print": 516, "writer": 517}
SELFHOST_FIRST_FAMILY_ID = 539

# the section weights (seed.md — The band of the seed; the C face
# mirrors them in intrinsic/alloc/__init__.h): the root opens the
# band, the bootstrap border (round W1) stands between root and
# core with the boot chain, the ladder stays strictly monotone,
# and the closing border (round S4) — weight 0 — is the band's
# LAST object: behind it is nothing.
WEIGHT_ROOT = 255
WEIGHT_BOOTSTRAP = 240
WEIGHT_CORE = 224
WEIGHT_STDLIB = 208
WEIGHT_DRIVER = 192
WEIGHT_OS = 184
WEIGHT_ORIGINAL = 176
WEIGHT_STATE = 144
WEIGHT_TEMP = 80
WEIGHT_CLOSING = 0

# the section an object lands in (seed.md's table; the weight
# arithmetic the alloc/of door spells — of(weight) answers the
# smallest border weight at or above the object's own)
SECTION_WEIGHTS: dict[str, int] = {
    "root": WEIGHT_ROOT,
    "bootstrap": WEIGHT_BOOTSTRAP,
    "core": WEIGHT_CORE,
    "stdlib": WEIGHT_STDLIB,
    "driver": WEIGHT_DRIVER,
    "os": WEIGHT_OS,
    "original": WEIGHT_ORIGINAL,
    "state": WEIGHT_STATE,
    "temp": WEIGHT_TEMP,
}

# the lay ranks (round W1 — seed.md — *The lay law*): within a
# section the writer lays by dependency depth — the containers
# (modules) first, then the type axis (faces), then the editions
# (impls), then the unit texts (sources, headers), then the
# machine code (binaries). The mint's walk order IS this order,
# so ids and bytes agree by construction; the rank names it.
# Round S5: the arch kind retired — the three arch leaves are
# Faces (type.face → 7, the arch Face); they ride the face rank.
LAY_RANK: dict[str, int] = {
    "module": 0,
    "face": 1,
    "impl": 2,
    "source": 3,
    "header": 3,
    "binary": 4,
    "border": -1,  # a border opens its section: always first
    "root": -1,
}


def parse_seed() -> list[dict]:
    """The seed tree: every object with id, kind, name, info, parent."""
    text = SEED_MD.read_text()
    entries: list[dict] = []
    stack: list[tuple[str, int]] = []
    tag_re = re.compile(
        r'<details(?:\s+open)?\s+data-kind="(\w+)"[^>]*>\s*<summary><span class="seed-name">([a-zA-Z_0-9]+)</span>'
        r'<span class="seed-id">(\d+)</span><span class="seed-kind seed-kind--\w+">[^<]*</span>'
        r'(?:<span class="seed-info">([^<]*)</span>)?</summary>'
        r'|<div class="seed-leaf"><span class="seed-name">([a-zA-Z_0-9]+)</span><span class="seed-id">(\d+)</span>'
        r'<span class="seed-kind seed-kind--(\w+)">[^<]*</span>(?:<span class="seed-info">([^<]*)</span>)?</div>'
        r"|</details>"
    )
    for m in tag_re.finditer(text):
        if m.group(1):
            kind, name, oid, info = (
                m.group(1),
                m.group(2),
                int(m.group(3)),
                m.group(4) or "",
            )
            parent = stack[-1][1] if stack else None
            entries.append(
                {"kind": kind, "name": name, "id": oid, "info": info, "parent": parent}
            )
            stack.append((kind, oid))
        elif m.group(5):
            name, oid, kind, info = (
                m.group(5),
                int(m.group(6)),
                m.group(7),
                m.group(8) or "",
            )
            parent = stack[-1][1] if stack else None
            entries.append(
                {"kind": kind, "name": name, "id": oid, "info": info, "parent": parent}
            )
        else:
            if stack:
                stack.pop()
    if len(entries) != 522:
        raise ValueError(f"the seed holds 522 objects, parsed {len(entries)}")
    return entries


def path_of(entry: dict, by_id: dict) -> str:
    """The dotted path of an object (root.pymergetic.rxf...)."""
    parts: list[str] = []
    cur: int | None = entry["id"]
    while cur is not None:
        e = by_id[cur]
        parts.append(e["name"])
        cur = e["parent"]
    return ".".join(reversed(parts))


def source_bytes_of(impl_id: int, entries: list[dict], by_id: dict) -> bytes:
    """The Source object's payload: the door's own unit text from the tree.

    The impl's parent is the Face (the door name); the Face's
    parents name the cluster: intrinsic.<cluster>.<name> — the file
    is src/pymergetic/rxf/intrinsic/<cluster>/<name>.c.

    ROUND 21 — the selfhost Sources: a Source under a selfhost
    submodule (lower/print/writer) answers the submodule's own
    .rx text (the file-is-the-path law — the seed carries the
    translator's sources like every source). The callers hand
    the SOURCE'S PARENT (the door's Impl for the units, the
    submodule for the selfhost), so the selfhost arm reads the
    parent itself.
    """
    holder = by_id[impl_id]
    if (
        holder["kind"] == "module"
        and holder["name"] in SELFHOST_SOURCE_IDS
        and by_id[holder["parent"]]["name"] == "selfhost"
    ):
        unit = SELFHOST / f"{holder['name']}.rx"
        if unit.exists():
            return unit.read_bytes()
    impl = holder
    face = by_id[impl["parent"]]
    face_name = face["name"]
    cluster = by_id[face["parent"]]
    if cluster["name"] == "types" or by_id[cluster["parent"]]["name"] != "intrinsic":
        return b""  # a type Impl: no unit
    unit = FLOOR / cluster["name"] / f"{face_name}.c"
    if not unit.exists():
        return b""
    return unit.read_bytes()


def header_bytes_of(impl_id: int, entries: list[dict], by_id: dict) -> bytes:
    """The Header object's payload: the door's own header text."""
    impl = by_id[impl_id]
    face = by_id[impl["parent"]]
    face_name = face["name"]
    cluster = by_id[face["parent"]]
    if cluster["name"] == "types" or by_id[cluster["parent"]]["name"] != "intrinsic":
        return b""
    header = FLOOR / cluster["name"] / f"{face_name}.h"
    if not header.exists():
        return b""
    return header.read_bytes()


def binary_bytes_of(name: str, arch: str) -> bytes:
    """The Binary object's payload: the placeholder signature.

    The real bytes come from the floor's own compiler (the
    self-host round); the seed ships the signature so the band
    opens and the tree walks today.
    """
    return f"{name}:{arch}".encode()


# ROUND BX — THE REAL BRIDGE (the door binaries' own resolution).
# A door unit the subset compiles calls its neighbour doors
# through CALL slots (code.md — the alias table: the binary holds
# only the slot numbers); the emitted bytes bake ONE external
# word, the bridge address, and the python seat's binding funnels
# every bridge call through the holder of the LAST emit call (the
# binding's one-bridge-at-a-time law). This bridge is REAL: it
# dispatches each slot to the callee the unit's call table names
# and runs the door's own C ABI through ctypes on the extension
# .so (the LX stand-in's write arm rides the same pattern). The
# doors a subset unit can call all speak the u64-word law: the
# raw words the emitted code pushed become the door's arguments
# (a pointer is a u64 — code.md), the out-parameters write
# through the raw addresses, the int status rides back as the
# answer word. The bridge resolves by NAME (the unit's call
# table), never by a per-unit slot map — one table per process,
# the callee names the law.
_REAL_BRIDGE_PROTOS: dict[str, tuple] | None = None
_REAL_BRIDGE_FNS: dict[str, object] = {}


def _real_bridge_table() -> dict[str, tuple]:
    """The ctypes prototypes of the doors a subset unit can call
    (the header ABIs — the door's C face, spelled once). Answers
    {callee name: (fn, argtypes, restype)}; built lazily, the .so
    of the running interpreter's own extension."""
    global _REAL_BRIDGE_PROTOS
    if _REAL_BRIDGE_PROTOS is not None:
        return _REAL_BRIDGE_PROTOS
    import ctypes

    import pymergetic.rxf.core as _core

    lib = ctypes.CDLL(_core.__file__)
    u64 = ctypes.c_uint64
    sz = ctypes.c_size_t
    u8p = ctypes.c_void_p  # a pointer is a u64 (code.md)
    i = ctypes.c_int
    table: dict[str, tuple] = {
        "pymergetic_rxf_intrinsic_index_lookup": (
            lib.pymergetic_rxf_intrinsic_index_lookup,
            [u8p, sz, u64, ctypes.POINTER(sz)],
            i,
        ),
        "pymergetic_rxf_intrinsic_core_word_get": (
            lib.pymergetic_rxf_intrinsic_core_word_get,
            [u8p, u64, u64, ctypes.POINTER(u64)],
            i,
        ),
        "pymergetic_rxf_intrinsic_core_word_set": (
            lib.pymergetic_rxf_intrinsic_core_word_set,
            [u8p, u64, u64, u64],
            i,
        ),
        # ROUND DS — the lay doors the writer's honest sequence
        # reaches (take's pair flip, save's freeze): the seat's
        # bridge carries their C ABIs too, the trampolines forward
        # through these entries (one table per process, the base
        # the emitted bytes baked)
        "pymergetic_rxf_intrinsic_index_take": (
            lib.pymergetic_rxf_intrinsic_index_take,
            [u8p, sz, u64, sz, u8p, sz],
            i,
        ),
        "pymergetic_rxf_intrinsic_band_save": (
            lib.pymergetic_rxf_intrinsic_band_save,
            [u8p, sz, sz],
            i,
        ),
    }
    _REAL_BRIDGE_PROTOS = table
    return table


def real_bridge_of(call_names: list[str]):
    """The REAL bridge callable for a unit whose call table is
    `call_names` (the parse's answer, slot order): bridge(slot, a1..a5)
    runs the named door's C ABI and answers its status word. The
    emitted bytes carry only the slot numbers — THIS table carries
    the names; a slot the table does not name answers 0 (the
    honest refusal, the stand-in shape the seed's signature
    binaries keep)."""
    import ctypes

    protos = _real_bridge_table()
    # the out-parameter types (the pointer kinds the doors take):
    # the raw addresses the emitted code passed become ctypes
    # pointers that write through (a pointer is a u64 — code.md).
    # The membership test rides type EQUALITY — ctypes.POINTER
    # builds a fresh class per call, `is` never answers true.
    out_params = {ctypes.POINTER(ctypes.c_size_t), ctypes.POINTER(ctypes.c_uint64)}

    def bridge(slot: int, *args: int) -> int:
        if slot >= len(call_names):
            return 0  # a slot past the table: the honest refusal
        name = call_names[slot]
        entry = protos.get(name)
        if entry is None:
            return 0  # a door the bridge does not know: refused
        fn, argtypes, restype = entry
        fn.argtypes = argtypes
        fn.restype = restype
        # the raw words cross as the door's own arguments: the
        # pointers ride as u64s, the out-parameters write through
        # the addresses the emitted code passed
        cooked = []
        for at, word in zip(argtypes, args):
            if at in out_params:
                cooked.append(ctypes.cast(word, at))
            else:
                cooked.append(word)
        return int(fn(*cooked))

    return bridge


def lower_selfhost_family(
    band: bytearray, frontier: int, submodule_ids: dict[str, int]
) -> tuple[int, list[int]]:
    """ROUND 21 — THE BUILD PATH (seed.md's round-21 paragraph): the
    three .rx texts lower through the FLOOR door at build time.

    The rung-2 path (tests/test_rxf_selfhost18.py's
    build_selfhost_band is the reference) — THE LAST EXTERNAL USE of
    the C door on .rx text: the seed build lowers the selfhost
    sources ONCE, every later band (editions, upgrades) lowers
    through the composed path (rung 6's writer). What the rung
    retires is the RUNTIME external dependency — the band the
    builder answers carries everything the runner needs.

    The caller extends the band behind the frontier (the door lays
    at the frontier); the save inside rebuilds the pair tables so
    the door's tree walks resolve, then the three lowerings mint
    the family past world.mint (539 — the tree's 539 objects stand,
    the LX lay doors' 21 among them)
    in the seed.md tree order (lower, print, writer). Answers (the
    new frontier, the family ids in mint order).
    """
    from pymergetic.rxf.intrinsic.band import save as band_save
    from pymergetic.rxf.intrinsic.core import word_get
    from pymergetic.rxf.intrinsic.flow import lower as flow_lower

    assert band_save(band, frontier) is True, "the mid-build save names the tree"
    for name in ("lower", "print", "writer"):
        module_id = submodule_ids[name]
        text = (SELFHOST / f"{name}.rx").read_bytes()
        made = flow_lower(band, frontier, module_id, text)
        if made is None or made["refuse"] != 0:
            refuse = made["refuse"] if made else "no answer"
            raise ValueError(f"the selfhost {name}.rx does not lower: refuse {refuse}")
        frontier = made["frontier"]
    mint_now = word_get(band, 0, 6, 0x10)
    return frontier, list(range(SELFHOST_FIRST_FAMILY_ID, mint_now))


def parse_info(info: str) -> dict:
    """The wiring of an info field: {'type.face': 6, 'arch': 40} ...

    The text values (round W1's ``band.section → bootstrap``)
    ride under the same key: the marker names the section the
    object lays in.
    """
    out: dict[str, int | str] = {}
    for m in re.finditer(r"([\w.]+)\s*→\s*(\d+)", info):
        out[m.group(1)] = int(m.group(2))
    for m in re.finditer(r"([\w.]+)\s*→\s*([a-z]+)", info):
        if m.group(1) not in out:
            out[m.group(1)] = m.group(2)
    return out


def section_of(entry: dict) -> str:
    """The section an object lays in (seed.md — The band of the
    seed). The root is the root section; a border opens the
    section its weight names (the closing border, round S4,
    opens none — it answers "closing"); every other object
    answers from
    its own marker (``band.section``, round W1) — the tree says
    which of the catalog's objects ride the bootstrap section —
    and the kind law names the rest: binaries are the original
    section's whole content, the catalog rides core."""
    if entry["kind"] == "root":
        return "root"
    if entry["kind"] == "border":
        return section_of_weight(parse_info(entry["info"])["band.border.weight"])
    marker = parse_info(entry["info"]).get("band.section")
    if isinstance(marker, str):
        return marker
    if entry["kind"] == "binary":
        return "original"
    return "core"


def section_of_weight(weight: int) -> str:
    """The section a border weight names — the ceiling law
    (intrinsic/alloc/of.h): the smallest border weight at or
    above the object's own; of(200) = 208 (stdlib), of(230) =
    255 (root), of(100) = 144 (state). The closing border
    (round S4, weight 0) opens NO section — it is the band's
    end object — so it answers "closing" only for its own
    weight; every POSITIVE weight at or below temp's border
    lands in temp, never behind the closing border."""
    if weight == WEIGHT_CLOSING:
        return "closing"
    for name in ("temp", "state", "original", "os", "driver", "stdlib", "core", "bootstrap"):
        if weight <= SECTION_WEIGHTS[name]:
            return name
    return "root"


def section_weight_of(entry: dict) -> int:
    """The weight of an object's section (seed.md's table). The
    closing border (round S4) opens no section: its weight 0 is
    the floor, lawful under every parent."""
    section = section_of(entry)
    return WEIGHT_CLOSING if section == "closing" else SECTION_WEIGHTS[section]


def check_weight_laws(entries: list[dict]) -> None:
    """THE WEIGHT BOUNDARY (round W1 — seed.md — *The weight
    boundary*): the three laws proven on the parsed tree — the
    writer refuses a build whose tree breaks any of them.

    1. THE TREE LAW: a module-tree child sits in a section of
       same-or-lower weight than its parent (child ≤ parent).
    2. THE CALL LAW: a call resolves only toward heavier-or-equal
       sections — the callee's section weighs at least the
       caller's (callee ≥ caller). The tree's wiring answers the
       edges: a function Impl's code objects name their targets
       (the source word, the binary pairs, the edition bind).
    3. THE TYPE LAW: a struct's field types resolve only toward
       heavier-or-equal sections — the same arithmetic, one
       axis (a field's type Face weighs at least the struct's).

    The scan reads the tree's own words (the info fields the
    builder lays); a doctored tree that violates any law refuses
    the build with the offender named.
    """
    by_id = {e["id"]: e for e in entries}

    # the tree law
    for e in entries:
        if e["parent"] is None:
            continue
        parent = by_id[e["parent"]]
        cw, pw = section_weight_of(e), section_weight_of(parent)
        if cw > pw:
            raise ValueError(
                f"the tree law: {e['kind']} {e['id']} (weight {cw}) "
                f"is a child of {parent['kind']} {parent['id']} (weight {pw}) "
                "— a child may not be heavier than its parent"
            )

    # the call law: a call resolves only toward heavier-or-equal
    # sections. The CALL edges are the alias pairs
    # (code.alias.count — code.md — *the binary holds slot
    # numbers, the band holds the mapping*): every pair's Impl
    # target must weigh at least the calling Impl's. The seed's
    # Impls carry no alias pairs yet (the flow rounds' tables);
    # the scan reads them the moment a tree spells them. The
    # code children (source, headers, binaries) are NOT calls —
    # they are the edition's own body (the holder/member wire,
    # code.edition.bind), and the seed's own section law places
    # the binaries in original.
    for e in entries:
        info = parse_info(e["info"])
        if not isinstance(info.get("code.alias.count"), int):
            continue
        for key in (f"alias.{i}" for i in range(info["code.alias.count"])):
            target = by_id.get(info[key]) if key in info else None
            if target is not None and section_weight_of(target) < section_weight_of(e):
                raise ValueError(
                    f"the call law: impl {e['id']} "
                    f"(weight {section_weight_of(e)}) calls {key} "
                    f"{info[key]} (weight {section_weight_of(target)}) "
                    "— a call may resolve only toward heavier-or-equal"
                )

    # the type law: the struct field words (layout.ref.face,
    # layout.ref.impl) — the seed's catalog Impls carry none
    # today; the scan holds for the tree that grows them.
    for e in entries:
        info = parse_info(e["info"])
        for key in ("layout.ref.face", "layout.ref.impl"):
            if key in info and isinstance(info[key], int):
                target = by_id.get(info[key])
                if target is not None and section_weight_of(target) < section_weight_of(e):
                    raise ValueError(
                        f"the type law: {e['kind']} {e['id']} "
                        f"(weight {section_weight_of(e)}) names "
                        f"{key} {info[key]} (weight {section_weight_of(target)}) "
                        "— a field type may resolve only toward heavier-or-equal"
                    )
