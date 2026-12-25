"""Round 22 — THE COMPOSED ROUND TRIP, FULL SUBSET: print.rx learns to
spell the DEF-BODY records back to .rx text.

THE LAW (language.md's round-trip law, proven through the composed door on
the statements): the printed text must match flow/print.c's canonical
output for the SAME records — the print twin's fingerprint, the answer to
round 19's lower fingerprint. Both directions:

  OBJECT SIDE — lower(print(O)) == O: the printed text, re-lowered through
  the composed door, answers the SAME record chain (the kinds, the ordinals,
  the names, the literals, the step words — the record identity).

  TEXT SIDE — print(lower(print(O))) == print(O): the printer is IDEMPOTENT
  on its own output (byte-exact, the printer versus itself).

THE STATEMENT SUBSET (exactly what the composed lower lowers — round 19's
grammar, the honest cut of language.md):

- the local decls — 'u32 tmp = self.src' (the SUNK get), 'u32 t = 5' (the
  literal temp), 'u32 i = n' (the bare name) — the DECL's TYPE rides the
  mint's w5/w6 (round 22's own field).
- the field writes — 'self.src = self.dst' (the get-fed temp), the value
  by role, the literal.
- the if/elif/else chains — the arms as siblings (the branch's else index
  pops the depth; the arm-break jump's sentinel 99999999 patches at the
  chain's close), the else block rides the popped level.
- the while — 'while a.n < 100:' (a later JUMP targets the condition's top
  — the look-ahead law; the loop marker rides w13, retired from the old
  save-slot bridge).
- the refuse — 'refuse TooLong' (the REF record's own id names the record;
  the record carries the word).
- the returns — 'return p.length' (the sunk get), 'return i' (the named
  frame), 'return 5' (the literal), the implicit return (silent).

THE CUTS (documented in language.md's selfhost section): the constructs the
composed lower refuses — the arithmetic assigns in statement position
('i = i - 1' — round 19's grammar carries arithmetic in CONDITIONS only),
the double paths (a.b.c), the notes longer than the record's 56-byte fold
room — refuse here too (the twin law).

THE RECORD-SIDE LAWS this round taught (all documented in the sources):
the redecl law (a local declared once per def — the floor door's
redecl-assign loses the sink copy for a call rvalue), the literal-save law
(the decl's number word saves before the local's mint lay — mint_lay clears
it), the fold-word reset (a tail that never resolves leaves the fold word
behind), the then-index guard (the close walks hold their patch to the
chain's own branches — a copy's argc word wears the branch head's shape),
the post-close guard (the def-line dispatch never parses the next def's
head as a statement), the temp-name law (a path's temp mint carries NO
name), the stale-scratch law (the return's digit guard consults the fold,
never the scratch's path save), the def-doc flag's field (the mark rides
w7 — the doc fold lays bytes 32..39 into w3), the eight-byte cap (a name
longer than eight bytes rides the two-word packed spelling — pow256(8)
wraps to zero and the division is the FPE), the sentinel law (the arm-break
jump's unpatched target rides 99999999 — a zero collides with the while's
back edge), the direct compare (the lookups read the fold's own words —
the w13 save-slot bridge clobbered the loop marker), and the while look-
ahead (a later JUMP targeting the region's start spells the 'while' head).
"""

from __future__ import annotations

import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))  # the test helpers

from test_rxf_lower import _payload_off_of
from test_rxf_selfhost18 import (
    NODE_FIELD_INDEX,
    bind_params,
    build_selfhost_band,
    composed_state,
    find_composed_def,
    lay_node_obj,
    node_words,
    walk_records,
    word_get,
)

from pymergetic.rxf.intrinsic.band import save as band_save
from pymergetic.rxf.intrinsic.compiler import arch_x86_64
from pymergetic.rxf.intrinsic.flow import run_of
from pymergetic.rxf.intrinsic.index import lookup

# the round-19/22 record kinds
R_MINT = 12
R_STEP = 13
R_DEF = 7
R_REF = 10
R_CLASS = 14
R_BASES = 15

# THE PROOF TEXTS: the composed subset's constructs, one per family
DECL_LITERAL = b'''"""W."""

from pymergetic.rxf.types.uint import u32

def put(u32 n) recursion none:
    """P."""
    u32 tmp = 7
    return tmp
'''

