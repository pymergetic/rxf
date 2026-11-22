"""Start the viewer: `python -m pymergetic.rxf.viewer [file]`.

python -m pymergetic.rxf.viewer                  the standard band, to look at and to change
python -m pymergetic.rxf.viewer band.rxf         a file that holds a band
python -m pymergetic.rxf.viewer --attach PATH    a band in shared memory, read-only, following the writer
python -m pymergetic.rxf.viewer --shot out.png   draw the window into a picture and leave (no screen needed)

Over ssh the window is drawn on the machine you sit at: `ssh -X` (or `-Y`) to the host, then start it there. When
Qt's xcb plugin lacks libxcb-cursor the viewer says how to get it (`display.py`).
"""

from __future__ import annotations

import argparse
import sys

from ..object import ObjectError
from . import display
from .editor import Editor


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="rxf-viewer", description="A window on a band."
    )
    parser.add_argument(
        "file", nargs="?", help="a file that holds a band (default: the standard band)"
    )
    parser.add_argument(
        "--attach", metavar="PATH", help="use a band in a mapped file where it is"
    )
    parser.add_argument(
        "--writable", action="store_true", help="with --attach: allow changes"
    )
    parser.add_argument(
        "--select", metavar="ID_OR_NAME", help="select an object at start"
    )
    parser.add_argument(
        "--indent",
        action="store_true",
        help="in the roll, indent by depth instead of writing the whole path of every line",
    )
    parser.add_argument(
        "--tab",
        help="start on a tab (Band, Modules, Types, Sections, Holes and ids, Native, Laws)",
    )
    parser.add_argument(
        "--shot", metavar="PNG", help="write a picture of the window and leave"
    )
    parser.add_argument(
        "--size", default="1500x900", help="the size of the window for --shot"
    )
    args = parser.parse_args(argv)

    decided = display.prepare(shot=bool(args.shot))
    if not decided.ok:
        sys.stderr.write(decided.message)
        return 2

    from .window import run

    try:
        if args.attach:
            editor = Editor.attach(args.attach, writable=args.writable)
        elif args.file:
            editor = Editor.open(args.file)
        else:
            editor = Editor.new()
    except (ObjectError, OSError, ValueError) as refused:
        sys.stderr.write(f"{args.attach or args.file}: {refused}\n")
        return 2
    app, window = run(editor, select=args.select, tab=args.tab)
    width, height = (int(part) for part in args.size.split("x"))
    window.resize(width, height)
    if args.indent:
        window.a_paths.setChecked(False)
        window.roll.set_path_mode(False)
    window.show()
    app.processEvents()
    window.follow_current()  # a view that was not shown yet could not scroll to the object
    if args.shot:
        app.processEvents()
        window.grab().save(args.shot)
        editor.close()
        return 0
    window.stop_on_signal()
    code = app.exec()
    window.editor.close()
    return 128 + window.interrupted if window.interrupted else code


if __name__ == "__main__":
    sys.exit(main())
