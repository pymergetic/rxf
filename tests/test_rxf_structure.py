"""The structure of the band under many hands: the lock of the root, the epoch, and the stable reads.

Every door that writes the structure takes the lock of the root (bit 6 of its gate) for its time and moves the epoch, a
world word of the root, to odd and back to even. Every door that reads takes no lock: it reads the epoch before and
after and starts again when it moved. These tests hold the epoch to its numbers, the version words of the holders,
`busy`, `freeze`, the death of a writer that holds the lock, and then put several writer processes and a reader onto one
band in shared memory.
"""

from __future__ import annotations

import gc
import shutil
import subprocess
import sys
import time
import uuid
from collections.abc import Iterator
from pathlib import Path

import build_ext
import pytest

build_ext.build()

from pymergetic.rxf import (
    Arena,
    BusyError,
    Object,
    ObjectError,
    analyst,
    bootstrap,
    ids,
    shared,
    stable,
    status_name,
)
from pymergetic.rxf.viewer.editor import Editor

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
SRC = ROOT / "src"
COMPILERS = [name for name in ("gcc", "clang") if shutil.which(name)]
ENV = {
    "PATH": "/usr/bin:/bin",
    "PYTHONPATH": ":".join(str(p) for p in (ROOT / "tools", ROOT / "src", ROOT, HERE)),
}
EPOCH_AT = 136  # the root: 16 bytes of prefix and padding, nine words, six world words, then the epoch


def fresh() -> Arena:
    return bootstrap.new_arena(1 << 16)


def laws(arena: Arena) -> list[str]:
    return [finding.law for finding in analyst.check(arena)]


# ---- the epoch ------------------------------------------------------------------------------


def test_busy_is_a_status_and_an_object_error_that_can_be_told_apart() -> None:
    assert status_name(10) == "busy"
    assert issubclass(BusyError, ObjectError)
    with pytest.raises(ObjectError, match="refused: invalid"):
        fresh().release(0)  # another refusal is no BusyError
    try:
        fresh().release(0)
    except BusyError:
        pytest.fail("a refusal that is no `busy` must not be a BusyError")
    except ObjectError:
        pass


def test_the_epoch_is_the_world_word_after_the_free_ranges_and_is_even_at_rest() -> (
    None
):
    arena = fresh()
    assert arena.epoch % 2 == 0
    assert arena.read(EPOCH_AT, 8) == arena.epoch.to_bytes(8, "little")
    root = arena.object(0)
    assert root is not None
    assert root.context is not None and root.context[6] == arena.epoch


def test_a_door_that_writes_before_it_knows_it_will_refuse_keeps_the_epoch_moved() -> (
    None
):
    arena = fresh()
    start = arena.epoch
    arena.release(
        ids.REF
    )  # the first release makes the register: written before the door is done
    assert arena.epoch > start + 2 and arena.epoch % 2 == 0


def test_every_door_that_writes_moves_the_epoch_by_two_and_a_refusal_by_none() -> None:
    arena = fresh()
    arena.release(
        ids.REF
    )  # (the first release makes the register, and moves the epoch on by more)
    start = arena.epoch
    home = arena.make(parent=ids.IMAGE, type=ids.MODULE, name="home", hold=True)
    assert arena.epoch == start + 2
    other = arena.make(parent=ids.IMAGE, type=ids.MODULE, name="other", hold=True)
    child = arena.make(parent=home, type=ids.MODULE, name="child")
    before = arena.epoch
    arena.move(child, other)
    assert arena.epoch == before + 2
    arena.release(child)
    assert arena.epoch == before + 4
    arena.set_mint(arena.mint + 5)
    assert arena.epoch == before + 6
    # refused doors write nothing, and the epoch stands where it was
    here, snapshot = arena.epoch, arena.bytes()
    for refused in (
        lambda: arena.release(0),
        lambda: arena.move(0, home),
        lambda: arena.make(parent=ids.U8, type=ids.MODULE, name="no"),
    ):
        with pytest.raises(ObjectError):
            refused()
    assert (arena.epoch, arena.bytes()) == (here, snapshot)


def test_a_read_does_not_move_the_epoch() -> None:
    arena = fresh()
    here = arena.epoch
    arena.locate(ids.IMAGE)
    arena.find(ids.IMAGE, "pymergetic")
    arena.children(ids.TYPES)
    arena.objects()
    analyst.check(arena)
    assert arena.epoch == here


def test_no_lock_stays_behind_a_door() -> None:
    arena = fresh()
    arena.make(parent=ids.IMAGE, type=ids.MODULE, name="x")
    root = arena.object(0)
    assert root is not None and not root.locked


# ---- the version words of the holders ---------------------------------------------------------


