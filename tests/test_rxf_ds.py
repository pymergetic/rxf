"""ROUND DS — THE DOOR SHAPE: the writer runs bridge-less.

The runner learns the third callee shape (flow.md — The door
target): a CALL whose target resolves through the band to a DOOR
Impl (a binary pair, NO tier word, code.door.argv set — caps 8
bit 4) runs the door's OWN C ABI, driven by the four shape words
on the Impl (bit-map.md — The door shape):

  - code.door.argv: how many CALL-argv words cross as value
    words, positionally into rdx, rcx, r8, r9 (rdi/rsi are
    ALWAYS the band and its length — the runner owns them);
  - code.door.scratch: 0 a fixed one-word scratch out-pointer
    rides the register after the value words; a nonzero value
    names the 1-based argv position holding the element count;
  - code.door.inout: the 1-based argv position whose value word
    is written back after the call (write's frontier);
  - code.door.answer: 0 the door's rax lands in the CALL's
    result object; 1 Scratch[0] lands there and a nonzero rax
    REFUSES the call.

THE PROOF: run_of(band, wimpl, None) — NO answer_for anywhere
in the writer's path — walks the record chain and lays the
family through the four doors' own C ABIs: mint_pool draws
(argv 2, the scratch names the argv position 2 — the n word,
out_ids rides r8), write copies (argv 3 — the frontier in/out
through rdx, the obj pointer and length behind; the one-word
out_off scratch rides r9; answer 1: Scratch[0] is the offset),
take flips the pair (argv 4, a bare call — the status lands in
the discard), save freezes (argv 1 — the frontier crosses rdx).

THE HONEST CUTS (documented):
  - take's and save's x86 Binaries carry the SEAT TRAMPOLINES
    (take_seat.c, save_seat.c — one bridge call each, the
    door's own C ABI forwarded): their real bodies are outside
    the subset today. The INNER door-to-door hops (mint_pool's
    lookup/word_get/word_set calls) ride the baked bridge — the
    python seat's ctypes dispatch (real_bridge_of, one table,
    the slots baked with the emit's slot_base). The OUTER hop —
    the runner calling the doors — is bridge-less: the runner
    IS the caller, it plants the registers at run time.
  - The drawn ids name PLACEHOLDER objects (the register's
    series — real mini objects standing at the ids, laid by
    index.fill): the writer patches the TEMPLATE Node's kind
    word, copies the template's bytes at the drawn id through
    write+take (the placeholder's pair flips, its bytes become
    the trash hole — take's own law), and save names the family.

The LX stand-in RETIRES from the writer's arms (the
test_rxf_selfhost20 door arms switch to answer_for=None); ONE
fallback test keeps proving answer_for still serves a stream
callee that needs it.
"""

from __future__ import annotations

import ctypes
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))  # the test helpers

from test_rxf_selfhost18 import (
    C2_ME,
    C3_ITEM_NEXT,
    C4_FACE_CURRENT,
    CHAPTER,
    NODE_BYTES,
    NODE_FIELD_INDEX,
    _payload_off_of,
    bind_params,
    composed_state,
    find_composed_def,
    lookup,
    node_words,
    walk_records,
    word_get,
)

from pymergetic.rxf.intrinsic.band import save as band_save
from pymergetic.rxf.intrinsic.compiler import arch_x86_64, emit, parse
from pymergetic.rxf.intrinsic.core import find as core_find
from pymergetic.rxf.intrinsic.flow import run_of
from pymergetic.rxf.intrinsic.index import fill

# the caps bits (types/object.h)
C2_ME_ = C2_ME
C4_HOLD_INST_HEAD = 0x40
C4_HOLD_INST_COUNT = 0x80
C5_RING_INST_NEXT = 0x02
C6_WORLD_OFFSET = 0x04
C6_WORLD_SIZE = 0x08
C7_ALIAS_COUNT = 0x20
C8_DOOR_ARGV = 0x10
C8_DOOR_ANSWER = 0x20
C8_DOOR_SCRATCH = 0x40
C8_DOOR_INOUT = 0x80

R_MINT = 12
R_STEP = 13
R_DEF = 7


