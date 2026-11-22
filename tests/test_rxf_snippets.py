"""The snippets of the object library: single C functions that are also machine code.

object/__impl__.c wraps the functions of the library. Built freestanding, one
function becomes one blob. The tests hold that chain to itself:

- a blob is flat: no relocation, no data section, no leftover helper function,
  so the bytes run at any address - at every optimisation level, because a
  snippet is built into its caller by the compiler, not by its luck
- the bytes, run from an executable page, answer what the same function built
  the usual way answers, and what the model of the format says
  (tests/rxf_model.py, written from the documentation)
"""

from __future__ import annotations

import ctypes
import random
import subprocess
from collections.abc import Callable
from pathlib import Path
from typing import Any

import build_ext
import pytest
import snippet_blobs
from snippet_blobs import BINUTILS, CONFIGS, PREFIX, SNIPPETS, SRC

build_ext.build()

from pymergetic.rxf import native
from tests import rxf_model as model
from tests.rxf_mirrors import Form, Layout

CAN_RUN = native.can_run()
ABI = native.ABI
FUNCTIONS = list(ABI)
Machine = native.Machine
build = snippet_blobs.build
sections = snippet_blobs.sections
blob = snippet_blobs.blob

STATUS = {
    "ok": 0,
    "cut": 1,
    "gate": 2,
    "width": 3,
    "reserved": 4,
    "length": 5,
    "invalid": 6,
    "no_space": 7,
    "missing": 8,
}

pytestmark = pytest.mark.skipif(
    not CONFIGS or not BINUTILS, reason="no C compiler or no binutils"
)


def test_the_mirrors_have_the_size_the_headers_assert() -> None:
    assert ctypes.sizeof(Form) == 48  # pymergetic_rxf_object_form_is_48_bytes
    assert ctypes.sizeof(Layout) == 80  # pymergetic_rxf_object_layout_is_80_bytes


@pytest.fixture(scope="module", params=CONFIGS, ids=[f"{c}{o}" for c, o in CONFIGS])
def built(
    request: pytest.FixtureRequest, tmp_path_factory: pytest.TempPathFactory
) -> tuple[Path, Path]:
    compiler, optimisation = request.param
    out = tmp_path_factory.mktemp(f"snippets-{compiler}{optimisation}")
    return build(compiler, optimisation, out), out


def test_every_snippet_is_flat(built: tuple[Path, Path]) -> None:
    obj, _out = built
    relocations = subprocess.run(
        ["readelf", "-r", "-W", str(obj)], capture_output=True, text=True, check=True
    ).stdout
    assert "no relocations" in relocations, relocations
    held = sections(obj)
    # only the wrappers remain: every helper was built in, nothing is data
    assert set(held) == {f".text.{PREFIX}{name}" for name in FUNCTIONS}, held
    assert all(size > 0 for size in held.values())


# ---- the bytes run -------------------------------------------------------------------------


@pytest.fixture(scope="module")
def host_library(tmp_path_factory: pytest.TempPathFactory) -> ctypes.CDLL:
    """The same snippets built the usual way, as a shared library."""
    compiler = CONFIGS[0][0]
    out = tmp_path_factory.mktemp("host")
    library = out / "libsnippets.so"
    done = subprocess.run(
        [
            compiler,
            "-std=c11",
            "-O2",
            "-fPIC",
            "-shared",
            f"-I{SRC}",
            str(SNIPPETS),
            "-o",
            str(library),
        ],
        capture_output=True,
        text=True,
        check=False,
    )
    assert done.returncode == 0, done.stderr
    lib = ctypes.CDLL(str(library))
    for name, (restype, argtypes) in ABI.items():
        function = getattr(lib, PREFIX + name)
        function.restype = restype
        function.argtypes = argtypes
    return lib


@pytest.fixture(scope="module")
def machines(built: tuple[Path, Path]) -> dict[str, Callable[..., Any]]:
    obj, out = built
    return {
        name: Machine(blob(obj, name, out), ABI[name][0], *ABI[name][1]).call
        for name in FUNCTIONS
    }


@pytest.fixture(scope="module")
def host(host_library: ctypes.CDLL) -> dict[str, Callable[..., Any]]:
    return {name: getattr(host_library, PREFIX + name) for name in FUNCTIONS}


def popcount(value: int) -> int:
    return value.bit_count()


def model_caps_at(gate: int, n: int) -> int:
    """The law of the format: caps byte n lies behind byte 0 and the smaller named caps bytes."""
    if not gate & 1 or not 1 <= n <= 5 or not gate & (1 << n):
        return 0
    return 1 + popcount(gate & ((1 << n) - 1) & ~1)


