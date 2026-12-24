"""Round 12-complete — the boot chain under real execution.

The whole chain the docs promise (docs/specs/architecture/
intrinsics.md — Bootstrap & band build; code.md — Run):

  image → the seat finds the band at the packed offset → the
  band opens (magic) → init binds (impl, binary, entry) → the
  binary's use.count pins +1 → the payload RUNS from the band
  bytes → unpin.

The band is the honest one: build_init_band's tree (the module
path down to pymergetic.rxf.intrinsic.init, its Impl with the
binary pair (arch → binary id), the Binary object) — but the
Binary carries REAL machine bytes the floor's own compiler
emitted (a door: uint64_t f(uint64_t a, uint64_t b) { return
a + b; }), not the placeholder signature. pack_seated lays
[seat][band]; the seat bytes EXECUTE from the image and name
band_off; init's bind law resolves against the unpacked band;
the four-step call (code.md) runs the payload OUT OF THE BAND
and answers.
"""

from __future__ import annotations

import ctypes
import struct
import subprocess
import tempfile
from pathlib import Path

import pytest

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
SRC = ROOT / "src" / "pymergetic" / "rxf"
SEAT_C = SRC / "intrinsic" / "bootstrap" / "seat.c"

from pymergetic.rxf.intrinsic.band import write as band_write
from pymergetic.rxf.intrinsic.bootstrap import pack_seated, setup, unpack
from pymergetic.rxf.intrinsic.compiler import arch_aarch64, arch_x86_64, emit
from pymergetic.rxf.intrinsic.core import (
    bytes_get,
    call_pin,
    call_unpin,
    init,
    make,
    word_get,
)
from pymergetic.rxf.intrinsic.index import lookup

# the caps bits (types/object.h)
C2_ME = 0x01
C2_INDEX_SIZE = 0x10
C2_INDEX_COUNT = 0x20
C3_BAG_HEAD = 0x01
C3_BAG_COUNT = 0x02
C3_ITEM_PREV = 0x04
C3_ITEM_NEXT = 0x08
C3_LINK_PARENT = 0x10
C4_FACE_CURRENT = 0x04
C6_BORDER_WEIGHT = 0x01
C6_WORLD_OFFSET = 0x04
C6_WORLD_MINT = 0x10
C6_WORLD_SIZE = 0x08
C6_MAGIC = 0x80
C7_BINARY_ARCH = 0x08
C7_BINARY_ENTRY = 0x10
C7_USE_COUNT = 0x40
C7_EDITION_BIND = 0x80
C7_BINARY_COUNT = 0x04

IMAGE_LEN = 0x8000

# the door the band carries: a real unit the floor's compiler emits.
# The band names it pymergetic.rxf.intrinsic.init's Binary — the
# honest chain runs whatever the pair names; this round the pair
# names the floor's smallest door shape (the add law the compiler
# round proved, seed.md's self-host subset).
DOOR_TEXT = b"uint64_t f(uint64_t a, uint64_t b) { return a + b; }"


