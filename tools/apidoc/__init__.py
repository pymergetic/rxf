"""apidoc — the API reference generator: headers are the truth.

This package is the D1 round's tool: it reads the floor's headers
(``src/pymergetic/rxf/**/*.h``) and emits the user-facing API
pages under ``docs/specs/api/`` — one MyST page per cluster, plus
the narratives and this page you are reading.

THE LAW (docs/specs/api/index.md): the extractor NEVER invents
semantics. Every sentence on a generated page is a header's own
comment. When a header comment is thin, the page is thin — the
report names the thin pages, no padding with fiction.

The module is IDEAL deterministic: the same headers make the
same pages, byte for byte. ``tests/test_rxf_apidoc.py`` pins the
honesty — regenerate with ``python -m tools.apidoc`` (run from
the package root) and commit the result; the test fails when a
header changed without regenerating.
"""

from __future__ import annotations

from . import parse  # noqa: F401 — the public names re-export below
from .generate import main  # noqa: F401