def offset(base: int, pointer: int | None) -> int:
    return 0 if not pointer else pointer - base


pytestmark_run = pytest.mark.skipif(
    not CAN_RUN, reason="the bytes are x86_64 Linux code"
)


@pytestmark_run
def test_caps_at_answers_the_law_for_every_gate(
    machines: dict[str, Callable[..., Any]], host: dict[str, Callable[..., Any]]
) -> None:
    for gate in range(256):
        buffer = ctypes.create_string_buffer(
            bytes([gate]) + bytes(range(0xB1, 0xB8)) + bytes(8), 16
        )
        base = ctypes.addressof(buffer)
        for n in range(9):
            expected = model_caps_at(gate, n)
            by_bytes = offset(base, machines["caps_at"](base, n))
            by_library = offset(base, host["caps_at"](base, n))
            assert by_bytes == by_library == expected, (
                gate,
                n,
                by_bytes,
                by_library,
                expected,
            )
    assert not machines["caps_at"](None, 3)  # no object, no caps byte


@pytestmark_run
def test_caps_2_is_the_typed_caps_at(
    machines: dict[str, Callable[..., Any]], host: dict[str, Callable[..., Any]]
) -> None:
    for gate in range(256):
        buffer = ctypes.create_string_buffer(bytes([gate]) + bytes(15), 16)
        base = ctypes.addressof(buffer)
        expected = model_caps_at(gate, 2)
        assert offset(base, machines["caps_2"](base)) == expected
        assert offset(base, host["caps_2"](base)) == expected


@pytestmark_run
def test_caps_bytes_exists_and_place(
    machines: dict[str, Callable[..., Any]], host: dict[str, Callable[..., Any]]
) -> None:
    for gate in range(256):
        buffer = ctypes.create_string_buffer(bytes([gate]) + bytes(15), 16)
        base = ctypes.addressof(buffer)
        for door in (machines, host):
            # byte 0, the caps bytes the gate names (the lock and the extension bit name none), and the chain: the
            # bytes behind the gate are zero here, so a chain is one byte long (that byte has no "more")
            assert door["caps_bytes"](base) == popcount(gate & 0x3F) + (
                1 if gate & 0x81 == 0x81 else 0
            )
            assert bool(door["exists"](base)) == bool(gate & 1)
    assert not machines["exists"](None)
    for run in (machines["place"], host["place"]):
        buffer = ctypes.create_string_buffer(b"\xee" * 16, 16)
        base = ctypes.addressof(buffer)
        assert run(base) == base
        assert bytes(buffer.raw) == b"\x01" + b"\xee" * 15  # only the gate is written


@pytestmark_run
def test_caps_add_at_builds_what_the_law_says(
    machines: dict[str, Callable[..., Any]], host: dict[str, Callable[..., Any]]
) -> None:
    for subset in range(32):  # bit k-1: caps byte k is named
        named = [n for n in range(1, 6) if subset & (1 << (n - 1))]
        gate = 1 + sum(1 << n for n in named)
        results: list[bytes] = []
        for door in (machines, host):
            buffer = ctypes.create_string_buffer(b"\xee" * 16, 16)
            base = ctypes.addressof(buffer)
            door["place"](base)
            for n in named:
                where = door["caps_add_at"](base, n)
                assert where, (subset, n)
                assert offset(base, where) == model_caps_at(gate, n)
            for n in range(1, 6):
                if (
                    subset >> (n - 1)
                ) != 0:  # itself or a greater one is named: the bytes would move
                    assert not door["caps_add_at"](base, n), (subset, n)
            results.append(bytes(buffer.raw))
        # the gate, the new caps bytes zeroed, the rest untouched
        expected = bytes([gate]) + bytes(len(named)) + b"\xee" * (15 - len(named))
        assert results[0] == results[1] == expected, (subset, results, expected)


# ---- the layout, the form, make --------------------------------------------------------------


def address(thing: Any) -> int:
    return ctypes.addressof(thing)


def fixed_arg(shape: dict[str, Any]) -> int:
    """The payload length the type of a shape gives, as the doors take it: -1 for none."""
    fixed = model.fixed_for(shape)
    return -1 if fixed is None else fixed


