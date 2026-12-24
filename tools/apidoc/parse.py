"""The header reader: declarations, comments, constants, typedefs, wrappers.

One module, one law: the header text is the truth. Nothing here
interprets or rewrites; it reads the shapes every floor header
follows (docs/specs/architecture/module-layout.md — the naming
law, the leaf law) and answers them as data:

- the leading block comment of a header (the job, the doc
  references, the naming paragraph)
- the inline comment blocks before each declaration (the
  semantics)
- the declarations themselves: functions (the full C
  signature), typedefs (structs, enums, aliases) and the
  ``#define`` constants with their trailing comments
- the C++ face: the ``namespace`` block of the ``__cplusplus``
  half — its inline wrappers, constants and type aliases
- the python face: the names a cluster's ``__init__.py``
  exports (the nanobind names of the binding)

The comment blanking keeps byte offsets: every comment body is
replaced by spaces (newlines preserved), so a declaration's
offset in the skeleton is its offset in the original text —
the semantics attach by position, never by guess.
"""

from __future__ import annotations

import re
from dataclasses import dataclass, field
from pathlib import Path

# the words that can precede a CALL of a door name, never a
# declaration (the same law tests/test_rxf_scheme.py holds)
CALL_KEYWORDS = ("return", "if", "for", "while", "switch", "sizeof", "else", "do", "case")


# ---------------------------------------------------------------------------
# the data shapes


@dataclass(frozen=True)
class Define:
    """One ``#define`` constant of the header."""

    name: str
    value: str
    comment: str  # the trailing /* … */ on the same line, "" when none


@dataclass(frozen=True)
class Typedef:
    """One typedef of the header: a struct, an enum or an alias."""

    name: str
    kind: str  # "struct" | "enum" | "alias"
    body: str  # the full declaration text, normalized
    comment: str  # the preceding comment block, "" when none
    fields: tuple[tuple[str, str], ...] = ()  # struct/enum members (name, comment)


@dataclass(frozen=True)
class Function:
    """One function declaration: the ABI face of a door or helper."""

    name: str
    signature: str  # the full C signature, normalized
    comment: str  # the preceding comment block: the semantics
    thin: bool  # no comment, or too thin to carry semantics


@dataclass(frozen=True)
class CxxFace:
    """The C++ half of a header: the namespace block's own names."""

    namespace: str
    constants: tuple[tuple[str, str], ...]  # inline constexpr name -> value
    wrappers: tuple[tuple[str, str], ...]  # inline wrapper name -> signature
    types: tuple[str, ...]  # using aliases


@dataclass
class Header:
    """One parsed header of the tree."""

    path: Path
    module: str  # the dotted python path, e.g. pymergetic.rxf.intrinsic.core.find
    lead: str  # the leading comment block (before the include guard)
    naming: str  # the "Naming" paragraph of the lead, "" when the header has none
    defines: list[Define] = field(default_factory=list)
    typedefs: list[Typedef] = field(default_factory=list)
    functions: list[Function] = field(default_factory=list)
    cxx: CxxFace | None = None


# ---------------------------------------------------------------------------
# the comment readers


def blank_comments(text: str) -> tuple[str, list[tuple[int, int, str]]]:
    """The text with every /* */ body blanked (offsets preserved).

    Every comment character except newlines becomes a space, so a
    declaration's offset in the skeleton is its offset in the
    original text. The comment spans answer the bodies.
    """
    spans: list[tuple[int, int, str]] = []

    def blank(match: re.Match[str]) -> str:
        spans.append((match.start(), match.end(), match.group(1)))
        return re.sub(r"[^\n]", " ", match.group(0))

    return re.sub(r"/\*(.*?)\*/", blank, text, flags=re.DOTALL), spans