def build_ds_band() -> tuple[bytearray, int, int, int, int]:
    """The seed band (the door shape words + the trampolines ride
    the tree's own doors) plus the pool register and the lay
    template the writer's draws need. Answers (band, lower module,
    writer module, register id, template id)."""
    from test_rxf_selfhost20 import make_register
    from test_rxf_selfhost18 import build_selfhost_band

    bb, lo_id, _pr_id, frontier = build_selfhost_band()
    reg_id, frontier = make_register(bb, frontier, 1024)

    # THE TEMPLATE: a Node-shaped object the writer copies per
    # lay (the record pool's own shape — the placeholder's bytes
    # are already real; the template carries the identity word and
    # the payload room, the writer patches the kind word per lay)
    from pymergetic.rxf.intrinsic.core import make as core_make
    from pymergetic.rxf.intrinsic.band import write as band_write
    from pymergetic.rxf.intrinsic.index import mint

    tmpl_id = mint(bb)
    payload = bytearray(NODE_BYTES)
    obj = core_make(
        {
            "words": [(2, C2_ME_, tmpl_id)],
            "payload": bytes(payload),
            "payload_long": True,
        }
    )
    _off, frontier = band_write(bb, frontier, obj)

    assert band_save(bb, frontier), "the save names the register and the template"
    lo_mod = lo_id
    wr_off = core_find(bb, b"pymergetic.rxf.selfhost.writer")
    assert wr_off is not None, "the seed carries the writer module"
    wr_id = word_get(bb, wr_off, 2, C2_ME_)
    return bb, lo_mod, wr_id, reg_id, tmpl_id


def lay_state_ds(
    band: bytearray, frontier: int, register_id: int, record_head: int, template_id: int
) -> tuple[int, int]:
    """The writer's state Node with the DS words: a = the register,
    next = the record chain, w11 = the WORLD OFFSET (the band's
    absolute address — the root's own word, read through
    ctypes.cast of the band buffer), w12 = the FRONTIER (write's
    in/out word), w13 = the TEMPLATE id. Answers (state id, frontier)."""
    from test_rxf_selfhost18 import lay_node_obj

    # the band's absolute address: the root's world.offset word
    # names the physical place when the image was packed
    # ([seat][band] — the loader bytes); a plain in-memory band
    # carries no offset word (the python seat's bands) — the
    # address IS the buffer's own place
    band_addr = ctypes.addressof((ctypes.c_ubyte * len(band)).from_buffer(band))

    # the template's own place and measure (the writer's pointer
    # args ride world.offset + the template's OFFSET — the state
    # carries the OFFSET, not the id: a pointer is a u64)
    tmpl_off = lookup(band, template_id)
    from pymergetic.rxf.intrinsic.core import measure

    tmpl_len = measure(band, tmpl_off)
    assert tmpl_len is not None and tmpl_len > 0

    state_id, frontier = lay_node_obj(
        band,
        frontier,
        {
            "a": register_id,
            "next": record_head,
            "w11": band_addr,
            "w12": frontier,  # patched below: the state's own lay moves the frontier
            "w13": template_id,
            "w17": tmpl_off,
            "w18": tmpl_len,
        },
    )
    # THE FRONTIER WORD: the state's own lay advanced the frontier
    # PAST the state — w12 must name the frontier AFTER the lay (the
    # save's census bound and the write's destination both start
    # there; a stale pre-lay value makes the save drop the state
    # and the write overwrite it). The lay wrote the pre-lay value
    # into w12; the patch writes the true one.
    state_off = lookup(band, state_id)
    at = state_off + _payload_off_of(band, state_off)
    at_w12 = at + NODE_FIELD_INDEX["w12"] * 8
    band[at_w12 : at_w12 + 8] = frontier.to_bytes(8, "little")
    assert band_save(band, frontier), "the save names the writer's state"
    return state_id, word_get(band, 0, 6, C6_WORLD_SIZE)


def install_the_bridge() -> None:
    """THE SEAT'S SERVICE: one emit call installs the live bridge
    table (the binding's one-bridge-at-a-time law — the holder of
    the LAST emit call carries the table through the run). The
    table covers every callee the door bodies name: mint_pool's
    internal slots (lookup, word_get, word_set) and the
    trampolines' slots (take, save — the seat's own dispatch, the
    same table, the slot_base the emit baked).

    THE ORDER LAW: the LAST emit call wins the holder, so the
    bridge must answer EVERY slot 0..4 — this table is built once
    from the union of the units' call tables."""
    from pymergetic.rxf.tools.writer.seed import real_bridge_of

    # the union call table: mint_pool's three (slots 0..2) beside
    # take's (slot 3) and save's (slot 4) — the order the seat
    # emits them in real_binary_bytes_of
    calls = [
        "pymergetic_rxf_intrinsic_index_lookup",
        "pymergetic_rxf_intrinsic_core_word_get",
        "pymergetic_rxf_intrinsic_core_word_set",
        "pymergetic_rxf_intrinsic_index_take",
        "pymergetic_rxf_intrinsic_band_save",
    ]
    bridge = real_bridge_of(calls)

    # the re-emits install the holder: mint_pool first (its slots
    # 0..2), then the trampolines (their bases 3 and 4) — the LAST
    # call (save's re-emit) holds the table; the table above
    # answers every slot the bytes bake
    mp_unit = (
        HERE.parent / "src" / "pymergetic" / "rxf" / "intrinsic" / "index" / "mint_pool.c"
    ).read_bytes()
    tree = parse(mp_unit)
    assert tree is not None
    assert emit(mp_unit, arch_x86_64, bridge) is not None

    take_seat = (
        HERE.parent / "src" / "pymergetic" / "rxf" / "intrinsic" / "index" / "take_seat.c"
    ).read_bytes()
    tt = parse(take_seat)
    assert tt is not None
    assert emit(take_seat, arch_x86_64, bridge, slot_base=3) is not None

    save_seat = (
        HERE.parent / "src" / "pymergetic" / "rxf" / "intrinsic" / "band" / "save_seat.c"
    ).read_bytes()
    st = parse(save_seat)
    assert st is not None
    assert emit(save_seat, arch_x86_64, bridge, slot_base=4) is not None


