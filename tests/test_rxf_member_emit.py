"""The layout-aware emit: member reads with registered offsets.

Round 12b (round 10's documented decision, now complete): the
tree keeps slot.field symbolic because the unit text cannot say
where a field sits — that is header knowledge the compiler never
reads (code.md). The Binary law forbids baking a guess, so the
caller REGISTERS the offsets (the emit ABI's member table), and
the emitters load through the slot's ADDRESS — the struct lives
in the frame; the callee filled it through &slot (the ADDR the
unit passed).

The proof: measure.c's shape (a struct local, a call receiving
&struct, a member read) emits for x86_64 and EXECUTES — the
bridge writes the struct through the address, the member loads
the registered offset, the answer lands in the out pointer.
"""

from __future__ import annotations

import ctypes

from pymergetic.rxf.intrinsic.compiler import arch_aarch64, arch_x86_64, emit, parse

MEASURE_SHAPE = (
    b"int f(const uint8_t *obj, uint64_t *out_size) {\n"
    b"    pymergetic_rxf_intrinsic_core_layout_t lay;\n"
    b"    if (g(obj, &lay) != 0) {\n"
    b"        return -1;\n"
    b"    }\n"
    b"    *out_size = (uint64_t)lay.total_len;\n"
    b"    return 0;\n"
    b"}\n"
)


def test_the_member_tree_stays_symbolic() -> None:
    """The parse names the member; the offset never rides the tree."""
    fn = parse(MEASURE_SHAPE)
    assert fn is not None
    assert fn["members"] == ["total_len"]


def test_no_registry_refuses() -> None:
    """The Binary law: no registered offset, no bytes — a guess
    must not bake into the payload."""
    def bridge(slot: int, a1: int, a2: int, a3: int, a4: int, a5: int, a6: int) -> int:
        return 0

    assert emit(MEASURE_SHAPE, arch_x86_64, bridge, None) is None
    assert emit(MEASURE_SHAPE, arch_x86_64, None, {"total_len": 0}) is None  # the call needs the bridge


def test_the_registered_member_emits_and_runs() -> None:
    """The member loads through the slot's address; the callee fills
    the struct through &slot; the answer reads back."""
    def bridge(slot: int, a1: int, a2: int, a3: int, a4: int, a5: int, a6: int) -> int:
        # the callee writes the struct's first word through &lay
        ctypes.memmove(a2, (12345).to_bytes(8, "little"), 8)
        return 0

    code = emit(
        MEASURE_SHAPE, arch_x86_64, bridge, {"total_len": 0},
        {"pymergetic_rxf_intrinsic_core_layout_t": 8},
    )
    assert code is not None
    assert len(code) > 0

    libc = ctypes.CDLL(None)
    libc.mmap.restype = ctypes.c_void_p
    addr = libc.mmap(
        ctypes.c_void_p(0),
        ctypes.c_size_t(8192),
        ctypes.c_int(1 | 2 | 4),
        ctypes.c_int(0x02 | 0x20),
        ctypes.c_int(-1),
        ctypes.c_size_t(0),
    )
    assert addr, "the executable page maps"
    ctypes.memmove(addr, code, len(code))
    f = ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint64))(addr)
    out = ctypes.c_uint64(0)
    rc = f(None, ctypes.byref(out))
    assert rc == 0, "the member-reading unit answers 0"
    assert out.value == 12345, f"the member read the callee's word, got {out.value}"


def test_the_slot_is_the_struct_room() -> None:
    """A local's frame slot is one u64 wide — the member's offset
    names a place INSIDE the struct the callee wrote through &slot.
    The slot-width law: offset 0 reads the slot itself; a wider
    struct needs the room round (a later compiler round reserves
    n*8 per local — the test pins the boundary the honest way)."""
    def bridge(slot: int, a1: int, a2: int, a3: int, a4: int, a5: int, a6: int) -> int:
        ctypes.memmove(a2, (4242).to_bytes(8, "little"), 8)
        return 0

    code = emit(
        MEASURE_SHAPE, arch_x86_64, bridge, {"total_len": 0},
        {"pymergetic_rxf_intrinsic_core_layout_t": 8},
    )
    assert code is not None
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
    ctypes.memmove(addr, code, len(code))
    f = ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint64))(addr)
    out = ctypes.c_uint64(0)
    rc = f(None, ctypes.byref(out))
    assert rc == 0
    assert out.value == 4242, "offset 0 reads the slot's word"


