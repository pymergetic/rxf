"""The compiler through the python seat: the stages and the machine proof.

lex → parse → emit → compile (docs/specs/architecture/intrinsics.md —
The compiler). The proof of round 1: the emitted x86_64 bytes are real
machine code — this test calls them through ctypes and compares with the
Python arithmetic. The C seats prove the same (tests/rxf_c/compiler.c,
compiler.cpp).
"""

from __future__ import annotations

import ctypes

import pytest

from pymergetic.rxf.intrinsic.band import write as band_write
from pymergetic.rxf.intrinsic.compiler import (
    arch_aarch64,
    arch_wasm32,
    arch_x86_64,
    compile,
    emit,
    parse,
)
from pymergetic.rxf.intrinsic.core import make

CAPS2_IDENTITY_ME = 0x01
CAPS2_INDEX_COUNT = 0x20
CAPS2_INDEX_SIZE = 0x10
CAPS6_BORDER_WEIGHT = 0x01
CAPS6_WORLD_MINT = 0x10
CAPS6_MAGIC_VALUE = 0x80

FN2 = ctypes.CFUNCTYPE(ctypes.c_uint64, ctypes.c_uint64, ctypes.c_uint64)


def run_emitted(code: bytes, a: int, b: int) -> int:
    """Lay the PIC bytes into an executable page and call them: the machine proof."""
    import mmap

    exec_page = mmap.mmap(
        -1, 4096, prot=mmap.PROT_READ | mmap.PROT_WRITE | mmap.PROT_EXEC
    )
    exec_page.write(code)
    addr = ctypes.addressof(ctypes.c_char.from_buffer(exec_page))
    fn = ctypes.cast(addr, FN2)
    return fn(a, b)


def run(text: bytes, a: int, b: int) -> int:
    """Parse, emit and execute one function of the subset."""
    code = emit(text, arch_x86_64)
    assert isinstance(code, bytes), "emit refused"
    return run_emitted(code, a, b)


def test_parse_answers_the_tree() -> None:
    tree = parse(b"uint64_t add(uint64_t a, uint64_t b) { return a + b * 2; }")
    assert isinstance(tree, dict)
    assert tree["name"] == "add"
    assert list(tree["params"]) == ["a", "b"]
    kinds = [n["kind"] for n in tree["nodes"]]
    # post-order: a, b, 2, mul, add — the * binds before the +
    assert kinds == [1, 1, 0, 4, 2]


def test_parse_refuses_a_syntax_error() -> None:
    assert parse(b"uint64_t ( { return; }") is None
    assert parse(b"return 1;") is None  # not one function of the subset


@pytest.mark.parametrize(
    ("text", "a", "b", "want"),
    [
        (b"uint64_t f(uint64_t a, uint64_t b) { return a + b; }", 7, 5, 12),
        (b"uint64_t f(uint64_t a, uint64_t b) { return a - b; }", 9, 4, 5),
        (b"uint64_t f(uint64_t a, uint64_t b) { return a * b; }", 6, 7, 42),
        (b"uint64_t f(uint64_t a, uint64_t b) { return a + b * 2; }", 10, 3, 16),
        (b"uint64_t f(uint64_t a, uint64_t b) { return (a + b) * 2; }", 3, 4, 14),
        (b"uint64_t f(uint64_t a, uint64_t b) { return a * b + a; }", 5, 3, 20),
        (b"uint64_t f(uint64_t a, uint64_t b) { return 2 + 3 * 4; }", 0, 0, 14),
    ],
)
def test_the_machine_runs_the_emitted_bytes(
    text: bytes, a: int, b: int, want: int
) -> None:
    code = emit(text, arch_x86_64)
    assert isinstance(code, bytes) and len(code) > 0
    assert run_emitted(code, a, b) == want