def build_boot_band(arch_id: int) -> tuple[bytearray, int]:
    """The init band with a REAL binary: build_init_band's tree, the
    placeholder entry 0x2000 replaced by the compiler's emitted
    bytes and the honest entry word.

    The tree is the same one tests/test_rxf_bootstrap.py lays
    (root, pymergetic.rxf.intrinsic, the init Face, its Impl with
    the binary pair (arch_id → 6), the Binary id 6) — the band the
    bootstrap chain already proved, now carrying machine code.
    """
    code = emit(DOOR_TEXT, arch_id)
    assert code is not None, "the door emits for the arch"

    band = bytearray(8192)
    frontier = 0

    root = make(
        {
            "face": 12,
            "words": [
                (2, C2_ME, 0),
                (2, C2_INDEX_SIZE, 16),
                (2, C2_INDEX_COUNT, 0),
                (3, C3_BAG_HEAD, 1),
                (3, C3_BAG_COUNT, 1),
                (6, C6_BORDER_WEIGHT, 255),
                (6, C6_WORLD_OFFSET, 0),
                (6, C6_WORLD_MINT, 7),
                (6, C6_WORLD_SIZE, 0),
                (6, C6_MAGIC, 0x216A6230667872),
            ],
            "payload": b"\x00" * (16 * 16),
            "payload_long": True,
        }
    )
    _, frontier = band_write(band, frontier, root)

    def node(
        me: int, parent: int, head: int, count: int, name: bytes, current: int = 0
    ) -> None:
        nonlocal frontier
        words = [
            (2, C2_ME, me),
            (3, C3_ITEM_PREV, me),
            (3, C3_ITEM_NEXT, me),
            (3, C3_LINK_PARENT, parent),
        ]
        if head or count:
            words += [(3, C3_BAG_HEAD, head), (3, C3_BAG_COUNT, count)]
        if current:
            words += [(4, C4_FACE_CURRENT, current)]
        _, frontier = band_write(band, frontier, make({"name": name, "words": words}))

    node(1, 0, 2, 1, b"pymergetic")
    node(2, 1, 3, 1, b"rxf")
    node(3, 2, 4, 1, b"intrinsic")
    node(4, 3, 0, 0, b"init", current=5)

    # ROUND S6 — THE EMIT READS THE NAME: the band carries the
    # named arch objects (the seed's words) — the setup's own
    # x86_64 word resolves, and the door's arch word (either
    # arch) resolves to its object's NAME
    for _oid, _name in ((arch_x86_64, b"x86_64"), (arch_aarch64, b"aarch64")):
        _, frontier = band_write(
            band, frontier, make({"name": _name, "words": [(2, C2_ME, _oid)]})
        )

    impl = make(
        {
            "words": [(2, C2_ME, 5), (7, C7_BINARY_COUNT, 1)],
            "pairs": (arch_id).to_bytes(8, "little") + (6).to_bytes(8, "little"),
        }
    )
    _, frontier = band_write(band, frontier, impl)

    binary = make(
        {
            "words": [
                (2, C2_ME, 6),
                (7, C7_BINARY_ARCH, arch_id),
                (7, C7_BINARY_ENTRY, 0),  # the emitted entry: payload start
                (7, C7_USE_COUNT, 0),
                (7, C7_EDITION_BIND, 5),
            ],
            "payload": bytes(code),
            "payload_long": len(code) >= 256,
        }
    )
    _, frontier = band_write(band, frontier, binary)
    return band, frontier


def mmap_exec(code: bytes) -> int:
    """The executable page: the pattern the seat tests prove."""
    libc = ctypes.CDLL(None)
    libc.mmap.restype = ctypes.c_void_p
    addr = libc.mmap(
        ctypes.c_void_p(0),
        ctypes.c_size_t(8192),
        ctypes.c_int(1 | 2 | 4),  # PROT_READ|WRITE|EXEC
        ctypes.c_int(0x02 | 0x20),  # MAP_PRIVATE|MAP_ANONYMOUS
        ctypes.c_int(-1),
        ctypes.c_size_t(0),
    )
    assert addr, "the executable page maps"
    ctypes.memmove(addr, code, len(code))
    return addr


def test_the_band_carries_real_machine_code() -> None:
    """The placeholder is gone: the Binary's payload is the bytes
    the floor's own compiler emitted (the same door the compiler
    round proved), the entry word names the payload start, and
    the bytes alone answer the door's law (mmap + call)."""
    band, frontier = build_boot_band(arch_x86_64)
    assert setup(band, frontier, 0x40000000) is True

    binary_off = lookup(band, 6)
    assert binary_off is not None, "the Binary resolves through the index"
    assert word_get(band, binary_off, 7, C7_BINARY_ARCH) == arch_x86_64
    assert word_get(band, binary_off, 7, C7_BINARY_ENTRY) == 0
    assert word_get(band, binary_off, 7, C7_USE_COUNT) == 0

    payload = bytes_get(band, binary_off, 0)  # the payload range
    assert payload is not None
    want = emit(DOOR_TEXT, arch_x86_64)
    assert payload == want, "the Binary carries the compiler's bytes verbatim"

    page = mmap_exec(payload)
    fn = ctypes.CFUNCTYPE(ctypes.c_uint64, ctypes.c_uint64, ctypes.c_uint64)(page)
    assert fn(3, 4) == 7, "the real binary answers (3+4)"
    assert fn(10, 20) == 30, "the real binary answers (10+20)"


