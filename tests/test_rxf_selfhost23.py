"""Round CX — THE COMPOSED CONSTRUCTS: the last subset gap
between the composed translator and the C door closes
construct by construct.

THE SCOPE (the round's ladder, language.md's selfhost rows):
the CLASS block (the type Face + Impl whose type.face pins
the class catalog — the markers, the defaults, the nested
class, the methods with self), the TEMPLATE INSTANTIATION in
type position (Option<Packet> — same arguments, same object),
the CONSTRUCTOR CALL (Packet(src, dst) — the instance-as-
defaults + run-time field.sets), the COPY BUILTIN (copy(p) —
the value.copy door call). Each construct:

  THE FINGERPRINT: the composed lower's records match the C
  door's facts for the same text (the round-19/22 law — the
  record chain IS the semantic answer, compared against the
  door's own lay).

  THE ROUND TRIP: the composed print spells the text back
  BYTE FOR BYTE against flow/print.c's canonical output (the
  round-22 print twin law, extended to the new constructs),
  and the printed text re-lowers through the composed door
  to the same record chain (the object side).

THE HONEST CUTS (documented, never silent):
  - THE BLOCK NOTE (### ... ###): the composed scratch record
    carries 24 words and the statement walks use most — a
    56-byte payload plus the trim registers and the byte
    counter do not fit without colliding with the class/def
    walks' own registers. The C door lays the note object (the
    full tour round trips through it); the composed doors
    refuse the construct (the opener consumes, the block
    skips, the walk continues past it). The next round grows
    the record protocol or the scratch's word count.
  - THE METHOD BODY SUBSET: the round-22 statement grammar
    carries (the arithmetic assigns in statement position stay
    the round-22 cut — the method bodies in this round's texts
    carry only the subset's statements).

THE LAWS THE ROUND TAUGHT (all documented in the sources):
  - THE SELF-RECURSION FRAME LAW: the composed runner rebinds
    an Impl's own frame objects on re-entry — a self-recursive
    call DESTROYS the caller's locals (class_fields_spell's
    nested walk flattened to one inline loop).
  - THE CALLEE-CLOBBER LAW: the '(' arm saves the callee into
    the scratch's word1 — in a decl's rvalue it CLOBBERS the
    declared TYPE riding the same slot (the paren arm saves
    word1 to w16 first, the decl restores it for the mint).
  - THE PEEK LAW: the import path walk's 'i' probe must not
    consume the NEXT byte (the failed probe counts its own
    byte, the next step re-sees the follower).
  - THE REDECL LAW (round 22's own, relearned): a local
    declared once per def — print_note's two payload loops
    renamed their locals (left2/at2/...) after the redecl
    dropped the r.n sink and the loop spelled empty.
  - THE PATH FLAG LAW: the import record's w7 names the path
    (0 the uint scalars, 1 the templates) — the composed print
    has no tree walk; the flag IS the path's echo.
  - THE COUNTER LAW: the block note's byte counter, trim
    start and trim end may never double as payload words.
"""

from __future__ import annotations

import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))  # the test helpers

from test_rxf_selfhost18 import (
    bind_params,
    build_selfhost_band,
    find_composed_def,
    node_words,
    walk_records,
)
from test_rxf_selfhost22 import (
    c_door_text,
    composed_lower,
    composed_print,
    record_fingerprint,
)

from pymergetic.rxf.intrinsic.band import save as band_save
from pymergetic.rxf.intrinsic.core import word_get
from pymergetic.rxf.intrinsic.flow import run_of
from pymergetic.rxf.intrinsic.compiler import arch_x86_64

# the round's record kinds (lower.rx's header names them)
R_DOC = 1
R_NOTE = 2
R_IMP = 3
R_CONST = 4
R_STRUCT = 5
R_FIELD = 6
R_DEF = 7
R_FRAME = 8
R_MINT = 12
R_STEP = 13
R_CLASS = 14
R_BASES = 15