def clean_comment(comment: str) -> str:
    """A comment block as prose: the box stars dropped, lines joined.

    A path broken across lines (``docs/specs/architecture/`` at one
    line's end, the file name at the next's start) joins without a
    space — the header comment's own wrapping style. A word broken
    at a HYPHEN or an UNDERSCORE (``canon-`` + ``ical``, ``tier_`` +
    ``bridge``) joins the same way: the break is the column wrap,
    the word is one word.
    """
    lines = []
    for raw in comment.splitlines():
        line = raw.strip()
        if line.startswith("*"):
            line = line[1:].lstrip()
        lines.append(line.strip())
    while lines and not lines[0]:
        lines.pop(0)
    while lines and not lines[-1]:
        lines.pop()
    out = ""
    for line in lines:
        if not line:
            continue
        if out and out[-1] in "/-_":
            out += line
        else:
            out += (" " if out else "") + line
    return out


def lead_comment(text: str) -> str:
    """The leading comment block of a header (before the include guard)."""
    match = re.match(r"\s*/\*(.*?)\*/", text, flags=re.DOTALL)
    return clean_comment(match.group(1)) if match else ""


def naming_of(lead: str) -> str:
    """The Naming paragraph of a header's lead comment, "" when absent."""
    match = re.search(
        r"Naming \(docs/specs/architecture/module-layout\.md\):\s*(.*?)(?:\.\s|$)",
        lead,
    )
    return match.group(1).strip() if match else ""


def signature_of(code: str) -> str:
    """A declaration's code as a one-line normalized signature."""
    one = " ".join(code.split())
    one = re.sub(r"\s*\(\s*", "(", one)
    one = re.sub(r"\s*\)\s*", ")", one)
    one = re.sub(r"\s*,\s*", ", ", one)
    one = re.sub(r"\s*;\s*$", "", one)
    return one.strip()


def trailing_comment(line: str) -> str:
    """The /* … */ comment at a line's end, "" when the line has none."""
    match = re.search(r"/\*\s*(.*?)\s*\*/\s*$", line)
    return match.group(1) if match else ""


def comment_before(
    code: str, spans: list[tuple[int, int, str]], at: int
) -> str:
    """The comment block that stands immediately before offset ``at``.

    A declaration's semantics are the comment block standing right
    above it — only whitespace between the comment's end and the
    declaration's start.
    """
    for start, end, body in reversed(spans):
        if end <= at and not code[end:at].strip():
            return clean_comment(body)
    return ""


# ---------------------------------------------------------------------------
# the tree names (module-layout.md: the path is the name)


def dotted_module(header: Path, src_root: Path) -> str:
    """The dotted python path of a header: the folder path plus the leaf."""
    rel = header.relative_to(src_root)
    parts = list(rel.with_suffix("").parts)
    if parts[-1] == "__init__":
        parts.pop()
    return ".".join(parts)


def c_prefixes_of(header: Path, src_root: Path) -> list[str]:
    """The C prefixes a header declares under.

    The leaf law (plan.md): a leaf ``<name>.h`` declares
    ``pymergetic_rxf_<folder path>_<name>…`` — the prefix carries
    the leaf name. The package face ``__init__.h`` declares the
    names of its own module: ``pymergetic_rxf_<folder path>_…``.
    Longest first: the leaf prefix is the more specific one.
    """
    rel = header.parent.relative_to(src_root)
    folder = "_".join(rel.parts) + "_"
    prefixes = [folder]
    if header.name != "__init__.h":
        prefixes.append(folder + header.stem + "_")
    return sorted(prefixes, key=len, reverse=True)


# ---------------------------------------------------------------------------
# the declaration readers


def _find_close(code: str, open_at: int) -> int:
    """The index of the ``)`` matching the ``(`` at ``open_at``."""
    depth = 0
    for i in range(open_at, len(code)):
        if code[i] == "(":
            depth += 1
        elif code[i] == ")":
            depth -= 1
            if depth == 0:
                return i
    return -1


def _find_brace_close(code: str, open_at: int) -> int:
    """The index of the ``}`` matching the ``{`` at ``open_at``."""
    depth = 0
    for i in range(open_at, len(code)):
        if code[i] == "{":
            depth += 1
        elif code[i] == "}":
            depth -= 1
            if depth == 0:
                return i
    return -1


