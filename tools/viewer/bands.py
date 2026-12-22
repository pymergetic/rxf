"""The band registry of the viewer: one entry per file argument.

The server opens each path once per fetch (no cache — the watch
checkbox refetches when the mtime moves), keeps the order the
argv named, and refuses nothing: a file that does not open stays
in the list with an error note, so the page can show what failed.
"""

from __future__ import annotations

from pathlib import Path

from tools.viewer.graph import BandFile


class BandRegistry:
    """The band files the viewer serves."""

    def __init__(self, paths: list[str]) -> None:
        self._paths = [Path(p) for p in paths]

    def open(self, index: int) -> BandFile:
        """The band file at index — raised when the index is out of range."""
        return BandFile(self._paths[index])

    def list(self) -> list[dict]:
        """The band list: one entry per path, errors included."""
        entries: list[dict] = []
        for i, path in enumerate(self._paths):
            entry: dict = {"i": i, "path": str(path)}
            try:
                band = BandFile(path)
                entry.update(
                    {
                        "ok": True,
                        "objects": None,  # counted on open; kept light here
                        "world_size": band.opened["world_size"],
                        "band_off": band.band_off,
                    }
                )
            except (OSError, ValueError) as exc:
                entry.update({"ok": False, "error": str(exc)})
            entries.append(entry)
        return entries

    def __len__(self) -> int:
        return len(self._paths)