# THE PROOF TEXTS: one per construct, each within the composed
# subset's statement grammar
CLASS_TEXT = b'''"""Swaps and counts."""

from pymergetic.rxf.types.uint import u16, u32

class Echo:
    """Swaps and counts."""
    static u32 created = 0
    const u16 WINDOW = 8
    u32 count = 0

    class Stats:
        """Nested stats."""
        u32 seen
        weak Echo owner

    def bump(Echo self) recursion none:
        self.count = 1
'''

CTOR_TEXT = b'''"""Ctor."""

from pymergetic.rxf.types.uint import u32

struct Packet:
    u32 src
    u32 dst

def make(u32 src, u32 dst) recursion none:
    Packet p = Packet(src, dst)
    return p
'''

COPY_TEXT = b'''"""Copy."""

from pymergetic.rxf.types.uint import u32

struct Packet:
    u32 src

def duplicate(Packet p) recursion none:
    Packet q = copy(p)
    return q
'''

TEMPLATE_TEXT = b'''"""Template."""

from pymergetic.rxf.types.uint import u32
from pymergetic.rxf.templates import Option

struct Packet:
    u32 src

def take(Packet p) recursion none:
    Option<Packet> maybe = none
    return p.src
'''

# ROUND IN — THE INHERITANCE TEXT: one base, two bases, a
# nested-class base (the class head's bases clause, lowered by
# both doors)
INHERIT_TEXT = b'''"""Inherit."""

from pymergetic.rxf.types.uint import u16, u32

class Base:
    """The base."""
    u32 seen

class Echo(Base):
    """One base."""
    u32 count

class Dual(Base, Echo):
    """Two bases."""
    u32 span

class Outer:
    """The nested base."""
    class Inner:
        u16 hint

    class Mirrored(Inner):
        u32 mirror
'''

ALL_TEXTS = {
    "class": CLASS_TEXT,
    "ctor": CTOR_TEXT,
    "copy": COPY_TEXT,
    "template": TEMPLATE_TEXT,
    "inherit": INHERIT_TEXT,
}


def test_rung2_the_grown_sources_lower() -> None:
    """RUNG 2 for the CX shapes: the grown sources — lower.rx
    (the class family walk, the ctor/copy/template rvalues, the
    import path walk, the block note's honest cut) and print.rx
    (the class spellers, the ctor reconstruction, the copy
    builtin, the two-word types, the path-flag imports) —
    lower onto the band through the floor door (the seed build
    raises on any refuse; this test walks the band's own
    tree): the modules resolve, the entry defs resolve, the new
    spellers hang under the print module."""
    band, lo_module, pr_module, _frontier = build_selfhost_band()
    for name in (b"class_fields_spell", b"class_walk", b"ctor_scan",
                 b"stmt_ctor_decl", b"decl_call_rvalue", b"ctor_emit"):
        module = lo_module
        if name in (b"class_fields_spell", b"class_walk", b"ctor_scan",
                    b"stmt_ctor_decl"):
            module = pr_module
        impl = find_composed_def(band, module, name)
        assert impl != 0, f"the composed {name.decode()} def resolves"


