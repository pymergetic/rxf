"""An arena in shared memory, used where it is: no copy, two processes, two languages.

The band is the same bytes in every process that maps the file. These tests attach an arena to memory that
somebody else owns (a buffer, a mapped file), hold it read-only for a reader, and prove the point with a second
process: a python reader and a C program open the arena the writer made without copying it, the writer sees an
object that the C process makes while it is attached, and the laws of the band hold at the end.
"""

from __future__ import annotations

import ctypes
import gc
import shutil
import subprocess
import sys
import uuid
from collections.abc import Iterator
from pathlib import Path

import build_ext
import pytest

build_ext.build()

from pymergetic.rxf import Arena, ObjectError, analyst, bootstrap, ids, shared

HERE = Path(__file__).resolve().parent
SRC = HERE.parent / "src"
COMPILERS = [name for name in ("gcc", "clang") if shutil.which(name)]
CAPACITY = 1 << 16


@pytest.fixture
def segment(tmp_path: Path) -> Iterator[Path]:
    """A path in shared memory when the host has it (`/dev/shm`), else in the temporary directory."""
    root = Path("/dev/shm") if Path("/dev/shm").is_dir() else tmp_path
    path = root / f"rxf-test-{uuid.uuid4().hex}"
    yield path
    path.unlink(missing_ok=True)


def written(path: Path) -> shared.Shared:
    """A shared arena with the bootstrap in it and one object of its own."""
    made = shared.create(path, CAPACITY)
    bootstrap.fill(made.arena)
    bootstrap.fill_image(made.arena)
    bootstrap.fill_schema(made.arena)
    made.arena.make(parent=ids.IMAGE, type=ids.MODULE, name="from_python")
    return made


def lines(arena: Arena) -> list[str]:
    """What `rxf_shared_reader.py` and `shm_tool peek` print for an arena."""
    out = [f"world {arena.frontier} {arena.mint} {arena.hole_count}"]
    for view in arena.objects():
        if view.id is not None:
            name = (view.name or b"").decode()
            out.append(f"{view.id} {view.at} {view.size} {view.type or 0} {name}")
    return out


# ---- memory that is not the arena's own -----------------------------------------------------


def test_an_arena_can_live_in_a_buffer_it_was_given() -> None:
    memory = bytearray(1 << 14)
    arena = Arena.attach(memory, True, True)
    assert (arena.owns_memory, arena.writable, arena.capacity) == (False, True, 1 << 14)
    bootstrap.fill(arena)
    assert analyst.check(arena) == []
    # the arena is the buffer: what it wrote is there, and a byte written into the buffer is read back
    assert bytes(memory[: arena.frontier]) == arena.bytes()
    named = arena.object(ids.TYPES)
    assert named is not None and named.name == b"types"
    spot = bytes(memory).index(b"types")  # the name of the object, in the buffer
    memory[spot + 4] = ord("z")
    assert named.name == b"typez"  # the view reads the buffer, there is no copy of it
    assert Arena(1 << 12).owns_memory


def test_a_buffer_that_holds_an_arena_is_opened_as_it_is() -> None:
    made = bootstrap.new_arena(1 << 14)
    memory = bytearray(made.bytes()) + bytearray((1 << 14) - len(made.bytes()))
    arena = Arena.attach(memory)
    assert lines(arena) == lines(made)
    arena.make(parent=ids.IMAGE, type=ids.MODULE, name="later")
    assert memory[arena.frontier - 8 : arena.frontier] != bytes(
        8
    )  # written into the buffer itself
    assert analyst.check(arena) == []


