"""Sphinx configuration for the RXF specifications.

The specs are the one place where the design is written down as decided:
problem, decision, reason, proof - never a story (the stories live in
attic/docs/ideas/). The build fails on broken references and on any spec without
its status, so a stale document cannot hide.
"""

project = "RXF specifications"
author = "pymergetic"
copyright = "2026, pymergetic"  # noqa: A001 - Sphinx owns this name

extensions = [
    "myst_parser",
    "sphinx.ext.intersphinx",
    "sphinx.ext.ifconfig",
]

# MyST: markdown in, sphinx semantics out.
myst_enable_extensions = [
    "deflist",
    "fieldlist",
    "html_admonition",
    "colon_fence",
]

# A term glossary renders from definition lists; each term is citable.
myst_heading_anchors = 3

# The build is strict: a broken cross-reference is a defect, not a warning.
nitpicky = True
warnings_as_errors = {
    "myst",
    "ref",
    "doc",
}

exclude_patterns = ["_build", "Thumbs.db", ".DS_Store"]

html_theme = "alabaster"
html_title = "RXF specifications"
html_static_path = ["_static"]