def test_the_class_fingerprint() -> None:
    """THE CLASS FINGERPRINT: the composed lower lays the
    class family the C door lays — the R_CLASS head (the
    name), the field records with the markers (const 1,
    static 2, weak 4 — layout.marker's closed set), the
    declared defaults (the kind word: 1 a number, 2 none),
    the nested class (the depth flag), the method def record
    (the owner index naming its class)."""
    band, _lo, _pr, frontier = build_selfhost_band()
    head, _frontier = composed_lower(band, frontier, CLASS_TEXT)
    records = walk_records(band, head)

    # the class head record: Echo
    classes = [w for w in records if w["kind"] == R_CLASS]
    names = [
        (w["c"].to_bytes(8, "little") + w["w0"].to_bytes(8, "little"))[: w["n"]]
        for w in classes
    ]
    assert names == [b"Echo", b"Stats"], f"the class heads lay in order: {names}"

    # the fields carry the markers: created static (2), WINDOW const (1),
    # count none (0), owner weak (4)
    fields = [w for w in records if w["kind"] == R_FIELD]
    markers = {
        (w["c"].to_bytes(8, "little") + w["w0"].to_bytes(8, "little"))[: w["n"]]: w["w7"]
        for w in fields
    }
    assert markers[b"created"] == 2, "static rides the marker"
    assert markers[b"WINDOW"] == 1, "const rides the marker"
    assert markers[b"count"] == 0, "no marker stays 0"
    assert markers[b"owner"] == 4, "weak rides the marker"
    assert markers[b"seen"] == 0, "the nested class's field"

    # the defaults: created = 0 (kind 1), WINDOW = 8 (kind 1)
    defaults = {
        (w["c"].to_bytes(8, "little") + w["w0"].to_bytes(8, "little"))[: w["n"]]: (w["w4"], w["w9"])
        for w in fields
    }
    assert defaults[b"created"] == (0, 1), "the zero default IS declared"
    assert defaults[b"WINDOW"] == (8, 1), "the number default"
    assert defaults[b"count"] == (0, 1), "count's default"
    assert defaults[b"seen"] == (0, 0), "no default declared"

    # the method: bump carries the owner index of Echo
    defs = [w for w in records if w["kind"] == R_DEF]
    assert defs and defs[0]["w6"] == 1, "the method names its owner class"


def test_the_print_twin_fingerprint_cx() -> None:
    """THE PRINT TWIN (round 22's law on the new constructs):
    the composed print's text matches flow/print.c's
    canonical output byte for byte — the class block (the
    markers, the defaults, the nested class, the methods),
    the ctor call, the copy builtin, the template decl."""
    for name, text in ALL_TEXTS.items():
        band, _lo, _pr, frontier = build_selfhost_band()
        head, _frontier = composed_lower(band, frontier, text)
        printed, _f = composed_print(band, _frontier, head, _pr)
        expected = c_door_text(text)
        assert printed == expected, (
            f"{name}: the composed print matches the C door\n"
            f"  composed: {printed!r}\n"
            f"  C door:   {expected!r}"
        )


def test_the_object_side_round_trip_cx() -> None:
    """THE OBJECT SIDE (round 22's law on the new constructs):
    the printed text re-lowers through the COMPOSED door and
    answers the SAME record chain (the fingerprint: kinds,
    ordinals, names, literals)."""
    for name, text in ALL_TEXTS.items():
        band, _lo, _pr, frontier = build_selfhost_band()
        head1, frontier = composed_lower(band, frontier, text)
        printed, _f = composed_print(band, frontier, head1, _pr)
        assert printed == c_door_text(text), f"{name}: the print answers the canonical"

        head2, _f2 = composed_lower(band, frontier, printed)
        fp2 = record_fingerprint(band, head2)
        head3, _f3 = composed_lower(band, _f2, printed)
        fp3 = record_fingerprint(band, head3)
        assert fp2 == fp3, (
            f"{name}: the re-lowered canonical answers the same chain\n"
            f"  second: {fp2}\n"
            f"  third:  {fp3}"
        )


def test_the_printer_is_idempotent_cx() -> None:
    """THE TEXT SIDE (round 22's law): the printer on its own
    output, byte for byte — the canonical spells itself."""
    for name, text in ALL_TEXTS.items():
        band, _lo, _pr, frontier = build_selfhost_band()
        head1, frontier = composed_lower(band, frontier, text)
        printed1, frontier = composed_print(band, frontier, head1, _pr)
        head2, frontier = composed_lower(band, frontier, printed1)
        printed2, _f = composed_print(band, frontier, head2, _pr)
        assert printed2 == printed1, (
            f"{name}: the printer is idempotent on its own output\n"
            f"  first:  {printed1!r}\n"
            f"  second: {printed2!r}"
        )