def test_a_holder_moves_its_version_word_by_two_when_its_ring_changes() -> None:
    arena = fresh()
    home = arena.make(parent=ids.IMAGE, type=ids.MODULE, name="home", hold=True)
    other = arena.make(parent=ids.IMAGE, type=ids.MODULE, name="other", hold=True)

    def version(id_: int) -> int:
        view = arena.object(id_)
        assert view is not None
        found = view.word("version_current")
        assert found is not None
        return found

    assert version(home) == version(other) == 0
    child = arena.make(parent=home, type=ids.MODULE, name="c")
    assert (version(home), version(other)) == (2, 0)
    arena.move(child, other)  # leaves one ring, enters the other
    assert (version(home), version(other)) == (4, 2)
    arena.release(child)
    assert (version(home), version(other)) == (4, 4)
    assert all(version(id_) % 2 == 0 for id_ in (home, other))
    root = arena.object(0)
    assert (
        root is not None and root.word("version_current") is None
    )  # its version is the epoch


def test_the_children_of_a_holder_come_in_the_order_of_its_ring_however_many() -> None:
    arena = fresh()
    home = arena.make(parent=ids.IMAGE, type=ids.MODULE, name="home", hold=True)
    made = [
        arena.make(parent=home, type=ids.MODULE, name=f"c{i}") for i in range(150)
    ]  # more than the first buffer of the binding
    assert arena.children(home) == made
    with pytest.raises(ObjectError, match="missing"):
        arena.children(99999)
    with pytest.raises(ObjectError, match="invalid"):
        arena.children(ids.U8)  # holds nothing


# ---- busy, freeze, thaw ------------------------------------------------------------------------


def test_a_frozen_structure_is_read_by_everybody_and_written_by_nobody() -> None:
    arena = fresh()
    here = arena.epoch
    arena.freeze()
    root = arena.object(0)
    assert root is not None and root.locked
    assert arena.epoch == here  # no move: what the readers see is standing still
    assert arena.children(ids.TYPES)
    assert (
        laws(arena) == []
    )  # the lock of the root is the lock of the structure, no finding
    with pytest.raises(BusyError):
        arena.make(parent=ids.IMAGE, type=ids.MODULE, name="blocked")
    with pytest.raises(BusyError):
        arena.set_mint(arena.mint + 1)
    with pytest.raises(BusyError):
        arena.freeze()  # nobody takes it twice
    arena.thaw()
    assert not root.locked and arena.epoch == here
    arena.make(parent=ids.IMAGE, type=ids.MODULE, name="free again")


def test_frozen_holds_the_structure_for_a_block_and_gives_it_back() -> None:
    arena = fresh()
    with stable.frozen(arena), pytest.raises(BusyError):
        arena.make(parent=ids.IMAGE, type=ids.MODULE, name="blocked")
    arena.make(parent=ids.IMAGE, type=ids.MODULE, name="after")
    with pytest.raises(RuntimeError, match="boom"), stable.frozen(arena):
        raise RuntimeError("boom")
    assert arena.epoch % 2 == 0
    arena.make(
        parent=ids.IMAGE, type=ids.MODULE, name="and again"
    )  # the lock was given back


def test_a_read_only_arena_cannot_freeze_or_recover(tmp_path: Path) -> None:
    path = tmp_path / "band"
    with shared.create(path, 1 << 14) as made:
        bootstrap.fill(made.arena)
    with shared.attach(path) as seen:
        with pytest.raises(PermissionError):
            seen.arena.freeze()
        with pytest.raises(PermissionError):
            seen.arena.recover()
        assert seen.arena.epoch % 2 == 0  # a reading, allowed


# ---- a writer that dies --------------------------------------------------------------------------


left_memory: list[
    bytearray
] = []  # the memory of the arenas that `crashed` made (they only borrow it)


def crashed() -> tuple[Arena, Object]:
    """A band of a writer that died inside a door: the lock of the root held, the epoch odd. With a view of the
    root, which is taken first (a band whose epoch is odd does not even locate its root)."""
    arena = fresh()
    memory = bytearray(arena.bytes() + bytes((1 << 16) - len(arena.bytes())))
    left = Arena.attach(memory, True, False)
    assert left.read(EPOCH_AT, 8) == left.epoch.to_bytes(8, "little")
    root = left.object(0)
    assert root is not None and root.try_lock()
    memory[EPOCH_AT : EPOCH_AT + 8] = (left.epoch + 1).to_bytes(8, "little")
    assert left.epoch % 2 == 1
    left_memory.append(memory)  # the arena only borrows it
    return left, root


def test_a_dead_writer_leaves_everybody_busy_and_the_analyst_says_why() -> None:
    arena, _ = crashed()
    with pytest.raises(BusyError):
        arena.make(parent=ids.IMAGE, type=ids.MODULE, name="no")
    with pytest.raises(BusyError):
        stable.stable(arena, lambda: arena.children(ids.TYPES), tries=3, pause=0)
    assert "epoch" in laws(arena)
    assert "locks" not in laws(arena)  # the lock of the root is not an object's lock