def test_emit_answers_the_known_arches_and_refuses_the_unknown() -> None:
    """Round 6: x86_64, wasm32 and aarch64 answer bytes; an unknown
    arch refuses. ROUND S6 — the emit reads the NAME: the arch
    argument answers the NAME itself (the identity.name the arch
    objects carry), the seed's arch ids (40/41/42 — the band
    words the band-side doors resolve) and the abstract emit
    targets; every spelling resolves through the ONE name mapping
    (emit_target_of_name), an unknown one refuses."""
    # the names the arch objects carry
    assert emit(b"uint64_t f(uint64_t a) { return a; }", "x86_64") is not None
    assert emit(b"uint64_t f(uint64_t a) { return a; }", "aarch64") is not None
    assert emit(b"uint64_t f(uint64_t a) { return a; }", "wasm32") is not None
    assert emit(b"uint64_t f(uint64_t a) { return a; }", b"x86_64") is not None
    # the seed's arch ids resolve to their names
    assert emit(b"uint64_t f(uint64_t a) { return a; }", arch_x86_64) is not None
    assert emit(b"uint64_t f(uint64_t a) { return a; }", arch_aarch64) is not None
    assert emit(b"uint64_t f(uint64_t a) { return a; }", arch_wasm32) is not None
    # the abstract targets answer directly
    from pymergetic.rxf.intrinsic.compiler import (
        emit_target_aarch64,
        emit_target_wasm32,
        emit_target_x86_64,
    )

    assert emit(b"uint64_t f(uint64_t a) { return a; }", emit_target_x86_64) is not None
    assert (
        emit(b"uint64_t f(uint64_t a) { return a; }", emit_target_aarch64) is not None
    )
    assert emit(b"uint64_t f(uint64_t a) { return a; }", emit_target_wasm32) is not None
    # the refusals: an unknown name, an unknown id, a wrong spelling
    assert emit(b"uint64_t f(uint64_t a) { return a; }", "mips64") is None
    assert emit(b"uint64_t f(uint64_t a) { return a; }", "x86-64") is None
    assert emit(b"uint64_t f(uint64_t a) { return a; }", 99) is None


def test_the_name_to_target_helper_answers_the_law() -> None:
    """ROUND S6 — THE ONE NAME->BRANCH MAPPING: the helper's answers
    are pinned — the three spellings the arch objects carry, and
    the refusal (NONE) for everything else. No other place in the
    tree spells this mapping."""
    from pymergetic.rxf.intrinsic.compiler import (
        emit_target_aarch64,
        emit_target_none,
        emit_target_of_name,
        emit_target_wasm32,
        emit_target_x86_64,
    )

    assert emit_target_of_name(b"x86_64") == emit_target_x86_64
    assert emit_target_of_name(b"aarch64") == emit_target_aarch64
    assert emit_target_of_name(b"wasm32") == emit_target_wasm32
    # everything else is NONE — the refusal's word
    assert emit_target_of_name(b"mips64") == emit_target_none
    assert emit_target_of_name(b"") == emit_target_none
    assert (
        emit_target_of_name(b"x86_64 ") == emit_target_none
    )  # a space is not the name
    assert emit_target_of_name(b"X86_64") == emit_target_none  # the case is the name's


