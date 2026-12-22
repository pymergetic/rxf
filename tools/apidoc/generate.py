"""The page writer: headers as data become MyST pages, deterministically.

THE FORMS (docs/specs/api/index.md — the D1 round):

1. THE CLUSTER PAGES — one MyST page per cluster (core, index,
   band, alloc, edition, compiler, bootstrap, compress, run, op)
   plus the types page (the canonical types + the caps bit map):
   every door a section with its C signature, the semantics from
   the header comment, the refusals, the C++ wrapper and the
   python name.
2. THE NARRATIVES — pure-comment headers (``docs/api_src/
   narrative_*.h``) rendered into prose chapters: the user journey
   through the doors, pointing at the generated reference.
3. THE .RX CHAPTERS — documentation chapters written as .rx
   files (``docs/api_src/*.rx``), lowered and printed through the
   python seat's flow doors (the two-way law). The test proves
   the round trip; the pages copy the sources beside the docs so
   sphinx renders them with the rx lexer.

Determinism: the same headers produce byte-identical pages. No
timestamps, no absolute paths, no environment in the output.
"""

from __future__ import annotations

import re
import shutil
from pathlib import Path

from .parse import (
    Header,
    python_face_map,
    python_names_of,
    read_tree,
)

ROOT = Path(__file__).resolve().parents[2]
PACKAGE = ROOT / "src" / "pymergetic" / "rxf"
SRC_ROOT = ROOT / "src"
API_DIR = ROOT / "docs" / "specs" / "api"
API_SRC = ROOT / "docs" / "api_src"

CLUSTERS = [
    "core",
    "index",
    "band",
    "alloc",
    "edition",
    "compiler",
    "bootstrap",
    "compress",
    "run",
    "flow",
    "op",
]

# the clusters whose doors have no python binding: the page says
# so honestly — a missing fill is a stub the prove names
NO_PYTHON = {"alloc", "run", "compress"}


# ---------------------------------------------------------------------------
# the small writers


def fence(text: str, lang: str = "c") -> str:
    """A fenced code block."""
    return f"```{lang}\n{text}\n```"


def para(text: str) -> list[str]:
    """A prose paragraph, wrapped at 88 columns."""
    words = text.split()
    lines: list[str] = []
    line: list[str] = []
    width = 0
    for word in words:
        if width + len(word) + 1 > 88 and line:
            lines.append(" ".join(line))
            line, width = [], 0
        line.append(word)
        width += len(word) + 1
    if line:
        lines.append(" ".join(line))
    return lines


def doc_refs(comment: str) -> list[str]:
    """The docs/specs paths a header comment names, as {doc} targets.

    The pages live in docs/specs/api/ — the architecture pages
    sit one level up, so the targets stay relative (the house
    style of the existing docs).
    """
    refs = []
    for match in re.finditer(r"docs/specs/([A-Za-z0-9_/.-]+?\.md)", comment):
        refs.append("../" + match.group(1).removesuffix(".md"))
    return sorted(set(refs))


def refusals_of(comment: str) -> str:
    """The refusal sentence of a semantics comment, "" when none.

    The floor's refusal law: a door's header comment names the -1
    (or the refusal word) with its cases. The page carries the
    sentence verbatim — no invented semantics.
    """
    match = re.search(r"(Returns[^.]*?\.)", comment)
    return match.group(1) if match else ""


def members_table(fields: tuple[tuple[str, str], ...]) -> str:
    """A struct/enum's members as a table."""
    rows = ["| member | says |", "|---|---|"]
    for name, comment in fields:
        rows.append(f"| `{name}` | {comment or '—'} |")
    return "\n".join(rows)


def defines_table(defines: list) -> str:
    """The #define constants as a table (name, value, says)."""
    rows = ["| constant | value | says |", "|---|---|---|"]
    for define in defines:
        value = re.sub(r"/\*.*?\*/", "", define.value).strip()
        rows.append(f"| `{define.name}` | `{value}` | {define.comment or '—'} |")
    return "\n".join(rows)


# ---------------------------------------------------------------------------
# the door section


def _cxx_path(header: Header) -> str:
    """The C++ namespace path of a header (the path is the name)."""
    parts = header.module.split(".")
    return "::".join(parts[2:])