def form_of(door: dict[str, Callable[..., Any]], shape: dict[str, Any]) -> Form:
    """A form for a shape, built with the builders of one implementation."""
    form = Form()
    door["form_init"](address(form))
    for name in shape.get("words", {}):
        door["form_word"](address(form), model.ALL_NAMES.index(name))
    if shape.get("type") is not None:
        door["form_type"](address(form), shape["type"])
    if shape.get("payload") is not None:
        door["form_payload"](address(form), len(shape["payload"]), fixed_arg(shape))
    if shape.get("name") is not None:
        door["form_name"](address(form), len(shape["name"]))
    if shape.get("context") is not None:
        door["form_context"](address(form), len(shape["context"]))
    return form


def zeroed(shape: dict[str, Any]) -> dict[str, Any]:
    """The shape with every value 0: what `make` leaves behind the prefix."""
    out: dict[str, Any] = {}
    if shape.get("type") is not None:
        out["type"] = shape["type"]
    if shape.get("name") is not None:
        out["name"] = bytes(len(shape["name"]))
    if shape.get("payload") is not None:
        out["payload"] = bytes(len(shape["payload"]))
    if shape.get("context") is not None:
        out["context"] = [0] * len(shape["context"])
    if shape.get("words"):
        out["words"] = dict.fromkeys(shape["words"], 0)
    return out


@pytestmark_run
@pytest.mark.parametrize("seed", range(3))
def test_the_form_makes_the_object_the_model_says(
    machines: dict[str, Callable[..., Any]],
    host: dict[str, Callable[..., Any]],
    seed: int,
) -> None:
    rng = random.Random(seed)
    for _ in range(60):
        shape = model.random_shape(rng)
        expected = model.encode(zeroed(shape))
        forms: list[Form] = []
        for door in (machines, host):
            form = form_of(door, shape)
            forms.append(form)
            size = ctypes.c_uint64()
            assert door["form_size"](address(form), address(size)) == STATUS["ok"]
            assert size.value == len(expected)
            # the room has to be enough: one byte less is refused, and nothing is written
            canary = ctypes.create_string_buffer(
                b"\xee" * (len(expected) + 8), len(expected) + 8
            )
            made = ctypes.c_uint64()
            assert (
                door["form_make"](
                    address(canary), len(expected) - 1, address(form), address(made)
                )
                == STATUS["no_space"]
            )
            assert bytes(canary.raw) == b"\xee" * (len(expected) + 8)
            assert (
                door["form_make"](
                    address(canary), len(expected), address(form), address(made)
                )
                == STATUS["ok"]
            )
            assert made.value == len(expected)
            assert bytes(canary.raw[: len(expected)]) == expected
            assert (
                bytes(canary.raw[len(expected) :]) == b"\xee" * 8
            )  # nothing behind the object

            layout = Layout()
            assert (
                door["layout"](
                    address(canary), len(expected), fixed_arg(shape), address(layout)
                )
                == STATUS["ok"]
            )
            assert layout.size == len(expected)
            assert layout.type == (shape.get("type") or 0)
            assert layout.has_name == (shape.get("name") is not None)
            assert layout.name_len == len(shape.get("name") or b"")
            assert layout.has_context == (shape.get("context") is not None)
            assert layout.context_len == len(shape.get("context") or [])
            assert layout.has_payload == (shape.get("payload") is not None)
            assert layout.payload_len == len(shape.get("payload") or b"")
            # one byte of room less than the object: it is cut, whatever is asked
            assert (
                door["layout"](
                    address(canary),
                    len(expected) - 1,
                    fixed_arg(shape),
                    address(layout),
                )
                == STATUS["cut"]
            )
        # the builders of the bytes and of the library build the same form
        assert bytes(forms[0]) == bytes(forms[1])


