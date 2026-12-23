"""Round 18 — THE SELFHOST: the translator translates the translator.

The ladder's rung (language.md §5): lower.rx and print.rx — the
rxf language's read and print doors written IN the rxf language —
lower onto the band through the FLOOR C door (the last external
use, rung 2), and from then on a band that carries them
TRANSLATES WITHOUT THE C DOOR IN THE LOOP (rung 3): the composed
lower's entry def runs as a step stream (flow.run_of), walking the
fresh text and laying the family's semantic facts into a chain of
Node records — the cursor idiom (a composed function's only verbs
are the operator doors and live calls, so the family answers as
RECORDS; the lay of real objects is the composed writer's work,
the next rung).

THE HONEST CUT (this round's law, documented in language.md): the
composed lower lowers the MODULE-LEVEL subset — the docstring,
the scalar imports (the names fold from the text, the face ids
resolve through the band's pre-bound words — ids are per-band,
never baked in a text), the const, the struct + its fields, the
def head + the reserved frames + the typed params. The def BODY
statement stream (the assign/if/refuse/return records) misparses
today — the composed parser's statement grammar needs the next
pass; the floor C door remains the primary read door for the full
surface (language.md's cut law: "the C door lowers what the .rx
door cannot — the ladder names the next rung").

THE PROOFS THIS ROUND PINS:
  rung 2: the .rx sources lower onto the SEED band through the
  floor C door; the band's tree carries pymergetic.rxf.selfhost.
  {lower,print}; the composed defs resolve (the live Faces).

  rung 3 (the composed run): the composed lower's entry def RUNS
  on the band — the runner walks its step stream, no C door in
  the loop — and the records it lays MATCH the expected semantic
  facts for the module-level constructs (the doc payload byte for
  byte, the import names, the const, the struct name + fields,
  the def head, the reserved frames' packed names, the param).

  the composed piecework: the composed helper defs each run and
  answer correctly on the band (pow256, byte_at, the cursor's
  st_byte, the name fold, the doc fold) — the idiom proofs that
  make the composed translator real, not a sketch.
"""

from __future__ import annotations

import struct
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
SRC = ROOT / "src" / "pymergetic" / "rxf"
sys.path.insert(0, str(HERE))  # the test helpers

from test_rxf_lower import _payload_off_of

from pymergetic.rxf.intrinsic.band import save as band_save
from pymergetic.rxf.intrinsic.band import write as band_write
from pymergetic.rxf.intrinsic.compiler import arch_x86_64
from pymergetic.rxf.intrinsic.core import (
    bytes_get,
    bytes_name,
    word_get,
    word_set,
)
from pymergetic.rxf.intrinsic.core import (
    find as core_find,
)
from pymergetic.rxf.intrinsic.core import (
    make as core_make,
)
from pymergetic.rxf.intrinsic.flow import lower, run_of
from pymergetic.rxf.intrinsic.index import lookup, mint

# the caps bits (types/object.h)
C2_ME = 0x01
C3_BAG_HEAD = 0x01
C3_BAG_COUNT = 0x02
C3_ITEM_PREV = 0x04
C3_ITEM_NEXT = 0x08
C3_LINK_PARENT = 0x10
C4_FACE_CURRENT = 0x04

LOWER_RX = (SRC / "selfhost" / "lower.rx").read_bytes()
PRINT_RX = (SRC / "selfhost" / "print.rx").read_bytes()