def test_the_aarch64_member_cross_emits() -> None:
    """The same member tree cross-emits for aarch64: the registered
    offset rides the ldr's imm12 (the u64 words stay aligned)."""
    def bridge(slot: int, a1: int, a2: int, a3: int, a4: int, a5: int, a6: int) -> int:
        return 0

    code = emit(MEASURE_SHAPE, arch_aarch64, bridge, {"total_len": 0})
    assert code is not None
    assert len(code) % 4 == 0, "the aarch64 payload is a word stream"


def test_the_room_round_reads_the_real_offset() -> None:
    """12c: a struct local reserves its TYPE's registered size; the
    member reads at the real offset (192 — the layout_t truth), far
    past the old 8-byte slot boundary."""
    def bridge(slot: int, a1: int, a2: int, a3: int, a4: int, a5: int, a6: int) -> int:
        ctypes.memmove(a2 + 192, (12345).to_bytes(8, "little"), 8)
        return 0

    # no type table: refuse (the room law — the Binary law's shape)
    assert emit(MEASURE_SHAPE, arch_x86_64, bridge, {"total_len": 192}, None) is None

    code = emit(
        MEASURE_SHAPE, arch_x86_64, bridge,
        {"total_len": 192},
        {"pymergetic_rxf_intrinsic_core_layout_t": 208},
    )
    assert code is not None
    libc = ctypes.CDLL(None)
    libc.mmap.restype = ctypes.c_void_p
    addr = libc.mmap(
        ctypes.c_void_p(0), ctypes.c_size_t(8192), ctypes.c_int(7),
        ctypes.c_int(0x22), ctypes.c_int(-1), ctypes.c_size_t(0),
    )
    ctypes.memmove(addr, code, len(code))
    f = ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint64))(addr)
    out = ctypes.c_uint64(0)
    rc = f(None, ctypes.byref(out))
    assert rc == 0
    assert out.value == 12345, "the member at offset 192 reads the struct's word"


def test_the_real_measure_unit_compiles() -> None:
    """The REAL core/measure.c — verbatim from the tree — parses,
    emits and runs: the door's own unit through the floor's own
    compiler with the registered layout_t truth."""
    from pathlib import Path

    unit = (
        Path(__file__).resolve().parent.parent
        / "src" / "pymergetic" / "rxf" / "intrinsic" / "core" / "measure.c"
    ).read_bytes()
    fn = parse(unit)
    assert fn is not None
    assert fn["members"] == ["total_len"]
    assert fn["calls"] == ["pymergetic_rxf_intrinsic_core_layout_read"]

    def bridge(slot: int, a1: int, a2: int, a3: int, a4: int, a5: int, a6: int) -> int:
        # the callee writes the layout through &lay: total_len at 192
        ctypes.memmove(a2 + 192, (12345).to_bytes(8, "little"), 8)
        return 0

    code = emit(
        unit, arch_x86_64, bridge,
        {"total_len": 192},
        {"pymergetic_rxf_intrinsic_core_layout_t": 208},
    )
    assert code is not None
    libc = ctypes.CDLL(None)
    libc.mmap.restype = ctypes.c_void_p
    addr = libc.mmap(
        ctypes.c_void_p(0), ctypes.c_size_t(8192), ctypes.c_int(7),
        ctypes.c_int(0x22), ctypes.c_int(-1), ctypes.c_size_t(0),
    )
    ctypes.memmove(addr, code, len(code))
    f = ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint64))(addr)
    out = ctypes.c_uint64(0)
    rc = f(None, ctypes.byref(out))
    assert rc == 0, "the real measure unit answers 0"
    assert out.value == 12345, "the real unit reads the layout's total_len"