def read_functions(
    code: str, spans: list[tuple[int, int, str]], prefixes: list[str]
) -> list[Function]:
    """Every function declaration of the code skeleton.

    A declaration names a function of the header's own prefixes
    (the naming law) and starts a line — a call keyword never
    declares (``return door(...)`` calls, it does not declare).
    Static inline helpers count: they are the header's ABI to C
    callers. The signature runs to the closing paren; the
    semantics are the comment block above.
    """
    functions: list[Function] = []
    seen: set[str] = set()
    not_call = "".join(rf"(?!{kw}\b)" for kw in CALL_KEYWORDS)
    alternatives = "|".join(re.escape(p) + r"[a-z0-9_]*" for p in prefixes)
    pattern = re.compile(
        r"(?:^|\n)(" + not_call + r"[A-Za-z_][\w \t]*?[\w\*])[ \t]+("
        + alternatives
        + r")[ \t]*\("
    )
    for match in pattern.finditer(code):
        name = match.group(2)
        if name in seen:
            continue
        close_at = _find_close(code, code.find("(", match.start(2)))
        if close_at == -1:
            continue
        sig = signature_of(code[match.start(1) : close_at + 1])
        comment = comment_before(code, spans, match.start(1))
        seen.add(name)
        functions.append(
            Function(
                name=name,
                signature=sig,
                comment=comment,
                thin=not comment or len(comment) < 25,
            )
        )
    return functions


def read_defines(text: str, prefixes: list[str]) -> list[Define]:
    """Every ``#define`` constant of the header.

    The constants carry the prefix of their field (bit-map.md):
    the bit of ``inherit.bases.count`` is
    ``PYMERGETIC_RXF_TYPES_OBJECT_INHERIT_BASES_COUNT``. The C
    macros are upper case (module-layout.md) — the prefixes match
    case-insensitively through their upper-case spelling.

    A constant's semantics ride its trailing comment — or the
    comment block standing immediately above the ``#define``
    when the line carries none (the D6 pad: a header whose
    constant is explained by the prose right above it answers
    that prose; the same law the declarations follow, no second
    truth).
    """
    defines: list[Define] = []
    upper = [p.upper() for p in prefixes]
    guard = re.compile(r"[A-Z0-9_]+_H$")
    alternatives = "|".join(re.escape(p) + r"[A-Z0-9_]+" for p in upper)
    pattern = re.compile(
        r"^#define\s+(" + alternatives + r")(.*)$",
        re.MULTILINE,
    )
    for match in pattern.finditer(text):
        name = match.group(1)
        if guard.search(name):
            continue  # the include guard, not a constant
        line = match.group(2).strip()
        comment = trailing_comment(line)
        if not comment:
            code, spans = blank_comments(text)
            comment = comment_before(code, spans, match.start())
        value = re.sub(r"/\*.*?\*/", "", line).strip()
        defines.append(Define(name=name, value=value, comment=comment))
    return defines


def _typedef_name(body: str) -> str | None:
    """The declared name of a typedef body: struct, function pointer, alias."""
    braced = re.search(r"\}\s*([A-Za-z_]\w*)\s*;\s*$", body)
    if braced:
        return braced.group(1)
    fnptr = re.search(r"\(\s*\*\s*([A-Za-z_]\w*)\s*\)", body)
    if fnptr:
        return fnptr.group(1)
    alias = re.search(r"([A-Za-z_]\w*)\s*;\s*$", body)
    return alias.group(1) if alias else None