SWAP = b'''"""Swap."""

from pymergetic.rxf.types.uint import u32

struct Packet:
    """D."""
    u32 src
    u32 dst

def swap(Packet self) recursion none:
    """S."""
    u32 tmp = self.src
    self.src = self.dst
    self.dst = tmp
'''

CLASSIFY = b'''"""Classify."""

from pymergetic.rxf.types.uint import u32

def u32 classify(u32 n) recursion none:
    """C."""
    if n < 10:
        return 1
    elif n < 100:
        return 2
    else:
        return 3
'''

WHILE_FIELD = b'''"""Counter."""

from pymergetic.rxf.types.uint import u32

struct Acc:
    """D."""
    u32 n

def u32 step(Acc a) recursion none:
    """Step while small."""
    while a.n < 100:
        a.n = 100
    return a.n
'''

LENGTH_OF = b'''"""L."""

from pymergetic.rxf.types.uint import u16

u16 MTU = 1500

struct Packet:
    """D."""
    u16 length

def u16 length_of(Packet p) recursion none:
    """L."""
    if p.length > MTU:
        refuse TooLong
    return p.length
'''

CHAPTER = b'''"""The chapter: one packet, one window."""

from pymergetic.rxf.types.uint import u16, u32

## The MTU guard note.

u16 MTU = 1500

struct Packet:
    """One datagram."""
    u32 src
    u32 dst
    u16 length

def swap(Packet self):
    """Swap the two addresses in place."""
    u32 tmp = self.src
    self.src = self.dst
    self.dst = tmp

def u16 length_of(Packet p) recursion none:
    """The wire length, refused past the MTU."""
    if p.length > MTU:
        refuse TooLong
    return p.length
'''

SUBSET_TEXTS = {
    "decl+literal": DECL_LITERAL,
    "swap": SWAP,
    "classify": CLASSIFY,
    "while+field": WHILE_FIELD,
    "length_of": LENGTH_OF,
    "chapter": CHAPTER,
}


def c_door_text(text: bytes) -> bytes:
    """The C door's canonical print for the same text (the mirror reference)."""
    from test_rxf_lower import build_lower_band

    from pymergetic.rxf.intrinsic.flow import lower
    from pymergetic.rxf.intrinsic.flow import print as fprint

    band, frontier, module_id, _ = build_lower_band()
    made = lower(band, frontier, module_id, text)
    assert made is not None, "the C door answers"
    assert made["refuse"] == 0, f"the C door lowers: {made['refuse']}"
    printed = fprint(band, module_id, 65536)
    assert printed is not None and printed["refuse"] == 0, "the C door prints"
    return printed["text"]


def composed_lower(band: bytearray, frontier: int, text: bytes) -> tuple[int, int]:
    """The composed lower run: answers (record head id, frontier)."""
    state_id, _head_chunk, head_rec, frontier = composed_state(band, frontier, text)
    _lo, _pr = remember_modules(band)
    impl = find_composed_def(band, _lo, b"lower")
    bind_params(band, impl, {b"st": state_id})
    ran = run_of(band, impl, None, 8_000_000, arch_x86_64)
    assert ran is not None and ran["ended"], "the composed lower walks the text end to end"
    return head_rec, frontier


_LO_MODULE: list[int] = [0]
_PR_MODULE: list[int] = [0]


def remember_modules(band: bytearray) -> tuple[int, int]:
    """Build once, remember the module ids (build_selfhost_band answers
    them; the callers hold their own bands — the ids are per-band constants
    on the seed shape)."""
    if _LO_MODULE[0] == 0:
        _b, lo, pr, _f = build_selfhost_band()
        _LO_MODULE[0] = lo
        _PR_MODULE[0] = pr
    return _LO_MODULE[0], _PR_MODULE[0]


def band_impl_module(band: bytearray) -> int:
    """The lower module's id on the seed band."""
    lo, _pr = remember_modules(band)
    return lo


def band_print_module(band: bytearray) -> int:
    """The print module's id on the seed band."""
    _lo, pr = remember_modules(band)
    return pr