@pytestmark_run
@pytest.mark.parametrize("seed", range(3))
def test_the_words_lie_where_the_model_puts_them(
    machines: dict[str, Callable[..., Any]],
    host: dict[str, Callable[..., Any]],
    seed: int,
) -> None:
    rng = random.Random(100 + seed)
    for _ in range(60):
        shape = model.random_shape(rng)
        present = list(shape.get("words", {}))
        expected = model.encode(
            {
                **zeroed(shape),
                "words": {name: model.ALL_NAMES.index(name) + 1 for name in present},
            }
        )
        for door in (machines, host):
            form = form_of(door, shape)
            buffer = ctypes.create_string_buffer(len(expected))
            made = ctypes.c_uint64()
            assert (
                door["form_make"](
                    address(buffer), len(expected), address(form), address(made)
                )
                == STATUS["ok"]
            )
            layout = Layout()
            assert (
                door["layout"](
                    address(buffer), len(expected), fixed_arg(shape), address(layout)
                )
                == STATUS["ok"]
            )
            # the weight is a byte of the prefix and no word: it is no bit of the mask, and has its own door
            mask = sum(
                1 << model.ALL_NAMES.index(name)
                for name in present
                if name != "alloc_weight"
            )
            assert layout.words_mask == mask == door["words_mask"](address(buffer))
            assert bool(layout.has_weight) == ("alloc_weight" in present)
            for role, name in enumerate(model.ALL_NAMES):
                if name == "alloc_weight":
                    assert door["word_offset"](address(layout), role) == 0
                    assert (
                        door["word_set"](address(buffer), address(layout), role, 7)
                        == STATUS["missing"]
                    )
                    if name in present:
                        assert (
                            door["weight_set"](
                                address(buffer), address(layout), role + 1
                            )
                            == STATUS["ok"]
                        )
                        assert (
                            door["weight_set"](address(buffer), address(layout), 256)
                            == STATUS["invalid"]
                        )
                    else:
                        assert (
                            door["weight_set"](address(buffer), address(layout), 7)
                            == STATUS["missing"]
                        )
                elif name in present:
                    assert (
                        door["word_set"](
                            address(buffer), address(layout), role, role + 1
                        )
                        == STATUS["ok"]
                    )
                    assert door["word_offset"](address(layout), role) != 0
                else:
                    assert (
                        door["word_set"](address(buffer), address(layout), role, 7)
                        == STATUS["missing"]
                    )
                    assert door["word_offset"](address(layout), role) == 0
            assert door["word_offset"](address(layout), 63) == 0  # there is no role 63
            assert bytes(buffer.raw) == expected


@pytestmark_run
def test_the_type_is_set_inside_its_width(
    machines: dict[str, Callable[..., Any]], host: dict[str, Callable[..., Any]]
) -> None:
    for door in (machines, host):
        shape = {"type": 5, "name": b"x"}
        form = form_of(door, shape)
        buffer = ctypes.create_string_buffer(64)
        made = ctypes.c_uint64()
        assert (
            door["form_make"](address(buffer), 64, address(form), address(made))
            == STATUS["ok"]
        )
        layout = Layout()
        assert door["layout"](address(buffer), 64, -1, address(layout)) == STATUS["ok"]
        assert door["type_set"](address(buffer), address(layout), 255) == STATUS["ok"]
        assert (
            door["type_set"](address(buffer), address(layout), 256) == STATUS["invalid"]
        )  # one byte wide
        assert door["layout"](address(buffer), 64, -1, address(layout)) == STATUS["ok"]
        assert layout.type == 255
        # an object without a type has no width to set
        bare = form_of(door, {"name": b"x"})
        door["form_make"](address(buffer), 64, address(bare), address(made))
        door["layout"](address(buffer), 64, -1, address(layout))
        assert (
            door["type_set"](address(buffer), address(layout), 1) == STATUS["invalid"]
        )


@pytestmark_run
def test_the_length_a_type_gives_is_asked_for_not_looked_up(
    machines: dict[str, Callable[..., Any]], host: dict[str, Callable[..., Any]]
) -> None:
    """A value of a type that measures its payload: the reader is told the length, or it answers `length`."""
    for door in (machines, host):
        shape = {"type": 9, "payload": b"\x07"}  # a u8
        form = form_of(door, shape)
        buffer = ctypes.create_string_buffer(16)
        made = ctypes.c_uint64()
        assert (
            door["form_make"](address(buffer), 16, address(form), address(made))
            == STATUS["ok"]
        )
        layout = Layout()
        # nobody said what the type gives: the answer is `length`, with the type for the caller to look up
        assert (
            door["layout"](address(buffer), 16, -1, address(layout)) == STATUS["length"]
        )
        assert layout.type == 9
        assert door["layout"](address(buffer), 16, 1, address(layout)) == STATUS["ok"]
        assert (layout.payload_len, layout.payload_width) == (1, 0)
        assert layout.size == 8


