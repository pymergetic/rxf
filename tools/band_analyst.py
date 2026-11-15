"""The word-wise band analyst: the scene's referee.

Reads the arena word by word and answers three questions:

1. STRUCTURE — every object's caps, size, and word roles, decoded against
   the one bit map (words/header/caps.h).
2. REFERENCES — every id-carrying word: where does it point, does the
   target live, is the reference sound (chain, ring, hold all checked)?
3. LAWS — the popcount size, the frontier, the mint, the circle's closure:
   what the specs promise, checked against the real bytes.

Usage: python -m tools.band_analyst [--bytes N]
"""

from __future__ import annotations

import argparse
import sys
from dataclasses import dataclass
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))

from pymergetic.rxf import Arena, identity, ring  # noqa: E402

# the one bit map, mirrored from words/header/caps.h (the code is the truth;
# this table is its reading — the map_check sweep holds the C side)
CAP_NAMES: dict[int, str] = {
    0: "header.caps", 1: "header.magic", 2: "header.lock",
    3: "header.context", 4: "header.payload",
    8: "alloc.weight", 9: "alloc.span", 10: "alloc.prev", 11: "alloc.next",
    16: "identity.me", 17: "identity.type",
    18: "identity.prev", 19: "identity.next", 20: "identity.name",
    24: "ring.parent", 25: "ring.prev", 26: "ring.next",
    32: "hold.head", 33: "hold.count",
    40: "version.current", 41: "version.back",
    42: "version.prev", 43: "version.next",
    48: "acl.allow", 49: "acl.deny",
}

# the words that carry ids (reference checks apply to them)
ID_WORDS = {
    16: "me", 17: "type", 18: "chain.prev", 19: "chain.next", 20: "name",
    24: "ring.parent", 25: "ring.prev", 26: "ring.next",
    32: "hold.head",
}


def popcount(x: int) -> int:
    return bin(x).count("1")


def caps_bits(caps: int) -> list[int]:
    return [b for b in range(64) if caps & (1 << b)]


@dataclass
class word_view:
    at: int          # byte place
    index: int       # word index in the band
    bit: int         # the cap bit that names it
    name: str        # the cap's name
    value: int       # the word


@dataclass
class object_view:
    at: int
    caps: int
    words: list[word_view]
    size: int        # caps words * 8

    def role(self, name: str) -> int | None:
        for w in self.words:
            if name in w.name:
                return w.value
        return None


class analyst:
    def __init__(self, arena: Arena, size: int) -> None:
        self.a = arena
        self.size = size
        self.band = arena.bytes()
        self.objects: list[object_view] = []
        self._walk()

    def _walk(self) -> None:
        at = 0
        while at + 8 <= self.size:
            caps = int.from_bytes(self.band[at:at + 8], "little")
            if caps == 0:
                break  # the free band: no bit 0, no object
            bits = caps_bits(caps)
            ov = object_view(at=at, caps=caps, words=[], size=0)
            # bit 0 names the header ITSELF (at + 0); the body words are the
            # remaining bits, in order, from at + 8 on
            body_bits = [b for b in bits if b != 0]
            ov.words.append(word_view(
                at=at, index=0, bit=0, name="header.caps", value=caps))
            for i, b in enumerate(body_bits):
                w_at = at + 8 * (i + 1)
                if w_at + 8 > self.size:
                    break
                val = int.from_bytes(self.band[w_at:w_at + 8], "little")
                ov.words.append(word_view(
                    at=w_at, index=i + 1, bit=b,
                    name=CAP_NAMES.get(b, f"?bit{b}"), value=val))
            ov.size = 8 * (len(bits) + 0)  # caps words incl. header
            self.objects.append(ov)
            step = 8 * popcount(caps)
            # context/payload ride behind: read from the header words
            ctx = ov.role("context")
            payload = ov.role("payload")
            step += 8 * (ctx or 0) + (payload or 0)
            if step == 0:
                break
            at += step

    def report(self) -> str:
        out = ["THE BAND, word by word", "=" * 64]
        for ov in self.objects:
            out.append(f"\nobject at 0x{ov.at:04X}  caps=0x{ov.caps:016X}  "
                       f"words={popcount(ov.caps)}")
            for w in ov.words:
                out.append(f"  w{w.index:>2}  0x{w.at:04X}  bit {w.bit:>2}  "
                           f"{w.name:<16}  {w.value:>20}  (0x{w.value:X})")
        return "\n".join(out)

    def check_references(self) -> list[str]:
        problems: list[str] = []
        by_me: dict[int, object_view] = {}
        for ov in self.objects:
            me = ov.role("identity.me")
            if me is not None and me != 0:
                by_me[me] = ov
        for ov in self.objects:
            for w in ov.words:
                if w.bit in ID_WORDS and w.value != 0:
                    target = w.value
                    if target not in by_me and target != 0:
                        if w.bit == 17 and target == 0:
                            continue  # the ROOT TYPE: reserved, legal
                        problems.append(
                            f"BAD REF at 0x{ov.at:04X} w{w.index} "
                            f"({CAP_NAMES[w.bit]}): id {target} does not live")
        return problems

    def check_laws(self) -> list[str]:
        problems: list[str] = []
        for ov in self.objects:
            want = 8 * popcount(ov.caps)
            if ov.size != want:
                problems.append(f"SIZE LIE at 0x{ov.at:04X}: {ov.size} != {want}")
        # the frontier: after the last object's tail
        if self.objects:
            last = self.objects[-1]
            ctx = last.role("context") or 0
            payload = last.role("payload") or 0
            tail = last.at + 8 * popcount(last.caps) + 8 * ctx + payload
            frontier = self.a.frontier()
            if tail != frontier:
                problems.append(
                    f"FRONTIER: last tail 0x{tail:X} != frontier {frontier}")
        return problems

    def check_circle(self) -> list[str]:
        problems: list[str] = []
        # the chain circle: from the root's next, follow identity.next home
        root = self.objects[0] if self.objects else None
        if root is None:
            return problems
        head = root.role("identity.next")
        tail = root.role("identity.prev")
        if head is None or tail is None:
            return problems  # no identity words: nothing to walk
        if head == 0:
            if tail != 0:
                problems.append("CIRCLE: empty head but tail != 0")
            return problems
        at = head
        seen = 0
        while at != 0 and seen <= len(self.objects) + 1:
            ov = None
            for o in self.objects:
                if o.role("identity.me") == at:
                    ov = o
                    break
            if ov is None:
                problems.append(f"CIRCLE: id {at} in the chain does not live")
                break
            nxt = ov.role("identity.next")
            if nxt is None:
                break
            at = nxt
            seen += 1
        if at != 0 and seen > len(self.objects):
            problems.append("CIRCLE: the walk never came home (a cycle?)")
        return problems


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--bytes", type=int, default=4096)
    ap.add_argument("--quiet", action="store_true")
    args = ap.parse_args()

    a = Arena(args.bytes)
    a.open()
    print(f"scene: the root opened - magic=0x{a.magic():X}, mint={a.mint()}, "
          f"frontier={a.frontier()}, first_child={a.first_child()}")

    an = analyst(a, args.bytes)
    if not args.quiet:
        print(an.report())

    problems = []
    problems += an.check_references()
    problems += an.check_laws()
    problems += an.check_circle()

    if problems:
        print("\n".join(problems))
        return 1
    print("\nALL SOUND: every reference lives, every size holds, the circle closes.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