def test_a_read_only_attach_reads_and_refuses_every_change() -> None:
    made = bootstrap.new_arena(1 << 14)
    memory = bytes(made.bytes()) + bytes((1 << 14) - len(made.bytes()))
    arena = Arena.attach(memory, writable=False)
    assert not arena.writable
    assert lines(arena) == lines(made)
    view = arena.object(ids.TYPES)
    assert view is not None
    before = arena.bytes()
    for attempt in (
        lambda: arena.make(parent=ids.IMAGE, type=ids.MODULE, name="no"),
        lambda: arena.release(ids.TEMP),
        lambda: arena.move(ids.TEMP, ids.TYPES),
        lambda: arena.set_mint(arena.mint + 5),
        lambda: arena.set_fixed_length(ids.BYTES, 3),
        lambda: arena.set_free_ids([]),
        lambda: arena.poke(0, b"x"),
        lambda: view.set_word("alloc_span", 1),
        lambda: view.set_type(5),
    ):
        with pytest.raises(PermissionError, match="read-only"):
            attempt()
    assert arena.bytes() == before
    with pytest.raises(BufferError):
        Arena.attach(memory, writable=True)  # bytes cannot be written


def test_memory_that_is_not_an_arena_is_refused() -> None:
    with pytest.raises(ObjectError):
        Arena.attach(bytearray(1 << 14))  # zeros: no root
    with pytest.raises(ValueError, match="at least the root"):
        Arena.attach(bytearray(64), True, True)
    made = bootstrap.new_arena(1 << 14)
    short = bytearray(made.bytes())[: 1 << 12]
    with pytest.raises(ValueError, match="more room than there is"):
        Arena.attach(short)
    # the memory has to be on a grid of 8
    raw = bytearray(1 << 14)
    start = ctypes.addressof(ctypes.c_char.from_buffer(raw))
    odd = 1 if start % 8 == 0 else 8 - start % 8 + 1
    with pytest.raises(ValueError, match="grid of 8"):
        Arena.attach(memoryview(raw)[odd : odd + 4096], True, True)


# ---- a file two processes map -----------------------------------------------------------------


def test_a_reader_sees_what_the_writer_makes_without_attaching_again(
    segment: Path,
) -> None:
    writer = written(segment)
    reader = shared.attach(segment)
    assert lines(reader.arena) == lines(writer.arena)
    assert not reader.arena.writable and not reader.arena.owns_memory
    # the writer makes more: the reader finds it, nothing was copied, nothing was opened again
    assert reader.arena.find(ids.IMAGE, "later") is None
    made = writer.arena.make(parent=ids.IMAGE, type=ids.MODULE, name="later")
    assert reader.arena.find(ids.IMAGE, "later") == made
    writer.arena.release(made)
    assert reader.arena.find(ids.IMAGE, "later") is None
    assert analyst.check(reader.arena) == []
    with pytest.raises(PermissionError):
        reader.arena.make(parent=ids.IMAGE, type=ids.MODULE, name="no")


def test_a_writer_attached_later_adds_to_the_same_band(segment: Path) -> None:
    first = written(segment)
    second = shared.attach(segment, writable=True)
    made = second.arena.make(parent=ids.IMAGE, type=ids.MODULE, name="from_second")
    assert first.arena.find(ids.IMAGE, "from_second") == made
    assert analyst.check(first.arena) == []


def test_a_second_python_process_lists_the_same_arena(segment: Path) -> None:
    writer = written(segment)
    done = subprocess.run(
        [sys.executable, str(HERE / "rxf_shared_reader.py"), str(segment)],
        capture_output=True,
        text=True,
        check=False,
        env={**__import__("os").environ, "PYTHONPATH": _pythonpath()},
    )
    assert done.returncode == 0, done.stderr
    assert done.stdout.splitlines() == lines(writer.arena)


def _pythonpath() -> str:
    root = HERE.parent
    return ":".join(str(path) for path in (root / "tools", root / "src", root, HERE))


def test_a_file_that_is_not_an_arena_is_refused(segment: Path) -> None:
    segment.write_bytes(bytes(4096))
    with pytest.raises(ObjectError):
        shared.attach(segment)
    with pytest.raises(FileExistsError):
        shared.create(segment, 4096)  # a file is never taken over


