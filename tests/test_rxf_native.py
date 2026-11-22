"""Native code in the band: the snippets as intrinsics, run from the band they stand in.

The blobs are built by `tools/snippet_blobs.py` (flat machine code, no relocation), `native.fill` puts them into a
band as objects of a machine type that inherits `intrinsic`, and `native.load` runs them from copies of their
bytes. The strongest proof is the last one: the `layout` function that stands in the band reads the very objects
of that band, and answers what the library and the views of the arena answer.
"""

from __future__ import annotations

import ctypes
from collections.abc import Callable
from typing import Any

import build_ext
import pytest
import snippet_blobs
from snippet_blobs import BINUTILS, CONFIGS

build_ext.build()

from pymergetic.rxf import (
    Arena,
    ObjectError,
    analyst,
    bootstrap,
    ids,
    native,
)
from tests.rxf_mirrors import Layout

pytestmark = pytest.mark.skipif(
    not CONFIGS or not BINUTILS, reason="no C compiler or no binutils"
)

CAN_RUN = native.can_run()


@pytest.fixture(scope="module", params=CONFIGS, ids=[f"{c}{o}" for c, o in CONFIGS])
def blobs(
    request: pytest.FixtureRequest, tmp_path_factory: pytest.TempPathFactory
) -> dict[str, bytes]:
    compiler, optimisation = request.param
    out = tmp_path_factory.mktemp(f"native-{compiler}{optimisation}")
    return snippet_blobs.blobs(snippet_blobs.build(compiler, optimisation, out), out)


def filled(blobs: dict[str, bytes], **more: Any) -> Arena:
    arena = bootstrap.new_arena(1 << 18, **more)
    native.fill(arena, blobs)
    return arena


def test_the_blobs_are_every_function_of_the_library(blobs: dict[str, bytes]) -> None:
    assert set(blobs) == set(
        native.ABI
    )  # a function that is built has its C signature, and the other way round
    assert all(code for code in blobs.values())


def test_the_native_code_is_a_module_a_type_and_an_intrinsic_per_function(
    blobs: dict[str, bytes],
) -> None:
    arena = bootstrap.new_arena(1 << 18)
    made = native.fill(arena, blobs)
    assert list(made) == list(blobs)
    # the module native under rxf, the machine below it, and the type of its code in the machine
    module = arena.find(ids.RXF, "native")
    assert module is not None
    machine = native.holder(arena)
    assert arena.find(module, "x86_64") == machine
    kind = arena.find(machine, native.KIND)
    assert kind is not None
    kind_view = arena.object(kind)
    assert kind_view is not None and kind_view.context == [1, ids.INTRINSIC]
    # every function is an instance of the machine type, its payload the bytes of the blob
    for name, code in blobs.items():
        view = arena.object(made[name])
        assert view is not None
        assert (view.type, view.name, view.payload) == (kind, name.encode(), code)
        assert native.code(arena, name) == code
    assert native.names(arena) == list(blobs)
    assert analyst.check(arena) == []


def test_the_native_step_takes_the_next_ids_behind_the_schema(
    blobs: dict[str, bytes],
) -> None:
    arena = bootstrap.new_arena(1 << 18)
    mint = arena.mint
    made = native.fill(arena, blobs)
    # module, machine and its type, then the functions in the order of the blobs
    assert list(made.values()) == list(range(mint + 3, mint + 3 + len(blobs)))


def test_the_native_code_has_the_weight_of_the_core_and_stands_in_its_section(
    blobs: dict[str, bytes],
) -> None:
    arena = bootstrap.new_arena(1 << 18)
    made = native.fill(arena, blobs)
    core = arena.locate(ids.CORE)
    assert core is not None
    module = arena.find(ids.RXF, native.NATIVE)
    assert module is not None
    for id_ in (module, native.holder(arena), *made.values()):
        view = arena.object(id_)
        assert view is not None and view.word("alloc_weight") == 8000
        at = arena.locate(id_)
        assert (
            at is not None and at < core
        )  # in the section that `core` ends, which grew for it
    assert analyst.check(arena) == []