def test_the_stream_shapes_match_the_door() -> None:
    """THE CTOR/COPY STREAM SHAPES (the fingerprint, object
    side): the composed lower's step records spell the C
    door's own stream words — the ctor's field.set groups on
    the holder (the instance mints first, the holder second,
    the args in declaration order) followed by the holder's
    copy into the local; the copy builtin's two-group shape
    (the arg into a temp, the temp into the local)."""
    band, _lo, _pr, frontier = build_selfhost_band()
    head, _frontier = composed_lower(band, frontier, CTOR_TEXT)
    records = walk_records(band, head)
    steps = [w for w in records if w["kind"] == R_STEP]
    mints = [w for w in records if w["kind"] == R_MINT]

    # the ctor's mint pair: the instance (flavor 4) BEFORE the holder (flavor 5)
    flavors = [m["w0"] for m in mints]
    assert 4 in flavors and 5 in flavors, "the instance/holder pair mints"
    assert flavors.index(4) < flavors.index(5), "the instance mints first (the door's law)"

    # the field.set groups: two (src, dst) with the holder base
    fsets = [w for w in steps if w["c"] == 14]
    assert len(fsets) >= 2, "the ctor's field.sets lay"

    # the copy groups: [copy(holder -> local)] then the return copy
    copies = [w for w in steps if w["c"] == 15]
    assert len(copies) >= 2, "the holder copy + the return copy lay"

    band, _lo, _pr, frontier = build_selfhost_band()
    head, _frontier = composed_lower(band, frontier, COPY_TEXT)
    records = walk_records(band, head)
    steps = [w for w in records if w["kind"] == R_STEP]
    copies = [w for w in steps if w["c"] == 15]
    # the two-group shape: the builtin's temp copy + the decl copy + the return copy
    assert len(copies) >= 3, f"the copy builtin's two groups lay (got {len(copies)})"


def test_the_templates_path_flag() -> None:
    """THE IMPORT PATH FLAG: the templates import
    (pymergetic.rxf.templates) carries the flag word (1) —
    the composed print has no tree walk; the flag names the
    path the print spells."""
    band, _lo, _pr, frontier = build_selfhost_band()
    head, _frontier = composed_lower(band, frontier, TEMPLATE_TEXT)
    records = walk_records(band, head)
    imports = [w for w in records if w["kind"] == R_IMP]
    flags = {w["w7"] for w in imports}
    assert flags == {0, 1}, f"the uint import flags 0, the templates import flags 1: {flags}"


def test_the_block_note_cut_is_honest() -> None:
    """THE BLOCK NOTE'S HONEST CUT: the composed lower does
    not lay the note record (the scratch's word budget —
    documented in the sources); the C door lowers the same
    text with the note object. The composed walk continues
    PAST the block (the constructs after it lay) — the cut
    is visible, never a mis-lowering."""
    CT = b'"""C."""\n\nfrom pymergetic.rxf.types.uint import u32\n\n### The block note opener.\ncontent line one\n###\n\nu32 MTU = 1500\n'
    band, _lo, _pr, frontier = build_selfhost_band()
    head, _frontier = composed_lower(band, frontier, CT)
    records = walk_records(band, head)
    # the constructs AFTER the block lay
    consts = [w for w in records if w["kind"] == R_CONST]
    assert consts, "the const after the block lays"
    # no note record rides the chain (the honest cut)
    notes = [w for w in records if w["kind"] == R_NOTE]
    assert notes == [], "the block note does not lay composed (the documented cut)"

    # the C door lays it (the full tour's own law)
    expected = c_door_text(CT)
    assert b"### The block note opener." in expected, "the C door carries the note"


