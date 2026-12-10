# The version words

```{admonition} Status: v1, history
The word grid of v1. The built format is the byte band, see {doc}`../arena-bytes`:
the version words are the roles `version_current`, `version_back`, `version_prev`
and `version_next` of its caps map.

Octet 5: the reader's foothold. Files: `words/version/`.
```

## Problem

How does a reader trust what it reads while a writer may change the object
underneath — without blocking anyone?

## Decision

**The versions** — octet 5. The reader's foothold while a writer changes
the object. CURRENT leads — the question every reader asks first; BACK
answers the undo, PREV the version before the change (the history), NEXT
the redo (the way forward): the directions in chronological order, back to
next.

| Bit | Name | The word it names |
|---|---|---|
| 40 | `object.words.version.current` | the version the reader holds — asked first |
| 41 | `object.words.version.back` | the version to fall back to (the undo's answer) |
| 42 | `object.words.version.prev` | the version before the change (the history word) |
| 43 | `object.words.version.next` | the version to move forward to (the redo's answer) |
| 44–47 | *(the versions' reserve)* | — |

### `version.current` (bit 40)

The version the reader holds — THE QUESTION THE GROUP EXISTS TO ANSWER. A
reader holds current (the version it read at), reads, and repeats when the
word moved; a writer writes the change, then moves current. What "moved"
means is the carrier's to define — the words are the reader's foothold, not
a policy.

### `version.back` (bit 41)

The version to fall back to — the undo's answer. When a change is undone,
back says where the reader lands.

### `version.prev` (bit 42)

The version before the change — the history word. It tells a reader how far
the object has come since it last looked.

### `version.next` (bit 43)

The version to move forward to — the redo's answer. After an undo, next
says the way forward; THE UNDO/REDO PAIR IS COMPLETE: the two directions of
movement each have their word.

The doors: `..._hold` (the current version, as the reader found it),
`..._moved` (1: repeat the read, 0: the answer holds), `..._end` (the
writer wrote: current moves, back keeps the undo's answer, next the redo's).

## Reason

Optimistic reading instead of blocking: a reader never waits, it verifies.
The chronological order — current, back, prev, next — reads as the
timeline: the question, the way back, where it was, the way forward. The
guarded form carries all four; an object that never changes carries none.

## Proof

- The word maps held (the v1 sweep, removed with the word grid): the guarded form's four version
  words sit at bits 40..43's offsets, current first.
