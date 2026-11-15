"""The kind sweep: every kind's caps, proven against the one bit map.

There are no ready-thing structs anymore: a KIND is its caps constant plus
its doors, and the words are read through the ONE doors every kind shares
(object/__init__.h). So the sweep no longer compares two layouts - it
proves the ONE layout's discipline, kind by kind:

1. ``kind_caps & bit0`` - a kind without the caps bit is not an object.
2. Octet discipline: no kind claims a bit above the named words
   (56..63 are the world's reserve).
3. The goldens: the caps constants themselves, against the numbers the
   docs promise (arena-words.md is the scene's truth: the root 14 words
   + 6 context, the module 11 words).
4. The word count: popcount(kind_caps) matches the kind's documented
   word list - the doc's "laid open" comment is the second half of the
   constant.
5. The context law: where a kind carries context words (the root's
   world), popcount + context words * 8 == the kind's whole footprint.

The probe is C++ because ``static_assert`` lives there comfortably; the
constants are C enums included as-is. Run it from anywhere; it needs no
build. A kind that fails is a lie in one of its halves - constant or
comment - and the sweep names which.
"""

from __future__ import annotations
import subprocess
import sys
import tempfile
from pathlib import Path

TREE = Path(__file__).resolve().parents[1]
RXF = TREE / "src"

CC = "g++"
STD = "-std=c++20"

# (kind header, caps constant, golden value, words, context words)
# The words number is the kind's documented word count - the "laid open"
# comment in the kind's header is the constant's second half.
KINDS: list[tuple[str, str, int, int, int]] = [
    # THE ROOT: the band's beginning - 14 caps words, the world's six
    # behind them as the context. The goldens come from arena-words.md.
    (
        "object/root.h",
        "pymergetic_rxf_object_root_caps",
        0x3001F0F0B,
        14,
        6,
    ),
    # THE MODULE: a node in the tree - 11 words, no context, no payload.
    (
        "object/module.h",
        "pymergetic_rxf_object_module_caps",
        0x3071F0001,
        11,
        0,
    ),
]


def _probe(header: str, caps_name: str, golden: int, words: int, ctx_words: int) -> str:
    """One translation unit that holds the kind to its halves."""
    asserts = (
        f'static_assert({caps_name} == 0x{golden:X}ull,\n'
        f'    "the golden moved: {caps_name} (the docs promise 0x{golden:X})");\n'
        f'static_assert(__builtin_popcountll((unsigned long long)({caps_name})) == {words},\n'
        f'    "the word count moved: {caps_name} (the doc says {words} words)");\n'
        f'static_assert(({caps_name} & pymergetic_rxf_object_words_header_caps) != 0,\n'
        f'    "no caps bit: {caps_name} - not an object at all");\n'
        f'static_assert(({caps_name} & ~((1ull << 56) - 1)) == 0,\n'
        f'    "a kind claims a bit above the named words: {caps_name}");\n'
        f'static_assert(8 * (__builtin_popcountll((unsigned long long)({caps_name})) + {ctx_words}) == {8 * (words + ctx_words)},\n'
        f'    "the footprint moved: {caps_name} (the docs promise {8 * (words + ctx_words)} bytes)");'
    )
    return (
        f'#include "pymergetic/rxf/{header}"\n'
        "#include <cstdint>\n"
        "\n"
        "#pragma GCC diagnostic push\n"
        "#pragma GCC diagnostic ignored \"-Wunused-const-variable\"\n"
        "\n"
        f"{asserts}\n"
        "\n"
        "int main() { return 0; }\n"
    )


def main() -> int:
    failures: list[str] = []
    with tempfile.TemporaryDirectory() as td:
        probe = Path(td) / "probe.cpp"
        for header, caps_name, golden, words, ctx_words in KINDS:
            probe.write_text(_probe(header, caps_name, golden, words, ctx_words))
            r = subprocess.run(
                [CC, STD, "-I", str(RXF), "-fsyntax-only", str(probe)],
                capture_output=True,
                text=True,
            )
            if r.returncode != 0:
                failures.append(f"{header}:\n{r.stderr.strip()[:2000]}")
                print(f"FAIL {header}")
            else:
                print(f"OK   {header}")
    if failures:
        print("", file=sys.stderr)
        print("\n\n".join(failures), file=sys.stderr)
        return 1
    print("the kind caps hold: every constant sits where the docs promise")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
