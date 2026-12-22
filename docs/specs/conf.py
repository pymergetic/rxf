"""Sphinx configuration for the RXF specifications.

Live tree only (``architecture/``).
"""

project = "RXF"
author = "pymergetic"
copyright = "2026, pymergetic"  # noqa: A001 - Sphinx owns this name

import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "_ext"))

extensions = [
    "myst_parser",
    "sphinx.ext.intersphinx",
    "rx_lexer",
]

myst_enable_extensions = [
    "deflist",
    "fieldlist",
    "html_admonition",
    "colon_fence",
]
myst_heading_anchors = 3

nitpicky = True
# Broken refs fail the build.
suppress_warnings = []

exclude_patterns = [
    "_build",
    "Thumbs.db",
    ".DS_Store",
]

# Plain code blocks are diagrams and tables, not Python.
highlight_language = "none"

html_theme = "furo"
html_title = "RXF"
html_static_path = ["_static"]
html_css_files = ["nav.css", "caps.css", "seed.css", "lower.css"]
html_js_files = ["nav.js", "caps-tips.js", "seed-tree.js"]

# PDF via ``make latexpdf`` (needs a LaTeX install).
latex_engine = "xelatex"
latex_elements = {
    "papersize": "a4paper",
    "pointsize": "11pt",
}
latex_documents = [
    ("index", "rxf.tex", "RXF", "pymergetic", "manual"),
]