def test_a_doctored_band_with_shifted_arch_ids_still_compiles() -> None:
    """ROUND S6 — THE DOCTORED-BAND PROOF: the arch id is a
    seed-build detail, the NAME is the identity. A band whose arch
    objects carry SHIFTED ids (x86_64's object at id 77, aarch64's
    at 78 — the seed's 40/41 moved) still compiles: the resolution
    reads the object's identity.name at the id the caller hands,
    the name decides the emit branch, and the laid Binary answers
    the machine proof. The Binary's code.binary.arch word keeps
    the CALLER'S id (77) — the band word is the id, the emit
    branch is the name."""
    band = bytearray(4096)
    frontier = 0
    root = make(
        {
            "face": 12,
            "words": [
                (2, CAPS2_IDENTITY_ME, 0),
                (2, CAPS2_INDEX_SIZE, 8),
                (2, CAPS2_INDEX_COUNT, 0),
                (6, CAPS6_BORDER_WEIGHT, 255),
                (6, CAPS6_WORLD_MINT, 5),
                (6, CAPS6_MAGIC_VALUE, 0x216A6230667872),
            ],
            "payload": b"\x00" * (16 * 8),
            "payload_long": True,
        }
    )
    _, frontier = band_write(band, frontier, root)

    # the DOCTOR: the arch objects carry SHIFTED ids — x86_64 at 77
    # (the seed's 40 moved), aarch64 at 78, and a nameless decoy at
    # 79 (an arch object without identity.name must refuse)
    for oid, name in ((77, b"x86_64"), (78, b"aarch64")):
        _, frontier = band_write(
            band,
            frontier,
            make({"name": name, "words": [(2, CAPS2_IDENTITY_ME, oid)]}),
        )
    _, frontier = band_write(
        band, frontier, make({"words": [(2, CAPS2_IDENTITY_ME, 79)]})
    )

    # the compile through the SHIFTED id answers the machine proof
    compiled = compile(
        band,
        frontier,
        77,  # the doctored x86_64 word — the NAME decides (S6)
        b"uint64_t mul(uint64_t a, uint64_t b) { return a * b; }",
    )
    assert isinstance(compiled, dict), "the doctored band compiles — the name decides"
    assert compiled["code_len"] > 0

    from pymergetic.rxf.intrinsic.core import bytes_get, len_get, len_payload, measure

    binary_len = measure(band, compiled["binary_off"])
    assert binary_len is not None
    payload_len = len_get(band, compiled["binary_off"], len_payload)
    assert payload_len == compiled["code_len"]
    code = bytes_get(band, compiled["binary_off"], 0)  # 0 = payload
    assert isinstance(code, bytes) and len(code) == compiled["code_len"]
    assert run_emitted(code, 6, 7) == 42

    # the Binary's band word keeps the CALLER'S id (77) — the pair
    # the runner picks binaries by
    from pymergetic.rxf.intrinsic.core import word_get

    assert word_get(band, compiled["binary_off"], 7, 0x08) == 77

    # an arch object with NO name refuses (the S5 law: the object's
    # name is the arch — identity.name missing, no emit)
    assert compile(band, frontier, 79, b"uint64_t f(uint64_t a) { return a; }") is None

    # an id the band does not hold refuses
    assert compile(band, frontier, 40, b"uint64_t f(uint64_t a) { return a; }") is None


def test_an_arch_object_with_an_unknown_name_refuses_with_the_word() -> None:
    """ROUND S6 — THE REFUSAL NAMES THE WORD: an arch object whose
    identity.name the emit does not know ('riscv64') refuses the
    compile — the honest refusal is 'the arch is not known:
    riscv64' (the C door's out_name carries the word; the python
    seat answers None, the refusal's shape)."""
    band = bytearray(4096)
    frontier = 0
    root = make(
        {
            "face": 12,
            "words": [
                (2, CAPS2_IDENTITY_ME, 0),
                (2, CAPS2_INDEX_SIZE, 8),
                (2, CAPS2_INDEX_COUNT, 0),
                (6, CAPS6_BORDER_WEIGHT, 255),
                (6, CAPS6_WORLD_MINT, 5),
                (6, CAPS6_MAGIC_VALUE, 0x216A6230667872),
            ],
            "payload": b"\x00" * (16 * 8),
            "payload_long": True,
        }
    )
    _, frontier = band_write(band, frontier, root)
    _, frontier = band_write(
        band,
        frontier,
        make({"name": b"riscv64", "words": [(2, CAPS2_IDENTITY_ME, 41)]}),
    )

    # the refusal: the arch is not known: riscv64
    assert compile(band, frontier, 41, b"uint64_t f(uint64_t a) { return a; }") is None
    # the seed's spelling of the SAME id is not consulted — the
    # band's own object names riscv64, the name decides
    assert compile(band, frontier, 40, b"uint64_t f(uint64_t a) { return a; }") is None


def test_round3_logic_words() -> None:
    """&& || ! / % and the unary minus — round 3's value words."""
    assert (
        run(b"uint64_t f(uint64_t a, uint64_t b) { return a > 5 && b > 5; }", 7, 8) == 1
    )
    assert (
        run(b"uint64_t f(uint64_t a, uint64_t b) { return a > 5 && b > 5; }", 7, 4) == 0
    )
    assert (
        run(b"uint64_t f(uint64_t a, uint64_t b) { return a > 5 || b > 5; }", 7, 4) == 1
    )
    assert run(b"uint64_t f(uint64_t a) { return !a; }", 0, 0) == 1
    assert run(b"uint64_t f(uint64_t a) { return !a; }", 42, 0) == 0
    assert run(b"uint64_t f(uint64_t a, uint64_t b) { return a / b; }", 47, 5) == 9
    assert run(b"uint64_t f(uint64_t a, uint64_t b) { return a % b; }", 47, 5) == 2
    assert run(b"uint64_t f(uint64_t a) { return -a; }", 5, 0) == (2**64 - 5)


