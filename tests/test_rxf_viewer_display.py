"""Where the viewer draws: the screen it is given, and what it says when it has none.

The decision (`viewer/display.py`) is plain python and is held to every case: a screen from X11 forwarding, one
from Wayland, none at all, a platform the person asked for, and the library that Qt's xcb plugin needs and a server
often lacks. The last tests start the viewer for real against a virtual X server, which is what an X11 forwarded
screen looks like to it.
"""

from __future__ import annotations

import os
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

from pymergetic.rxf.viewer import display
from pymergetic.rxf.viewer.display import NO_DISPLAY, NO_LIBRARY, Plan, plan

ROOT = Path(__file__).resolve().parent.parent
LIBRARY = Path("/somewhere/libxcb-cursor.so.0")


def decide(
    env: dict[str, str],
    *,
    shot: bool = False,
    has_library: bool = True,
    vendored: Path | None = None,
) -> Plan:
    return plan(env, shot=shot, has_library=has_library, vendored=vendored)


# ---- the decision ---------------------------------------------------------------------------------------------


def test_a_screen_from_x11_forwarding_needs_nothing_when_the_library_is_there() -> None:
    assert decide({"DISPLAY": "localhost:10.0"}) == Plan(True)


def test_a_wayland_screen_needs_nothing() -> None:
    assert decide({"WAYLAND_DISPLAY": "wayland-0"}, has_library=False) == Plan(True)


def test_without_the_library_a_named_copy_is_loaded_first() -> None:
    got = decide({"DISPLAY": ":10"}, has_library=False, vendored=LIBRARY)
    assert got == Plan(True, preload=LIBRARY)


def test_without_the_library_and_without_a_copy_the_person_is_told_what_to_install() -> (
    None
):
    got = decide({"DISPLAY": ":10"}, has_library=False)
    assert not got.ok and got.message == NO_LIBRARY
    assert (
        "sudo apt install libxcb-cursor0" in got.message
        and "RXF_XCB_LIBS" in got.message
    )


def test_without_any_screen_the_person_is_told_how_to_get_one() -> None:
    got = decide({})
    assert not got.ok and got.message == NO_DISPLAY
    assert "ssh -X" in got.message and "offscreen" in got.message


def test_a_picture_needs_no_screen() -> None:
    assert decide({}, shot=True) == Plan(True, platform="offscreen")


def test_a_platform_that_was_asked_for_is_left_alone() -> None:
    for asked in ("offscreen", "minimal", "wayland", "vnc:port=5900"):
        assert decide({"QT_QPA_PLATFORM": asked}, has_library=False) == Plan(True), (
            asked
        )


def test_asking_for_xcb_needs_the_library_even_without_a_display_variable() -> None:
    got = decide({"QT_QPA_PLATFORM": "xcb"}, has_library=False)
    assert not got.ok and got.message == NO_LIBRARY
    assert decide({"QT_QPA_PLATFORM": "xcb"}) == Plan(True)


def test_a_display_wins_over_nothing_but_not_over_a_wayland_session() -> None:
    both = decide({"DISPLAY": ":0", "WAYLAND_DISPLAY": "wayland-0"}, has_library=False)
    assert both == Plan(True)  # Qt takes wayland, which has no such need


# ---- the library -----------------------------------------------------------------------------------------------


def test_a_named_directory_is_looked_in_first(tmp_path: Path) -> None:
    (tmp_path / display.XCB_LIBRARY).write_bytes(b"")
    assert (
        display.vendored_library({display.ENV_LIBS: str(tmp_path)})
        == tmp_path / display.XCB_LIBRARY
    )
    assert display.vendored_library({display.ENV_LIBS: str(tmp_path / "nowhere")}) in (
        None,
        Path.home() / ".local" / "lib" / "rxf-xcb" / display.XCB_LIBRARY,
    )