def door_section(header: Header, cluster_exports: list[str]) -> list[str]:
    """One door of a cluster as a page section.

    The law: the section carries the door's C signature, the
    semantics from the header comment (verbatim), the refusals,
    the C++ wrapper and the python name — nothing else. A thin
    header stays thin; the page never pads.
    """
    lines = [f"## `{header.module}`", ""]

    # the job — the header's own lead
    if header.lead:
        lines += para(header.lead)
        lines.append("")

    # the docs references
    refs = doc_refs(header.lead)
    if refs:
        ref_list = ", ".join(f"{{doc}}`{r}`" for r in refs)
        lines += para(f"The law: {ref_list}.")
        lines.append("")

    # the C face: functions, then the typedefs and the constants
    for fn in header.functions:
        lines += _function_block(header, fn, cluster_exports)
    for typedef in header.typedefs:
        lines += _typedef_block(header, typedef)
    if header.defines:
        lines.append(f"### The constants of `{header.module}`")
        lines.append("")
        lines.append(defines_table(header.defines))
        lines.append("")

    lines += _faces_block(header, cluster_exports)
    return lines


def _function_block(
    header: Header, fn, cluster_exports: list[str], level: int = 3
) -> list[str]:
    """One function declaration: signature, semantics, refusals."""
    del header, cluster_exports  # the faces come in their own block
    head = "#" * level
    lines = [f"{head} `{fn.name}`", "", fence(fn.signature), ""]
    if fn.comment:
        lines += para(fn.comment)
        lines.append("")
        refusal = refusals_of(fn.comment)
        if refusal:
            lines += para(f"**Refusals.** {refusal}")
            lines.append("")
    return lines


def _typedef_block(header: Header, typedef, level: int = 3) -> list[str]:
    """One typedef: the semantics and the member table or the body."""
    del header  # the header's own face block names the module
    head = "#" * level
    lines = [f"{head} `{typedef.name}`", ""]
    if typedef.comment:
        lines += para(typedef.comment)
        lines.append("")
    if typedef.fields:
        lines.append(members_table(typedef.fields))
        lines.append("")
    else:
        lines.append(fence(typedef.body))
        lines.append("")
    return lines


def _faces_block(header: Header, cluster_exports: list[str]) -> list[str]:
    """The C++ and python faces of a header."""
    lines: list[str] = []
    if header.cxx is not None:
        namespace = header.cxx.namespace
        if header.cxx.wrappers:
            for name, sig in header.cxx.wrappers:
                lines.append(f"**C++** — `{namespace}::{name}`:")
                lines.append("")
                lines.append(fence(sig, "cpp"))
                lines.append("")
        elif header.cxx.constants:
            names = ", ".join(f"`{namespace}::{n}`" for n, _v in header.cxx.constants)
            lines += para(f"**C++** — the constants {names}.")
            lines.append("")
        else:
            lines += para(
                f"**C++** — `{namespace}`: the extern \"C\" face; the header "
                "declares no C++ wrappers."
            )
            lines.append("")

    cluster = header.path.parent.name
    if cluster in NO_PYTHON:
        lines += para(
            "**Python** — no binding this round: the cluster's doors work "
            "through the C, C++ and firmware seats (a missing fill is a stub "
            "the prove names, not a dark port)."
        )
        lines.append("")
    else:
        names = python_names_of(header, cluster_exports)
        if names:
            joined = ", ".join(names)
            module = header.path.parent.name
            lines += para(
                f"**Python** — `from pymergetic.rxf.intrinsic.{module} import "
                f"{joined}`."
            )
            lines.append("")
        else:
            lines += para(
                "**Python** — the binding of this package carries no name of "
                "this leaf."
            )
            lines.append("")
    return lines


# ---------------------------------------------------------------------------
# the cluster page


def cluster_page(cluster: str, tree: list[Header]) -> str:
    """One cluster's page: the package face, then the doors in
    file-is-the-path order."""
    faces = python_face_map(PACKAGE)
    cluster_exports = faces.get(cluster, [])

    lines = [f"# The `{cluster}` cluster", ""]
    package_face = next(
        (h for h in tree
         if h.path.name == "__init__.h" and h.path.parent.name == cluster),
        None,
    )
    if package_face is not None and package_face.lead:
        lines += para(package_face.lead)
        lines.append("")
        # the package face's own declarations: the shared shapes and
        # helpers (no Face of their own — the header law)
        for fn in package_face.functions:
            lines += _function_block(package_face, fn, cluster_exports, level=2)
        for typedef in package_face.typedefs:
            lines += _typedef_block(package_face, typedef, level=2)
        if package_face.defines:
            lines.append(
                f"## The constants of `pymergetic.rxf.intrinsic.{cluster}`"
            )
            lines.append("")
            lines.append(defines_table(package_face.defines))
            lines.append("")

    leaf_headers = [
        h for h in tree
        if h.path.parent.name == cluster and h.path.name != "__init__.h"
    ]
    for header in leaf_headers:
        lines += door_section(header, cluster_exports)
    return "\n".join(lines) + "\n"