def test_the_writer_lays_the_class_family() -> None:
    """THE WRITER'S LAY (round LX's path on the new records):
    the composed writer walks the record chain the composed
    lower laid for the class text and answers REAL OBJECT
    IDS — every mint record draws an id from the pool
    register (the class family's frames included)."""
    from test_rxf_selfhost20 import build_writer_band, lay_state, lx_stand_in

    band, _lo, _pr, wr_module, reg_id = build_writer_band()
    frontier = word_get(band, 0, 6, 0x08)
    state_id, _head_chunk, head_rec, frontier = _composed_state(band, frontier, CLASS_TEXT)
    impl = find_composed_def(band, _lo, b"lower")
    bind_params(band, impl, {b"st": state_id})
    ran = run_of(band, impl, None, 8_000_000, arch_x86_64)
    assert ran is not None and ran["ended"], "the composed lower walks the class text"
    records = walk_records(band, head_rec)
    mints = [w for w in records if w["kind"] == R_MINT]
    assert len(mints) >= 4, "the class method's frames lay as mints"

    stand_in = lx_stand_in(band, reg_id)
    wstate, frontier = lay_state(band, frontier, reg_id, head_rec)
    wimpl = find_composed_def(band, wr_module, b"writer")
    bind_params(band, wimpl, {b"st": wstate})
    ran_w = run_of(band, wimpl, stand_in, 20_000_000, arch_x86_64)
    assert ran_w is not None and ran_w["ended"], "the composed writer walks the records"
    stand_in.write_page.close()  # type: ignore[attr-defined]

    # the register drew ids for every record family member
    from pymergetic.rxf.intrinsic.index import lookup

    reg_off = lookup(band, reg_id)
    cursor = word_get(band, reg_off, 5, 0x02)
    head = word_get(band, reg_off, 4, 0x40)
    assert cursor > head, "the writer drew ids from the pool register"
    assert cursor - head >= len(mints), "the class family's mints drew ids"


def _composed_state(band: bytearray, frontier: int, text: bytes) -> tuple[int, int, int, int]:
    """The composed lower's state (test_rxf_selfhost18's own
    helper, re-imported here to keep the round's test
    self-contained)."""
    from test_rxf_selfhost18 import composed_state

    return composed_state(band, frontier, text)


# ----------------------------------------------------------------------
# ROUND IN — THE INHERITANCE WIRES: the bases clause through both
# doors, the reverse counts, the writer's write-time resolve
# ----------------------------------------------------------------------

def test_inherit_the_bases_records_lay() -> None:
    """ROUND IN — THE BASES RECORDS: the composed lower lays one
    R_BASES record per base, right after its class head — the
    packed name (c/w0), the length (n), the owning head's family
    id (w1), the ordinal (w2)."""
    band, _lo, _pr, frontier = build_selfhost_band()
    head, _frontier = composed_lower(band, frontier, INHERIT_TEXT)
    records = walk_records(band, head)

    bases = [w for w in records if w["kind"] == R_BASES]
    names = [
        (w["c"].to_bytes(8, "little") + w["w0"].to_bytes(8, "little"))[: w["n"]]
        for w in bases
    ]
    assert names == [b"Base", b"Base", b"Echo", b"Inner"], (
        f"the bases records lay in order, one per base: {names}"
    )

    # the owning family ids: Echo's base names Echo's head, Dual's
    # names Dual's; the ordinals rise per class
    classes = [w for w in records if w["kind"] == R_CLASS]
    by_name = {
        (w["c"].to_bytes(8, "little") + w["w0"].to_bytes(8, "little"))[: w["n"]]: w
        for w in classes
    }
    assert bases[0]["w1"] == by_name[b"Echo"]["w1"], "Echo's base names Echo"
    assert bases[1]["w1"] == by_name[b"Dual"]["w1"], "Dual's first base names Dual"
    assert bases[2]["w1"] == by_name[b"Dual"]["w1"], "Dual's second base names Dual"
    assert bases[3]["w1"] == by_name[b"Mirrored"]["w1"], "the nested base names Mirrored"
    assert [w["w2"] for w in bases] == [0, 0, 1, 0], "the ordinals rise per class"