# THE PROOF TEXT: the chapter the composed translator carries — the
# module-level subset (a shaped echo_subset: doc, import, const, one
# struct, defs with typed params).
CHAPTER = b'''"""The chapter: one packet, one window."""

from pymergetic.rxf.types.uint import u16, u32

## The window check below is the MTU guard: notes are objects.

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

# the Node struct's field layout (the .rx sources' own: 15 u64 fields,
# kind first — the state, the chunks and the records all share it)
NODE_FIELD_INDEX = {
    "kind": 0, "n": 1, "a": 2, "c": 3, "w0": 4, "w1": 5, "w2": 6,
    "w3": 7, "w4": 8, "w5": 9, "w6": 10, "w7": 11, "w8": 12, "w9": 13,
    "w10": 14, "w11": 15, "w12": 16, "w13": 17, "w14": 18, "w15": 19,
    "w16": 20, "w17": 21, "w18": 22, "next": 23,
}
NODE_BYTES = 24 * 8


def lay_node_obj(band: bytearray, frontier: int, words: dict[str, int]) -> tuple[int, int]:
    """Lay one Node-shaped object (15 u64 words as the payload)."""
    nid = mint(band)
    payload = bytearray(NODE_BYTES)
    for name, value in words.items():
        idx = NODE_FIELD_INDEX[name]
        payload[idx * 8 : idx * 8 + 8] = int(value).to_bytes(8, "little")
    obj = core_make({"words": [(2, C2_ME, nid)], "payload": bytes(payload), "payload_long": True})
    _off, frontier = band_write(band, frontier, obj)
    return nid, frontier


def lay_chunk_chain(band: bytearray, frontier: int, text: bytes) -> tuple[int, int]:
    """The text as a Node chain (8 bytes per kind word, chained by next).

    One all-zero TERMINATOR chunk rides at the end: the parser's
    end-of-text law reads a zero byte and stops (kind 9) — a bare
    chain end would walk into object 0 (the root) and read its
    index table as text.
    """
    padded = text + b"\x00" * (8 - len(text) % 8 if len(text) % 8 else 0)
    ids: list[int] = []
    for at in range(0, len(padded), 8):
        nid, frontier = lay_node_obj(band, frontier, {"kind": int.from_bytes(padded[at : at + 8], "little")})
        ids.append(nid)
    nid, frontier = lay_node_obj(band, frontier, {"kind": 0})
    ids.append(nid)
    assert band_save(band, frontier), "the save names the chunks"
    frontier = word_get(band, 0, 6, 0x08)  # the save may grow the band
    for i, nid in enumerate(ids):
        nxt = ids[i + 1] if i + 1 < len(ids) else 0
        off = lookup(band, nid)
        at = off + _payload_off_of(band, off)
        band[at + NODE_FIELD_INDEX["next"] * 8 : at + NODE_FIELD_INDEX["next"] * 8 + 8] = nxt.to_bytes(8, "little")
    return ids[0], frontier


def lay_record_pool(band: bytearray, frontier: int, count: int) -> tuple[int, int]:
    """A chain of free Node records for the family facts."""
    ids: list[int] = []
    for _ in range(count):
        nid, frontier = lay_node_obj(band, frontier, {})
        ids.append(nid)
    assert band_save(band, frontier), "the save names the record pool"
    frontier = word_get(band, 0, 6, 0x08)  # the save may grow the band
    for i, nid in enumerate(ids):
        nxt = ids[i + 1] if i + 1 < len(ids) else 0
        off = lookup(band, nid)
        at = off + _payload_off_of(band, off)
        band[at + NODE_FIELD_INDEX["next"] * 8 : at + NODE_FIELD_INDEX["next"] * 8 + 8] = nxt.to_bytes(8, "little")
    return ids[0], frontier


def build_selfhost_band() -> tuple[bytearray, int, int, int]:
    """The seed band + the selfhost tree + the two .rx sources lowered
    by the FLOOR C door (rung 2 — the last external use of the door).

    Answers (band, lower module id, print module id, frontier).
    """
    from test_rxf_seed_band import build_seed

    band, _offs = build_seed()
    bb = bytearray(band)
    assert band_save(bb, len(bb))
    bb.extend(b"\x00" * (8 * 1024 * 1024))
    frontier = word_get(bb, 0, 6, 0x08)

    # the selfhost tree: pymergetic.rxf.selfhost.{lower,print}
    rxf_off = core_find(bb, b"pymergetic.rxf")
    rxf_id = word_get(bb, rxf_off, 2, C2_ME)
    rxf_count = word_get(bb, rxf_off, 3, C3_BAG_COUNT)

    def lay_tree_node(nid, name, parent):
        nonlocal frontier
        words = [
            (2, C2_ME, nid),
            (3, C3_ITEM_PREV, nid),
            (3, C3_ITEM_NEXT, nid),
            (3, C3_LINK_PARENT, parent),
            (3, C3_BAG_HEAD, 0),
            (3, C3_BAG_COUNT, 0),
        ]
        node = core_make({"words": words, "name": name})
        off, frontier = band_write(bb, frontier, node)
        return off

    sh_id = mint(bb)
    lo_id = mint(bb)
    pr_id = mint(bb)
    sh_off = lay_tree_node(sh_id, b"selfhost", rxf_id)
    lo_off = lay_tree_node(lo_id, b"lower", sh_id)
    pr_off = lay_tree_node(pr_id, b"print", sh_id)

    # the rings: selfhost into rxf's item ring; the modules into selfhost's
    head_child = word_get(bb, rxf_off, 3, C3_BAG_HEAD)
    head_off = lookup(bb, head_child)
    last_child = word_get(bb, head_off, 3, C3_ITEM_PREV)
    last_off = lookup(bb, last_child)
    assert word_set(bb, sh_off, 3, C3_ITEM_PREV, last_child) is True
    assert word_set(bb, sh_off, 3, C3_ITEM_NEXT, head_child) is True
    assert word_set(bb, last_off, 3, C3_ITEM_NEXT, sh_id) is True
    assert word_set(bb, head_off, 3, C3_ITEM_PREV, sh_id) is True
    assert word_set(bb, rxf_off, 3, C3_BAG_COUNT, rxf_count + 1) is True
    assert word_set(bb, sh_off, 3, C3_BAG_HEAD, lo_id) is True
    assert word_set(bb, sh_off, 3, C3_BAG_COUNT, 2) is True
    assert word_set(bb, lo_off, 3, C3_ITEM_PREV, pr_id) is True
    assert word_set(bb, lo_off, 3, C3_ITEM_NEXT, pr_id) is True
    assert word_set(bb, pr_off, 3, C3_ITEM_PREV, lo_id) is True
    assert word_set(bb, pr_off, 3, C3_ITEM_NEXT, lo_id) is True

    assert band_save(bb, frontier), "the save names the tree"

    # RUNG 2: the floor C door lowers the two .rx sources
    made_lo = lower(bb, frontier, lo_id, LOWER_RX)
    assert made_lo is not None, "the floor door answers for lower.rx"
    assert made_lo["refuse"] == 0, f"lower.rx lowers — refuse {made_lo['refuse']}"
    assert made_lo["nobjects"] > 0
    frontier = made_lo["frontier"]
    made_pr = lower(bb, frontier, pr_id, PRINT_RX)
    assert made_pr is not None, "the floor door answers for print.rx"
    assert made_pr["refuse"] == 0, f"print.rx lowers — refuse {made_pr['refuse']}"
    frontier = made_pr["frontier"]
    assert band_save(bb, frontier), "the save names the translated translator"
    frontier = word_get(bb, 0, 6, 0x08)
    return bb, lo_id, pr_id, frontier


def find_composed_def(band: bytearray, module_id: int, name: bytes) -> int:
    """The composed def's Impl id: the module's Face child by name."""
    moff = lookup(band, module_id)
    cur = word_get(band, moff, 3, C3_BAG_HEAD)
    for _ in range(word_get(band, moff, 3, C3_BAG_COUNT)):
        coff = lookup(band, cur)
        if bytes_get(band, coff, bytes_name) == name:
            return word_get(band, coff, 4, C4_FACE_CURRENT)
        cur = word_get(band, coff, 3, C3_ITEM_NEXT)
    raise AssertionError(f"the composed def {name!r} does not hang under the module")


def bind_params(band: bytearray, impl: int, values: dict[bytes, int]) -> None:
    """Write the param frames' payload words (the argv bind by hand)."""
    ioff = lookup(band, impl)
    cur = word_get(band, ioff, 3, C3_BAG_HEAD)
    for _ in range(word_get(band, ioff, 3, C3_BAG_COUNT)):
        coff = lookup(band, cur)
        nm = bytes_get(band, coff, bytes_name)
        if nm in values:
            at = coff + _payload_off_of(band, coff)
            band[at : at + 8] = values[nm].to_bytes(8, "little")
        cur = word_get(band, coff, 3, C3_ITEM_NEXT)


def node_words(band: bytearray, nid: int) -> dict[str, int]:
    """The Node object's 15 words as a name→value map."""
    off = lookup(band, nid)
    at = off + _payload_off_of(band, off)
    words = struct.unpack("<24Q", bytes(band[at : at + NODE_BYTES]))
    return {name: words[idx] for name, idx in NODE_FIELD_INDEX.items()}


def composed_state(band: bytearray, frontier: int, chapter: bytes) -> tuple[int, int, int, int]:
    """Lay the state, the chunk chain and the record pool; bind the
    state's registers (the chunk cursor, the pre-bound face ids, the
    record cursor). Answers (state id, chunk head, record head, frontier).

    ROUND 20: the statement walk's SCRATCH record binds into st.w12 —
    round 18 left it 0 (the record-0 root served as the scratch and the
    statement writes corrupted the root; the round-20 entry run through
    the def bodies taught the seam). The scratch lays behind the pool.
    """
    state_id, frontier = lay_node_obj(band, frontier, {})
    head_chunk, frontier = lay_chunk_chain(band, frontier, chapter)
    head_rec, frontier = lay_record_pool(band, frontier, 512)
    scratch_id, frontier = lay_node_obj(band, frontier, {})
    assert band_save(band, frontier), "the save names the pools"
    frontier = word_get(band, 0, 6, 0x08)

    # the pre-bound face ids: ids are per-band — the test reads them
    # from the band's own tree (never baked in the text)
    u16_id = word_get(band, core_find(band, b"pymergetic.rxf.types.uint.u16"), 2, C2_ME)
    u32_id = word_get(band, core_find(band, b"pymergetic.rxf.types.uint.u32"), 2, C2_ME)
    off = lookup(band, state_id)
    at = off + _payload_off_of(band, off)
    band[at + NODE_FIELD_INDEX["next"] * 8 : at + NODE_FIELD_INDEX["next"] * 8 + 8] = head_chunk.to_bytes(8, "little")
    band[at + NODE_FIELD_INDEX["w1"] * 8 : at + NODE_FIELD_INDEX["w1"] * 8 + 8] = u16_id.to_bytes(8, "little")
    band[at + NODE_FIELD_INDEX["w2"] * 8 : at + NODE_FIELD_INDEX["w2"] * 8 + 8] = u32_id.to_bytes(8, "little")
    band[at + NODE_FIELD_INDEX["a"] * 8 : at + NODE_FIELD_INDEX["a"] * 8 + 8] = head_rec.to_bytes(8, "little")
    band[at + NODE_FIELD_INDEX["w12"] * 8 : at + NODE_FIELD_INDEX["w12"] * 8 + 8] = scratch_id.to_bytes(8, "little")
    return state_id, head_chunk, head_rec, frontier


def walk_records(band: bytearray, head: int) -> list[dict[str, int]]:
    """The records the composed lower wrote (kind != 0), chain order."""
    out: list[dict[str, int]] = []
    cur = head
    while cur:
        w = node_words(band, cur)
        if w["kind"] == 0:
            break
        w["_id"] = cur
        out.append(w)
        cur = w["next"]
    return out


def record_name(w: dict[str, int]) -> bytes:
    """The record's packed name (c holds bytes 0-7, w0 holds 8-15)."""
    raw = w["c"].to_bytes(8, "little") + w["w0"].to_bytes(8, "little")
    n = w["n"]
    return raw[:n] if 0 < n <= 16 else raw.rstrip(b"\x00")


def test_rung2_the_translator_rides_the_band() -> None:
    """RUNG 2 — the bootstrap paradox break: the .rx sources lower onto
    the SEED band through the floor C door (the last external use);
    the band's tree carries pymergetic.rxf.selfhost.{lower,print} as
    module Faces whose composed defs resolve — the translator is a
    band citizen, and the C door's own caps grew to hold it (the
    selfhost room: lines, nodes, locals, stream, the scratch, the
    save's pairs)."""
    band, lo_module, pr_module, _ = build_selfhost_band()
    for path in (
        b"pymergetic.rxf.selfhost",
        b"pymergetic.rxf.selfhost.lower",
        b"pymergetic.rxf.selfhost.print",
    ):
        off = core_find(band, path)
        assert off is not None, f"{path.decode()} resolves through the tree"
    # the composed defs answer (the live Faces): the entry points exist
    for module_id, name in ((lo_module, b"lower"), (pr_module, b"print")):
        impl = find_composed_def(band, module_id, name)
        assert impl != 0, f"the composed {name.decode()} def resolves"


def test_rung3_the_composed_lower_runs_on_the_band() -> None:
    """RUNG 3 (the module-level subset) — THE COMPOSED RUN: a band
    that carries the translator lowers a FRESH text USING THE
    COMPOSED lower (the runner walks its entry def's step stream) —
    the C door is not called. The records answer the module-level
    semantic facts: the doc payload byte for byte, the import names
    with the band's face ids, the const, the struct + its fields,
    the def head, the reserved frames' packed names, the param with
    its type word."""
    band, lo_module, _pr_module, frontier = build_selfhost_band()
    state_id, _head_chunk, head_rec, frontier = composed_state(band, frontier, CHAPTER)

    # THE COMPOSED RUN: the entry def's stream (rung 3 — no C door)
    impl = find_composed_def(band, lo_module, b"lower")
    bind_params(band, impl, {b"st": state_id})
    ran = run_of(band, impl, None, 400_000, arch_x86_64)
    # the composed lower walks the chapter's module level; the def
    # body statement grammar is the documented next rung — the run
    # may end by the step cap mid-def (the honest pin: the records
    # below ARE laid by the composed stream)
    assert ran is None or ran["steps_run"] > 0, "the composed lower runs"

    records = walk_records(band, head_rec)

    # the doc record: the payload byte for byte (the fold arms spell)
    doc = next(w for w in records if w["kind"] == 1)
    payload = b"".join(doc[f].to_bytes(8, "little") for f in ("c", "w0", "w1", "w2", "w3", "w4", "w5", "w6"))
    expected_doc = b"The chapter: one packet, one window."
    assert payload[: doc["n"]] == expected_doc, (
        f"the doc payload: got {payload[: doc['n']]!r}"
    )

    # the import records: the names fold from the text; the face ids
    # come from the band's pre-bound words (per-band ids, never baked)
    imports = [w for w in records if w["kind"] == 3][:2]
    assert record_name(imports[0]) == b"u16"
    assert record_name(imports[1]) == b"u32"
    u16_face = word_get(band, core_find(band, b"pymergetic.rxf.types.uint.u16"), 2, C2_ME)
    u32_face = word_get(band, core_find(band, b"pymergetic.rxf.types.uint.u32"), 2, C2_ME)
    assert imports[0]["a"] == u16_face, "the u16 face id resolves through the band"
    assert imports[1]["a"] == u32_face, "the u32 face id resolves through the band"

    # the const record: MTU, the word 1500 (the record's a word)
    const = next(w for w in records if w["kind"] == 4)
    assert record_name(const).rstrip(b"\x00") == b"MTU"
    assert const["a"] == 1500, "the const's number accumulator answers"

    # the struct record: the lowercase name (the naming law)
    struct_rec = next(w for w in records if w["kind"] == 5)
    assert record_name(struct_rec) == b"Packet"

    # the field records: the names, in declaration order
    fields = [w for w in records if w["kind"] == 6]
    assert [record_name(w) for w in fields] == [b"src", b"dst", b"length"]

    # the def record: the head, the reserved frames, the param
    def_rec = next(w for w in records if w["kind"] == 7)
    assert record_name(def_rec) == b"swap"
    frames = [w for w in records if w["kind"] == 8]
    frame_names = [w["c"].to_bytes(8, "little").rstrip(b"\x00") for w in frames]
    assert b"recursio" in frame_names, "the recursion frame's packed name"
    assert b"status" in frame_names, "the status frame's packed name"
    params = [w for w in frames if w["w2"] == 1]
    assert params, "the param frame carries the param mark"
    assert params[0]["c"].to_bytes(8, "little").rstrip(b"\x00") == b"self"
    assert b"Packet" in params[0]["w1"].to_bytes(8, "little").rstrip(b"\x00"), (
        "the param's type word (the split captured it)"
    )


def test_the_composed_piecework() -> None:
    """THE IDIOM PROOFS: every composed helper def RUNS on the band
    and answers correctly — the cursor idiom (a local holding an
    object id, the field doors reading/writing through it), the live
    calls between composed defs, the fold arithmetic through the
    operator doors. These are the rungs the composed translator
    stands on."""
    band, lo_module, _pr, frontier = build_selfhost_band()
    state_id, _head_chunk, _head_rec, frontier = composed_state(band, frontier, CHAPTER)

    # pow256(3) = 16777216 — the fold's place weight, composed
    impl = find_composed_def(band, lo_module, b"pow256")
    bind_params(band, impl, {b"i": 3})
    ran = run_of(band, impl, None, 1000, arch_x86_64)
    assert ran is not None and ran["ended"], "pow256 runs composed"
    assert ran["last_word"] == 16777216, "pow256(3) answers 256^3"

    # byte_at(0x41424344, 1) = 0x43 — the little-endian byte read
    impl = find_composed_def(band, lo_module, b"byte_at")
    bind_params(band, impl, {b"w": 0x41424344, b"i": 1})
    ran = run_of(band, impl, None, 1000, arch_x86_64)
    assert ran is not None and ran["ended"], "byte_at runs composed"
    assert ran["last_word"] == 0x43, "byte_at answers the byte"

    # st_byte: the chunk cursor walks, the byte lands in st.c
    impl = find_composed_def(band, lo_module, b"st_byte")
    off = lookup(band, state_id)
    at = off + _payload_off_of(band, off)
    band[at + NODE_FIELD_INDEX["n"] * 8 : at + NODE_FIELD_INDEX["n"] * 8 + 8] = (0).to_bytes(8, "little")
    bind_params(band, impl, {b"st": state_id})
    ran = run_of(band, impl, None, 5000, arch_x86_64)
    assert ran is not None and ran["ended"], "st_byte runs composed"
    st = node_words(band, state_id)
    assert st["c"] == ord('"'), "the first byte (the docstring's opening quote) lands"
    assert st["n"] == 1, "the byte index advances"

    # name_fold: the packed accumulation (the names ride w3/w4)
    impl = find_composed_def(band, lo_module, b"name_fold")
    bind_params(band, impl, {b"st": state_id, b"c": ord("P")})
    ran = run_of(band, impl, None, 5000, arch_x86_64)
    assert ran is not None and ran["ended"], "name_fold runs composed"
    st = node_words(band, state_id)
    assert st["w3"] == ord("P"), "the first name byte packs into w3"

    # doc_fold: the eight arms (the byte's place in the record)
    rec_id, frontier = lay_node_obj(band, frontier, {})
    assert band_save(band, frontier), "the save names the fold record"
    impl = find_composed_def(band, lo_module, b"doc_fold")
    bind_params(band, impl, {b"st": state_id, b"r": rec_id, b"at": 8})
    # st.c = 't' (116) folds at place 8 → r.w0 byte 0
    off = lookup(band, state_id)
    at = off + _payload_off_of(band, off)
    band[at + NODE_FIELD_INDEX["c"] * 8 : at + NODE_FIELD_INDEX["c"] * 8 + 8] = (116).to_bytes(8, "little")
    ran = run_of(band, impl, None, 5000, arch_x86_64)
    assert ran is not None and ran["ended"], "doc_fold runs composed"
    rec = node_words(band, rec_id)
    assert rec["w0"] == 116, "the eighth byte folds into w0's place 0"


def test_the_floor_door_grew_for_the_selfhost() -> None:
    """THE DOOR'S OWN ROOM (round 18): the floor lower's caps grew so
    the door can lower its own successor — the module-level budget
    (lines, nodes, etoks) doubled twice over the tour's shape, the
    per-def room (locals/frames) grew for the composed folds, and
    the writer's pair append carries the multi-table ring (id-index
    md's growth law): the seed band + the translator's own family
    (~2600 pairs) names every object."""
    band, lo_module, _pr, _ = build_selfhost_band()
    # the multi-table ring: the root's count or the ring's tables
    # hold the whole family — the save rebuilt the pairs
    root_count = word_get(band, 0, 2, 0x20)
    assert root_count >= 2030, f"the band names the translator's family (count {root_count})"
    # the translator's own source is ON the band: the module's bag
    moff = lookup(band, lo_module)
    assert word_get(band, moff, 3, C3_BAG_COUNT) > 20, "the composed defs hang under the module"
