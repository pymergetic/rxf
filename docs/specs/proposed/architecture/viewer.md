# The viewer

```{admonition} Status: draft
A desktop window on a band, built on the python face of the core. What is on this page is what the tests of
`tests/test_rxf_viewer_model.py` and `tests/test_rxf_viewer_window.py` hold.
```

## Problem

A band is bytes. The rings, the circle of the ids, the types, the sections and the holes are all in it, but
nobody sees them from a hex dump. The structure has to be something a person can scroll through and follow.

## Decision

`python -m pymergetic.rxf.viewer [file]` opens a window (the extra `viewer` brings PySide6). It is split in two:

- `pymergetic.rxf.viewer.model` and `.editor` are plain python and know nothing of Qt. The model turns a band into
  rows (one per object, in the order of the bytes), sections (what a border ends), links (the ring, the circle of
  the ids, the type, the bases, the fields, the ids that a context names) and the runs of the bytes of one
  object. The editor makes, moves and releases through the doors of the arena, keeps the bytes before each change
  for undo and redo, and opens and saves files or attaches to a mapped file.
- The window draws what they say.

### What is on the screen

- **The roll** (tab *Band*): every object as a line in the order of the bytes, indented by its depth in the tree of
  rings and coloured by what it is (root, module, type, field, border, intrinsic, register, object). A border is
  a bar that says what its section holds. A hole is hatched: the room in front of a border is the reserve of its
  section, any other hole is released room. A strip next to it shows the whole band at once and where the roll is.
- **The details** of the selected object: its bytes, 16 to a line, in the colour of what each run is (gate, caps,
  type and lengths, words, context, payload, name, padding), with identical lines folded; its words by the name of
  their role; its context by the names its type gives it; and its links. A word or a context word that is an id is
  a link, in the table and in the bytes.
  The gate, every caps byte and every extension byte are a run of their own: a hover on one of them lists its eight
  bits under the bytes (set or not, and what each switches on: the caps byte it names, the word, the width, the lock);
  the list is gone as soon as the mouse is on anything else or has left the bytes.
  The extension bytes of the gate are a run of their own (`extension`), and an object that is locked (bit 6 of its
  gate) says `locked` in the location bar, in the details and in its line of the roll; the laws name every lock
  except the one of the root, which is the lock of the structure.
- **A band that others write.** The band is read as one piece that held still (`stable`), so the roll never shows a half-written
  band. Where the writers never let it hold still, the editor keeps the rows it had and says `stale`. A change made here
  that meets a writer in the door is refused with `busy` like any refusal, and changes nothing.
- **Tabs**: *Modules* (the tree of rings, opened as it is read), *Types* (the bases, fields and instances),
  *Sections* (the borders, their weight, fill and room), *Holes and ids* (the holes, the ranges of free ids and
  what the root says), *Native* (the machines and their intrinsics), *Laws* (what the analyst finds, each a link
  to the object).
- **Doing**: new object, move and release from the toolbar or the menu of a line. A refusal says the door and the
  reasons that can be found in the band (for a release: children, instances of the type, the register). Undo and
  redo write the old bytes back, in the same arena.
- **Finding and going**: find by `#id` or by name, go to an id, back and forward through the objects visited.
- **Following a writer**: a band in a mapped file is attached read-only and reloaded when it changes
  (`shared`, see {doc}`arena-bytes`).

### One object, three orders

A band has three orders that agree only while it is made in order: the **bytes** (the position, `@6648`), the **ids**
(`#60`, given again after a release) and the **rings** (who hangs under whom, changed by a move). The roll is the
first, the tree of modules the third, and after releases and moves they differ. The viewer keeps them apart and
names all three for the same object:

- **The mark of an object is `name #id @position`**, in the roll, the trees and the links. A name is no mark: names
  repeat (`util`, `net`, `tmp`), so a name that is not unique says where it hangs (`util #59 in image #34`).
- **The location bar** above every view says where the selected object is: `#id @position · size`, the path from
  the root with every name a link, its place in its ring (`6 of 9`) and its section.
- **The selection is shared.** What is selected in the roll is opened and selected in the tree of modules (the way
  down is opened, level by level), in the type library (the object, or the type it is of), in the native tab and in
  the table of sections. What is picked in a tree, a section (its border, or the first line of the open section), a
  hole or a finding that names an id or a position is selected in the roll, the details and the bar. The view that
  was picked in stays where it is.
- **The roll writes the whole path of every line** by default (`pymergetic.rxf.image.tmp.net`, the name last, written as a python module is): the
  roll is the order of the bytes, and where an object hangs is written, not implied by its place. `Ctrl+P` (or
  `--indent`) indents by depth instead; a line whose parent is not the line above or one of the lines it hangs under
  then carries `↳ in parent #id`. In a band made in order only the first field of each type has it (the fields are
  made after the image, far from their type).
- **The band ends with a closing line**, behind the last object: `end of the band · frontier @8072 · limit … · … B
  free`. It is no object and cannot be selected; the strip ends with the same mark. The band has no border object at
  its end: what is made next goes behind the last border, so such an object would not stay last.
- **Each tab says what order it shows** (its tooltip): the roll is the order of the bytes, the modules the order of the
  rings.

### Seeing it over ssh

The window is drawn on the machine you sit at, by X11 forwarding: `ssh -X` (or `-Y`) to the host, then start the
viewer in that session (`DISPLAY` names the forwarded screen). The client needs an X server (on Windows VcXsrv,
X410 or MobaXterm). Qt's xcb plugin needs `libxcb-cursor`; `viewer/display.py` looks for it before Qt starts and
loads it from `RXF_XCB_LIBS` or `~/.local/lib/rxf-xcb` when the system has none, and otherwise says what to
install (`sudo apt install libxcb-cursor0`) instead of aborting. With no screen at all it says how to get one;
`--shot` needs none. `tests/test_rxf_viewer_display.py` starts the viewer against a virtual X server, which is
what a forwarded screen looks like to it.

## Reason

The viewer reads only through the views of the core: what it shows is what the doors and the analyst say, not a
second reading of the format. Running it without a screen (`QT_QPA_PLATFORM=offscreen`, `--shot out.png`) lets the
tests draw the window and look at the colours.

### The Band menu

*Compact up to a weight…* pulls the band together up to the borders that weigh that much or more (their holes close,
the room is one hole behind them, and from then on those sections grow without slack); a weight of 0 says that none is
tight. *Build the index* and *Drop the index* make the index of the ids or take it away (the band builds it when it
is made or opened for writing; an image may leave it out). *Recover a dead writer's lock* clears the lock of the
structure and makes the epoch even, for a band that a writer died in (the laws say `epoch`); it says when there is
nothing to recover. *Save a compact image…* (File) writes the band pulled together up to a weight, and the band
here keeps its holes. All of them are off for a band that is attached read-only, and each change is one step of
undo and redo.

## Not done

Editing a word or a context in
place, and a version for the browser (the core builds to WebAssembly with `clang --target=wasm32 -mbulk-memory`,
which was tried but is not part of this tool).