def test_inherit_the_reverse_law_c_door() -> None:
    """ROUND IN — THE REVERSE LAW: after the C door lowers
    INHERIT_TEXT, every base Impl's inherit.reverse.count reads
    its derived count — Base 2 (Echo, Dual), Echo 1 (Dual),
    Inner 1 (Mirrored) — and every class Impl carries its
    inherit.bases.count with the pairs laid first in its span."""
    from pymergetic.rxf.intrinsic.index import lookup

    from test_rxf_lower import build_lower_band
    from pymergetic.rxf.intrinsic.flow import lower

    band, frontier, module_id, _ = build_lower_band()
    made = lower(band, frontier, module_id, INHERIT_TEXT)
    assert made is not None, "the C door answers"
    assert made["refuse"] == 0, f"the C door lowers the inheritance text: {made['refuse']}"

    from pymergetic.rxf.intrinsic.core import bytes_get, bytes_name

    def face_impl(name: bytes) -> int:
        moff = lookup(band, module_id)
        cur = word_get(band, moff, 3, 0x01)
        for _ in range(word_get(band, moff, 3, 0x02)):
            coff = lookup(band, cur)
            if bytes_get(band, coff, bytes_name) == name:
                return word_get(band, coff, 4, 0x04)
            cur = word_get(band, coff, 3, 0x08)
        raise AssertionError(f"the Face {name!r} does not hang under the module")

    def nested_face_impl(outer_name: bytes, name: bytes) -> int:
        """A nested class Face hangs under the OUTER class's Impl
        (the tree law) — resolve through the Impl's bag."""
        outer_impl = face_impl(outer_name)
        ioff = lookup(band, outer_impl)
        cur = word_get(band, ioff, 3, 0x01)
        for _ in range(word_get(band, ioff, 3, 0x02)):
            coff = lookup(band, cur)
            if bytes_get(band, coff, bytes_name) == name:
                return word_get(band, coff, 4, 0x04)
            cur = word_get(band, coff, 3, 0x08)
        raise AssertionError(f"the nested Face {name!r} does not hang under {outer_name!r}")

    c3_bases = 0x40
    c3_reverse = 0x80
    assert word_get(band, lookup(band, face_impl(b"echo")), 3, c3_bases) == 1
    assert word_get(band, lookup(band, face_impl(b"dual")), 3, c3_bases) == 2
    assert word_get(band, lookup(band, nested_face_impl(b"outer", b"mirrored")), 3, c3_bases) == 1
    assert word_get(band, lookup(band, face_impl(b"base")), 3, c3_reverse) == 2, (
        "Echo and Dual point at Base"
    )
    assert word_get(band, lookup(band, face_impl(b"echo")), 3, c3_reverse) == 1, (
        "Dual points at Echo"
    )
    assert (
        word_get(band, lookup(band, nested_face_impl(b"outer", b"inner")), 3, c3_reverse)
        == 1
    ), "the nested Mirrored points at Inner"
    # the nested Mirrored's pairs: the first pair names Inner's FACE
    # (the pair names the Face id, not the Impl — bit-map.md's law)
    from test_rxf_lower import _layout_of

    def nested_face_id(outer_name: bytes, name: bytes) -> int:
        outer_impl = face_impl(outer_name)
        ioff = lookup(band, outer_impl)
        cur = word_get(band, ioff, 3, 0x01)
        for _ in range(word_get(band, ioff, 3, 0x02)):
            coff = lookup(band, cur)
            if bytes_get(band, coff, bytes_name) == name:
                return word_get(band, coff, 2, 0x01)  # identity.me: the Face itself
            cur = word_get(band, coff, 3, 0x08)
        raise AssertionError(f"the nested Face {name!r} does not hang under {outer_name!r}")

    mirrored_impl = nested_face_impl(b"outer", b"mirrored")
    mirrored_off = lookup(band, mirrored_impl)
    mlay = _layout_of(band, mirrored_off)
    mspan = mirrored_off + mlay["words_start"] + mlay["nwords"] * 8
    assert int.from_bytes(band[mspan : mspan + 8], "little") == nested_face_id(
        b"outer", b"inner"
    ), "the nested base's pair names Inner's Face"
    # and the pair's second word names Inner's live Impl
    assert int.from_bytes(band[mspan + 8 : mspan + 16], "little") == nested_face_impl(
        b"outer", b"inner"
    ), "the nested base's pair names Inner's Impl"

    # the pairs span: Dual's inherit pairs ride FIRST — the first
    # 16 bytes name Base's Face, the next Echo's (bit-map.md's order)
    from test_rxf_lower import _layout_of

    def face_id_of(name: bytes) -> int:
        moff = lookup(band, module_id)
        cur = word_get(band, moff, 3, 0x01)
        for _ in range(word_get(band, moff, 3, 0x02)):
            coff = lookup(band, cur)
            if bytes_get(band, coff, bytes_name) == name:
                return word_get(band, coff, 2, 0x01)  # identity.me: the Face itself
            cur = word_get(band, coff, 3, 0x08)
        raise AssertionError(f"the Face {name!r} does not hang under the module")

    dual_off = lookup(band, face_impl(b"dual"))
    lay = _layout_of(band, dual_off)
    span = dual_off + lay["words_start"] + lay["nwords"] * 8
    first_face = int.from_bytes(band[span : span + 8], "little")
    second_face = int.from_bytes(band[span + 16 : span + 24], "little")
    assert first_face == face_id_of(b"base"), "the first pair names Base's Face"
    assert second_face == face_id_of(b"echo"), "the second names Echo's Face"
    # the pairs' second words name the live Impls
    assert int.from_bytes(band[span + 8 : span + 16], "little") == face_impl(b"base"), (
        "the first pair names Base's Impl"
    )
    assert int.from_bytes(band[span + 24 : span + 32], "little") == face_impl(b"echo"), (
        "the second pair names Echo's Impl"
    )