def _typedef_members(body: str, kind: str) -> tuple[tuple[str, str], ...]:
    """The member lines of a struct/enum body: (name, comment).

    A comment-only line never declares (the D6 fix): the block
    comments inside a struct body — the prose between members —
    once mistook a word of their own text for a member name
    (``words[]`` in ``* the count words in words[]`` answered as
    a member ``words``). A line whose comment-free remainder is
    empty, or whose text is still open comment prose (a
    continuation line of a block comment: no ``/*`` on it, its
    comment-free remainder is prose, not a declaration), is not
    a member line. The honest shape: a member line DECLARES —
    its comment-free remainder ends in ``;`` (a struct) or names
    the enum's ``=``/``,``, and it does not start a comment.
    """
    inner = re.search(r"\{(.*)\}", body, flags=re.DOTALL)
    if not inner:
        return ()
    members: list[tuple[str, str]] = []
    open_comment = False
    for raw in inner.group(1).splitlines():
        stripped = raw.strip()
        # the block-comment state: a line inside a /* ... */ block
        if open_comment:
            if "*/" in stripped:
                open_comment = False
            continue
        if "/*" in stripped and "*/" not in stripped:
            open_comment = True
            continue
        line = trailing_comment(raw)
        bare = re.sub(r"/\*.*?\*/", "", raw).strip()
        if not bare or bare.startswith(("/*", "*", "typedef", "struct", "enum", "}")):
            continue
        look = r"[:;\[]" if kind == "struct" else r"[=,;]"
        member = re.search(r"\b([A-Za-z_]\w*)\s*(?=\s*" + look + r")", bare)
        if member and member.group(1) != "int":
            members.append((member.group(1), line))
    return tuple(members)


def read_typedefs(
    code: str, spans: list[tuple[int, int, str]], prefixes: list[str], text: str = ""
) -> list[Typedef]:
    """Every typedef of the code skeleton: structs, enums, aliases.

    ``text`` (the original header) carries the member comments —
    the skeleton blanks them; the offsets match, so the raw
    slice of ``text`` reads them back.
    """
    typedefs: list[Typedef] = []
    pattern = re.compile(r"(?:^|\n)[ \t]*typedef\s+")
    for match in pattern.finditer(code):
        start = code.find("typedef", match.start())
        # the body runs to the ; that closes the declaration — a
        # function-pointer typedef holds its own parens, a struct
        # its braces; the first ; OUTSIDE them is the end
        i = start
        depth_paren = 0
        depth_brace = 0
        semi = -1
        while i < len(code):
            ch = code[i]
            if ch == "(":
                depth_paren += 1
            elif ch == ")":
                depth_paren -= 1
            elif ch == "{":
                depth_brace += 1
            elif ch == "}":
                depth_brace -= 1
            elif ch == ";" and depth_paren == 0 and depth_brace == 0:
                semi = i
                break
            i += 1
        if semi == -1:
            continue
        body = code[start : semi + 1]
        name = _typedef_name(body)
        if name is None or not any(
            name.startswith(p) and len(name) > len(p) for p in prefixes
        ):
            continue  # no name of this module (the naming law)
        kind_match = re.match(r"typedef\s+(struct|enum)?", body)
        kind = kind_match.group(1) if kind_match and kind_match.group(1) else "alias"
        typedefs.append(
            Typedef(
                name=name,
                kind=kind,
                body=signature_of(body),
                comment=comment_before(code, spans, start),
                fields=_typedef_members(
                    text[start : semi + 1] if text else body, kind
                ),
            )
        )
    return typedefs


# ---------------------------------------------------------------------------
# the C++ face