def test_the_mapping_stays_while_a_view_is_held(segment: Path) -> None:
    made = written(segment)
    view = made.arena.object(ids.TYPES)
    with pytest.raises(BufferError):
        made.close()  # the view keeps the arena, and the arena the mapping
    del view
    gc.collect()
    made.close()
    with pytest.raises(ValueError, match="closed"):
        _ = made.arena
    made.unlink()
    assert not segment.exists()


# ---- a second language --------------------------------------------------------------------------


@pytest.fixture(
    scope="module",
    params=COMPILERS or [pytest.param("none", marks=pytest.mark.skip("no C compiler"))],
)
def tool(
    request: pytest.FixtureRequest, tmp_path_factory: pytest.TempPathFactory
) -> Path:
    exe = tmp_path_factory.mktemp("shm") / "shm_tool"
    build = subprocess.run(
        [
            request.param, "-std=c11", "-O2", "-g", "-fsanitize=address,undefined",
            "-fno-sanitize-recover=all", "-D_POSIX_C_SOURCE=200809L", "-Wall", "-Wextra",
            "-Werror", "-Wconversion", "-Wshadow", f"-I{SRC}",
            str(HERE / "rxf_c" / "shm_tool.c"),
            str(SRC / "pymergetic" / "rxf" / "arena" / "__impl__.c"), "-o", str(exe),
        ],
        capture_output=True, text=True, check=False,
    )  # fmt: skip
    assert build.returncode == 0, build.stderr
    return exe


def run(tool: Path, *args: str) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        [str(tool), *args], capture_output=True, text=True, check=False
    )


def test_a_c_process_lists_the_arena_python_made(tool: Path, segment: Path) -> None:
    writer = written(segment)
    done = run(tool, "peek", str(segment))
    assert done.returncode == 0, done.stderr
    assert done.stdout.splitlines() == lines(writer.arena)


def test_a_c_process_finds_by_name_in_the_arena_python_made(
    tool: Path, segment: Path
) -> None:
    writer = written(segment)
    wanted = writer.arena.find(ids.IMAGE, "from_python")
    assert wanted is not None
    assert (
        run(tool, "find", str(segment), str(ids.IMAGE), "from_python").stdout
        == f"{wanted}\n"
    )
    assert run(tool, "find", str(segment), str(ids.IMAGE), "nobody").stdout == "none\n"


def test_an_object_that_a_c_process_makes_is_there_for_the_python_writer(
    tool: Path, segment: Path
) -> None:
    writer = written(segment)
    before = len(lines(writer.arena))
    done = run(tool, "make", str(segment), str(ids.IMAGE), str(ids.MODULE), "from_c")
    assert done.returncode == 0, done.stderr
    made = int(done.stdout)
    # the python arena was attached before the C process ran, and finds the object without opening anything
    assert writer.arena.find(ids.IMAGE, "from_c") == made
    view = writer.arena.object(made)
    assert view is not None and (view.type, view.name) == (ids.MODULE, b"from_c")
    assert len(lines(writer.arena)) == before + 1
    assert analyst.check(writer.arena) == []
    # and python goes on in the band that C wrote into
    later = writer.arena.make(parent=ids.IMAGE, type=ids.MODULE, name="after_c")
    assert later == made + 1
    assert run(tool, "peek", str(segment)).stdout.splitlines() == lines(writer.arena)
    assert analyst.check(writer.arena) == []


