"""The bootstrap through the python seat: the whole chain.

loader bytes → unpack → setup → init → the band lives
(docs/specs/architecture/intrinsics.md — Bootstrap & band build).
The C seats prove the same chain (tests/rxf_c/bootstrap.c,
bootstrap.cpp).
"""

from __future__ import annotations

from pymergetic.rxf.intrinsic.band import write as band_write
from pymergetic.rxf.intrinsic.bootstrap import pack, setup, unpack
from pymergetic.rxf.intrinsic.core import init, make

CAPS2_IDENTITY_ME = 0x01
CAPS2_INDEX_SIZE = 0x10
CAPS2_INDEX_COUNT = 0x20
CAPS3_BAG_HEAD = 0x01
CAPS3_BAG_COUNT = 0x02
CAPS3_ITEM_PREV = 0x04
CAPS3_ITEM_NEXT = 0x08
CAPS3_LINK_PARENT = 0x10
CAPS4_VERSION_FACE_CURRENT = 0x04
CAPS6_BORDER_WEIGHT = 0x01
CAPS6_WORLD_OFFSET = 0x04
CAPS6_WORLD_MINT = 0x10
CAPS6_WORLD_SIZE = 0x08
CAPS6_MAGIC_VALUE = 0x80
CAPS7_BINARY_COUNT = 0x04
CAPS7_BINARY_ARCH = 0x08
CAPS7_BINARY_ENTRY = 0x10
CAPS7_USE_COUNT = 0x40


