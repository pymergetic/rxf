"""Where the viewer can draw: which Qt platform it runs on, and what to say when there is none.

A window needs a screen. On a machine that is reached by ssh the screen is the one of the client, brought by X11
forwarding (`ssh -X` or `ssh -Y`, which sets `DISPLAY`), and Qt's xcb plugin needs one library for it that a server
often does not have (`libxcb-cursor0`). This module decides before Qt starts, so that a person gets a sentence
instead of an abort. No Qt in here.
"""

from __future__ import annotations

import ctypes
import os
from collections.abc import Mapping
from dataclasses import dataclass
from pathlib import Path

XCB_LIBRARY = "libxcb-cursor.so.0"
ENV_LIBS = "RXF_XCB_LIBS"  # a directory that holds that library, when it is not installed for the system

NO_DISPLAY = """\
There is no screen to draw on: DISPLAY and WAYLAND_DISPLAY are not set.

  Over ssh, forward the screen of the machine you sit at:
      ssh -X user@host        (or -Y), then run the viewer in that session
  (the machine you sit at needs an X server; on Windows that is VcXsrv, X410 or MobaXterm)

  To draw into a picture without any screen:
      QT_QPA_PLATFORM=offscreen python -m pymergetic.rxf.viewer --shot out.png
"""

NO_LIBRARY = """\
Qt's xcb plugin needs the library libxcb-cursor, and it is not installed.

  sudo apt install libxcb-cursor0

  Without root: unpack the package into a directory and name it,
      apt-get download libxcb-cursor0 && dpkg -x libxcb-cursor0_*.deb here
      RXF_XCB_LIBS=here/usr/lib/x86_64-linux-gnu python -m pymergetic.rxf.viewer
"""


@dataclass(frozen=True)
class Plan:
    """What to do before the application is made."""

    ok: bool
    platform: str | None = None  # QT_QPA_PLATFORM to set, None to leave it as it is
    preload: Path | None = None  # a library to load first, when the system has none
    message: str = ""  # what to tell the person (when not ok, why; when ok, a hint)


def system_has_library() -> bool:
    """Can the library be loaded as it is (it is installed, or already loaded)."""
    try:
        ctypes.CDLL(XCB_LIBRARY)
    except OSError:
        return False
    return True


def vendored_library(environ: Mapping[str, str]) -> Path | None:
    """The library in a directory that the person named, or in `~/.local/lib/rxf-xcb`."""
    named = environ.get(ENV_LIBS)
    for directory in ([Path(named)] if named else []) + [
        Path.home() / ".local" / "lib" / "rxf-xcb"
    ]:
        found = directory / XCB_LIBRARY
        if found.is_file():
            return found
    return None


def plan(
    environ: Mapping[str, str],
    *,
    shot: bool,
    has_library: bool,
    vendored: Path | None,
) -> Plan:
    """Decide the platform from the environment: what was asked for, what screen there is, what is missing."""
    asked = environ.get("QT_QPA_PLATFORM", "")
    if asked and not asked.startswith("xcb"):
        return Plan(True)  # offscreen, minimal, wayland, ...: the person chose
    display = environ.get("DISPLAY")
    wayland = environ.get("WAYLAND_DISPLAY")
    if not (asked or display or wayland):
        if shot:
            return Plan(True, platform="offscreen")
        return Plan(False, message=NO_DISPLAY)
    if (asked.startswith("xcb") or (display and not wayland)) and not has_library:
        if vendored is not None:
            return Plan(True, preload=vendored)
        return Plan(False, message=NO_LIBRARY)
    return Plan(True)


def prepare(environ: Mapping[str, str] | None = None, *, shot: bool = False) -> Plan:
    """Decide for this process and do what the plan says (set the platform, load the library)."""
    env = os.environ if environ is None else environ
    decided = plan(
        env, shot=shot, has_library=system_has_library(), vendored=vendored_library(env)
    )
    if decided.platform is not None:
        os.environ["QT_QPA_PLATFORM"] = decided.platform
    if decided.preload is not None:
        # a library that is loaded is found by its name when the plugin asks for it
        ctypes.CDLL(str(decided.preload), mode=ctypes.RTLD_GLOBAL)
    return decided