def test_a_maker_can_place_the_native_code_in_another_section_or_nowhere(
    blobs: dict[str, bytes],
) -> None:
    arena = bootstrap.new_arena(1 << 18)
    placed = native.fill(arena, blobs, "x86_64", weight=4000)  # `original`
    original, core = arena.locate(ids.ORIGINAL), arena.locate(ids.CORE)
    assert original is not None and core is not None
    for id_ in placed.values():
        at = arena.locate(id_)
        assert at is not None and core < at < original
    loose = bootstrap.new_arena(1 << 18)
    unplaced = native.fill(loose, blobs, weight=None)  # no weight: the end of the band
    for id_ in unplaced.values():
        view = loose.object(id_)
        at = loose.locate(id_)
        assert view is not None and view.word("alloc_weight") is None
        assert at is not None and at > (loose.locate(ids.TEMP) or 0)
    assert analyst.check(arena) == [] and analyst.check(loose) == []


def test_what_stands_in_the_native_code_cannot_be_released_from_under_it(
    blobs: dict[str, bytes],
) -> None:
    arena = filled(blobs)
    kind = arena.find(native.holder(arena), native.KIND)
    assert kind is not None
    before = arena.bytes()
    for victim in (kind, ids.INTRINSIC, native.holder(arena)):
        with pytest.raises(ObjectError, match="invalid"):
            arena.release(victim)
    assert arena.bytes() == before
    # a function itself is a leaf: it can go, and its room is a hole
    name = next(iter(blobs))
    found = arena.find(native.holder(arena), name)
    assert found is not None
    arena.release(found)
    assert name not in native.names(arena)
    assert analyst.check(arena) == []


def test_a_machine_is_filled_once_and_another_one_can_be_carried(
    blobs: dict[str, bytes],
) -> None:
    arena = filled(blobs)
    with pytest.raises(ValueError, match="already"):
        native.fill(arena, blobs)
    # code for a machine that this host cannot run is carried all the same
    native.fill(arena, {"nothing": b"\x00" * 8}, machine="riscv64")
    assert native.names(arena, "riscv64") == ["nothing"]
    assert native.names(arena) == list(blobs)
    assert analyst.check(arena) == []
    with pytest.raises(NotImplementedError):
        native.load(arena, "riscv64")
    with pytest.raises(KeyError):
        native.holder(arena, "mips")
    with pytest.raises(KeyError):
        native.code(arena, "no such function")


def test_an_arena_without_native_code_says_so() -> None:
    arena = bootstrap.new_arena(1 << 14)
    with pytest.raises(KeyError):
        native.holder(arena)


def test_the_native_code_survives_the_bytes_of_the_arena(
    blobs: dict[str, bytes],
) -> None:
    arena = filled(blobs)
    again = Arena.from_bytes(arena.bytes(), arena.capacity)
    assert analyst.check(again) == []
    assert [native.code(again, name) for name in blobs] == list(blobs.values())


@pytest.mark.skipif(not CAN_RUN, reason="the bytes are x86_64 Linux code")
def test_the_intrinsic_in_the_band_reads_the_objects_of_the_band(
    blobs: dict[str, bytes],
) -> None:
    """`layout` runs from the band and answers for every object of the band what the views answer."""
    arena = filled(blobs)
    functions: dict[str, Callable[..., Any]] = native.load(arena)
    assert set(functions) == set(native.ABI)
    raw = ctypes.create_string_buffer(arena.bytes(), arena.frontier)
    base = ctypes.addressof(raw)
    looked_at = 0
    for view in arena.objects():
        fixed = -1
        if view.type is not None:
            given = arena.fixed_length(view.type)
            fixed = -1 if given is None else given
        layout = Layout()
        status = functions["layout"](
            base + view.at, arena.frontier - view.at, fixed, ctypes.addressof(layout)
        )
        assert status == 0, (view.id, view.at, status)
        assert layout.size == view.size
        assert layout.type == (view.type or 0)
        assert functions["caps_bytes"](base + view.at) == view.gate.bit_count()
        assert bool(functions["exists"](base + view.at)) == bool(view.gate & 1)
        looked_at += 1
    assert looked_at > len(blobs)


@pytest.mark.skipif(not CAN_RUN, reason="the bytes are x86_64 Linux code")
def test_the_intrinsics_of_an_opened_band_run_too(blobs: dict[str, bytes]) -> None:
    arena = filled(blobs)
    again = Arena.from_bytes(arena.bytes(), arena.capacity)
    functions = native.load(again)
    gate = ctypes.create_string_buffer(bytes([0b1010_0111]) + bytes(15), 16)
    assert functions["caps_bytes"](ctypes.addressof(gate)) == 5