def test_the_editor_keeps_its_rows_and_says_stale_while_the_band_does_not_hold_still() -> (
    None
):
    arena, root = crashed()
    memory = left_memory[-1]
    memory[EPOCH_AT : EPOCH_AT + 8] = (arena.epoch - 1).to_bytes(8, "little")
    root.unlock()
    editor = Editor(arena)  # taken while the band was quiet
    rows = list(editor.band.rows)
    assert rows and not editor.stale
    memory[EPOCH_AT : EPOCH_AT + 8] = (arena.epoch + 1).to_bytes(
        8, "little"
    )  # a writer dies in a door
    editor.refresh()
    assert editor.stale and editor.band.rows == rows
    result = editor.make(parent=ids.IMAGE, type=ids.MODULE, name="no")
    assert not result.ok and result.busy and "busy" in result.message
    assert arena.recover() is True
    editor.refresh()
    assert not editor.stale


def test_a_dead_writers_band_cannot_be_attached_unless_it_is_taken_as_it_lies(
    tmp_path: Path,
) -> None:
    path = tmp_path / "band"
    with shared.create(path, 1 << 14) as made:
        bootstrap.fill(made.arena)
        epoch = made.arena.epoch
    with path.open(
        "r+b"
    ) as file:  # the writer died inside a door: the lock held, the epoch odd
        file.seek(0)
        gate = file.read(1)[0]
        file.seek(0)
        file.write(bytes([gate | 0x40]))
        file.seek(EPOCH_AT)
        file.write((epoch + 1).to_bytes(8, "little"))
    with pytest.raises(BusyError):
        shared.attach(path, writable=True)  # the check of the band never finds it quiet
    with shared.attach(path, writable=True, as_it_lies=True) as left:
        assert left.arena.recover() is True
        assert laws(left.arena) == []
        gc.collect()
    with shared.attach(path) as healed:  # and now anybody can
        assert healed.arena.epoch == epoch + 2
        gc.collect()


def test_recover_clears_the_lock_and_makes_the_epoch_even_and_the_band_works_again() -> (
    None
):
    arena, root = crashed()
    odd = arena.epoch
    assert arena.recover() is True
    assert not root.locked
    assert arena.epoch == odd + 1 and arena.epoch % 2 == 0
    assert laws(arena) == []
    arena.make(parent=ids.IMAGE, type=ids.MODULE, name="alive")
    assert arena.recover() is False  # nothing to recover from


def test_a_writer_that_finds_a_stale_odd_epoch_does_not_leave_the_readers_a_false_even_one() -> (
    None
):
    arena, root = crashed()
    root.unlock()  # the lock is gone, the epoch stays odd (a crash between two steps)
    odd = arena.epoch
    arena.make(parent=ids.IMAGE, type=ids.MODULE, name="after")
    assert arena.epoch % 2 == 0 and arena.epoch > odd
    assert laws(arena) == []


# ---- stable --------------------------------------------------------------------------------------


def test_stable_returns_what_a_read_that_held_still_gave() -> None:
    arena = fresh()
    assert stable.stable(arena, lambda: len(arena.children(ids.TYPES))) == len(
        arena.children(ids.TYPES)
    )


def test_stable_does_not_believe_a_read_that_the_structure_moved_under() -> None:
    arena = fresh()
    runs: list[int] = []

    def read() -> int:
        runs.append(1)
        if len(runs) == 1:
            arena.make(parent=ids.IMAGE, type=ids.MODULE, name="in between")
        return len(runs)

    assert stable.stable(arena, read) == 2  # the first run was thrown away


def test_stable_passes_on_a_refusal_when_the_structure_stood_still() -> None:
    arena = fresh()
    with pytest.raises(ObjectError, match="missing"):
        stable.stable(arena, lambda: arena.children(99999))


# ---- many writers, one reader -----------------------------------------------------------------


@pytest.fixture
def segment(tmp_path: Path) -> Iterator[Path]:
    root = Path("/dev/shm") if Path("/dev/shm").is_dir() else tmp_path
    path = root / f"rxf-structure-{uuid.uuid4().hex}"
    yield path
    path.unlink(missing_ok=True)


def launch(
    segment: Path, writers: int, rounds: int = 25
) -> list[subprocess.Popen[str]]:
    """`writers` processes that work on the band in `segment` until their rounds are done."""
    return [
        subprocess.Popen(
            [
                sys.executable,
                str(HERE / "rxf_stress_writer.py"),
                str(segment),
                f"w{n}",
                str(rounds),
                str(n),
            ],
            cwd=ROOT,
            env=ENV,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,  # a writer that fails says why in what it printed
            text=True,
        )
        for n in range(writers)
    ]