def read_cxx_face(text: str) -> CxxFace | None:
    """The ``__cplusplus`` half: the namespace block's own names.

    The namespace is the path (module-layout.md): a door's C++
    face is the folder namespace with the wrapper inside
    (``pymergetic::rxf::intrinsic::core::find``), a type leaf is
    its own namespace (``pymergetic::rxf::types::object``). The
    reader takes every ``pymergetic::rxf::`` namespace block the
    header holds — no hardcoded spelling.
    """
    namespace = ""
    constants: list[tuple[str, str]] = []
    wrappers: list[tuple[str, str]] = []
    types: list[str] = []
    for match in re.finditer(r"namespace\s+(pymergetic::rxf[\w:]*)\s*\{", text):
        if not namespace:
            namespace = match.group(1)
        open_at = text.find("{", match.start())
        close_at = _find_brace_close(text, open_at)
        if close_at == -1:
            continue
        block, _ = blank_comments(text[open_at + 1 : close_at])
        constants.extend(
            (m.group(1), m.group(2).strip())
            for m in re.finditer(
                r"inline\s+constexpr\s+[\w:]+\s+(\w+)\s*=\s*([^;]+);", block
            )
        )
        types.extend(m.group(1) for m in re.finditer(r"using\s+(\w+)\s*=", block))
        for m in re.finditer(r"static\s+inline\s+[\w \t:]*?\s*\w+\s*\(", block):
            name_match = re.search(r"(\w+)\s*\($", m.group(0))
            if not name_match:
                continue
            close = _find_close(block, block.find("(", m.start()))
            if close == -1:
                continue
            wrappers.append(
                (name_match.group(1), signature_of(block[m.start() : close + 1]))
            )
    if not namespace:
        return None
    return CxxFace(
        namespace=namespace,
        constants=tuple(constants),
        wrappers=tuple(wrappers),
        types=tuple(types),
    )


# ---------------------------------------------------------------------------
# the python face


def python_face_of(folder: Path) -> list[str]:
    """The exported names of a package's python face (``__init__.py``)."""
    init = folder / "__init__.py"
    if not init.exists():
        return []
    text = init.read_text()
    match = re.search(r"__all__\s*=\s*\[(.*?)\]", text, flags=re.DOTALL)
    if match:
        return re.findall(r'"([a-z0-9_]+)"', match.group(1))
    return []


def python_face_map(package: Path) -> dict[str, list[str]]:
    """Every cluster folder -> its python face exports (the binding names)."""
    faces: dict[str, list[str]] = {}
    for folder in sorted((package / "intrinsic").iterdir()):
        if folder.is_dir() and folder.name != "__pycache__":
            faces[folder.name] = python_face_of(folder)
    return faces


def python_names_of(header: Header, cluster_exports: list[str]) -> list[str]:
    """The python names of a header's faces.

    The law: a binding name is the C name without the cluster
    prefix (``pymergetic_rxf_intrinsic_core_find`` -> ``find``).
    A name counts when the cluster's python face exports it —
    the binding of the package carries it (tests/test_rxf_scheme.py
    holds the law). A leaf with no exported name says so on the
    page; a cluster with no binding at all (alloc, run, compress)
    is a stub the page names, not a dark port.
    """
    exports = set(cluster_exports)
    prefix = "pymergetic_rxf_" + "_".join(
        header.path.parent.relative_to(header.path.parent.parents[1]).parts
    ) + "_"
    names: set[str] = set()
    for fn in header.functions:
        short = fn.name.removeprefix(prefix)
        if short in exports:
            names.add(short)
    if header.path.name != "__init__.h" and header.path.stem in exports:
        names.add(header.path.stem)
    for typedef in header.typedefs:
        if typedef.kind == "enum":
            for member, _comment in typedef.fields:
                short = member.removeprefix(prefix)
                if short in exports:
                    names.add(short)
    for define in header.defines:
        short = define.name.removeprefix(prefix.upper()).lower()
        if short in exports:
            names.add(short)
    return sorted(names)


# ---------------------------------------------------------------------------
# the header reader


def read_header(header: Path, src_root: Path) -> Header:
    """One header of the tree as data."""
    text = header.read_text()
    code, spans = blank_comments(text)
    lead = lead_comment(text)
    prefixes = c_prefixes_of(header, src_root)

    return Header(
        path=header,
        module=dotted_module(header, src_root),
        lead=lead,
        naming=naming_of(lead),
        defines=read_defines(text, prefixes),
        typedefs=read_typedefs(code, spans, prefixes, text),
        functions=read_functions(code, spans, prefixes),
        cxx=read_cxx_face(text),
    )


def read_tree(package: Path, src_root: Path) -> list[Header]:
    """Every public header of the tree, in file-is-the-path order."""
    return [read_header(h, src_root) for h in sorted(package.rglob("*.h"))]