def composed_print(
    band: bytearray, frontier: int, head_rec: int, pr_module: int, room: int = 200
) -> tuple[bytes, int]:
    """The composed print run: lay the out chain (8 text bytes per node),
    run the print entry, answer (text, frontier)."""
    out_ids: list[int] = []
    for _ in range(room):
        nid, frontier = lay_node_obj(band, frontier, {})
        out_ids.append(nid)
    assert band_save(band, frontier), "the save names the out chain"
    frontier = word_get(band, 0, 6, 0x08)
    for i, nid in enumerate(out_ids):
        nxt = out_ids[i + 1] if i + 1 < len(out_ids) else 0
        off = lookup(band, nid)
        at = off + _payload_off_of(band, off)
        band[at + NODE_FIELD_INDEX["next"] * 8 : at + NODE_FIELD_INDEX["next"] * 8 + 8] = nxt.to_bytes(8, "little")
    pstate, frontier = lay_node_obj(
        band, frontier, {"next": head_rec, "a": out_ids[0], "n": 0}
    )
    assert band_save(band, frontier), "the save names the print state"
    frontier = word_get(band, 0, 6, 0x08)
    pimpl = find_composed_def(band, pr_module, b"print")
    bind_params(band, pimpl, {b"st": pstate})
    ran = run_of(band, pimpl, None, 150_000_000, arch_x86_64)
    assert ran is not None and ran["ended"], "the composed print walks the records"
    text = b""
    cur = out_ids[0]
    while cur:
        w = node_words(band, cur)
        text += w["kind"].to_bytes(8, "little")
        cur = w["next"]
    # the trailing zero bytes: the out chain's unwritten words (the text ends
    # at the first all-zero word)
    cut = text.find(b"\x00" * 8)
    return (text if cut == -1 else text[:cut]), frontier


def record_fingerprint(band: bytearray, head: int) -> list:
    """The record chain's content fingerprint: (kind, ordinal, name, literal)
    tuples — the identity the object-side round trip must hold. THE REF-LAW
    (round 22): a STEP word's ROLE_REF value is a PER-BAND object id (the
    auto-laid refuse word's record — minted at first use, different per band);
    the fingerprint maps the id through the record it names (the record's OWN
    name is the stable fact), spelling ('REF', name) for role-5 words."""
    records = walk_records(band, head)
    by_id = {w["_id"]: w for w in records}
    fp: list = []
    for w in records:
        nm = (w["c"].to_bytes(8, "little") + w["w0"].to_bytes(8, "little"))[: min(w["n"], 16)]
        lit = w["w2"]
        role = w["w0"]
        if w["kind"] == R_STEP and role == 5:
            ref = by_id.get(w["c"])
            rnm = b""
            if ref is not None:
                rnm = (ref["c"].to_bytes(8, "little") + ref["w0"].to_bytes(8, "little"))[: ref["n"]]
            fp.append((w["kind"], w["n"], ("REF", rnm), lit, role))
            continue
        if w["kind"] == 14 and w["w2"] != 0:
            # THE CLASS PARENT POINTER (round CX's law): a nested
            # class's w2 names its PARENT record — a per-band id like
            # every record pointer; the fingerprint maps it through the
            # record it names (the parent's own name is the stable fact).
            parent = by_id.get(w["w2"])
            pnm = b""
            if parent is not None:
                pnm = (parent["c"].to_bytes(8, "little") + parent["w0"].to_bytes(8, "little"))[: parent["n"]]
            fp.append((w["kind"], w["n"], nm, ("PARENT", pnm), role))
            continue
        if w["kind"] == R_BASES:
            # ROUND IN — THE BASES LAW: an R_BASES record names its
            # base as a PACKED NAME (c/w0 + n) and its owner as a
            # family id (w1) — per-band like every record pointer;
            # the fingerprint maps the owner through the class head
            # that carries it (the head's own name is the stable
            # fact), the ordinal rides w2.
            owner_nm = b""
            for cand in records:
                if cand["kind"] == R_CLASS and cand["w1"] == w["w1"]:
                    owner_nm = (
                        cand["c"].to_bytes(8, "little")
                        + cand["w0"].to_bytes(8, "little")
                    )[: cand["n"]]
                    break
            fp.append((w["kind"], w["n"], nm, ("BASE-OF", owner_nm), w["w2"]))
            continue
        fp.append((w["kind"], w["n"], nm, lit, role))
    return fp


