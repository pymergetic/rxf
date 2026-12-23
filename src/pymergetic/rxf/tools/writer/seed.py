"""Build the seed band from the docs' tree.

The seed is the first RXF image (docs/specs/architecture/seed.md):
492 objects — 110 named (the op cluster's module and 16 door
Faces join them, and the round-S2 borders module), 88 Impls (the
scalar ones carry layout.width; the 16 op door Impls join), 112
Sources and Headers (the op doors' units join), 168 Binaries
(the op doors' three per arch join), 7 section borders (core,
stdlib, driver, os, original, state, temp — round S3: the three
anchors between core and original ship empty, the borders
reserve the room), and the round-C1 actors (the authorship
axis: the actors/author/team modules, the team core module,
rouven's author Face and its Impl — credit.md) — every
intrinsic carries its unit, its
header and one binary per architecture. The tree sits in
``seed.md`` as HTML; the writer parses it, lays every object in
walk order (id order) and answers the band.

The sources ship the floor's own texts: the Source object of
``intrinsic.core.measure`` holds the bytes of
``src/pymergetic/rxf/intrinsic/core/measure.c`` — the seed
carries its own sources, so a rebuild from inside needs no
filesystem (code.md — Compiler). The op doors' Sources ship
their own unit texts the same way (``intrinsic/op/<door>.c``).

The binaries: the units the floor's own compiler reads carry
REAL bytes (round 12a's law — the op door bodies are inside the
compiler subset); the rest keep the signature placeholders until
the compiler grows.
"""

from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[5]
SEED_MD = ROOT / "docs" / "specs" / "architecture" / "seed.md"
FLOOR = ROOT / "src" / "pymergetic" / "rxf" / "intrinsic"


def parse_seed() -> list[dict]:
    """The seed tree: every object with id, kind, name, info, parent."""
    text = SEED_MD.read_text()
    entries: list[dict] = []
    stack: list[tuple[str, int]] = []
    tag_re = re.compile(
        r'<details(?:\s+open)?\s+data-kind="(\w+)"[^>]*>\s*<summary><span class="seed-name">([a-zA-Z_0-9]+)</span>'
        r'<span class="seed-id">(\d+)</span><span class="seed-kind seed-kind--\w+">[^<]*</span>'
        r'(?:<span class="seed-info">([^<]*)</span>)?</summary>'
        r'|<div class="seed-leaf"><span class="seed-name">([a-zA-Z_0-9]+)</span><span class="seed-id">(\d+)</span>'
        r'<span class="seed-kind seed-kind--(\w+)">[^<]*</span>(?:<span class="seed-info">([^<]*)</span>)?</div>'
        r"|</details>"
    )
    for m in tag_re.finditer(text):
        if m.group(1):
            kind, name, oid, info = (
                m.group(1),
                m.group(2),
                int(m.group(3)),
                m.group(4) or "",
            )
            parent = stack[-1][1] if stack else None
            entries.append(
                {"kind": kind, "name": name, "id": oid, "info": info, "parent": parent}
            )
            stack.append((kind, oid))
        elif m.group(5):
            name, oid, kind, info = (
                m.group(5),
                int(m.group(6)),
                m.group(7),
                m.group(8) or "",
            )
            parent = stack[-1][1] if stack else None
            entries.append(
                {"kind": kind, "name": name, "id": oid, "info": info, "parent": parent}
            )
        else:
            if stack:
                stack.pop()
    if len(entries) != 492:
        raise ValueError(f"the seed holds 492 objects, parsed {len(entries)}")
    return entries


def path_of(entry: dict, by_id: dict) -> str:
    """The dotted path of an object (root.pymergetic.rxf...)."""
    parts: list[str] = []
    cur: int | None = entry["id"]
    while cur is not None:
        e = by_id[cur]
        parts.append(e["name"])
        cur = e["parent"]
    return ".".join(reversed(parts))


def source_bytes_of(impl_id: int, entries: list[dict], by_id: dict) -> bytes:
    """The Source object's payload: the door's own unit text from the tree.

    The impl's parent is the Face (the door name); the Face's
    parents name the cluster: intrinsic.<cluster>.<name> — the file
    is src/pymergetic/rxf/intrinsic/<cluster>/<name>.c.
    """
    impl = by_id[impl_id]
    face = by_id[impl["parent"]]
    face_name = face["name"]
    cluster = by_id[face["parent"]]
    if cluster["name"] == "types" or by_id[cluster["parent"]]["name"] != "intrinsic":
        return b""  # a type Impl: no unit
    unit = FLOOR / cluster["name"] / f"{face_name}.c"
    if not unit.exists():
        return b""
    return unit.read_bytes()


def header_bytes_of(impl_id: int, entries: list[dict], by_id: dict) -> bytes:
    """The Header object's payload: the door's own header text."""
    impl = by_id[impl_id]
    face = by_id[impl["parent"]]
    face_name = face["name"]
    cluster = by_id[face["parent"]]
    if cluster["name"] == "types" or by_id[cluster["parent"]]["name"] != "intrinsic":
        return b""
    header = FLOOR / cluster["name"] / f"{face_name}.h"
    if not header.exists():
        return b""
    return header.read_bytes()


def binary_bytes_of(name: str, arch: str) -> bytes:
    """The Binary object's payload: the placeholder signature.

    The real bytes come from the floor's own compiler (the
    self-host round); the seed ships the signature so the band
    opens and the tree walks today.
    """
    return f"{name}:{arch}".encode()


def parse_info(info: str) -> dict:
    """The wiring of an info field: {'type.face': 6, 'arch': 40} ..."""
    out = {}
    for m in re.finditer(r"([\w.]+)\s*→\s*(\d+)", info):
        out[m.group(1)] = int(m.group(2))
    return out