def test_round_bx_the_bitwise_words() -> None:
    """ROUND BX — the bitwise words: the value AND `a & b` (the
    precedence law: bit-and sits BETWEEN cmp and && — C's own
    table), the address-of-member `&slot.field` (the registered
    offset rides the lea), and the word store through a pointer
    param whose POINTEE is a u64 kind."""
    # the value AND: the bits answer bitwise (never a 0/1 fold)
    assert run(b"uint64_t f(uint64_t a, uint64_t b) { return a & 0x0Fu; }", 0x36, 0) == 6
    assert run(b"uint64_t f(uint64_t a, uint64_t b) { return a & b; }", 0x36, 0x0F) == 6
    assert run(b"uint64_t f(uint64_t a) { return a & 0u; }", 42, 0) == 0
    # the precedence: (a & 0x40) == 0 parses as cmp over bit-and
    assert run(b"uint64_t f(uint64_t a) { return (a & 0x40u) == 0; }", 0x40, 0) == 0
    assert run(b"uint64_t f(uint64_t a) { return (a & 0x40u) == 0; }", 0x20, 0) == 1
    # && still binds over the comparisons, never into the mask
    assert (
        run(b"uint64_t f(uint64_t a, uint64_t b) { return (a & 1u) && (b & 1u); }", 3, 5)
        == 1
    )
    assert (
        run(b"uint64_t f(uint64_t a, uint64_t b) { return (a & 1u) && (b & 1u); }", 2, 5)
        == 0
    )
    # the address-of stays the prefix: &x is the slot's address
    assert parse(b"uint64_t f(uint64_t *out) { *out = 1; return 0; }") is not None

    # the word store through a u64 pointer param: out[i] = v writes
    # the full u64; a byte pointee (uint8_t) keeps the byte law
    def bridge(_slot: int, *args: int) -> int:
        return 0

    word_store = (
        b"uint64_t f(uint64_t *out, uint64_t i, uint64_t v) { out[i] = v; return 0; }"
    )
    code = emit(word_store, arch_x86_64, bridge)
    assert code is not None, "the word store emits"

    # the parse pins the table: the u64 pointer marks the base
    fn = parse(word_store)
    assert fn is not None
    assert fn["params"] == ["out", "i", "v"]

    # field_set's byte pointee keeps the byte-store law (the
    # width follows the pointee, never the star alone)
    byte_store = (
        b"uint64_t f(uint8_t *at, uint64_t width, uint64_t v) {"
        b" uint64_t i = 0; while (i < width) { at[i] = v % 256; v = v / 256;"
        b" i = i + 1; } return v; }"
    )
    code2 = emit(byte_store, arch_x86_64, bridge)
    assert code2 is not None, "the byte store stays the byte law"


def test_round_bx_the_addr_member() -> None:
    """ROUND BX — `&slot.field`: the member's address, the offset
    REGISTERED (the Binary law: no guess bakes), the aarch64 arm
    cross-emits (a plain-local base — the struct-local frame room
    is the aarch64 emitter's own pre-existing cut, probed by the
    member-emit tests), and an unregistered field refuses."""
    text = (
        b"int f(const uint8_t *obj, uint64_t *out) {\n"
        b"    pymergetic_rxf_intrinsic_core_layout_t lay;\n"
        b"    if (g(obj, &lay) != 0) {\n"
        b"        return -1;\n"
        b"    }\n"
        b"    h(&lay.header, out);\n"
        b"    return 0;\n"
        b"}\n"
    )
    fn = parse(text)
    assert fn is not None
    assert fn["members"] == ["header"]

    def bridge(_slot: int, *args: int) -> int:
        return 0

    members = {"header": 0}
    types = {"pymergetic_rxf_intrinsic_core_layout_t": 208}
    code = emit(text, arch_x86_64, bridge, members, types)
    assert code is not None, "the registered member address emits"
    # the aarch64 arm: a plain-local base carries the same node
    plain = b"int f(uint64_t *out) { uint64_t lay; h(&lay.header, out); return 0; }"
    code_a64 = emit(plain, arch_aarch64, bridge, members)
    assert code_a64 is not None, "the aarch64 arm cross-emits"
    # no registry: the honest refusal (the Binary law)
    assert emit(text, arch_x86_64, bridge, None, types) is None
    # wasm32 refuses the address-of-member (the arch's honest cut)
    assert emit(text, arch_wasm32, bridge, members, types) is None