def wait_for(procs: list[subprocess.Popen[str]]) -> list[str]:
    outputs = [p.communicate(timeout=120)[0] for p in procs]
    assert all(p.returncode == 0 for p in procs), outputs
    assert all(out.startswith("done") for out in outputs), outputs
    return outputs


def band_in(segment: Path) -> shared.Shared:
    made = shared.create(segment, 1 << 17)
    bootstrap.fill(made.arena)
    bootstrap.fill_image(made.arena)
    bootstrap.fill_schema(made.arena)
    return made


def at_the_end(made: shared.Shared, writers: int, before: int, epoch: int) -> None:
    """Every writer has its module with two children, and the laws hold."""
    arena = made.arena
    assert len(arena.children(ids.IMAGE)) == before + writers
    for n in range(writers):
        home = arena.find(ids.IMAGE, f"w{n}")
        assert home is not None and len(arena.children(home)) == 2
    assert laws(arena) == []
    assert arena.epoch % 2 == 0 and arena.epoch > epoch
    root = arena.object(0)
    assert root is not None and not root.locked


@pytest.mark.parametrize("writers", [1, 4])
def test_the_ring_that_a_reader_gets_is_never_torn_while_writers_work(
    segment: Path, writers: int
) -> None:
    with band_in(segment) as made:
        before, epoch = len(made.arena.children(ids.IMAGE)), made.arena.epoch
        procs = launch(segment, writers)
        reads = 0
        sizes: list[int] = []
        deadline = time.monotonic() + 120
        while any(p.poll() is None for p in procs) and time.monotonic() < deadline:
            try:
                kids = made.arena.children(ids.IMAGE)
                for id_ in (
                    kids
                ):  # every one of them is there (the modules are never released)
                    assert made.arena.locate(id_) is not None
            except BusyError:  # a storm of writers: the reader is told so, and never given a torn answer
                continue
            reads += 1
            assert len(set(kids)) == len(kids)  # nobody twice
            sizes.append(len(kids))
        wait_for(procs)
        assert reads > 0
        assert sizes == sorted(sizes)  # the modules only come, so the ring only grows
        at_the_end(made, writers, before, epoch)
        gc.collect()  # a view that is still held keeps the mapping open


def test_a_whole_band_that_the_analyst_reads_while_writers_work_is_never_torn() -> None:
    """The analyst reads the whole band: an answer it gives without the `epoch` law is the answer for one state of
    the band, and in every state the laws hold. (How often it gets a quiet moment is up to the writers.)"""
    segment = Path("/dev/shm") if Path("/dev/shm").is_dir() else Path("/tmp")
    segment /= f"rxf-structure-{uuid.uuid4().hex}"
    try:
        with band_in(segment) as made:
            before, epoch = len(made.arena.children(ids.IMAGE)), made.arena.epoch
            procs = launch(segment, 3, rounds=40)
            quiet = moving = 0
            deadline = time.monotonic() + 120
            while any(p.poll() is None for p in procs) and time.monotonic() < deadline:
                found = laws(made.arena)
                if "epoch" in found:
                    moving += 1  # it never got a quiet moment: it says so, and what it found was torn
                    continue
                quiet += 1
                assert found == []
            wait_for(procs)
            assert quiet + moving > 0
            at_the_end(made, 3, before, epoch)
            gc.collect()
    finally:
        segment.unlink(missing_ok=True)


@pytest.mark.skipif(not COMPILERS, reason="no C compiler")
@pytest.mark.parametrize("compiler", COMPILERS)
def test_threads_of_a_c_program_make_and_release_while_others_read_and_nobody_gets_a_torn_ring(
    compiler: str, tmp_path: Path
) -> None:
    """rxf_c/door_race.c: four writer threads make and release 3000 children each in holders of their own, three
    readers ask for the rings; the epoch moved by two for every write, and `open` accepts the band at the end."""
    exe = tmp_path / "door_race"
    build = subprocess.run(
        [
            compiler, "-std=c11", "-O2", "-pthread", "-Wall", "-Wextra", "-Werror", "-Wconversion",
            "-Wshadow", f"-I{SRC}", str(HERE / "rxf_c" / "door_race.c"),
            str(SRC / "pymergetic" / "rxf" / "arena" / "__impl__.c"), "-o", str(exe),
        ],
        capture_output=True, text=True, check=False,
    )  # fmt: skip
    assert build.returncode == 0, build.stderr
    run = subprocess.run(
        [str(exe)], capture_output=True, text=True, check=False, timeout=300
    )
    assert run.returncode == 0, run.stdout + run.stderr
    assert run.stdout.startswith("ok"), run.stdout