@pytest.fixture(
    scope="module",
    params=[
        (c, x)
        for c, x in (("gcc", "g++"), ("clang", "clang++"))
        if shutil.which(c) and shutil.which(x)
    ]
    or [pytest.param(("none", "none"), marks=pytest.mark.skip("no C++ compiler"))],
)
def cpp_reader(
    request: pytest.FixtureRequest, tmp_path_factory: pytest.TempPathFactory
) -> Path:
    """The C++ reader, linked with the core that the C compiler of the same family built."""
    cc, cxx = request.param
    out = tmp_path_factory.mktemp("shm_cpp")
    flags = ["-O2", "-g", "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-Wall", "-Wextra", "-Werror", "-Wconversion", "-Wshadow", f"-I{SRC}"]  # fmt: skip
    core = subprocess.run(
        [cc, "-std=c11", *flags, "-c", str(SRC / "pymergetic" / "rxf" / "arena" / "__impl__.c"), "-o", str(out / "arena.o")],
        capture_output=True, text=True, check=False,
    )  # fmt: skip
    assert core.returncode == 0, core.stderr
    exe = out / "shm_peek"
    build = subprocess.run(
        [cxx, "-std=c++20", *flags, str(HERE / "rxf_cpp" / "shm_peek.cpp"), str(out / "arena.o"), "-o", str(exe)],
        capture_output=True, text=True, check=False,
    )  # fmt: skip
    assert build.returncode == 0, build.stderr
    return exe


@pytest.fixture(scope="module")
def rust_reader(tmp_path_factory: pytest.TempPathFactory) -> Path:
    """The Rust reader, linked with the objects of the core (the door `arena` and the snippet `word_offset`)."""
    if not (shutil.which("rustc") and COMPILERS):
        pytest.skip("no Rust or no C compiler")
    out = tmp_path_factory.mktemp("shm_rust")
    objects: list[str] = []
    for source in ("arena/__impl__.c", "object/__impl__.c"):
        obj = out / (
            Path(source).parent.name + ".o"
        )  # one `__impl__.c` per module: the folder names the object
        built = subprocess.run(
            [COMPILERS[0], "-std=c11", "-O2", "-fPIC", f"-I{SRC}", "-c", str(SRC / "pymergetic" / "rxf" / source), "-o", str(obj)],
            capture_output=True, text=True, check=False,
        )  # fmt: skip
        assert built.returncode == 0, built.stderr
        objects += ["-C", f"link-arg={obj}"]
    exe = out / "shm_peek"
    build = subprocess.run(
        ["rustc", "--edition", "2021", "-O", str(HERE / "rxf_rust" / "shm_peek.rs"), "-o", str(exe), *objects],
        capture_output=True, text=True, check=False,
    )  # fmt: skip
    assert build.returncode == 0, build.stderr
    return exe


def test_a_cpp_process_lists_the_arena_python_made(
    cpp_reader: Path, segment: Path
) -> None:
    writer = written(segment)
    done = run(cpp_reader, str(segment))
    assert done.returncode == 0, done.stderr
    assert done.stdout.splitlines() == lines(writer.arena)


def test_a_rust_process_lists_the_arena_python_made(
    rust_reader: Path, segment: Path
) -> None:
    writer = written(segment)
    done = run(rust_reader, str(segment))
    assert done.returncode == 0, done.stderr
    assert done.stdout.splitlines() == lines(writer.arena)
    # what a C process adds is listed by Rust too: one band, four languages
    writer.arena.make(parent=ids.IMAGE, type=ids.MODULE, name="after")
    assert run(rust_reader, str(segment)).stdout.splitlines() == lines(writer.arena)


def test_the_readers_in_every_language_refuse_a_file_that_is_no_arena(
    cpp_reader: Path, rust_reader: Path, tmp_path: Path
) -> None:
    junk = tmp_path / "junk"
    junk.write_bytes(bytes(4096))
    for reader in (cpp_reader, rust_reader):
        done = run(reader, str(junk))
        assert done.returncode == 1, reader
        assert "status" in done.stderr


def test_a_c_process_refuses_a_file_that_is_no_arena(
    tool: Path, tmp_path: Path
) -> None:
    junk = tmp_path / "junk"
    junk.write_bytes(bytes(4096))
    done = run(tool, "peek", str(junk))
    assert done.returncode == 1
    assert "status" in done.stderr
