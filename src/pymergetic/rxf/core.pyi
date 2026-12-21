"""The extension module of the package: pymergetic.rxf.core.

The type face of the nanobind extension (docs/specs/architecture/
module-layout.md — the extension is private; everybody imports the
module of the folder). One submodule per package of the tree; the
python faces re-export them:

    from pymergetic.rxf.intrinsic.core import measure

The build (tools/build_ext.py) makes the module; this stub names
its face for the type checker.
"""

from typing import Any

def __getattr__(name: str) -> Any: ...