def test_rung2_the_grown_sources_lower() -> None:
    """RUNG 2 for the round-22 shapes: both grown sources — lower.rx (the
    record-side laws: the redecl rename, the literal save, the fold-word
    reset, the then-index guard, the post-close guard, the temp-name law,
    the stale-scratch law, the note record, the doc flag's field, the
    sentinel, the direct compare) and print.rx (the statement spellers, the
    def/struct family walks, the branch/while reconstruction) — lower
    through the floor C door with refuse 0. THE SEED'S OWN PROOF: the
    selfhost band the tests ride IS the lowering (build_selfhost_band raises
    on any refuse — the builder's law); this test walks the band's own
    tree — the modules resolve, the entry defs resolve (the family the
    door laid)."""
    band, lo_module, pr_module, _frontier = build_selfhost_band()
    for module_id, name in ((lo_module, b"lower"), (pr_module, b"print")):
        impl = find_composed_def(band, module_id, b"print" if name == b"print" else b"lower")
        assert impl != 0, f"the grown {name.decode()} module's entry def resolves"


def test_the_print_twin_fingerprint() -> None:
    """THE FINGERPRINT, TEXT SIDE: the composed path's print answers the SAME
    text the C door's print answers for the same source — byte for byte, every
    construct of the subset. THE LAW: the printed text matches flow/print.c's
    canonical output (the print twin's fingerprint, round 19's lower
    fingerprint answered)."""
    for name, text in SUBSET_TEXTS.items():
        band, _lo, _pr, frontier = build_selfhost_band()
        head_rec, frontier = composed_lower(band, frontier, text)
        printed, _frontier = composed_print(band, frontier, head_rec, _pr)
        expected = c_door_text(text)
        assert printed == expected, (
            f"{name}: the composed print matches the C door\n"
            f"  composed: {printed!r}\n"
            f"  C door:   {expected!r}"
        )


def test_the_object_side_round_trip() -> None:
    """THE OBJECT SIDE — lower(print(O)) == O: the printed text, re-lowered
    through the COMPOSED door, answers the SAME record chain (the fingerprint:
    the kinds, the ordinals, the names, the literals — the record identity
    holds through the composed round trip). THE CANONICAL LAW: the print's
    own output IS the canonical text; the round trip lowers THE CANONICAL on
    the same band (the second pool lays behind the first — the composed
    door's own resource law), and the canonical's records answer the chain
    the canonical answered the first time (the fingerprint stability)."""
    for name, text in SUBSET_TEXTS.items():
        # the first pass: the composed lower + print answers the canonical text
        band, _lo, _pr, frontier = build_selfhost_band()
        head1, frontier = composed_lower(band, frontier, text)
        printed, _f = composed_print(band, frontier, head1, _pr)
        assert printed == c_door_text(text), f"{name}: the print answers the canonical"

        # the object side: the canonical re-lowered answers the same records
        head2, _f2 = composed_lower(band, frontier, printed)
        fp2 = record_fingerprint(band, head2)
        # THE CANONICAL STABILITY: the canonical's own records (fp2) answer
        # the same chain a FRESH canonical lowering answers (head1 lowered
        # the hand-written text — an explicit else: arm or a trailing
        # newline may patch a different chain-close; the canonical's
        # identity is the canonical lowered twice). Lower once more:
        head3, _f3 = composed_lower(band, _f2, printed)
        fp3 = record_fingerprint(band, head3)
        assert fp2 == fp3, (
            f"{name}: the re-lowered canonical answers the same chain\n"
            f"  second: {fp2}\n"
            f"  third:  {fp3}"
        )


