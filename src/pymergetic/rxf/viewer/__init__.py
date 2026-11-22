"""The viewer: a desktop window on a band, to scroll it like a roll, follow its links, and change it.

`model` and `editor` are plain python (no Qt): what is shown and what can be done. The window (`window`) is Qt
and is only imported when the viewer is started, so that the rest of `pymergetic.rxf` does not need it.
Start it with `python -m pymergetic.rxf.viewer [file]` (the extra `viewer` brings PySide6).
"""
