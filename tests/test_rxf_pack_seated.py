"""Round 9 — pack lays the SEAT BINARY in front of the band.

The law (docs/specs/architecture/intrinsics.md — The loader is a
band citizen): "The right stub for the target. When an image is
built **for another platform**, pack puts the **target's** seat
binary in front, not the builder's own: pack(image, target arch
id) resolves the seat binary for that arch from the band and
ships [seat of the target][band]."

pack_seated takes the seat unit's source TEXT as a parameter (the
band ships it as a source object — the loader is a band citizen;
pack never reads the filesystem), cross-emits it for the target
arch through the floor's own compiler, and lays the image as
[seat][band].

The proof: the packed image executes. The x86_64 seat bytes are
mmapped straight from the image and FIND the band at the packed
offset — the image opens itself. The aarch64 seat (the target a
builder on x86_64 writes for) cross-emits too: every word decodes
as aarch64 (llvm-mc), and under qemu the seat bytes from the
image find the band inside it.
"""

from __future__ import annotations

import ctypes
import shutil
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

import pytest

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
SRC = ROOT / "src" / "pymergetic" / "rxf"
SEAT_C = SRC / "intrinsic" / "bootstrap" / "seat.c"

sys.path.insert(0, str(HERE))  # the test helpers (build_init_band)

from test_rxf_bootstrap import build_init_band

from pymergetic.rxf.intrinsic.bootstrap import pack_seated, setup
from pymergetic.rxf.intrinsic.compiler import arch_aarch64, arch_x86_64, emit

LLVM_MC = "/usr/lib/llvm-18/bin/llvm-mc"
IMAGE_LEN = 16384


def _mmap_exec(code: bytes) -> int:
    """The executable page: the same pattern tests/test_rxf_seat.py proves."""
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


def seated_image(arch_id: int) -> tuple[bytearray, int, int]:
    """The packed image and where the band sits: build the init band,
    freeze it (setup), pack it behind the cross-emitted seat."""
    band, frontier = build_init_band()
    assert setup(band, frontier, 0x40000000) is True
    frozen = bytes(band[:frontier])
    seat_text = SEAT_C.read_bytes()

    image = bytearray(IMAGE_LEN)
    band_off = pack_seated(image, frozen, seat_text, arch_id)
    assert band_off is not None, "pack_seated lays the seated image"
    return image, band_off, frontier


def test_pack_seated_lays_the_seat_in_front() -> None:
    """The image is [seat bytes][band]: the cross-emitted seat sits at
    the image start, padded to the word boundary (the band behind it
    starts 8-aligned — the scan's law), the frozen band behind it."""
    image, band_off, _frontier = seated_image(arch_x86_64)

    code = emit(SEAT_C.read_bytes(), arch_x86_64)
    assert code is not None
    # the emitted bytes ARE the image's first bytes
    assert bytes(image[: len(code)]) == bytes(code)
    # the pad: the band lands on the next word boundary
    assert band_off == (len(code) + 7) // 8 * 8
    assert band_off % 8 == 0
    # the band behind the seat, byte for byte
    band, _frontier = build_init_band()
    assert setup(band, _frontier, 0x40000000) is True
    assert bytes(image[band_off : band_off + _frontier]) == bytes(band[:_frontier])


def test_pack_seated_executes_the_x86_64_seat() -> None:
    """The image opens itself: the seat bytes FROM the seated image
    (mmap of image[:band_off]) find the band INSIDE the image at the
    packed offset — the answer pack_seated wrote is the answer the
    loader's own scan gives."""
    image, band_off, _frontier = seated_image(arch_x86_64)

    addr = _mmap_exec(bytes(image[:band_off]))
    fn = ctypes.CFUNCTYPE(
        ctypes.c_int, ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)
    )(addr)
    out = ctypes.c_size_t(0)
    rc = fn(bytes(image), len(image), ctypes.byref(out))
    assert rc == 0, "the seat answers the find"
    assert out.value == band_off, (
        f"the seat finds the band at the packed offset, got {out.value}"
    )
    libc = ctypes.CDLL(None)
    libc.munmap(ctypes.c_void_p(addr), ctypes.c_size_t(8192))


def test_pack_seated_cross_emits_the_aarch64_seat() -> None:
    """The right stub for the target: a builder on x86_64 writes an
    aarch64 image — the seat in front is aarch64 bytes, every word
    decodes (llvm-mc refuses garbage), and the image carries the
    band behind them at the packed offset."""
    image, band_off, frontier = seated_image(arch_aarch64)

    code = emit(SEAT_C.read_bytes(), arch_aarch64)
    assert code is not None
    assert bytes(image[: len(code)]) == bytes(code), "the aarch64 seat leads the image"
    assert len(code) % 4 == 0, "the aarch64 payload is whole words"
    assert band_off == (len(code) + 7) // 8 * 8

    # the words decode: llvm-mc assembles the .inst listing back
    mc = LLVM_MC if Path(LLVM_MC).exists() else shutil.which("llvm-mc")
    assert mc is not None, "llvm-mc is not installed"
    with tempfile.TemporaryDirectory() as td:
        blob = Path(td) / "seat.bin"
        blob.write_bytes(bytes(code))
        lines = [".text"]
        for i in range(0, len(code), 4):
            (w,) = struct.unpack("<I", code[i : i + 4])
            lines.append(f".inst 0x{w:08x}")
        asm = Path(td) / "seat.s"
        asm.write_text("\n".join(lines))
        done = subprocess.run(
            [mc, "-triple", "aarch64-linux-gnu", "-filetype=obj", str(asm), "-o", str(blob) + ".o"],
            capture_output=True,
            text=True,
            check=False,
        )
        assert done.returncode == 0, f"llvm-mc refuses the seat words:\n{done.stderr}"

    # the band sits behind the aarch64 seat at the packed offset
    band, _frontier = build_init_band()
    assert setup(band, _frontier, 0x40000000) is True
    assert bytes(image[band_off : band_off + _frontier]) == bytes(band[:_frontier])
    assert frontier == _frontier


