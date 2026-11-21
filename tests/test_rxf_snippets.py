"""The snippets of the object library: single C functions that are also machine code.

object/snippets.c wraps the functions of the library. Built freestanding, one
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
import mmap
import platform
import random
import re
import shutil
import subprocess
import sys
from collections.abc import Callable
from pathlib import Path
from typing import Any

import pytest

from tests import rxf_model as model

HERE = Path(__file__).resolve().parent
SRC = HERE.parent / "src"
SNIPPETS = SRC / "pymergetic" / "rxf" / "object" / "snippets.c"

CAN_RUN = sys.platform == "linux" and platform.machine() == "x86_64"

FLAGS = [
    "-std=c11",
    "-ffreestanding",
    "-fno-builtin",
    "-fno-stack-protector",
    "-fno-jump-tables",
    "-fno-asynchronous-unwind-tables",
    "-fno-unwind-tables",
    "-fcf-protection=none",
    "-fno-pic",
    "-fno-plt",
    "-ffunction-sections",
    "-Wall",
    "-Wextra",
    "-Werror",
    "-Wconversion",
    "-Wshadow",
    # no vector registers: a vectorised loop brings constants in a data section
    *(["-mgeneral-regs-only"] if platform.machine() in ("x86_64", "aarch64") else []),
]
# a switch can become a table of data, and neighbouring byte operations can be merged into one
# operation with a constant from memory: both compilers are told not to
EXTRA = {
    "gcc": [
        "-fno-tree-switch-conversion",
        "-fno-tree-vectorize",
        "-fno-tree-slp-vectorize",
    ],
    "clang": ["-fno-vectorize", "-fno-slp-vectorize"],
}
CONFIGS = [
    (compiler, optimisation)
    for compiler in ("gcc", "clang")
    if shutil.which(compiler)
    for optimisation in ("-O0", "-Os", "-O2", "-O3")
]
BINUTILS = all(shutil.which(tool) for tool in ("readelf", "objcopy", "size"))

# the sections of an object file that are no code and no data of the program
IGNORED = {
    ".comment",
    ".llvm_addrsig",
    ".symtab",
    ".strtab",
    ".shstrtab",
    ".note.GNU-stack",
    ".note.gnu.property",
}

PREFIX = "pymergetic_rxf_snippet_"
ABI = {
    # name: (return type, argument types)
    "caps_at": (ctypes.c_void_p, (ctypes.c_void_p, ctypes.c_uint)),
    "caps_add_at": (ctypes.c_void_p, (ctypes.c_void_p, ctypes.c_uint)),
    "caps_2": (ctypes.c_void_p, (ctypes.c_void_p,)),
    "caps_bytes": (ctypes.c_uint, (ctypes.c_void_p,)),
    "place": (ctypes.c_void_p, (ctypes.c_void_p,)),
    "exists": (ctypes.c_int, (ctypes.c_void_p,)),
    "words_mask": (ctypes.c_uint32, (ctypes.c_void_p,)),
    "layout": (
        ctypes.c_int32,
        (ctypes.c_void_p, ctypes.c_uint64, ctypes.c_int64, ctypes.c_void_p),
    ),
    "word_offset": (ctypes.c_uint64, (ctypes.c_void_p, ctypes.c_uint)),
    "word_set": (
        ctypes.c_int32,
        (ctypes.c_void_p, ctypes.c_void_p, ctypes.c_uint, ctypes.c_uint64),
    ),
    "type_set": (ctypes.c_int32, (ctypes.c_void_p, ctypes.c_void_p, ctypes.c_uint64)),
    "form_init": (None, (ctypes.c_void_p,)),
    "form_bits": (None, (ctypes.c_void_p, ctypes.c_uint, ctypes.c_uint)),
    "form_word": (None, (ctypes.c_void_p, ctypes.c_uint)),
    "form_type": (None, (ctypes.c_void_p, ctypes.c_uint64)),
    "form_payload": (None, (ctypes.c_void_p, ctypes.c_uint64, ctypes.c_int64)),
    "form_name": (None, (ctypes.c_void_p, ctypes.c_uint8)),
    "form_context": (None, (ctypes.c_void_p, ctypes.c_uint8)),
    "form_size": (ctypes.c_int32, (ctypes.c_void_p, ctypes.c_void_p)),
    "form_make": (
        ctypes.c_int32,
        (ctypes.c_void_p, ctypes.c_uint64, ctypes.c_void_p, ctypes.c_void_p),
    ),
}
FUNCTIONS = list(ABI)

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


class Form(ctypes.Structure):
    """pymergetic_rxf_form_t (object/form.h)."""

    _fields_ = [
        ("caps", ctypes.c_uint8 * 8),
        ("type", ctypes.c_uint64),
        ("payload_len", ctypes.c_uint64),
        ("fixed", ctypes.c_int64),
        ("name_len", ctypes.c_uint8),
        ("context_len", ctypes.c_uint8),
    ]


class Layout(ctypes.Structure):
    """pymergetic_rxf_object_layout_t (object/layout.h)."""

    _fields_ = [
        ("type", ctypes.c_uint64),
        ("payload_len", ctypes.c_uint64),
        ("words_at", ctypes.c_uint64),
        ("context_at", ctypes.c_uint64),
        ("payload_at", ctypes.c_uint64),
        ("name_at", ctypes.c_uint64),
        ("size", ctypes.c_uint64),
        ("words_mask", ctypes.c_uint32),
        ("caps_len", ctypes.c_uint8),
        ("type_width", ctypes.c_uint8),
        ("payload_width", ctypes.c_uint8),
        ("name_len", ctypes.c_uint8),
        ("context_len", ctypes.c_uint8),
        ("has_payload", ctypes.c_uint8),
        ("has_name", ctypes.c_uint8),
        ("has_context", ctypes.c_uint8),
    ]


def test_the_mirrors_have_the_size_the_headers_assert() -> None:
    assert ctypes.sizeof(Form) == 40  # pymergetic_rxf_form_is_40_bytes
    assert ctypes.sizeof(Layout) == 72  # pymergetic_rxf_object_layout_is_72_bytes


def build(compiler: str, optimisation: str, out: Path) -> Path:
    obj = out / f"snippets-{compiler}{optimisation}.o"
    done = subprocess.run(
        [
            compiler,
            *FLAGS,
            *EXTRA[compiler],
            optimisation,
            f"-I{SRC}",
            "-c",
            str(SNIPPETS),
            "-o",
            str(obj),
        ],
        capture_output=True,
        text=True,
        check=False,
    )
    assert done.returncode == 0, done.stderr
    return obj


def sections(obj: Path) -> dict[str, int]:
    """Name and size of every section of the object file that holds bytes."""
    text = subprocess.run(
        ["size", "-A", str(obj)], capture_output=True, text=True, check=True
    ).stdout
    found: dict[str, int] = {}
    for line in text.splitlines():
        match = re.match(r"^(\.\S+)\s+(\d+)\s+\d+\s*$", line)
        if match and int(match.group(2)) > 0 and match.group(1) not in IGNORED:
            found[match.group(1)] = int(match.group(2))
    return found


def blob(obj: Path, function: str, out: Path) -> bytes:
    """The machine code of one snippet: its section, as flat bytes."""
    flat = out / f"{function}.bin"
    subprocess.run(
        [
            "objcopy",
            "-O",
            "binary",
            f"--only-section=.text.{PREFIX}{function}",
            str(obj),
            str(flat),
        ],
        capture_output=True,
        text=True,
        check=True,
    )
    return flat.read_bytes()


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


_KEEP: list[Any] = []  # the executable pages live as long as the process


class Machine:
    """Machine code in an executable page, callable as a C function."""

    def __init__(self, code: bytes, restype: Any, *argtypes: Any) -> None:
        page = mmap.mmap(
            -1,
            max(len(code), 1),
            prot=mmap.PROT_READ | mmap.PROT_WRITE | mmap.PROT_EXEC,
        )
        page.write(code)
        anchor = ctypes.c_char.from_buffer(page)
        self.call: Callable[..., Any] = ctypes.CFUNCTYPE(restype, *argtypes)(
            ctypes.addressof(anchor)
        )
        _KEEP.extend([page, anchor, self.call])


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
    if not gate & 1 or not 1 <= n <= 7 or not gate & (1 << n):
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
            assert door["caps_bytes"](base) == popcount(gate)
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
    for subset in range(128):  # bit k-1: caps byte k is named
        named = [n for n in range(1, 8) if subset & (1 << (n - 1))]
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
            for n in range(1, 8):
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
        door["form_word"](address(form), model.WORD_NAMES.index(name))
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
                "words": {name: model.WORD_NAMES.index(name) + 1 for name in present},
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
            mask = sum(1 << model.WORD_NAMES.index(name) for name in present)
            assert layout.words_mask == mask == door["words_mask"](address(buffer))
            for role, name in enumerate(model.WORD_NAMES):
                if name in present:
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
            assert door["word_offset"](address(layout), 21) == 0  # there is no role 21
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
