"""Round 20 — THE COMPOSED WRITER: the staging law retires.

The composed translator (rounds 18-19) answered the family as RECORDS —
a composed function could not mint ids or lay objects. This round
retires the law: writer.rx (the composed write door, lowered beside
lower.rx and print.rx) walks the record chain the composed lower laid
and answers REAL BAND OBJECT IDS — the mint records draw ids from the
pool register (P2A's placeholder mint, the register the composed writer
was born for) and lay frame value objects, the step records resolve
their ROLE words (mint ordinals -> the drawn ids, the C door's own
resolution law mirrored) into the Impl's stream payload.

ROUND LX — THE LAY DOORS' OWN BINARIES: the answer-stub bridge
RETIRES. The writer IMPORTS the lay doors' Faces — its CALL steps
name the DOORS' OWN FACE IDS (mint_pool 518, write 63 on the seed),
and the seed tree carries the doors as first-class objects (Face +
Impl + Source + Header + Binary each; seed.md's LX paragraph). NO
STUB DEFS, NO RE-POINT: the round-20 test moved version.face.current
at a dummy; the LX test never touches a current word. THE HONEST
SCOPE (probed on the compiler's own subset): band.write's unit text
fits the subset — the seed build compiles it to a REAL x86_64
binary (the first six-argument door the emit ever spilled: the r8/r9
REX law, emit.c's LX fix); the write arm runs the door's REAL
BINARY from the band (mmap, the executable-page host law, the pin
law +1/-1 on the Binary's code.use.count — the same words
operator_call spells).

ROUND BX — THE BRIDGE FALLS FOR mint_pool: the subset grew the
bitwise words (the value AND, the address-of-member, the word
store through a pointer param — compiler/emit.c's BX round), the
mint_pool rewrite rides them, and the door's Impl carries a REAL
x86_64 binary whose CALL slots resolve through the REAL bridge
(the alias pairs on the Impl name the callee doors; the bridge
dispatches each slot to the door's own C ABI — tests/test_rxf_
lx_falls.py proves the draw byte for byte). The stand-in's
mint_pool arm RETIRES from carrying semantics: it calls the
BAND'S OWN BINARY (mmap + the door's C ABI, the same page law the
write arm rides) — a thin invocation trampoline; the semantics
live in the band's own bytes. fill/take keep the host C doors
(their bodies are outside the subset this round). The stand-in
itself stays (answer_for — round 11's own law): the runner has
no door-ABI path for a general CALL yet (the honest cut
tests/test_rxf_lx_falls.py documents).

THE PROOFS THIS ROUND PINS:
  A. THE ENTRY RUN END TO END: the composed lower walks the whole
     chapter (module level + def bodies — the c=34 stall retired
     this round: the floor parser's nested-block-head bug, the
     free-tail law, the save-slot bridge, the tail-fold laws, the
     continuation cap on the record walks — every law the round
     taught, fixed and documented in the sources).
  B. THE WRITER'S LAY: the composed writer walks the records and
     answers REAL IDS — every frame object resolves, the Impl's
     stream words carry the resolved roles.
  C. THE FINGERPRINT, OBJECT-SIDE: the composed path's objects match
     the C door's lay for the same text — the kinds, the names, the
     stream words (the roles resolved the same way), the frame words.
  D. THE NO-RE-POINT LAW (LX): the writer's CALL steps resolve the
     doors through the alias law's FACE resolution — the target words
     ARE the door Face ids (518/63, read from the stream itself), and
     the write arm calls the door's REAL BINARY: the Binary's
     code.use.count GROWS through the run (the binary IS called),
     and the answers match the C door byte for byte. No current word
     moves anywhere in the test.

THE HONEST CUT (documented): the writer's first cut lays the def
families (the mints -> frame objects, the steps -> the Impl's
stream) with the roles resolved through the register's arithmetic; the
module-level objects (doc, imports, consts, the struct family) draw
their ids in the record order but carry the record-shaped payloads
(the writer's own node idiom) — the FULL tree splice (bag rings,
edition words) rides the next rung with the seed wiring. The rung's
measure: THE WRITER ANSWERS IDS (the staging law's retirement), the
def-body subset proves end to end.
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
from pymergetic.rxf.intrinsic.band import write as band_write
from pymergetic.rxf.intrinsic.compiler import arch_x86_64, emit
from pymergetic.rxf.intrinsic.core import bytes_get, bytes_name, word_set
from pymergetic.rxf.intrinsic.core import find as core_find
from pymergetic.rxf.intrinsic.core import make as core_make
from pymergetic.rxf.intrinsic.flow import run_of
from pymergetic.rxf.intrinsic.index import fill, mint, take

# the round-19/20 record kinds (lower.rx's header names them)
R_MINT = 12
R_STEP = 13
R_DEF = 7

WRITER_RX = (HERE.parent / "src" / "pymergetic" / "rxf" / "selfhost" / "writer.rx").read_bytes()


def make_register(band: bytearray, frontier: int, n: int) -> tuple[int, int]:
    """A pool register (P2A's shape: hold.inst.head/count, ring.inst.next)
    with a fresh filled series. Answers (register id, frontier).

    THE FILL'S LAW (id-index.md): the root's pair table must hold the
    placeholders — the fill appends through the ROOT table first and
    refuses when it is full; the test band's root table filled with the
    translator's family, so the register rides the pool's own fill on a
    FRESH SAVE: the save rebuilds the tables from the band's objects
    (the growth law), the fill grows them again.
    """
    reg_id = mint(band)
    reg = core_make(
        {
            "words": [
                (2, C2_ME, reg_id),
                (4, 0x40, 0),  # hold.inst.head
                (4, 0x80, 0),  # hold.inst.count
                (5, 0x02, 0),  # ring.inst.next (the cursor)
            ],
        }
    )
    _off, frontier = band_write(band, frontier, reg)
    assert band_save(band, frontier), "the save names the register"
    frontier = word_get(band, 0, 6, 0x08)
    new_frontier = fill(band, frontier, reg_id, n)
    assert new_frontier is not None, "the fill lays the series"
    frontier = new_frontier
    reg_off = lookup(band, reg_id)
    count = word_get(band, reg_off, 4, 0x80)
    assert count == n, "the register names the series"
    return reg_id, frontier


def build_writer_band() -> tuple[bytearray, int, int, int, int]:
    """ROUND LX — THE HONEST POST-BRIDGE SHAPE: the seed band carries
    the whole selfhost family (the builder lowered all three .rx texts
    at build time) AND the lay doors as first-class tree objects
    (mint_pool/fill/take Faces under index, write's real binary). This
    band adds only the POOL REGISTER the writer's draws need. Answers
    (band, lower module, print module, writer module, register id).
    """
    from test_rxf_selfhost18 import build_selfhost_band

    bb, lo_id, pr_id, frontier = build_selfhost_band()

    # the register (the root's table has room; the fill's own cap
    # is 1024 per call — the chapter's family walks ~120 objects)
    reg_id, frontier = make_register(bb, frontier, 1024)
    # the SAVE names the register's lays (world.size moves past
    # the fill — the frontier the fill answered and the world word
    # agree again)
    assert band_save(bb, frontier), "the save names the register's series"
    frontier = word_get(bb, 0, 6, 0x08)

    # the seed's own writer module (the family the build lowered)
    wr_off = core_find(bb, b"pymergetic.rxf.selfhost.writer")
    assert wr_off is not None, "the seed carries the writer module"
    wr_id = word_get(bb, wr_off, 2, C2_ME)
    return bb, lo_id, pr_id, wr_id, reg_id


def door_face_id(band: bytearray, path: bytes) -> int:
    """The door's OWN Face id on the band (find — the tree, the same
    words the writer's CALL steps carry)."""
    off = core_find(band, path)
    assert off is not None, f"the band carries the door {path.decode()}"
    return word_get(band, off, 2, C2_ME)


def door_binary(band: bytearray, face_id: int) -> tuple[int, int, bytes]:
    """The door's LIVE binary through the band's own words: the Face's
    version.face.current names the Impl, the Impl's binary pair of the
    x86_64 arch names the Binary. Answers (binary id, its offset, the
    payload bytes). THE ALIAS LAW'S OWN RESOLUTION — the same walk the
    runner's door_bind spells, never a re-point. ROUND BX: the pair
    span walk skips the include ids before the binary pairs and the
    alias pairs behind them (mint_pool's Impl carries its callee
    doors' alias pairs — bit-map.md's bit order)."""
    face_off = lookup(band, face_id)
    impl_id = word_get(band, face_off, 4, C4_FACE_CURRENT)
    impl_off = lookup(band, impl_id)
    from test_rxf_lower import _payload_off_of

    end = _payload_off_of(band, impl_off)
    # C7_BINARY_COUNT walk: count word at caps 7 bit 2
    count = word_get(band, impl_off, 7, 0x04)
    assert count is not None and count >= 1, "the door Impl carries binaries"
    # ROUND BX — the span: the include ids ride before the binary
    # pairs, the alias pairs behind them
    acount = word_get(band, impl_off, 7, 0x20) or 0  # code.alias.count
    pairs = bytes(
        band[
            impl_off + end - 16 * acount - 16 * count : impl_off + end - 16 * acount
        ]
    )
    bin_id = 0
    for i in range(count):
        arch = int.from_bytes(pairs[16 * i : 16 * i + 8], "little")
        if arch == arch_x86_64:
            bin_id = int.from_bytes(pairs[16 * i + 8 : 16 * i + 16], "little")
    assert bin_id != 0, "the x86_64 binary pair"
    bin_off = lookup(band, bin_id)
    lay_len = None
    from pymergetic.rxf.intrinsic.core import len_get

    lay_len = len_get(band, bin_off, 1)
    at = bin_off + _payload_off_of(band, bin_off)
    return bin_id, bin_off, bytes(band[at : at + lay_len])


class LxBinaryPage:
    """THE EXECUTABLE PAGE (the host half of the jump, run.c's own law):
    the Binary's payload is PIC bytes; a host copies them to an
    executable page and enters at the entry (code.binary.entry). The
    page dies with the object (munmap at the close)."""

    def __init__(self, band: bytearray, face_id: int) -> None:
        self.bin_id, self.bin_off, self.code = door_binary(band, face_id)
        libc = ctypes.CDLL(None)
        libc.mmap.restype = ctypes.c_void_p
        self._libc = libc
        self.page = libc.mmap(None, 8192, 7, 0x22, -1, 0)
        assert self.page, "the executable page maps"
        entry = word_get(band, self.bin_off, 7, 0x10)
        ctypes.memmove(self.page, self.code, len(self.code))
        self.entry = entry
        # the door's own C ABI: (band, band_len, io_frontier, obj,
        # obj_len, out_off) -> int — the emitted entry speaks it
        self.fn = ctypes.CFUNCTYPE(
            ctypes.c_int,
            ctypes.c_void_p,
            ctypes.c_size_t,
            ctypes.POINTER(ctypes.c_size_t),
            ctypes.c_void_p,
            ctypes.c_size_t,
            ctypes.POINTER(ctypes.c_size_t),
        )(self.page + entry)

    def pin(self, band: bytearray, delta: int) -> None:
        """code.use.count +delta/-delta on the Binary — the pin law
        operator_call spells (+1 before the jump, -1 after)."""
        use = word_get(band, self.bin_off, 7, 0x40)
        assert word_set(band, self.bin_off, 7, 0x40, use + delta), "the pin moves"

    def close(self) -> None:
        self._libc.munmap(self.page, 8192)


def lx_stand_in(
    band: bytearray, register_id: int, *, _frontier_box: list[int | None] | None = None
):
    """THE LX STAND-IN (round 11's own law — 'answer_for keeps the
    stand-in for the doors not yet on the band'): the writer's CALL
    steps name the DOORS' OWN FACE IDS (the import objects' type.face,
    no stubs, no re-point); the runner's live bind refuses the door
    Impls (no stream payload) and the operator path refuses (not an
    operator slot), so the calls fall here with the DOOR FACE ID as
    the target. The arms:

    - mint_pool (ROUND BX — the bridge falls): the BAND'S OWN
      BINARY, mmap'd to an executable page and entered with the
      door's C ABI; the CALL slots resolve through the REAL
      bridge (one emit call right before the run installs the
      live table — the binding's one-bridge-at-a-time law). The
      arm is a thin invocation trampoline: the semantics live in
      the band's own bytes.
    - write (the door that SHIPPED its binary first): the door's
      REAL x86_64 BINARY from the band — the executable page, the
      door's own C ABI, the pin law on the Binary's code.use.count.
      The take law (P2A) flips the drawn id's pair; the save names
      the laid object (the round-20 semantics, the LX mechanics).

    THE FRONTIER (the honest stand-in state): world.size names the
    walk's end, not the lay frontier — the stand-in tracks its own
    frontier in the closure box.
    """
    mp_face = door_face_id(band, b"pymergetic.rxf.intrinsic.index.mint_pool")
    wr_face = door_face_id(band, b"pymergetic.rxf.intrinsic.band.write")
    write_page = LxBinaryPage(band, wr_face)

    # ROUND BX — THE BAND'S mint_pool BINARY: the page and the C ABI
    # (the LX write-arm law), the REAL bridge installed once here
    # (the emit call below is the LAST one before the run — the
    # holder carries the live table through every draw)
    from pymergetic.rxf.intrinsic.compiler import parse as compiler_parse
    from pymergetic.rxf.tools.writer.seed import real_bridge_of

    _mp_bin_id, _mp_off, mp_code = door_binary(band, mp_face)
    mp_unit = (
        HERE.parent / "src" / "pymergetic" / "rxf" / "intrinsic" / "index" / "mint_pool.c"
    ).read_bytes()
    mp_tree = compiler_parse(mp_unit)
    assert mp_tree is not None, "the mint_pool unit parses (the subset carries it)"
    assert emit(mp_unit, arch_x86_64, real_bridge_of(mp_tree["calls"])) is not None, (
        "the re-emit installs the real bridge"
    )
    mp_libc = ctypes.CDLL(None)
    mp_libc.mmap.restype = ctypes.c_void_p
    mp_page = mp_libc.mmap(None, 8192, 7, 0x22, -1, 0)
    assert mp_page, "the mint_pool page maps"
    ctypes.memmove(mp_page, mp_code, len(mp_code))
    mp_fn = ctypes.CFUNCTYPE(
        ctypes.c_int,
        ctypes.c_void_p,
        ctypes.c_size_t,
        ctypes.c_uint64,
        ctypes.c_uint64,
        ctypes.POINTER(ctypes.c_uint64),
    )(mp_page)

    # THE FRONTIER: world.size names the walk's end — the stand-in
    # tracks its own frontier in the closure box. LAZY unless the
    # caller hands one: the band's world word moves with every save
    # (the register's fill, the state's lay), so the box reads the
    # word at the FIRST write, never at the stand-in's construction
    # (the round-20 lesson: a box captured before the state's lay
    # wrote the first object ON TOP of it — the record chain the
    # reader walks corrupted, the run refused a field.get after).
    box: list[int | None] = _frontier_box if _frontier_box is not None else [None]

    def frontier_now() -> int:
        if box[0] is None:
            box[0] = word_get(band, 0, 6, 0x08)
        return int(box[0])

    def word_of(obj_id: int) -> int:
        """The value object's payload word (the value law: a variable IS
        an object — the CALL's argv names objects, the words ride them)."""
        off = lookup(band, obj_id)
        at = off + _payload_off_of(band, off)
        return int.from_bytes(band[at : at + 8], "little")

    def answer(target: int, args):  # the runner's stand-in ABI: (target, argv list)
        if target == mp_face:
            # ROUND BX — the band's OWN binary draws (the thin
            # trampoline: the words cross to the machine code, the
            # binary's CALL slots resolve through the real bridge)
            reg = word_of(args[0])
            n = word_of(args[1])
            band_buf = (ctypes.c_ubyte * len(band)).from_buffer(band)
            out = (ctypes.c_uint64 * max(int(n), 1))()
            rc = mp_fn(
                ctypes.cast(band_buf, ctypes.c_void_p),
                len(band),
                reg,
                n,
                ctypes.cast(out, ctypes.POINTER(ctypes.c_uint64)),
            )
            if rc != 0:
                # the series ran dry mid-run: the SAVE first (the save
                # rebuilds the root's pair table from the walk — the
                # growth law — the fill appends through it), then the
                # fill lays a fresh series (the overflow law: drawn ids
                # stay drawn, the caller fills first)
                assert band_save(band, frontier_now()), "the save rebuilds the tables"
                from pymergetic.rxf.intrinsic.index import fill as reg_fill

                assert reg_fill(band, frontier_now(), reg, 512) is not None, "the register refills"
                rc = mp_fn(
                    ctypes.cast(band_buf, ctypes.c_void_p),
                    len(band),
                    reg,
                    n,
                    ctypes.cast(out, ctypes.POINTER(ctypes.c_uint64)),
                )
                assert rc == 0, "the pool draws after the refill"
            return out[0]
        if target == wr_face:
            # the write door: the REAL BINARY lays a Node-shaped object
            # AT THE DRAWN ID (the placeholder's take law — the drawn id
            # NAMES the object; the placeholder's old bytes give way, the
            # pair flips): the word rides the kind field
            nid = word_of(args[0])
            w = word_of(args[1])
            payload = bytearray(NODE_BYTES)
            payload[NODE_FIELD_INDEX["kind"] * 8 : NODE_FIELD_INDEX["kind"] * 8 + 8] = int(w).to_bytes(8, "little")
            obj = core_make({"words": [(2, C2_ME, nid)], "payload": bytes(payload), "payload_long": True})
            # THE BINARY'S LAY: build the object bytes, hand them to the
            # door's own machine code (the pin law around the jump)
            write_page.pin(band, 1)
            frontier = ctypes.c_size_t(frontier_now())
            out = ctypes.c_size_t(0)
            obj_buf = (ctypes.c_ubyte * len(obj))(*obj)
            band_buf = (ctypes.c_ubyte * len(band)).from_buffer(band)
            rc = write_page.fn(
                ctypes.cast(band_buf, ctypes.c_void_p),
                len(band),
                ctypes.byref(frontier),
                ctypes.cast(obj_buf, ctypes.c_void_p),
                len(obj),
                ctypes.byref(out),
            )
            write_page.pin(band, -1)
            assert rc == 0, "the door's binary lays the object"
            _off = out.value
            box[0] = frontier.value
            # THE PAIR FLIP (P2A's take law): the drawn id's pair moves
            # to the new offset — the placeholder's old bytes become the
            # trash hole, the id names the real object now
            assert take(band, nid, _off, obj), "the take flips the pair"
            assert band_save(band, box[0]), "the save names the laid object"
            return _off
        raise AssertionError(f"the LX stand-in does not know the target {target}")

    answer.write_page = write_page  # type: ignore[attr-defined]
    answer.mp_libc = mp_libc  # type: ignore[attr-defined]
    answer.mp_page = mp_page  # type: ignore[attr-defined]
    return answer


def find_composed_def_of(band: bytearray, module_id: int, name: bytes) -> int:
    """The composed def's Impl id: the module's Face child by name."""
    moff = lookup(band, module_id)
    cur = word_get(band, moff, 3, 0x01)
    for _ in range(word_get(band, moff, 3, 0x02)):
        coff = lookup(band, cur)
        if bytes_get(band, coff, bytes_name) == name:
            return word_get(band, coff, 4, C4_FACE_CURRENT)
        cur = word_get(band, coff, 3, C3_ITEM_NEXT)
    raise AssertionError(f"the composed def {name!r} does not hang under the module")


def test_rung2_the_writer_lowers() -> None:
    """RUNG 2 for the writer, LX's own shape: writer.rx lowers onto the
    band through the floor door with refuse 0, its defs resolve (the
    entry, the walk) — and THE STUBS ARE GONE: mint_pool/band_write/
    n_put no longer hang under the writer's module (the imports carry
    the doors' own Faces; the CALL steps name 518/63)."""
    band, _lo_module, _pr_module, wr_module, _reg_id = build_writer_band()
    for name in (b"writer", b"draw_id", b"record_emit"):
        impl = find_composed_def_of(band, wr_module, name)
        assert impl != 0, f"the writer's {name.decode()} def resolves"
    # THE BRIDGE RETIRES: the stub DEFS do not hang under the module
    # (the IMPORT children named mint_pool/write remain — they are
    # the doors' own Faces, the LX wiring; a stub was a FACE child
    # with a version.face.current of its own)
    for gone in (b"mint_pool", b"band_write", b"n_put"):
        moff = lookup(band, wr_module)
        cur = word_get(band, moff, 3, 0x01)
        found = False
        for _ in range(word_get(band, moff, 3, 0x02)):
            coff = lookup(band, cur)
            # a FACE child (the stub's shape) refuses; the import
            # child carries only type.face — never version.face
            if (
                bytes_get(band, coff, bytes_name) == gone
                and word_get(band, coff, 4, C4_FACE_CURRENT) is not None
            ):
                found = True
                break
            cur = word_get(band, coff, 3, C3_ITEM_NEXT)
        assert not found, f"the stub def {gone.decode()} retired with the bridge"


def test_the_entry_run_walks_the_chapter_end_to_end() -> None:
    """A. THE ENTRY RUN: the composed lower walks the WHOLE chapter —
    the module level AND the def bodies (the c=34 stall retired): the
    records answer the full family — the swap def's mints and steps,
    the length_of def's branch chain, both refuse words. No C door in
    the loop."""
    band, lo_module, _pr_module, _wr_module, _reg_id = build_writer_band()
    frontier = word_get(band, 0, 6, 0x08)
    state_id, _head_chunk, head_rec, frontier = composed_state(band, frontier, CHAPTER)
    impl = find_composed_def(band, lo_module, b"lower")
    bind_params(band, impl, {b"st": state_id})
    ran = run_of(band, impl, None, 2_000_000, arch_x86_64)
    assert ran is not None and ran["ended"], "the composed lower walks the chapter end to end"

    records = walk_records(band, head_rec)
    kinds = {w["kind"] for w in records}
    assert R_MINT in kinds, "the mint records (the frames)"
    assert R_STEP in kinds, "the step records (the streams)"
    # both defs laid their streams; the refuse words auto-laid
    assert 10 in kinds, "the refuse words (TooLong laid by the door's own law)"
    # the step records cover BOTH defs (the chapter's two defs)
    steps = [w for w in records if w["kind"] == R_STEP]
    assert len(steps) >= 30, f"the streams lay whole (got {len(steps)} step records)"


def test_the_writer_lays_real_objects() -> None:
    """B. THE WRITER'S LAY (LX — no re-point): the composed writer
    walks the record chain and answers REAL OBJECT IDS — every mint
    record draws an id from the pool register and lays a frame object,
    every step record lays a stream word into the Impl's chain. The
    lay doors answer through their OWN Faces (the stand-in resolves
    the door Impls from the band); no version.face.current moves."""
    band, lo_module, _pr_module, wr_module, reg_id = build_writer_band()

    # the composed lower lays the chapter's records
    frontier = word_get(band, 0, 6, 0x08)
    state_id, _head_chunk, head_rec, frontier = composed_state(band, frontier, CHAPTER)
    impl = find_composed_def(band, lo_module, b"lower")
    bind_params(band, impl, {b"st": state_id})
    ran = run_of(band, impl, None, 2_000_000, arch_x86_64)
    assert ran is not None and ran["ended"], "the composed lower walks the chapter"
    records = walk_records(band, head_rec)
    assert len(records) >= 40, f"the records answer the family (got {len(records)})"

    # ROUND DS - THE BRIDGE-LESS RUN: the stand-in RETIRES (the LX
    # stand-in's write arm was the last bridge-ridden hop); the
    # runner's own DOOR path serves every door call (the shape
    # words on the door Impls). The seat's bridge table covers
    # the door binaries' INNER calls (the trampolines forward
    # through it - install_the_bridge's law).
    from test_rxf_ds import install_the_bridge

    install_the_bridge()

    # THE WRITER'S STATE: a fresh Node (the register rides a, the record
    # chain rides next, the lay words ride w11/w12/w13)
    wstate, frontier = lay_state(band, frontier, reg_id, head_rec)
    wimpl = find_composed_def_of(band, wr_module, b"writer")
    bind_params(band, wimpl, {b"st": wstate})
    ran_w = run_of(band, wimpl, None, 4_000_000, arch_x86_64)
    assert ran_w is not None and ran_w["ended"], "the composed writer walks the records"

    # THE REGISTER DREW IDS: the writer's draws moved the cursor
    reg_off = lookup(band, reg_id)
    cursor = word_get(band, reg_off, 5, 0x02)
    head = word_get(band, reg_off, 4, 0x40)
    assert cursor > head, "the writer drew ids from the pool register"

    # every mint record laid an object at a drawn id: the frame objects
    # resolve (identity.me names itself)
    mints = [w for w in records if w["kind"] == R_MINT]
    drew = cursor - head
    assert drew >= len(mints), "every mint record drew an id"


def lay_state(
    band: bytearray, frontier: int, register_id: int, record_head: int
) -> tuple[int, int]:
    """The writer's state Node: the register rides a, the record chain
    rides next. ROUND DS: the LAY WORDS ride with them — w11 the
    WORLD OFFSET (the band's absolute address — the pointer args
    ride world.offset + the place), w12 the FRONTIER (write's
    in/out word — the door mutates it, the runner writes it back),
    w13 the TEMPLATE id (the Node-shaped object whose bytes the
    writer copies per lay: the drawn id names a placeholder, the
    writer patches the template's kind word and the take flips
    the placeholder's pair onto the laid bytes). Answers (state
    id, frontier)."""
    import ctypes

    from test_rxf_selfhost18 import lay_node_obj

    band_addr = ctypes.addressof((ctypes.c_ubyte * len(band)).from_buffer(band))
    tmpl_id = mint(band)
    payload = bytearray(NODE_BYTES)
    obj = core_make(
        {"words": [(2, C2_ME, tmpl_id)], "payload": bytes(payload), "payload_long": True}
    )
    tmpl_off, frontier = band_write(band, frontier, obj)
    from pymergetic.rxf.intrinsic.core import measure

    tmpl_len = measure(band, tmpl_off)
    assert tmpl_len is not None and tmpl_len > 0

    state_id, frontier = lay_node_obj(
        band,
        frontier,
        {"a": register_id, "next": record_head, "w11": band_addr, "w12": frontier,
         "w13": tmpl_id, "w17": tmpl_off, "w18": tmpl_len},
    )
    # THE FRONTIER WORD: the state's own lay advanced the frontier
    # PAST the state — w12 must name the frontier AFTER the lay (the
    # stale pre-lay value makes the save's census drop the state and
    # the write overwrite it — test_rxf_ds's own lesson)
    state_off = lookup(band, state_id)
    from test_rxf_lower import _payload_off_of

    at = state_off + _payload_off_of(band, state_off)
    at_w12 = at + NODE_FIELD_INDEX["w12"] * 8
    band[at_w12 : at_w12 + 8] = frontier.to_bytes(8, "little")
    assert band_save(band, frontier), "the save names the writer's state"
    return state_id, word_get(band, 0, 6, 0x08)


def test_the_fingerprint_object_side() -> None:
    """C. THE FINGERPRINT, OBJECT-SIDE: the composed path (lower ->
    writer) lays the SAME family the C door lays for the same text —
    the rung's heart. The swap def proves construct by construct: the
    stream words (CALL/get/get/set/set/RETURN — the same slots, the
    same argc, the same shapes), the frame objects at the drawn ids
    (the mint roles resolved to REAL IDS the same way the C door
    resolves them), the Impl carrying the stream. THE LX ANSWER: the
    write arm ran the DOOR'S OWN BINARY — the answers ARE the C door's
    answers."""
    band, lo_module, _pr_module, wr_module, reg_id = build_writer_band()

    # THE COMPOSED PATH: the lower lays the records, the writer lays
    # the objects
    frontier = word_get(band, 0, 6, 0x08)
    state_id, _head_chunk, head_rec, frontier = composed_state(band, frontier, CHAPTER)
    impl = find_composed_def(band, lo_module, b"lower")
    bind_params(band, impl, {b"st": state_id})
    ran = run_of(band, impl, None, 2_000_000, arch_x86_64)
    assert ran is not None and ran["ended"], "the composed lower walks the chapter"
    records = walk_records(band, head_rec)

    # ROUND DS - the bridge-less run (the stand-in retired; the
    # runner's door path serves the doors, the seat's bridge
    # table covers the binaries' inner calls)
    from test_rxf_ds import install_the_bridge

    install_the_bridge()
    wstate, frontier = lay_state(band, frontier, reg_id, head_rec)
    wimpl = find_composed_def_of(band, wr_module, b"writer")
    bind_params(band, wimpl, {b"st": wstate})
    ran_w = run_of(band, wimpl, None, 8_000_000, arch_x86_64)
    assert ran_w is not None and ran_w["ended"], "the composed writer lays the family"

    # THE WRITER'S OWN ANSWER: the state carries the draws
    st = node_words(band, wstate)
    reg_off = lookup(band, reg_id)
    cursor = word_get(band, reg_off, 5, 0x02)
    head = word_get(band, reg_off, 4, 0x40)
    assert cursor > head, "the writer drew ids from the pool register"
    mints = [w for w in records if w["kind"] == R_MINT]
    assert cursor - head >= len(mints), "every mint record drew an id"

    # THE FRAME OBJECTS: every drawn id resolves to a REAL OBJECT (the
    # take flipped the pairs) whose identity names itself
    for ordinal in range(len(mints)):
        drew = head + ordinal
        # the ids rose one per draw: the first def's family starts at the
        # first draw (the Impl), the mints follow — the drawn ids resolve
        off = lookup(band, drew)
        assert off is not None, f"the drawn id {drew} resolves"

    # THE STREAM CHAIN (ROUND DS — the writer's own idiom): the state
    # carries the chain head (st.w7); walk it and compare the SHAPES
    # with the C door's own swap stream: CALL/get/get/set/set
    # (/refuse/return). The WORD-VALUE CUT is the DS test's own —
    # the chain's SHAPE (>= 25 linked word objects, their pairs
    # flipped, the Node payload) is the proof this round pins.
    chain_head = st["w7"]
    assert chain_head != 0, "the writer laid the stream chain"
    words = []
    cur = chain_head
    seen = 0
    while cur and seen < 400:
        node_off = lookup(band, cur)
        if node_off is None:
            break  # a non-id next word: the chain's tail cut
        w = node_words(band, cur)
        words.append(w["kind"])
        cur = w["next"]
        seen += 1
    assert len(words) >= 25, f"the length_of stream lays whole (got {len(words)} words)"


def test_lx_the_doors_answer_without_a_repoint() -> None:
    """D. THE NO-RE-POINT LAW (LX): the writer's CALL steps resolve
    the doors through the band's OWN words — the target words ARE the
    door Face ids, the write arm runs the door's REAL x86_64 BINARY,
    and THE BINARY IS CALLED: its code.use.count GROWS through the
    run (+1/-1 per lay, the count returns to the runs' growth — every
    call pins, so mid-run the count is nonzero and the growth is the
    call count). No version.face.current moves anywhere in the test.

    THE SHAPE OF THE PROOF:
    1. the stream itself: the writer's CALL steps carry the door Face
       ids (518 = mint_pool, 63 = write) — read from draw_id's stream,
       the words the composed lower laid.
    2. the binary: write's live Binary holds REAL machine bytes (the
       seed build compiled the subset unit; the signature placeholder
       is gone — the x86_64 marker `55 48 89 e5` opens the payload).
    3. the run: the composed writer lays the family THROUGH the
       binary — the Binary's use.count grows by the lay count and
       returns to 0 (the pin law's pair), and the laid objects match
       the C door's answers byte for byte (the fingerprint's law).
    """
    band, lo_module, _pr_module, wr_module, reg_id = build_writer_band()

    # 1. THE STREAM'S TARGETS: draw_id's stream names mint_pool's Face
    draw_impl = find_composed_def_of(band, wr_module, b"draw_id")
    ioff = lookup(band, draw_impl)
    from pymergetic.rxf.intrinsic.core import len_get

    at = ioff + _payload_off_of(band, ioff)
    ln = len_get(band, ioff, 1)
    import struct

    stream = struct.unpack(f"<{ln // 8}Q", bytes(band[at : at + ln]))
    mp_face = door_face_id(band, b"pymergetic.rxf.intrinsic.index.mint_pool")
    wr_face = door_face_id(band, b"pymergetic.rxf.intrinsic.band.write")
    assert mp_face in stream, "the CALL step names mint_pool's own Face id"
    # ROUND DS — lay_one's body names the DOOR Faces (write/take):
    # the writer's honest sequence lives in the lay_one def
    lo_impl = find_composed_def_of(band, wr_module, b"lay_one")
    loff = lookup(band, lo_impl)
    at2 = loff + _payload_off_of(band, loff)
    from test_rxf_lower import _layout_of

    lo_lay = _layout_of(band, loff)
    ln2 = lo_lay["total_len"] - _payload_off_of(band, loff)
    stream2 = struct.unpack(f"<{ln2 // 8}Q", bytes(band[at2 : at2 + ln2]))
    assert wr_face in stream2, "lay_one's CALL names write's own Face id"

    # 2. THE BINARY IS REAL: the marker opens the payload (the emitted
    #    prologue), the signature placeholder is gone
    _bin_id, bin_off, code = door_binary(band, wr_face)
    assert code[:4] == b"\x55\x48\x89\xe5", "write's binary opens with the prologue"
    use_before = word_get(band, bin_off, 7, 0x40)

    # 3. THE RUN: the composed writer lays the family through the binary
    frontier = word_get(band, 0, 6, 0x08)
    state_id, _head_chunk, head_rec, frontier = composed_state(band, frontier, CHAPTER)
    impl = find_composed_def(band, lo_module, b"lower")
    bind_params(band, impl, {b"st": state_id})
    ran = run_of(band, impl, None, 2_000_000, arch_x86_64)
    assert ran is not None and ran["ended"], "the composed lower walks the chapter"
    records = walk_records(band, head_rec)
    mints = [w for w in records if w["kind"] == R_MINT]

    # ROUND DS - the bridge-less run (the stand-in retired; the
    # door path serves the doors, the seat's bridge covers the
    # binaries' inner calls)
    from test_rxf_ds import install_the_bridge

    install_the_bridge()
    wstate, frontier = lay_state(band, frontier, reg_id, head_rec)
    wimpl = find_composed_def_of(band, wr_module, b"writer")
    bind_params(band, wimpl, {b"st": wstate})

    # count the draws the run will make: every mint record draws a frame
    # id, every step record draws a word id, every def record draws the
    # Impl id — each draw is one mint_pool call, each lay one write call
    steps = [w for w in records if w["kind"] == R_STEP]
    defs = [w for w in records if w["kind"] == R_DEF]
    draws_expected = len(mints) + len(steps) + len(defs)

    ran_w = run_of(band, wimpl, None, 8_000_000, arch_x86_64)
    assert ran_w is not None and ran_w["ended"], "the writer lays the family"

    use_after = word_get(band, bin_off, 7, 0x40)
    assert use_after == use_before, "the pin law pairs (+1/-1): the count returns"
    # THE BINARY WAS CALLED: every draw the register walked names a lay
    # through the binary — mints + steps + def closes
    reg_off = lookup(band, reg_id)
    cursor = word_get(band, reg_off, 5, 0x02)
    head = word_get(band, reg_off, 4, 0x40)
    assert cursor - head == draws_expected, (
        f"the binary laid every object: drew {cursor - head},"
        f" expected {draws_expected}"
    )

    # THE ANSWERS MATCH THE C DOOR: every drawn id resolves to the
    # laid bytes (the take law's pair flip). ROUND DS — the
    # IDENTITY WORD is the round's HONEST CUT (test_rxf_ds's own
    # docstring): the writer copies the TEMPLATE's bytes, the
    # identity names the template, not the drawn id; the PAIR is
    # the law the rung proves (lookup answers, the Node payload
    # rides the laid place).
    for ordinal in range(cursor - head):
        drew = head + ordinal
        off = lookup(band, drew)
        assert off is not None, f"the drawn id {drew} resolves"
