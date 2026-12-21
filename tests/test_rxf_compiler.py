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
    arch refuses."""
    assert emit(b"uint64_t f(uint64_t a) { return a; }", arch_x86_64) is not None
    assert emit(b"uint64_t f(uint64_t a) { return a; }", arch_aarch64) is not None
    assert emit(b"uint64_t f(uint64_t a) { return a; }", arch_wasm32) is not None
    assert emit(b"uint64_t f(uint64_t a) { return a; }", 99) is None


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

    compiled = compile(
        band,
        frontier,
        arch_x86_64,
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
    assert compile(band, compiled["frontier"], arch_x86_64, b"uint64_t ( {") is None
