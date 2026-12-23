#!/usr/bin/env python
"""Serve the band viewer: one static page, one JSON API, no framework.

Usage (the report names this command):

    python tools/viewer/serve.py <bandfile> [<bandfile> ...]

Each argument is a band file; a packed ``[seat][band]`` image
opens via the magic scan (tests/test_rxf_pack_seated.py — the
law). The server answers:

    GET /                        the page (tools/viewer/_static/)
    GET /api/bands               the band list
    GET /api/band/<i>            the full graph of band i
    GET /api/band/<i>/raw?from=&len=   a raw hex window
    GET /api/band/<i>/object/<off>      the deep view of one object
    GET /api/band/<i>/docs       the docs browse of band i (round V2:
                                 the band's own documentation — chapters,
                                 docstrings, notes — with their anchors)
    GET /api/band/<i>/mtime      the mtime the watch checkbox polls

Python seat only — no new dependencies (http.server, the python
faces of the binding).
"""

from __future__ import annotations

import argparse
import json
import sys
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlparse

STATIC = Path(__file__).resolve().parent / "_static"

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))

from tools.viewer.bands import BandRegistry


def make_handler(registry: BandRegistry) -> type[BaseHTTPRequestHandler]:
    """The request handler, closed over the registry."""

    class ViewerHandler(BaseHTTPRequestHandler):
        def log_message(self, format: str, *args: object) -> None:
            pass  # quiet: the report names the command, not the chatter

        def _send_json(self, code: int, payload: object) -> None:
            body = json.dumps(payload).encode("utf-8")
            self.send_response(code)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)

        def _send_file(self, path: Path, content_type: str) -> None:
            try:
                body = path.read_bytes()
            except OSError:
                self._send_json(404, {"error": f"no asset at {path.name}"})
                return
            self.send_response(200)
            self.send_header("Content-Type", content_type)
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(body)

        def do_GET(self) -> None:
            url = urlparse(self.path)
            parts = [p for p in url.path.split("/") if p]
            try:
                self._route(url, parts)
            except Exception as exc:  # noqa: BLE001 — the page never crashes
                self._send_json(500, {"error": f"{type(exc).__name__}: {exc}"})


        def _route(self, url, parts: list[str]) -> None:
            if not parts:
                self._send_file(STATIC / "index.html", "text/html; charset=utf-8")
                return
            if parts[0] == "viewer.js":
                self._send_file(STATIC / "viewer.js", "application/javascript")
                return
            if parts[0] == "viewer.css":
                self._send_file(STATIC / "viewer.css", "text/css")
                return
            if parts[0] != "api" or len(parts) < 2:
                self._send_json(404, {"error": f"no route for {url.path}"})
                return
            if parts[1] == "bands" and len(parts) == 2:
                self._send_json(200, {"bands": registry.list()})
                return
            if parts[1] == "band":
                self._route_band(url, parts)
                return
            self._send_json(404, {"error": f"no route for {url.path}"})

        def _route_band(self, url, parts: list[str]) -> None:
            if len(parts) < 3 or not parts[2].isdigit():
                self._send_json(404, {"error": "the band index must be a number"})
                return
            i = int(parts[2])
            if i >= len(registry):
                self._send_json(404, {"error": f"band {i} is not in the list"})
                return
            if len(parts) == 3:
                self._send_json(200, registry.open(i).graph())
                return
            try:
                band = registry.open(i)
            except (OSError, ValueError) as exc:
                self._send_json(500, {"error": str(exc)})
                return
            tail = parts[3]
            if tail == "raw" and len(parts) == 4:
                query = parse_qs(url.query)
                start = int(query.get("from", ["0"])[0])
                length = int(query.get("len", ["512"])[0])
                self._send_json(200, band.raw(start, length))
                return
            if tail == "docs" and len(parts) == 4:
                # THE DOCS BROWSE (round V2): the band's own
                # documentation — the docs entries the graph's
                # decoder wires (chapters, docstrings, notes), with
                # their anchors. Read-only: the viewer never writes.
                self._send_json(200, {"docs": band.graph()["docs"]})
                return
            if tail == "object" and len(parts) == 5 and parts[4].isdigit():
                try:
                    self._send_json(200, band.deep(int(parts[4])))
                except ValueError as exc:
                    self._send_json(404, {"error": str(exc)})
                return
            if tail == "mtime" and len(parts) == 4:
                self._send_json(200, {"mtime": band.mtime()})
                return
            self._send_json(404, {"error": f"no route for {url.path}"})

    return ViewerHandler


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="serve.py",
        description="The band viewer: a graphical, off-band window onto band files.",
    )
    parser.add_argument("bands", nargs="+", help="band files (packed images open via the magic scan)")
    parser.add_argument("--host", default="127.0.0.1", help="the interface to bind")
    parser.add_argument("--port", type=int, default=8765, help="the port to bind")
    args = parser.parse_args(argv)

    registry = BandRegistry(args.bands)
    handler = make_handler(registry)
    server = ThreadingHTTPServer((args.host, args.port), handler)
    print(f"the band viewer: http://{args.host}:{args.port}/", file=sys.stderr)
    for entry in registry.list():
        state = "ok" if entry["ok"] else f"REFUSED: {entry['error']}"
        print(f"  [{entry['i']}] {entry['path']} — {state}", file=sys.stderr)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