def types_page(tree: list[Header]) -> str:
    """The types page: the canonical types and the caps bit map."""
    lines = [
        "# The type faces",
        "",
    ]
    package_face = next(
        (h for h in tree if h.path.name == "__init__.h" and h.path.parent.name == "types"),
        None,
    )
    if package_face is not None and package_face.lead:
        lines += para(package_face.lead)
        lines.append("")
    type_headers = [
        h for h in tree if h.path.parent.name == "types" and h.path.name != "__init__.h"
    ]
    for header in type_headers:
        lines += door_section(header, [])
    return "\n".join(lines) + "\n"


# ---------------------------------------------------------------------------
# the narratives


NARRATIVE_ORDER = [
    "narrative_open_a_band.h",
    "narrative_walk_objects.h",
    "narrative_lay_objects.h",
    "narrative_boot_chain.h",
    "narrative_run_composed.h",
    "narrative_lower_print.h",
]


def narrative_files() -> list[Path]:
    """The narrative pseudo-headers in their fixed chapter order."""
    return [API_SRC / name for name in NARRATIVE_ORDER if (API_SRC / name).exists()]


def render_narrative(path: Path) -> str:
    """A pure-comment header as a narrative MyST page.

    The pseudo-header is all comment — the extractor strips the
    box stars and emits the prose. A heading line inside the
    comment starts with `#`: the first is the page title, the
    rest shift one level down.
    """
    text = path.read_text()
    comment = re.match(r"\s*/\*(.*?)\*/", text, flags=re.DOTALL)
    if not comment:
        raise ValueError(f"{path}: a narrative is one comment block")
    body = comment.group(1)

    lines: list[str] = []
    saw_title = False
    for raw in body.splitlines():
        stripped = raw.strip()
        line = stripped[1:].lstrip() if stripped.startswith("*") else stripped
        if not line:
            if lines and lines[-1] != "":
                lines.append("")
            continue
        if line.startswith("#") and not saw_title:
            level = len(line) - len(line.lstrip("#"))
            heading = line[level:].strip()
            lines.append(f"# {heading}")
            saw_title = True
        else:
            lines.append(line)
    return "\n".join(lines).strip() + "\n"


def narrative_pages() -> list[tuple[str, str]]:
    """Every narrative chapter as (stem, page)."""
    return [(path.stem, render_narrative(path)) for path in narrative_files()]


def rx_chapter_page() -> str:
    """The .rx chapters page: the band-born documentation sources.

    The chapters are .rx files — lowered and printed through the
    python seat's flow doors (the two-way law); the test proves
    the round trip. This page carries each chapter's source in
    full: they are the seed of the band-born documentation the
    viewer will render.
    """
    lines = [
        "# The .rx chapters",
        "",
        "```{admonition} Band-born documentation",
        "These chapters are `.rx` files (docs/api_src/*.rx) — the",
        "two-way law: they lower through `flow.lower` onto a band",
        "and print back through `flow.print` to the canonical form.",
        "The test `tests/test_rxf_apidoc.py` proves the round trip",
        "on every chapter: lower → print → lower lays the same",
        "objects. The constructs stay to what lower supports today:",
        "docstrings, `##` notes, imports, consts, structs, defs.",
        "```",
        "",
    ]
    for rx in sorted(API_SRC.glob("*.rx")):
        source = rx.read_text().rstrip()
        title = source.splitlines()[0].strip().strip('"').rstrip('"').rstrip(".")
        lines.append(f"## `{rx.name}` — {title}")
        lines.append("")
        lines.append("```rx")
        lines.append(source)
        lines.append("```")
        lines.append("")
    return "\n".join(lines) + "\n"


def cluster_page_name(cluster: str) -> str:
    """The page file name of a cluster.

    The id & index cluster is `index` — its page cannot take the
    section's own name (api/index.md is the section root), so it
    spells itself twice: `index` the page is `cluster_index`.
    """
    if cluster == "index":
        return "cluster_index"
    return cluster


# ---------------------------------------------------------------------------
# the generated index


