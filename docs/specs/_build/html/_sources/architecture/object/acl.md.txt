# The access words

```{admonition} Status: draft
Octet 6: who may touch this object. Files: `words/acl/`.
```

## Problem

Where does an object say who may touch it — without baking a policy into the
memory model?

## Decision

**The access** — octet 6. Who may touch this object:

| Bit | Name | The word it names |
|---|---|---|
| 48 | `object.words.acl.allow` | who may read or write |
| 49 | `object.words.acl.deny` | who is refused, and why |
| 50–55 | *(the access' reserve)* | — |

### `acl.allow` (bit 48)

Who may read or write this object. The READING of the word is the carrier's
to define — a bitmask of carriers, a capability table, a single owner id:
the word is the FOOTHOLD, the policy lives elsewhere.

### `acl.deny` (bit 49)

Who is refused, and why. The deny word names the refusal AND its reason —
a reader that is refused learns more than "no": it learns which rule said
so, as the carrier defines it.

The pair answers the two halves of access — the open door and the closed
one — in two words. The doors: `..._allows` (1: who may, 0: refused),
`..._reason` (the deny word, as the carrier defines it).

## Reason

Access control belongs to the object (it travels with the object through
the band, through copies, through the packer), but the POLICY does not
belong to the memory model: the words carry the carrier's answers, and the
model only names their places. Two words, not a table — the everyday object
that trusts its ring carries none.

## Proof

- The word maps hold (`tools/map_check.py`): the guarded form's two acl
  words sit at bits 48/49's offsets.