def test_prepare_sets_the_platform_for_a_picture(
    monkeypatch: pytest.MonkeyPatch,
) -> None:
    monkeypatch.delenv("DISPLAY", raising=False)
    monkeypatch.delenv("WAYLAND_DISPLAY", raising=False)
    monkeypatch.delenv("QT_QPA_PLATFORM", raising=False)
    got = display.prepare(shot=True)
    assert got.ok and os.environ["QT_QPA_PLATFORM"] == "offscreen"


# ---- the real thing, on a virtual X server --------------------------------------------------------------------------


def _have_library() -> bool:
    return (
        display.system_has_library() or display.vendored_library(os.environ) is not None
    )


needs_x = pytest.mark.skipif(
    shutil.which("xvfb-run") is None or not _have_library(),
    reason="no virtual X server (xvfb-run) or no libxcb-cursor to run Qt's xcb plugin",
)


def _viewer(args: list[str], env: dict[str, str]) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        [sys.executable, "-m", "pymergetic.rxf.viewer", *args],
        capture_output=True,
        text=True,
        check=False,
        cwd=ROOT,
        env=env,
        timeout=120,
    )


def _clean_env() -> dict[str, str]:
    env = {
        k: v
        for k, v in os.environ.items()
        if k not in ("DISPLAY", "WAYLAND_DISPLAY", "QT_QPA_PLATFORM")
    }
    root = str(ROOT)
    env["PYTHONPATH"] = os.pathsep.join([str(ROOT / "tools"), str(ROOT / "src"), root])
    return env


@needs_x
def test_the_viewer_draws_on_an_x11_screen(tmp_path: Path) -> None:
    """What `ssh -X` gives a program is a DISPLAY that names an X server: here a virtual one."""
    picture = tmp_path / "x11.png"
    done = subprocess.run(
        [
            "xvfb-run",
            "-a",
            sys.executable,
            "-m",
            "pymergetic.rxf.viewer",
            "--select",
            "u8",
            "--shot",
            str(picture),
        ],
        capture_output=True,
        text=True,
        check=False,
        cwd=ROOT,
        env=_clean_env(),
        timeout=120,
    )
    assert done.returncode == 0, done.stderr
    assert picture.stat().st_size > 20_000
    assert "could not load" not in done.stderr.lower()


def test_the_viewer_says_so_when_there_is_no_screen() -> None:
    done = _viewer([], _clean_env())
    assert done.returncode == 2 and "no screen to draw on" in done.stderr
    assert "Aborted" not in done.stderr and "core dumped" not in done.stderr


def test_the_viewer_can_indent_the_roll_instead_of_writing_paths(
    tmp_path: Path,
) -> None:
    picture = tmp_path / "indent.png"
    done = _viewer(["--indent", "--select", "u8", "--shot", str(picture)], _clean_env())
    assert done.returncode == 0, done.stderr
    assert picture.stat().st_size > 20_000


def test_the_viewer_draws_a_picture_without_any_screen(tmp_path: Path) -> None:
    picture = tmp_path / "offscreen.png"
    done = _viewer(["--shot", str(picture)], _clean_env())
    assert done.returncode == 0, done.stderr
    assert picture.stat().st_size > 20_000


def test_a_file_of_another_layout_is_said_so_and_no_traceback_is_printed(
    tmp_path: Path,
) -> None:
    """A band made when the root had fewer world words: the viewer says why it cannot open it, and exits with 2."""
    from pymergetic.rxf import bootstrap

    raw = bytearray(bootstrap.new_arena(1 << 14).bytes())
    raw[6] = 6  # the root says six world words, as the layout of an earlier build had
    old = tmp_path / "old.rxf"
    old.write_bytes(bytes(raw))
    env = _clean_env()
    env["QT_QPA_PLATFORM"] = "offscreen"
    done = subprocess.run(
        [sys.executable, "-m", "pymergetic.rxf.viewer", str(old)],
        capture_output=True,
        text=True,
        check=False,
        cwd=ROOT,
        env=env,
        timeout=120,
    )
    assert done.returncode == 2
    assert (
        "6 world words" in done.stderr
        and "another version of the layout" in done.stderr
    )
    assert "Traceback" not in done.stderr
