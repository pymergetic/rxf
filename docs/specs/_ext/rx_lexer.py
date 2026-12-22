"""The RX lexer for Pygments — the docs render the language exactly
as the IDE grammar does (editors/rx/rx.tmLanguage.json is the twin:
one language, two readers, the same colors by scope).

The law of the surface (docs/specs/architecture/language.md):
it looks and behaves like Python, it is typed like C++.
"""

from __future__ import annotations

from typing import ClassVar

from pygments.lexer import RegexLexer, words
from pygments.token import (
    Comment,
    Keyword,
    Name,
    Number,
    Operator,
    Punctuation,
    String,
    Text,
    Whitespace,
)

# the refusal words carry their own kind — a refusal is a status
# word, the run's only failure (never an exception)
KEYWORD_FLOW = words(("if", "elif", "else", "for", "in", "while",
                      "return", "break", "continue", "pass", "try"),
                     suffix=r"\b")
KEYWORD_REFUSE = words(("refuse", "refuses"), suffix=r"\b")
KEYWORD_RECURSION = words(("recursion",), suffix=r"\b")
STORAGE_MODIFIER = words(("const", "static", "weak"), suffix=r"\b")
STORAGE_DEF = words(("def", "fn"), suffix=r"\b")
STORAGE_TYPE = words(("class", "struct", "enum"), suffix=r"\b")
KEYWORD_IMPORT = words(("import", "from", "as"), suffix=r"\b")
CONSTANT_LANGUAGE = words(("none", "true", "false"), suffix=r"\b")
KEYWORD_OP = words(("and", "or", "not", "is"), suffix=r"\b")


class RxLexer(RegexLexer):
    """The one language of the band."""

    # pygments declares `name`/`aliases`/`filenames`/`tokens` as bare
    # class attributes; the bare spelling (no annotations) is the
    # library's own idiom and what pyright accepts as an override —
    # ClassVar trips RUF012, the bare list does not.
    name = "RX"
    aliases = ["rx"]  # noqa: RUF012 — pygments' registration idiom
    filenames = ["*.rx"]  # noqa: RUF012 — pygments' registration idiom
    tokens: ClassVar[dict] = {
        "root": [
            (r'"""', String.Doc, "docstring"),
            # ## lowers to a note object; # is presentation only — the
            # note carries its own scope so the surface shows the law.
            # Round 17 — the BLOCK NOTE: `### … ###` lowers to ONE
            # note object (the trimmed block); the opener and the
            # closer carry their own scope so the surface shows the
            # block. A `##` line inside a block is content.
            (r"###.*$", Comment.Predoc),
            (r"##.*$", Comment.Special),
            (r"#.*$", Comment.Single),
            (r'"', String.Double, "string"),
            (r"\b(?:0x[0-9a-fA-F_]+|0b[01_]+|[0-9][0-9_]*)\b", Number),
            # the definitions first (they own the name after them)
            (STORAGE_DEF, Keyword.Declaration, "def-name"),
            (STORAGE_TYPE, Keyword.Declaration, "type-name"),
            (KEYWORD_REFUSE, Keyword.Reserved),
            (KEYWORD_RECURSION, Keyword.Reserved),
            (KEYWORD_FLOW, Keyword.Control),
            (KEYWORD_IMPORT, Keyword.Namespace),
            (STORAGE_MODIFIER, Keyword.Declaration),
            (KEYWORD_OP, Operator.Word),
            (CONSTANT_LANGUAGE, Keyword.Constant),
            (r"\bself\b", Name.Builtin.Pseudo),
            # the scalar types — the band's width tokens, one set for
            # every reader (docs/specs/architecture/language.md —
            # the naming law; the seed's types.uint/int/float faces)
            (r"\b(?:u8|u16|u32|u64|i8|i16|i32|i64|f32|f64)\b", Keyword.Type),
            (r"\b[A-Z][A-Z0-9_]+\b", Name.Constant),  # ALL_CAPS constants
            (r"\b[A-Z][A-Za-z0-9]*\b", Name.Class),   # CamelCase types
            (r"\b[a-z_]\w*(?=\s*\()", Name.Function),  # a call
            (r"(?<=\.)[a-z_]\w*", Name.Variable.Property),  # a member
            (r"[A-Za-z_]\w*", Name),
            (r"->", Operator),
            (r"<<|>>|[-+*/%&|^~<>=!]=?", Operator),
            (r"[:,.()\[\]{}]", Punctuation),
            (r"\s+", Whitespace),
        ],
        "docstring": [
            (r'"""', String.Doc, "#pop"),
            (r"[^\\\"]+", String.Doc),
            (r"\\.", String.Doc),
            (r'"', String.Doc),
        ],
        "string": [
            (r'"', String.Double, "#pop"),
            (r'\\.', String.Escape),
            (r'[^"\\]+', String.Double),
        ],
        "def-name": [
            # the return type (a scalar, a name or Option<T>) takes the
            # SAME scope a use in the body takes — no second coloring of
            # the same word; the name after it is the function
            (r"\s+", Whitespace),
            (r"(?:u8|u16|u32|u64|i8|i16|i32|i64|f32|f64)\b", Keyword.Type),
            (r"\b[A-Z][A-Za-z0-9]*\b", Name.Class),
            (r"<", Operator),
            (r">", Operator),
            (r"\b[a-z_]\w*(?=\s*\()", Name.Function),
            (r"(?s).", Text, "#pop"),
        ],
        "type-name": [
            (r"\s+", Whitespace),
            (r"\b[A-Za-z_]\w*", Name.Class),
            (r"(?s).", Text, "#pop"),
        ],
    }


def setup(sphinx):
    """Register the lexer with Sphinx (the docs' code blocks with the
    ``rx`` language render through this)."""
    import sphinx.highlighting  # type: ignore[import] — docs interpreter only

    sphinx.highlighting.lexers["rx"] = RxLexer(startinline=True)