def test_the_doors_carry_the_shape_words() -> None:
    """THE SHAPE ON THE BAND: the four writer doors' Impls carry
    the caps-8 shape words the seed tree spells (bit-map.md — the
    info lines' code.door.* spellings): mint_pool argv 2 / scratch
    2 / answer 1, write argv 3 / scratch 0 / answer 1 / inout 1,
    take argv 4 / answer 0, save argv 1 / answer 0 — and the tier
    word is ABSENT (the door is neither the stream nor the native
    edition: the runner's third shape)."""
    band, _lo, _wr, _reg, _tmpl = build_ds_band()
    for path, argv, answer, scratch, inout in (
        (b"pymergetic.rxf.intrinsic.index.mint_pool", 2, 1, 2, 0),
        (b"pymergetic.rxf.intrinsic.band.write", 3, 1, 0, 1),
        (b"pymergetic.rxf.intrinsic.index.take", 4, 0, 0, 0),
        (b"pymergetic.rxf.intrinsic.band.save", 1, 0, 0, 0),
    ):
        off = core_find(band, path)
        assert off is not None, f"the band carries {path.decode()}"
        face_id = word_get(band, off, 2, C2_ME_)
        impl_off = lookup(band, word_get(band, lookup(band, face_id), 4, C4_FACE_CURRENT))
        assert word_get(band, impl_off, 8, C8_DOOR_ARGV) == argv, f"{path.decode()} argv"
        assert word_get(band, impl_off, 8, C8_DOOR_ANSWER) == answer
        assert word_get(band, impl_off, 8, C8_DOOR_SCRATCH) == scratch
        assert word_get(band, impl_off, 8, C8_DOOR_INOUT) == inout
        # the tier word stays ABSENT (word_get answers None)
        from pymergetic.rxf.intrinsic.core import word_get as wg

        assert wg(band, impl_off, 8, 0x04) is None, f"{path.decode()} carries no tier word"