def index_page(tree: list[Header]) -> str:
    """The API index: what this section is, how to regenerate."""
    counts = {
        cluster: len([
            h for h in tree
            if h.path.parent.name == cluster and h.path.name != "__init__.h"
        ])
        for cluster in CLUSTERS
    }
    types_count = len([
        h for h in tree if h.path.parent.name == "types" and h.path.name != "__init__.h"
    ])
    lines = [
        "# API reference",
        "",
        "```{admonition} Generated — do not edit",
        "The cluster pages of this section are GENERATED from the floor's",
        "headers (`src/pymergetic/rxf/**/*.h`). The header comments are the",
        "single truth; edit a header, then regenerate with",
        "`python -m tools.apidoc` (run from the package root) and commit the",
        "pages. The test `tests/test_rxf_apidoc.py` fails when a header",
        "changed without regenerating — the doc cannot drift.",
        "```",
        "",
        "This section is the user-facing reference of the RXF API: the",
        "object doors, the band reader and writer, the allocation machinery,",
        "the edition and bootstrap chains, the compiler, the runner, the",
        "operator doors — each door's C signature, semantics, refusals, and",
        "its C++ and python faces. The architecture pages",
        "({doc}`../architecture/index`) specify the band; these pages tell a",
        "library user how to call it.",
        "",
        "The section holds three forms:",
        "",
        "1. **The cluster pages** — one page per cluster, every door a",
        "   section: signature, semantics, refusals, the C++ wrapper, the",
        "   python name. The types page carries the canonical types and",
        "   the caps bit map (the ABI vocabulary).",
        "2. **The narratives** — the user journey in prose: opening a band,",
        "   walking objects, laying objects, the boot chain, running",
        "   composed functions, the lower/print loop. The chapters point at",
        "   the generated reference.",
        "3. **The .rx chapters** — documentation written as `.rx` files",
        "   (the two-way law): lowered and printed through the python",
        "   seat's `flow.lower` and `flow.print`; the test proves the round",
        "   trip. They are the seed of the band-born documentation the",
        "   viewer will render ({doc}`rx_chapters`).",
        "",
        "## The clusters",
        "",
        "| cluster | page | doors |",
        "|---|---|---|",
    ]
    for cluster in CLUSTERS:
        lines.append(
            f"| `{cluster}` | {{doc}}`{cluster_page_name(cluster)}` | {counts[cluster]} |"
        )
    lines.append(f"| `types` | {{doc}}`types` | {types_count} |")
    lines.append("")
    lines.append("```{toctree}")
    lines.append(":hidden:")
    lines.append("")
    lines.extend(cluster_page_name(c) for c in CLUSTERS)
    lines.append("types")
    for stem, _page in narrative_pages():
        lines.append(stem)
    lines.append("rx_chapters")
    lines.append("```")
    lines.append("")
    return "\n".join(lines) + "\n"


# ---------------------------------------------------------------------------
# the report


def thin_headers(tree: list[Header]) -> list[str]:
    """The headers whose comments are too thin to carry semantics.

    The law: the extractor never invents semantics. A door whose
    comment is missing or under 25 characters is thin — the
    report names it for the owner; the page stays thin.
    """
    thin = []
    for header in tree:
        for fn in header.functions:
            if fn.thin:
                thin.append(f"{header.path.name}: {fn.name}")
    return sorted(set(thin))


def report(tree: list[Header], pages: dict[str, str]) -> str:
    """The generation report: counts, thin pages, the honest state."""
    functions = sum(len(h.functions) for h in tree)
    thin = thin_headers(tree)
    lines = [
        "apidoc report",
        "=============",
        "",
        f"headers read:        {len(tree)}",
        f"pages written:       {len(pages)}",
        f"functions declared:  {functions}",
        f"typedefs:            {sum(len(h.typedefs) for h in tree)}",
        f"constants:           {sum(len(h.defines) for h in tree)}",
        f"thin comments:       {len(thin)}",
        "",
    ]
    if thin:
        lines.append("thin headers (the page stays thin, no padding):")
        lines.extend(f"  - {name}" for name in thin)
    else:
        lines.append("no thin header comments: every declared function carries semantics")
    return "\n".join(lines) + "\n"


# ---------------------------------------------------------------------------
# the writer


def generate() -> dict[str, str]:
    """Every generated page as a dict: file name -> text.

    Deterministic: the same tree makes the same pages.
    """
    tree = read_tree(PACKAGE, SRC_ROOT)
    pages: dict[str, str] = {}
    for cluster in CLUSTERS:
        pages[f"{cluster_page_name(cluster)}.md"] = cluster_page(cluster, tree)
    pages["types.md"] = types_page(tree)
    for stem, page in narrative_pages():
        pages[f"{stem}.md"] = page
    pages["rx_chapters.md"] = rx_chapter_page()
    pages["index.md"] = index_page(tree)
    return pages


def write(pages: dict[str, str]) -> None:
    """Write the pages to docs/specs/api/ — committed, deterministic."""
    API_DIR.mkdir(parents=True, exist_ok=True)
    # a page that moved or went away must not stay behind
    for old in API_DIR.glob("*.md"):
        if old.name not in pages:
            old.unlink()
    for name, text in pages.items():
        (API_DIR / name).write_text(text)
    # the .rx chapters render as literal sources beside the pages
    rx_dir = API_DIR / "rx"
    rx_dir.mkdir(exist_ok=True)
    for old in rx_dir.glob("*.rx"):
        old.unlink()
    for rx in sorted(API_SRC.glob("*.rx")):
        shutil.copy(rx, rx_dir / rx.name)


def main() -> int:
    """Generate the pages, write them, print the report."""
    pages = generate()
    write(pages)
    tree = read_tree(PACKAGE, SRC_ROOT)
    print(report(tree, pages), end="")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
