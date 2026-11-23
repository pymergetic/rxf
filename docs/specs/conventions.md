# Conventions

```{admonition} Status: agreed
Every document in this tree follows these rules. A document that breaks one
is not a spec.
```

## The shape of a spec

Every document states, in this order:

1. **Problem** — what is being decided, in one paragraph.
2. **Decision** — the rule, in imperative sentences. "The allocator takes from
   the register first."
3. **Reason** — why this and not the alternative, in one paragraph.
4. **Proof** — how the rule is shown to hold: the test that fails when the
   rule breaks, the measurement, or the running proof. A claim without a
   proof reference is a draft, never agreed.

## The language

- Specs are written in English, like every other artifact of the tree.
- The words of the domain live in {doc}`glossary` once; a spec cites a term
  with `{term}` and never redefines it.
- A spec decides; it does not narrate. No "we discussed", no "at first we
  thought" — that belongs in a story (`attic/docs/ideas/` holds the old ones).

## Status

Every document carries one of:

| Status | Meaning |
|---|---|
| draft | written, not yet accepted; claims may be wrong |
| agreed | the owner accepted the decision; the proof is named |
| implemented | the code holds it and the proof runs |

A change to an agreed spec keeps the old decision readable: the replaced rule
stays in the document, marked superseded, with the reason it fell.

## References

- Documents reference each other by `{doc}` and by named anchors, never by
  raw paths in prose.
- The build fails on a broken reference (`nitpicky`), so a rename that
  breaks a citation is caught at build time.
