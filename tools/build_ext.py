"""Build the python module `pymergetic.rxf.core` and put it next to the python files.

    python tools/build_ext.py          build when a source is newer than the module
    python tools/build_ext.py --force  build always

The module comes from bind/CMakeLists.txt (nanobind). The build tree lives in
build/ext (with the stamp of the last successful build), the module in src/pymergetic/rxf/.
"""

from __future__ import annotations

import argparse
import fcntl
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PACKAGE = ROOT / "src" / "pymergetic" / "rxf"
BUILD = ROOT / "build" / "ext"
STAMP = BUILD / "built.stamp"
LOCK = BUILD / "build.lock"
SUFFIXES = (".c", ".cpp", ".h", ".hpp", ".txt")


def module_path() -> Path | None:
    """The built module, None when there is none."""
    found = sorted(PACKAGE.glob("core.*.so")) + sorted(PACKAGE.glob("core.*.pyd"))
    return found[0] if found else None


def sources() -> list[Path]:
    found = [
        path
        for path in (ROOT / "src" / "pymergetic" / "rxf").rglob("*")
        if path.suffix in SUFFIXES
    ]
    return found + [ROOT / "bind" / "CMakeLists.txt"]


def is_stale() -> bool:
    """True when there is no module, or a source is newer than the last successful build.

    The stamp, not the module, is what the sources are compared with: a source that
    the module does not contain (object/__impl__.c) changes no module when it is built.
    """
    if module_path() is None or not STAMP.exists():
        return True
    return any(path.stat().st_mtime > STAMP.stat().st_mtime for path in sources())


def build(force: bool = False) -> Path:
    """Build when needed; the path of the module.

    Only one process builds at a time: tests that run in many workers at once all
    call this when they are imported, the first one builds, and the others wait for
    the lock and then find the module current.
    """
    BUILD.mkdir(parents=True, exist_ok=True)
    with LOCK.open("w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        if not force and not is_stale():
            built = module_path()
            assert built is not None
            return built
        return _build()


def _build() -> Path:
    configure = [
        "cmake",
        "-S",
        str(ROOT / "bind"),
        "-B",
        str(BUILD),
        "-G",
        "Ninja",
        f"-DPython_EXECUTABLE={sys.executable}",
        f"-DCMAKE_LIBRARY_OUTPUT_DIRECTORY={PACKAGE}",
        "-DCMAKE_BUILD_TYPE=Release",
    ]
    for command in (configure, ["cmake", "--build", str(BUILD)]):
        done = subprocess.run(command, capture_output=True, text=True, check=False)
        if done.returncode != 0:
            raise RuntimeError(
                f"{' '.join(command[:2])} failed:\n{done.stdout}\n{done.stderr}"
            )
    built = module_path()
    if built is None:
        raise RuntimeError("the build ran and made no module")
    STAMP.touch()
    return built


def main() -> int:
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    parser.add_argument(
        "--force", action="store_true", help="build even when the module is current"
    )
    args = parser.parse_args()
    print(build(force=args.force))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