def test_the_boot_chain_runs_the_binary_from_the_band() -> None:
    """The full chain (the round's law):

    image → seat finds band_off → band opens (magic) → init binds
    (impl_id, binary_id, entry) → pin +1 → the payload RUNS from
    the band → unpin.
    """
    band, frontier = build_boot_band(arch_x86_64)
    assert setup(band, frontier, 0x40000000) is True
    frozen = bytes(band[:frontier])

    # [seat][band]: the floor's own compiler cross-emits the seat
    image = bytearray(IMAGE_LEN)
    band_off = pack_seated(image, frozen, SEAT_C.read_bytes(), arch_x86_64)
    assert band_off is not None, "pack_seated lays the seated image"
    assert band_off % 8 == 0, "the band starts 8-aligned behind the seat"

    # ---- the seat EXECUTES from the image and finds the band ----
    seat_page = mmap_exec(bytes(image[:band_off]))
    seat_fn = ctypes.CFUNCTYPE(
        ctypes.c_int, ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)
    )(seat_page)
    found = ctypes.c_size_t(0)
    rc = seat_fn(bytes(image), len(image), ctypes.byref(found))
    assert rc == 0, "the executed seat answers the find"
    assert found.value == band_off, (
        f"the seat finds the band at the packed offset, got {found.value}"
    )

    # ---- the band opens (unpack: the magic, the world words) ----
    opened = unpack(image)
    assert isinstance(opened, dict)
    assert opened["band_off"] == band_off
    assert opened["world_offset"] == 0x40000000
    assert opened["world_size"] == frontier

    # ---- init binds the floor's own entry against the unpacked band ----
    live = bytearray(image[opened["band_off"] : opened["band_off"] + frontier])
    handed = init(live, arch_x86_64)
    assert isinstance(handed, dict)
    assert handed["impl_id"] == 5, "current names the live Impl"
    assert handed["binary_id"] == 6, "the pair names the Binary"
    assert handed["entry"] == 0, "the real binary's entry is the payload start"
    assert handed["pin"] == 1, "init pins once, never unpins"

    binary_off = lookup(live, handed["binary_id"])
    assert binary_off is not None
    assert word_get(live, binary_off, 7, C7_USE_COUNT) == 1, (
        "the pin of init is on the band"
    )

    # ---- the four-step call (code.md — Run): pin, jump, unpin ----
    # 2. Pin: use.count +1 BEFORE the jump
    pinned = call_pin(live, handed["binary_id"])
    assert pinned == 2, "the call pins over init's pin"
    assert word_get(live, binary_off, 7, C7_USE_COUNT) == 2, "the pin is on the band"
    # 3. Jump: the payload runs FROM THE IMAGE's band bytes
    payload = bytes_get(live, binary_off, 0)
    assert payload is not None
    page = mmap_exec(payload)
    fn = ctypes.CFUNCTYPE(ctypes.c_uint64, ctypes.c_uint64, ctypes.c_uint64)(page)
    assert fn(3, 4) == 7, "the door binary RUNS from the band bytes"
    assert fn(20, 22) == 42
    # 4. Unpin: use.count -1 on the way back
    unpinned = call_unpin(live, handed["binary_id"])
    assert unpinned == 1, "the unpin lands"
    assert word_get(live, binary_off, 7, C7_USE_COUNT) == 1

    # the refused arch: the Impl holds no binary for aarch64 in this band
    assert init(live, arch_aarch64) is None


def test_the_pin_guard_the_count_never_drops_below_zero() -> None:
    """use.md's guard: an unpin without a pin is refused — the count
    never underflows (the binary stays reachable)."""
    band, frontier = build_boot_band(arch_x86_64)
    assert setup(band, frontier, 0x40000000) is True

    assert init(band, arch_x86_64) is not None  # pin 1 (the hand-off)
    assert call_unpin(band, 6) == 0, "the way back answers 0"
    assert call_unpin(band, 6) is None, "a pin that is not there is not unpinned"


def test_the_chain_refuses_a_corrupted_magic() -> None:
    """The honest refusal: an image whose band's magic is broken
    never opens — the chain dies at unpack, before init."""
    band, frontier = build_boot_band(arch_x86_64)
    assert setup(band, frontier, 0x40000000) is True

    # corrupt the root's magic word (the same arithmetic the
    # bootstrap test's corruption case spells: the stamp is the
    # last word of the root, words_start 24 + 9 * 8)
    band[24 + 9 * 8 : 24 + 10 * 8] = (0xDEADBEEF).to_bytes(8, "little")

    image = bytearray(IMAGE_LEN)
    band_off = pack_seated(
        image, bytes(band[:frontier]), SEAT_C.read_bytes(), arch_x86_64
    )
    assert band_off is not None
    assert unpack(image) is None, "a broken stamp never opens"