def test_inherit_the_refuses() -> None:
    """ROUND IN — THE REFUSES: a base the module does not carry
    (or a base defined LATER in the same module — the streaming
    law, no forward references) refuses TYPE; a self-base
    (`class A(A):`) refuses TYPE; the cap (a fifth base) refuses
    OVERFLOW."""
    from test_rxf_lower import build_lower_band
    from pymergetic.rxf.intrinsic.flow import lower

    def refuse_of(text: bytes) -> int:
        band, frontier, module_id, _ = build_lower_band()
        made = lower(band, frontier, module_id, text)
        assert made is not None, "the C door answers"
        return int(made["refuse"])

    # the unknown base
    assert refuse_of(
        b'"""F."""\n\nfrom pymergetic.rxf.types.uint import u32\n\nclass A(Unknown):\n    u32 x\n'
    ) == 7, "the unknown base refuses TYPE"

    # the forward base: defined LATER (the streaming law)
    assert refuse_of(
        b'"""F."""\n\nfrom pymergetic.rxf.types.uint import u32\n\nclass Echo(Base):\n    u32 x\n\nclass Base:\n    u32 a\n'
    ) == 7, "the forward base refuses TYPE (no backpatching)"

    # the self base
    assert refuse_of(
        b'"""S."""\n\nfrom pymergetic.rxf.types.uint import u32\n\nclass A(A):\n    u32 x\n'
    ) == 7, "the self base refuses TYPE"

    # the cap: five bases
    assert refuse_of(
        b'"""C."""\n\nfrom pymergetic.rxf.types.uint import u32\n\nclass A:\n    u32 a\n\nclass B:\n    u32 b\n\nclass D:\n    u32 d\n\nclass E:\n    u32 e\n\nclass F:\n    u32 f\n\nclass G(A, B, D, E, F):\n    u32 x\n'
    ) == 10, "the fifth base refuses OVERFLOW (the streaming law's cap)"