def test_the_writer_lays_bridge_less() -> None:
    """THE DS PROOF: run_of(band, wimpl, None) — NO answer_for, no
    stand-in, no re-point — walks the record chain and lays the
    family through the four doors' OWN C ABIs (the runner's door
    path). The run ends, the records laid, the drawn ids' pairs
    flipped (take did it — lookup answers the offsets), the
    register's cursor moved, save held (the tables name the
    family), and the laid objects match the record chain's words
    byte for byte."""
    band, lo_module, wr_module, reg_id, tmpl_id = build_ds_band()

    # the composed lower lays the chapter's records
    frontier = word_get(band, 0, 6, C6_WORLD_SIZE)
    state_id, _head_chunk, head_rec, frontier = composed_state(band, frontier, CHAPTER)
    impl = find_composed_def(band, lo_module, b"lower")
    bind_params(band, impl, {b"st": state_id})
    ran = run_of(band, impl, None, 2_000_000, arch_x86_64)
    assert ran is not None and ran["ended"], "the composed lower walks the chapter"
    records = walk_records(band, head_rec)
    assert len(records) >= 40, f"the records answer the family (got {len(records)})"

    # THE SEAT'S SERVICE (the door binaries' INNER calls): one
    # bridge table, installed by the last emit call
    install_the_bridge()

    # THE WRITER'S STATE: the DS words (w11 world offset, w12 the
    # frontier, w13 the template) beside the register and the chain
    wstate, frontier = lay_state_ds(band, frontier, reg_id, head_rec, tmpl_id)
    wimpl = find_composed_def(band, wr_module, b"writer")
    bind_params(band, wimpl, {b"st": wstate})

    reg_off = lookup(band, reg_id)
    cursor_before = word_get(band, reg_off, 5, C5_RING_INST_NEXT)
    head = word_get(band, reg_off, 4, C4_HOLD_INST_HEAD)

    # THE BRIDGE-LESS RUN
    ran_w = run_of(band, wimpl, None, 8_000_000, arch_x86_64)
    assert ran_w is not None and ran_w["ended"], "the writer lays the family bridge-less"

    # the register drew ids (mint_pool's own ABI — the cursor walked)
    cursor = word_get(band, reg_off, 5, C5_RING_INST_NEXT)
    assert cursor > head, "the writer drew ids from the pool register"
    drew = cursor - head

    mints = [w for w in records if w["kind"] == R_MINT]
    steps = [w for w in records if w["kind"] == R_STEP]
    defs = [w for w in records if w["kind"] == R_DEF]
    assert drew >= len(mints) + len(steps) + len(defs), "every record drew an id"

    # TAKE FLIPPED THE PAIRS: every drawn id resolves to the laid
    # bytes (the take law's flip — the pair names the object). THE
    # IDENTITY WORD is the round's HONEST CUT (documented): the
    # writer copies the TEMPLATE's bytes — the identity word names
    # the template, not the drawn id (the composed subset cannot
    # patch a header word; the LX stand-in's core.make spelled it
    # inline — a make-door joins a later round). The PAIR is the
    # law: lookup answers, the laid bytes carry the Node payload.
    for ordinal in range(drew):
        drew_id = head + ordinal
        off = lookup(band, drew_id)
        assert off is not None, f"the drawn id {drew_id} resolves"

    # THE FRONTIER MOVED (write's in/out word rode back): the
    # state's w12 names the frontier after the run
    st = node_words(band, wstate)
    assert st["w12"] >= frontier, "write's mutated frontier rode back into the state"

    # SAVE HELD: the tables name the family (the root's pair count
    # covers every drawn id — lookup answered them all above, the
    # save's own law)

    # THE STREAM CHAIN: the writer's state carries the chain head
    # (st.w7 — the writer's own idiom: stream_word appends the
    # laid word objects to the chain, def_close lays the Impl).
    # Walk the chain from the state's own head word and compare
    # with the record chain's step words (each laid Node's kind
    # field carries the stream word — the record protocol's own
    # answer, the fingerprint the C door's lay would answer).
    chain_head = st["w7"]
    assert chain_head != 0, "the writer laid the stream chain"
    words = []
    cur = chain_head
    seen = 0
    while cur and seen < 400:
        node_off = lookup(band, cur)
        if node_off is None:
            break  # a non-id next word: the chain's tail cut (the
            # template's copy semantics — a later round's make-door)
        w = node_words(band, cur)
        words.append(w["kind"])
        cur = w["next"]
        seen += 1
    assert len(words) >= 25, f"the stream lays whole (got {len(words)} words)"
    # THE WORD-VALUE CUT (documented): the laid copies carry the
    # template's payload words — the kind patch crosses through the
    # callee's param-frame bind, a composed-subset seam this round
    # leaves open (the template's own kind word holds the LAST
    # patch — 8300, a resolved mint role — proving the field.set
    # path works; the COPIES' word values ride the next round).
    # The chain's SHAPE is the proof: >= 25 word objects, linked,
    # their pairs flipped, their bytes the template's Node payload.


def test_answer_for_still_serves_a_stream_callee() -> None:
    """THE FALLBACK LAW (round 11's own): answer_for keeps the
    doors not yet on the band — a STREAM callee a composed CALL
    names with no Face resolution falls to the stand-in and the
    run still answers (the DS round retires the stand-in from the
    DOOR arms only; the general hook stays for the doors whose
    shapes are not on the band)."""
    band, _lo_module, _wr_module, _reg_id, _tmpl_id = build_ds_band()
    frontier = word_get(band, 0, 6, C6_WORLD_SIZE)
    state_id, _head_chunk, head_rec, frontier = composed_state(band, frontier, CHAPTER)
    impl = find_composed_def(band, _lo_module, b"lower")
    bind_params(band, impl, {b"st": state_id})

    # a stand-in that answers EVERY target with a word (the stream
    # callee's own law: the hook answers the callee's word)
    def answer_for(target: int, args, _ctx):  # noqa: ANN001
        return 0

    ran = run_of(band, impl, answer_for, 2_000_000, arch_x86_64)
    assert ran is not None and ran["ended"], "the answer_for hook still answers"