# ---- the qemu proof: the same chain on aarch64 ----
#
# The full-chain assertion on the cross arch: the aarch64 seat bytes
# cross-emitted by pack_seated EXECUTE under qemu-aarch64 and find
# the band at the packed offset inside the guest image, and the
# aarch64 DOOR binary (the same unit text cross-emitted for arch
# 41) runs under qemu with the answer as the exit code.
#
# The stale note at the foot of tests/test_rxf_pack_seated.py
# claimed the aarch64 seat mis-compares the stamp under qemu; that
# is NOT so (the probe proved the scan answers band_off) — the note
# confused the seat's refusal (rc -1, exit 201) with a compiler
# defect. The proof here checks the rc explicitly.


def qemu_available() -> bool:
    """qemu-aarch64 answers the execution proof (or the binfmt mount)."""
    import shutil

    return shutil.which("qemu-aarch64") is not None


def _put32(buf: bytearray, at: int, insn: int) -> None:
    buf[at : at + 4] = struct.pack("<I", insn)


def _put64(buf: bytearray, at: int, rd: int, v: int) -> None:
    movz = 0xD2800000 | ((v & 0xFFFF) << 5) | rd
    movk = 0xF2A00000 | (((v >> 16) & 0xFFFF) << 5) | (1 << 21) | rd
    buf[at : at + 8] = struct.pack("<II", movz, movk)


@pytest.mark.skipif(not qemu_available(), reason="qemu-aarch64 is not installed")
def test_the_aarch64_seat_finds_the_band_under_qemu() -> None:
    """The right stub for the target: a builder on x86_64 writes an
    aarch64 image; the aarch64 seat bytes EXECUTE under qemu and
    find the band INSIDE the seated image at the packed offset —
    the chain's first link proved on the cross arch (intrinsics.md
    — The loader is a band citizen)."""
    band, frontier = build_boot_band(arch_aarch64)
    assert setup(band, frontier, 0x40000000) is True
    frozen = bytes(band[:frontier])

    image = bytearray(IMAGE_LEN)
    band_off = pack_seated(image, frozen, SEAT_C.read_bytes(), arch_aarch64)
    assert band_off is not None
    image_len = band_off + frontier

    # the guest ELF: one R+W+X segment, the launcher at the entry,
    # the seated image at IMAGE_ADDR. The launcher calls the seat
    # (bl IMAGE_ADDR), checks the rc (a refuse exits 201) and exits
    # with the out word — band_off names the find.
    ELF_BASE = 0x400000
    ENTRY = 0x401000
    IMAGE_ADDR = 0x406000
    OUT_ADDR = 0x40F000
    SEG_LEN = 0x10000

    guest = bytearray(SEG_LEN)
    eh = struct.pack(
        "<16sHHIQQQIHHHHHH",
        b"\x7fELF\x02\x01\x01\x03\x00" + b"\x00" * 7,
        2,  # ET_EXEC
        183,  # EM_AARCH64
        1,
        ENTRY,
        64,  # e_phoff
        0,
        0,
        64,  # e_ehsize
        56,  # e_phentsize
        1,  # e_phnum
        0,
        0,
        0,
    )
    guest[0:64] = eh
    guest[64:120] = struct.pack(
        "<IIQQQQQQ", 1, 7, 0, ELF_BASE, ELF_BASE, SEG_LEN, SEG_LEN, 0x1000
    )

    launch = bytearray(96)
    _put64(launch, 0, 0, IMAGE_ADDR)  # x0 = image
    _put64(launch, 8, 1, image_len)  # x1 = image_len
    _put64(launch, 16, 2, OUT_ADDR)  # x2 = out (a zeroed scratch word)
    _put32(launch, 24, 0xAA0203F3)  # mov x19, x2 — callee-saved: the seat preserves it
    imm26 = (IMAGE_ADDR - (ENTRY + 28)) // 4
    _put32(launch, 28, 0x94000000 | imm26)  # bl IMAGE_ADDR
    _put32(launch, 32, 0x34000000 | (4 << 5))  # cbz x0, +48 (the ok path)
    _put32(launch, 36, 0xD2801920)  # mov x0, #201 — the refuse answer
    _put32(launch, 40, 0xD2800BA8)  # mov x8, #93
    _put32(launch, 44, 0xD4000001)  # svc #0
    _put32(launch, 48, 0xF940026A)  # ldr x10, [x19]
    _put32(launch, 52, 0xAA0A03E0)  # mov x0, x10
    _put32(launch, 56, 0xD2800BA8)  # mov x8, #93
    _put32(launch, 60, 0xD4000001)  # svc #0
    guest[ENTRY - ELF_BASE : ENTRY - ELF_BASE + 96] = launch

    guest[IMAGE_ADDR - ELF_BASE : IMAGE_ADDR - ELF_BASE + image_len] = image[:image_len]

    with tempfile.TemporaryDirectory() as td:
        elf = Path(td) / "seat_probe.elf"
        elf.write_bytes(bytes(guest))
        elf.chmod(0o755)
        run = subprocess.run(
            ["qemu-aarch64", str(elf)], capture_output=True, check=False
        )
    rc = run.returncode & 0xFF
    assert rc not in (245, 252), (
        f"the guest crashed: {run.stderr.decode(errors='replace')[:200]}"
    )
    assert rc != 201, "the aarch64 seat refused the seated image"
    assert rc == band_off & 0xFF, (
        f"the seat found the band at {rc}, want {band_off} (the packed offset)"
    )