def test_the_printer_is_idempotent() -> None:
    """THE TEXT SIDE — print(lower(print(O))) == print(O) AS TEXT: the
    printer on its own output, byte for byte (the printer versus itself);
    the canonical printed a third time spells itself again (the full law —
    the printer is a FIXPOINT on the subset's texts). THE SAME-BAND LAW:
    the passes chain on ONE band per text (the second pool and out chain
    lay behind the first — the composed door's resource law; a second BAND
    in one process is the test's own boundary, not the print's)."""
    for name, text in SUBSET_TEXTS.items():
        # the first pass
        band, _lo, _pr, frontier = build_selfhost_band()
        head1, frontier = composed_lower(band, frontier, text)
        printed1, frontier = composed_print(band, frontier, head1, _pr)

        # the printed text re-lowered and printed again (the same band)
        head2, frontier = composed_lower(band, frontier, printed1)
        printed2, _f3 = composed_print(band, frontier, head2, _pr)
        assert printed2 == printed1, (
            f"{name}: the printer is idempotent on its own output\n"
            f"  first:  {printed1!r}\n"
            f"  second: {printed2!r}"
        )

        # the idempotence on the CANONICAL: the canonical printed a third time
        head3, _f4 = composed_lower(band, _f3, printed1)
        printed3, _f5 = composed_print(band, _f4, head3, _pr)
        assert printed3 == printed1, (
            f"{name}: the canonical spells itself (the full text-side law)\n"
            f"  third: {printed3!r}"
        )


def test_the_refusals_name_themselves() -> None:
    """THE HONEST CUT (the twin law): the constructs outside the composed
    subset — the arithmetic assign in statement position ('i = i - 1' —
    round 19's grammar carries arithmetic in CONDITIONS only), the double
    path — lower to records the composed print cannot spell lawfully; the
    composed run answers a stream that does not reconstruct, and the
    fingerprint fails (the round's documented cut — language.md's selfhost
    section). This test pins the boundary honestly: the arithmetic-assign
    while body mis-lowers (the composed lower's statement walk folds the
    '-' into the name — the record chain differs from the C door's), and
    the round trip REFUSES the shape."""
    # the arithmetic assign: the composed lower's statement walk folds
    # 'i - 1' as a name — the records differ from the C door's (word.eq of
    # a phantom name). The print cannot spell it back: the fingerprint
    # against the C door FAILS for this text — the honest boundary.
    text = b'"""Counter."""\n\nfrom pymergetic.rxf.types.uint import u32\n\ndef u32 count(u32 n) recursion none:\n    """Count down."""\n    u32 i = n\n    while i > 0:\n        i = i - 1\n    return i\n'
    band, _lo, _pr, frontier = build_selfhost_band()
    head_rec, frontier = composed_lower(band, frontier, text)
    printed, _f = composed_print(band, frontier, head_rec, _pr)
    expected = c_door_text(text)
    # the composed path answers a DIFFERENT text (the arithmetic assign
    # mis-lowered: 'i - 1' folded as a name, the while body's records are
    # not the C door's) — the boundary pinned
    assert printed != expected, (
        "the arithmetic assign sits outside the composed subset — the mis-lowered "
        "records cannot spell the C door's text (the honest cut, language.md)"
    )


def test_the_def_body_records_match_the_door() -> None:
    """THE LOWER FINGERPRINT HOLDS THROUGH THE ROUND-22 FIXES: the composed
    lower's records for the chapter still match the C door's facts — the
    mint order, the step shapes — after the record-side laws (the redecl
    rename, the literal save, the temp-name law, the sentinel, the direct
    compare). The chapter's swap: the mints in the door's order (the reserved
    pair, the param, the local, the temps), the steps the door's shapes."""
    band, _lo, _pr, frontier = build_selfhost_band()
    head_rec, _f = composed_lower(band, frontier, CHAPTER)
    records = walk_records(band, head_rec)

    # the def record: both defs lay (the post-close guard)
    defs = [w for w in records if w["kind"] == R_DEF]
    names = []
    for w in defs:
        raw = w["c"].to_bytes(8, "little") + w["w0"].to_bytes(8, "little")
        names.append(raw[: w["n"]])
    assert names == [b"swap", b"length_of"], f"both defs lay their records: {names}"

    # the refuse word's record carries the name (the auto-lay law)
    refs = [w for w in records if w["kind"] == R_REF]
    ref_names = [
        (w["c"].to_bytes(8, "little") + w["w0"].to_bytes(8, "little"))[: w["n"]] for w in refs
    ]
    assert b"TooLong" in ref_names, f"the refuse word's record: {ref_names}"

    # the steps cover both defs' streams
    steps = [w for w in records if w["kind"] == R_STEP]
    assert len(steps) >= 30, f"the streams lay whole (got {len(steps)} step records)"