def test_round_bx_wasm32_grows_the_and_arm() -> None:
    """ROUND BX — the missing wasm32 i64.and arm (opcode 0x71):
    && lowers bitwise over the two evaluated answers, and the
    value AND rides the same opcode. The module bytes answer the
    export law (the W2 envelope)."""

    def bridge(_slot: int, *args: int) -> int:
        return 0

    logic = b"uint64_t f(uint64_t a, uint64_t b) { return a > 5 && b > 5; }"
    mask = b"uint64_t f(uint64_t a, uint64_t b) { return a & b; }"
    code = emit(logic, arch_wasm32, bridge)
    assert code is not None and code[:8] == b"\x00asm\x01\x00\x00\x00"
    code2 = emit(mask, arch_wasm32, bridge)
    assert code2 is not None and len(code2) > 8, "the value AND lowers on wasm32"


def test_round3_parse_answers_the_call_table() -> None:
    """The call allots slots (code.md — the alias table): the parse
    names the callees; the emit (without a bridge) refuses a calling
    unit on the python seat — the machine proof of the call rides
    the C seat's bridge."""
    tree = parse(b"uint64_t f(uint64_t x) { return double(inc(x)); }")
    assert isinstance(tree, dict)
    assert tree["name"] == "f"
    # the machine proof of the call stays in the C seat (the bridge)


def test_compile_lays_the_binary() -> None:
    # the smallest band with the mint word
    band = bytearray(4096)
    frontier = 0
    root = make(
        {
            "face": 12,
            "words": [
                (2, CAPS2_IDENTITY_ME, 0),
                (2, CAPS2_INDEX_SIZE, 8),
                (2, CAPS2_INDEX_COUNT, 0),
                (6, CAPS6_BORDER_WEIGHT, 255),
                (6, CAPS6_WORLD_MINT, 5),
                (6, CAPS6_MAGIC_VALUE, 0x216A6230667872),
            ],
            "payload": b"\x00" * (16 * 8),
            "payload_long": True,
        }
    )
    _, frontier = band_write(band, frontier, root)

    # ROUND S6 — THE EMIT READS THE NAME: the compile resolves the
    # arch id to its OBJECT's identity.name; the band carries the
    # named arch object (the seed's 40 is x86_64 — here a leaf of
    # the test's own, id 1 so the mint stays honest)
    arch = make(
        {
            "name": b"x86_64",
            "words": [(2, CAPS2_IDENTITY_ME, 1)],
        }
    )
    _, frontier = band_write(band, frontier, arch)

    compiled = compile(
        band,
        frontier,
        1,  # the named arch object's id — the NAME decides (S6)
        b"uint64_t mul(uint64_t a, uint64_t b) { return a * b; }",
    )
    assert isinstance(compiled, dict)
    assert compiled["binary_id"] == 5  # the mint named it
    assert compiled["code_len"] > 0

    # the payload runs: the doors read it back — measure the
    # Binary's length, len_get its payload, bytes_get the code
    from pymergetic.rxf.intrinsic.core import bytes_get as core_bytes_get
    from pymergetic.rxf.intrinsic.core import len_get, len_payload, measure

    binary_len = measure(band, compiled["binary_off"])
    assert binary_len is not None
    payload_len = len_get(band, compiled["binary_off"], len_payload)
    assert payload_len == compiled["code_len"]
    code = core_bytes_get(band, compiled["binary_off"], 0)  # 0 = payload
    assert isinstance(code, bytes) and len(code) == compiled["code_len"]

    # the machine proof of the laid Binary
    assert run_emitted(code, 6, 7) == 42

    # refused: the broken text
    assert compile(band, compiled["frontier"], 1, b"uint64_t ( {") is None

    # refused (S6): an arch id whose object carries an UNKNOWN
    # name — the refusal names the word
    odd = make(
        {
            "name": b"mips64",
            "words": [(2, CAPS2_IDENTITY_ME, 7)],
        }
    )
    _, frontier = band_write(band, frontier, odd)
    assert compile(band, frontier, 7, b"uint64_t f(uint64_t a) { return a; }") is None
