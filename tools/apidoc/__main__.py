"""The apidoc command line: `python -m tools.apidoc` regenerates the pages.

Run from the package root. The pages land in docs/specs/api/;
the report prints to stdout. The test regenerates and diffs —
the committed pages cannot drift from the headers.
"""

from __future__ import annotations

from .generate import main

raise SystemExit(main())