@pytest.mark.skipif(not qemu_available(), reason="qemu-aarch64 is not installed")
def test_the_aarch64_door_binary_runs_under_qemu() -> None:
    """The chain's last link on the cross arch: the band's aarch64
    door binary (pack_seated's band carries arch 41's pair) runs
    under qemu — the emitted aarch64 bytes pulled OUT OF THE BAND
    answer the door's law with the exit code."""
    band, frontier = build_boot_band(arch_aarch64)
    assert setup(band, frontier, 0x40000000) is True

    # the band's Binary answers its payload through the door
    binary_off = lookup(band, 6)
    assert binary_off is not None
    payload = bytes_get(band, binary_off, 0)
    assert payload is not None, "the Binary holds the real aarch64 bytes"
    assert len(payload) % 4 == 0, "the aarch64 payload is whole words"

    # the guest: the door at FN, the launcher bakes the arguments
    # 3 and 4 and exits with the answer (7)
    ELF_BASE = 0x400000
    ENTRY = 0x401000
    FN = 0x406000
    SEG_LEN = 0x10000
    guest = bytearray(SEG_LEN)
    eh = struct.pack(
        "<16sHHIQQQIHHHHHH",
        b"\x7fELF\x02\x01\x01\x03\x00" + b"\x00" * 7,
        2,
        183,
        1,
        ENTRY,
        64,
        0,
        0,
        64,
        56,
        1,
        0,
        0,
        0,
    )
    guest[0:64] = eh
    guest[64:120] = struct.pack(
        "<IIQQQQQQ", 1, 7, 0, ELF_BASE, ELF_BASE, SEG_LEN, SEG_LEN, 0x1000
    )

    launch = bytearray(64)
    _put64(launch, 0, 0, 3)  # x0 = 3
    _put64(launch, 8, 1, 4)  # x1 = 4
    imm26 = (FN - (ENTRY + 16)) // 4
    _put32(launch, 16, 0x94000000 | imm26)  # bl FN
    _put32(launch, 20, 0xD2800BA8)  # mov x8, #93
    _put32(launch, 24, 0xD4000001)  # svc #0
    for i in range(28, 64, 4):  # nop pad
        _put32(launch, i, 0xD503201F)
    guest[ENTRY - ELF_BASE : ENTRY - ELF_BASE + 64] = launch

    guest[FN - ELF_BASE : FN - ELF_BASE + len(payload)] = payload

    with tempfile.TemporaryDirectory() as td:
        elf = Path(td) / "door_probe.elf"
        elf.write_bytes(bytes(guest))
        elf.chmod(0o755)
        run = subprocess.run(
            ["qemu-aarch64", str(elf)], capture_output=True, check=False
        )
    rc = run.returncode & 0xFF
    assert rc == 7, (
        f"the aarch64 door answered {rc}, want 7 — the band's bytes run under qemu"
    )


def test_the_door_shape_stays_in_the_subset() -> None:
    """The guard the compiler law sets: the door's unit text must
    stay inside the door-shape subset (one function of u64
    parameters, no calls) — the chain's binary is REAL bytes, and
    the subset's edge is a refusal, not a silent fallback."""
    from pymergetic.rxf.intrinsic.compiler import parse

    fn = parse(DOOR_TEXT)
    assert fn is not None
    assert fn["calls"] == [], "the door calls nothing (no bridge needed)"
    assert len(fn["params"]) == 2