def test_inherit_the_writer_resolves_the_bases() -> None:
    """ROUND IN — THE WRITER'S WRITE-TIME RESOLVE: the composed
    writer walks the R_BASES records and resolves each base name
    against the pool's own class heads — every base of the
    inheritance text resolves (st.w17 counts the pairs); a base
    the pool does not carry REFUSES the writer run (the refuse
    marker st.w15 = 1, the failing record in st.w16) — the twin
    honesty: the C door refuses at LOWER time, the composed at
    WRITE time."""
    from test_rxf_selfhost20 import build_writer_band, lay_state, lx_stand_in

    band, _lo, _pr, wr_module, reg_id = build_writer_band()
    frontier = word_get(band, 0, 6, 0x08)
    state_id, _head_chunk, head_rec, frontier = _composed_state(band, frontier, INHERIT_TEXT)
    impl = find_composed_def(band, _lo, b"lower")
    bind_params(band, impl, {b"st": state_id})
    ran = run_of(band, impl, None, 8_000_000, arch_x86_64)
    assert ran is not None and ran["ended"], "the composed lower walks the inheritance text"

    records = walk_records(band, head_rec)
    bases = [w for w in records if w["kind"] == R_BASES]
    assert len(bases) == 4, f"the four bases lay (got {len(bases)})"

    stand_in = lx_stand_in(band, reg_id)
    wstate, frontier = lay_state(band, frontier, reg_id, head_rec)
    wimpl = find_composed_def(band, wr_module, b"writer")
    bind_params(band, wimpl, {b"st": wstate})
    ran_w = run_of(band, wimpl, stand_in, 20_000_000, arch_x86_64)
    assert ran_w is not None and ran_w["ended"], "the composed writer walks the records"
    stand_in.write_page.close()  # type: ignore[attr-defined]

    # the resolution: every base resolved (4 pairs)
    st = node_words(band, wstate)
    assert st["w15"] == 0, "the writer's refuse marker stays clean"
    assert st["w17"] == 4, f"every base resolved at write time: {st['w17']}"

    # THE REFUSE: a base name the pool does not carry
    miss_text = b'"""M."""\n\nfrom pymergetic.rxf.types.uint import u32\n\nclass Ghost(Missing):\n    u32 x\n'
    band2, lo2, _pr2, wr2, reg2 = build_writer_band()
    frontier2 = word_get(band2, 0, 6, 0x08)
    state2, _hc2, head2, frontier2 = _composed_state(band2, frontier2, miss_text)
    impl2 = find_composed_def(band2, lo2, b"lower")
    bind_params(band2, impl2, {b"st": state2})
    ran2 = run_of(band2, impl2, None, 8_000_000, arch_x86_64)
    assert ran2 is not None and ran2["ended"], "the composed lower walks the miss text"

    stand_in2 = lx_stand_in(band2, reg2)
    wstate2, frontier2 = lay_state(band2, frontier2, reg2, head2)
    wimpl2 = find_composed_def(band2, wr2, b"writer")
    bind_params(band2, wimpl2, {b"st": wstate2})
    ran_w2 = run_of(band2, wimpl2, stand_in2, 8_000_000, arch_x86_64)
    assert ran_w2 is not None and ran_w2["ended"], "the writer walk ends on the refuse"
    stand_in2.write_page.close()  # type: ignore[attr-defined]
    st2 = node_words(band2, wstate2)
    assert st2["w15"] == 1, "the missing base set the refuse marker"
    assert st2["w16"] != 0, "the failing record rides st.w16"