def build_init_band() -> tuple[bytearray, int]:
    """The band that carries the floor's own entry: the module tree down
    to pymergetic.rxf.intrinsic.init, its Impl and its Binary."""
    band = bytearray(4096)
    frontier = 0

    root = make(
        {
            "face": 12,
            "words": [
                (2, CAPS2_IDENTITY_ME, 0),
                (2, CAPS2_INDEX_SIZE, 16),
                (2, CAPS2_INDEX_COUNT, 0),
                (3, CAPS3_BAG_HEAD, 1),
                (3, CAPS3_BAG_COUNT, 1),
                (6, CAPS6_BORDER_WEIGHT, 255),
                (6, CAPS6_WORLD_OFFSET, 0),
                (6, CAPS6_WORLD_MINT, 7),
                (6, CAPS6_WORLD_SIZE, 0),
                (6, CAPS6_MAGIC_VALUE, 0x216A6230667872),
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
            (2, CAPS2_IDENTITY_ME, me),
            (3, CAPS3_ITEM_PREV, me),
            (3, CAPS3_ITEM_NEXT, me),
            (3, CAPS3_LINK_PARENT, parent),
        ]
        if head or count:
            words += [(3, CAPS3_BAG_HEAD, head), (3, CAPS3_BAG_COUNT, count)]
        if current:
            words += [(4, CAPS4_VERSION_FACE_CURRENT, current)]
        _, frontier = band_write(band, frontier, make({"name": name, "words": words}))

    node(1, 0, 2, 1, b"pymergetic")
    node(2, 1, 3, 1, b"rxf")
    node(3, 2, 4, 1, b"intrinsic")
    node(4, 3, 0, 0, b"init", current=5)

    impl = make(
        {
            "words": [
                (2, CAPS2_IDENTITY_ME, 5),
                (7, CAPS7_BINARY_COUNT, 1),
            ],
            "pairs": (40).to_bytes(8, "little") + (6).to_bytes(8, "little"),
        }
    )
    _, frontier = band_write(band, frontier, impl)

    # ROUND S6 — THE EMIT READS THE NAME: the band carries the
    # named arch objects (the seed's words — the init band ships
    # cross-arch images, both words resolve) — the setup resolves
    # the id to its object's NAME
    for _oid, _name in ((40, b"x86_64"), (41, b"aarch64")):
        _arch = make({"name": _name, "words": [(2, CAPS2_IDENTITY_ME, _oid)]})
        _, frontier = band_write(band, frontier, _arch)

    binary = make(
        {
            "words": [
                (2, CAPS2_IDENTITY_ME, 6),
                (7, CAPS7_BINARY_ARCH, 40),
                (7, CAPS7_BINARY_ENTRY, 0x2000),
                (7, CAPS7_USE_COUNT, 0),
            ],
        }
    )
    _, frontier = band_write(band, frontier, binary)
    return band, frontier


def test_the_bootstrap_chain() -> None:
    band, frontier = build_init_band()

    # setup: the band becomes usable (world.offset, the pairs, freeze)
    assert setup(band, frontier, 0x40000000) is True

    # pack: the image ships as [seat][band]
    image = bytearray(4096)
    image[:64] = b"\xab" * 64  # the seat bytes the loader runs
    band_off = pack(image, 64, bytes(band[:frontier]))
    assert band_off == 64

    # unpack: the scan finds the band inside the loader bytes
    unpacked = unpack(image)
    assert isinstance(unpacked, dict)
    assert unpacked["band_off"] == 64
    assert unpacked["world_offset"] == 0x40000000
    assert unpacked["world_size"] == frontier

    # init: the hand-off on the unpacked band — bind the floor's
    # own entry and pin it once
    live = bytearray(image[unpacked["band_off"] : unpacked["band_off"] + frontier])
    handed = init(live, 40)
    assert isinstance(handed, dict)
    assert handed["impl_id"] == 5
    assert handed["binary_id"] == 6
    assert handed["entry"] == 0x2000
    assert handed["pin"] == 1

    # a second hand-off on the same band: the count is not
    # exclusive (use.md) — the pin of the first is still there
    again = init(live, 40)
    assert again["pin"] == 2


def test_unpack_refuses_noise() -> None:
    image = bytearray(b"\xab" * 256)
    assert unpack(image) is None


def test_unpack_refuses_a_wrong_stamp() -> None:
    band, frontier = build_init_band()
    assert setup(band, frontier, 0x40000000) is True
    # corrupt the magic word (words_start 24 + word 9 * 8 = 96)
    band[96:104] = (0xDEADBEEF).to_bytes(8, "little")
    image = bytearray(1024)
    image[:64] = b"\xab" * 64
    pack(image, 64, bytes(band[:frontier]))
    assert unpack(image) is None


def test_init_refuses_an_arch_without_a_binary() -> None:
    band, frontier = build_init_band()
    assert setup(band, frontier, 0x40000000) is True
    assert init(band, 41) is None  # the Impl holds no binary for 41


CAPS7_SOURCE_TEXT = 0x01


def build_self_build_band() -> tuple[bytearray, int, int, int]:
    """A fresh band that ships a subset source: a module tree, one Impl
    carrying code.source.text, the Source object with the unit text —
    the seed's shape in the smallest form (a real door's unit refuses
    the subset; the test's unit is the shape the compiler reads).

    Answers (band, frontier, impl_offset, source_id)."""
    band = bytearray(8192)
    frontier = 0

    root = make(
        {
            "face": 12,
            "words": [
                (2, CAPS2_IDENTITY_ME, 0),
                (2, CAPS2_INDEX_SIZE, 8),
                (2, CAPS2_INDEX_COUNT, 0),
                (3, CAPS3_BAG_HEAD, 1),
                (3, CAPS3_BAG_COUNT, 1),
                (6, CAPS6_BORDER_WEIGHT, 255),
                (6, CAPS6_WORLD_OFFSET, 0),
                (6, CAPS6_WORLD_MINT, 7),
                (6, CAPS6_WORLD_SIZE, 0),
                (6, CAPS6_MAGIC_VALUE, 0x216A6230667872),
            ],
            "payload": b"\x00" * (16 * 8),
            "payload_long": True,
        }
    )
    _, frontier = band_write(band, frontier, root)

    # ROUND S6 — THE EMIT READS THE NAME: the band carries the
    # named arch object (id 40, the seed's x86_64 word) — the
    # self-build resolves the id to this object's NAME
    arch = make({"name": b"x86_64", "words": [(2, CAPS2_IDENTITY_ME, 40)]})
    _, frontier = band_write(band, frontier, arch)

    unit = b"uint64_t f(uint64_t a, uint64_t b) { return (a + b) * 2; }"

    # the Source object: identity 100, the unit text as the payload
    source = make(
        {
            "words": [(2, CAPS2_IDENTITY_ME, 100)],
            "payload": unit,
            "payload_long": len(unit) >= 256,
        }
    )
    _, frontier = band_write(band, frontier, source)

    # the Impl: identity 101, code.source.text -> 100, the binary
    # count word 1 with a placeholder pair — the pair list is what the
    # walk sees (pairs_len follows the count words); setup rewrites
    # the pair when the compiler lays the real binary
    impl = make(
        {
            "words": [
                (2, CAPS2_IDENTITY_ME, 101),
                (7, CAPS7_SOURCE_TEXT, 100),
                (7, CAPS7_BINARY_COUNT, 1),
            ],
            "pairs": (0).to_bytes(8, "little") * 2,  # the placeholder (arch, binary)
        }
    )
    impl_off = frontier
    _, frontier = band_write(band, frontier, impl)
    return band, frontier, impl_off, 100


def test_the_self_build_compiles_the_floor() -> None:
    """intrinsics.md — Bootstrap: setup compiles the floor's sources.
    The Impl names its Source; setup_arch reads the unit, compiles it
    for x86_64, lays the Binary, writes the pair — and the emitted
    bytes RUN: (3+4)*2 answers 14."""
    import ctypes

    from pymergetic.rxf.intrinsic.bootstrap import setup_arch

    band, frontier, impl_off, _source_id = build_self_build_band()

    compiled = setup_arch(band, frontier, 0x40000000, 40)  # arch 40 = x86_64
    assert compiled == 1, f"exactly one unit must compile, got {compiled}"

    # the Impl's pair: the words sit at the aligned prefix, three
    # words (identity, source, count), the pair list follows — the
    # same arithmetic the doors share, read raw here
    import struct

    words_at = 8  # the header (gate, ext, caps2, caps7) padded to 8
    pair_word_at = impl_off + words_at + 3 * 8  # three words, then the pair
    arch_got = struct.unpack_from("<Q", band, pair_word_at)[0]
    binary_id = struct.unpack_from("<Q", band, pair_word_at + 8)[0]
    assert arch_got == 40, f"the pair names the arch, got {arch_got}"
    assert binary_id != 0, "the pair names the binary the compiler laid"

    # the binary: the setup's save built the index pairs — the lookup
    # door answers the band offset of the minted id
    from pymergetic.rxf.intrinsic.index import lookup

    binary_off = lookup(band, binary_id)
    assert binary_off is not None, "the mint table answers the binary"
    # the binary's own header: gate+ext+caps(2,7), five words
    # (identity, arch, entry, use, bind), no pairs, the payload follows
    bin_words_at = 8
    # the words in bit order: identity, arch, entry, use, bind
    arch_word = struct.unpack_from("<Q", band, binary_off + bin_words_at + 1 * 8)[0]
    assert arch_word == 40, f"the binary names its arch, got {arch_word}"
    entry = struct.unpack_from("<Q", band, binary_off + bin_words_at + 2 * 8)[0]
    assert entry == 0, "the x86_64 entry sits at the payload start"
    payload_at = binary_off + bin_words_at + 5 * 8

    code = bytes(band[payload_at : payload_at + 96])

    # mmap + call: the emitted bytes are real x86_64 machine code
    libc = ctypes.CDLL(None)
    libc.mmap.restype = ctypes.c_void_p
    addr = libc.mmap(
        ctypes.c_void_p(0),
        ctypes.c_size_t(4096),
        ctypes.c_int(1 | 2 | 4),  # PROT_READ|WRITE|EXEC
        ctypes.c_int(0x02 | 0x20),  # MAP_PRIVATE|MAP_ANONYMOUS
        ctypes.c_int(-1),
        ctypes.c_size_t(0),
    )
    assert addr, "the executable page maps"
    ctypes.memmove(addr, code, len(code))
    fn = ctypes.CFUNCTYPE(ctypes.c_uint64, ctypes.c_uint64, ctypes.c_uint64)(addr)
    assert fn(3, 4) == 14, "the self-built binary runs: (3+4)*2 answers 14"
    assert fn(10, 20) == 60, "the self-built binary runs: (10+20)*2 answers 60"
    libc.munmap(ctypes.c_void_p(addr), ctypes.c_size_t(4096))