@pytestmark_run
def test_the_form_refuses_what_contradicts_itself(
    machines: dict[str, Callable[..., Any]], host: dict[str, Callable[..., Any]]
) -> None:
    for door in (machines, host):
        size = ctypes.c_uint64()

        # a name length without the name bit, a context length without its bit, a payload without its bit
        for field, value in (("name_len", 3), ("context_len", 3), ("payload_len", 3)):
            form = Form()
            door["form_init"](address(form))
            setattr(form, field, value)
            assert (
                door["form_size"](address(form), address(size)) == STATUS["invalid"]
            ), field

        # a payload the type measures, of another length than it measures
        form = Form()
        door["form_init"](address(form))
        door["form_type"](address(form), 9)  # u8
        form.caps[1] |= 0x10
        form.payload_len = 3
        form.fixed = 1  # it measures 1
        assert door["form_size"](address(form), address(size)) == STATUS["invalid"]

        # a payload that nothing measures: no width, and a type that gives no length
        form = Form()
        door["form_init"](address(form))
        door["form_type"](address(form), 5)
        form.caps[1] |= 0x10
        assert door["form_size"](address(form), address(size)) == STATUS["length"]

        # a type that does not fit its width, two width bits at once
        form = Form()
        door["form_init"](address(form))
        door["form_type"](address(form), 5)
        form.type = 300
        assert door["form_size"](address(form), address(size)) == STATUS["invalid"]
        form.caps[1] |= 0x03
        assert door["form_size"](address(form), address(size)) == STATUS["width"]

        # a payload so long that no arena could hold it
        form = Form()
        door["form_init"](address(form))
        door["form_payload"](address(form), 2**64 - 1, -1)
        assert door["form_size"](address(form), address(size)) == STATUS["no_space"]


@pytestmark_run
def test_byte_0_of_the_form_is_the_gate(
    machines: dict[str, Callable[..., Any]], host: dict[str, Callable[..., Any]]
) -> None:
    for door in (machines, host):
        size = ctypes.c_uint64()

        # an empty form is the gate with the anchor: an object of 8 bytes
        form = Form()
        door["form_init"](address(form))
        assert form.caps[0] == 0x01
        assert door["form_size"](address(form), address(size)) == STATUS["ok"]
        assert size.value == 8

        # the builders name the byte they set a bit in
        door["form_bits"](address(form), 4, 0x01)
        assert (form.caps[0], form.caps[4]) == (0x11, 0x01)
        door["form_word"](address(form), model.WORD_NAMES.index("ring_parent"))
        assert form.caps[0] == 0x13  # byte 1 is named now as well

        # a byte named and left empty is written as it is, and the reader accepts it
        named = Form()
        door["form_init"](address(named))
        named.caps[0] |= 0x10
        assert door["form_size"](address(named), address(size)) == STATUS["ok"]
        buffer = ctypes.create_string_buffer(size.value)
        made = ctypes.c_uint64()
        assert (
            door["form_make"](
                address(buffer), size.value, address(named), address(made)
            )
            == STATUS["ok"]
        )
        assert bytes(buffer.raw[:2]) == b"\x11\x00"
        layout = Layout()
        assert (
            door["layout"](address(buffer), size.value, -1, address(layout))
            == STATUS["ok"]
        )
        assert layout.caps_len == 2

        # a bit in a byte the gate does not name contradicts the form
        stray = Form()
        door["form_init"](address(stray))
        stray.caps[2] = 0x01
        assert door["form_size"](address(stray), address(size)) == STATUS["invalid"]

        # the lock is no part of a form, and the extension chain is the form's to write: bits there contradict it
        for caps_index, bit in ((0, 0x40), (0, 0x80), (6, 0x01), (6, 0x80), (12, 0x01)):
            odd = Form()
            door["form_init"](address(odd))
            odd.caps[caps_index] |= bit
            assert (
                door["form_size"](address(odd), address(size)) == STATUS["invalid"]
            ), (caps_index, bit)

        # a word of the extension: the form writes the gate bit and the chain
        wide = Form()
        door["form_init"](address(wide))
        door["form_word"](
            address(wide), 39
        )  # role 39: the fourth extension byte, its bit 2
        assert door["form_size"](address(wide), address(size)) == STATUS["ok"]
        assert (
            size.value == 16
        )  # the gate, four extension bytes, then the grid of 8 for the one word
        buffer = ctypes.create_string_buffer(size.value)
        made = ctypes.c_uint64()
        door["form_make"](address(buffer), size.value, address(wide), address(made))
        assert bytes(buffer.raw[:5]) == bytes(
            [0x81, 0x81, 0x81, 0x81, 0x05]
        )  # gate with the extension bit, the chain

        # without the anchor there is no object
        bare = Form()
        door["form_init"](address(bare))
        bare.caps[0] = 0
        assert door["form_size"](address(bare), address(size)) == STATUS["gate"]

        # a type given twice is the second one, and a payload length given twice is the second one
        again = Form()
        door["form_init"](address(again))
        door["form_type"](address(again), 70000)
        door["form_type"](address(again), 5)
        door["form_payload"](address(again), 300, -1)
        door["form_payload"](address(again), 3, -1)
        assert (again.caps[1] & 0x0F, again.caps[5] & 0x0F) == (1, 1)