def test_pack_seated_refuses_a_bad_text_and_arch_and_room() -> None:
    """The honest refusals: a text that does not parse, an arch the
    emitter does not know, an image without the room."""
    band, frontier = build_init_band()
    assert setup(band, frontier, 0x40000000) is True
    frozen = bytes(band[:frontier])
    seat_text = SEAT_C.read_bytes()

    # the text does not parse
    assert pack_seated(bytearray(IMAGE_LEN), frozen, b"not a unit", arch_x86_64) is None
    # the arch is not one the emitter knows
    assert pack_seated(bytearray(IMAGE_LEN), frozen, seat_text, 99) is None
    # the room is missing
    assert pack_seated(bytearray(64), frozen, seat_text, arch_x86_64) is None


# ---- the qemu bonus: the aarch64 seat runs from the image ----

# the static image law of the qemu proof (tests/rxf_c/aarch64_exec.c
# spells the same addresses)
ELF_BASE = 0x400000
ENTRY_ADDR = 0x401000
IMAGE_AT = 0x402000
OUT_AT = 0x406000
PAGE = 0x1000


def _put64(buf: bytearray, at: int, rd: int, v: int) -> None:
    """movz/movk a 64-bit constant into a register (the emitter's law)."""
    movz = 0xD2800000 | ((v & 0xFFFF) << 5) | rd
    movk = 0xF2A00000 | (((v >> 16) & 0xFFFF) << 5) | (1 << 21) | rd
    struct.pack_into("<II", buf, at, movz, movk)


def _put32(buf: bytearray, at: int, insn: int) -> None:
    struct.pack_into("<I", buf, at, insn)


def _qemu_available() -> bool:
    return shutil.which("qemu-aarch64") is not None


@pytest.mark.skipif(not _qemu_available(), reason="qemu-aarch64 is not installed")
def test_pack_seated_runs_the_aarch64_seat_under_qemu() -> None:
    """The aarch64 seat bytes FROM the seated image execute: the guest
    launcher calls the image's own first bytes with (image, len, &out),
    the seat's scan finds the band inside, the exit code names the
    packed offset (the low byte — the exit status is 8 bits)."""
    image, band_off, _frontier = seated_image(arch_aarch64)

    img = bytearray(0x8000)  # the guest image: header, launcher, the seated image
    # the ELF header
    ident = b"\x7fELF" + bytes([2, 1, 1, 3, 0]) + b"\x00" * 7
    img[0:16] = ident
    e_type, e_machine, e_version = 2, 0xB7, 1  # ET_EXEC, EM_AARCH64
    e_entry, e_phoff = ENTRY_ADDR, 64
    struct.pack_into("<HHIQQQIHHHHHH", img, 16, e_type, e_machine, e_version, e_entry,
                     e_phoff, 0, 0, 64, 56, 1, 0, 0, 0)
    # one PT_LOAD over the whole guest image: R+W+X — the seat runs
    # from the seated image, the scan writes the out word
    struct.pack_into("<IIQQQQQQ", img, 64, 1, 7, 0, ELF_BASE, ELF_BASE,
                     len(img), len(img), PAGE)

    # the launcher: x0 = the image, x1 = its length, x2 = the out word,
    # bl into the seat AT the image start, then exit with the answer
    launch = ENTRY_ADDR - ELF_BASE
    _put64(img, launch, 0, IMAGE_AT)
    _put64(img, launch + 8, 1, IMAGE_LEN)
    _put64(img, launch + 16, 2, OUT_AT)
    # bl IMAGE_AT: the delta from launch+32
    delta = IMAGE_AT - (ENTRY_ADDR + 32)
    _put32(img, launch + 32, 0x94000000 | ((delta // 4) & 0x3FFFFFF))
    # ldr x0, [x2] — the answer the seat wrote
    _put32(img, launch + 36, 0xF9400040)
    # mov x8, #93; svc #0 — exit(x0)
    _put32(img, launch + 40, 0xD2800BA8)
    _put32(img, launch + 44, 0xD4000001)

    # the seated image verbatim, the out word zeroed
    img[IMAGE_AT - ELF_BASE : IMAGE_AT - ELF_BASE + IMAGE_LEN] = image
    struct.pack_into("<Q", img, OUT_AT - ELF_BASE, 0)

    with tempfile.TemporaryDirectory() as td:
        elf = Path(td) / "seated.elf"
        elf.write_bytes(bytes(img))
        elf.chmod(0o755)
        done = subprocess.run([str(elf)], capture_output=True, check=False)
        if done.returncode in (126, 127) and b"Exec format" in (done.stderr or b""):
            qemu = shutil.which("qemu-aarch64")
            assert qemu is not None, "neither the binfmt mount nor qemu runs the guest"
            done = subprocess.run([qemu, str(elf)], capture_output=True, check=False)
        got = done.returncode & 0xFF
        assert got == band_off & 0xFF, (
            f"the aarch64 seat finds the band at {band_off}, the guest answered {got}"
        )
