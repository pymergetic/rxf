# Credit

```{raw} html
<div class="caps-lane caps-lane--focus">
  <div class="caps-lane__row caps-lane__row--head">
    <div class="caps-lane__label">bit</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__index">0</div>
      <div class="caps-lane__index">1</div>
      <div class="caps-lane__index">2</div>
      <div class="caps-lane__index">3</div>
      <div class="caps-lane__index">4</div>
      <div class="caps-lane__index">5</div>
      <div class="caps-lane__index">6</div>
      <div class="caps-lane__index">7</div>
    </div>
  </div>
  <div class="caps-lane__row">
    <div class="caps-lane__label caps-lane__label--c3">caps 3</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__group caps-lane__group--tree caps-lane__group--span5">
        <div class="caps-lane__group-name">tree</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--bag caps-lane__fam--span2">
          <div class="caps-lane__fam-name">bag</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">head</div>
            <div class="caps-lane__field">count</div>
          </div>
        </div>
        <div class="caps-lane__fam caps-lane__fam--item caps-lane__fam--span2">
          <div class="caps-lane__fam-name">item</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">prev</div>
            <div class="caps-lane__field">next</div>
          </div>
        </div>
        <div class="caps-lane__fam caps-lane__fam--link caps-lane__fam--span1">
          <div class="caps-lane__fam-name">link</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">parent</div>
          </div>
        </div>
      </div>
      </div>
      <div class="caps-lane__group caps-lane__group--access caps-lane__group--focus caps-lane__group--span1">
        <div class="caps-lane__group-name">access</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--control caps-lane__fam--focus caps-lane__fam--span1">
          <div class="caps-lane__fam-name">control</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">list</div>
          </div>
        </div>
        </div>
      </div>
      <div class="caps-lane__group caps-lane__group--inherit caps-lane__group--span2">
        <div class="caps-lane__group-name">inherit</div>
        <div class="caps-lane__group-ends">
        <div class="caps-lane__fam caps-lane__fam--bases caps-lane__fam--span1">
          <div class="caps-lane__fam-name">bases</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">count</div>
          </div>
        </div>
        <div class="caps-lane__fam caps-lane__fam--reverse caps-lane__fam--span1">
          <div class="caps-lane__fam-name">reverse</div>
          <div class="caps-lane__fam-fields">
            <div class="caps-lane__field">count</div>
          </div>
        </div>
        </div>
      </div>
    </div>
  </div>
</div>
```

Bit 5 of caps byte 3 — {doc}`../caps/acl`, the seat this page gives its
second reading. A work that carries credits sets the bit and its word
names the credit object; a work without credits carries no word:

```
bit 5   access.control.list    word: the credit object (the list seat)
```

Who wrote a thing and who may touch it are two different questions, and
the format keeps them apart. **Attribution** — who made a work — is
band truth: born with the object, carried through every round trip,
never a permission. **Authorization** — who may read or change it — is
the other reading of the same word: a mask, an owner id, a capability
table. Same actors, different words. A credit grants no rights; an
ACL grants no credits. An author removed from every access list is
still the author, and the object still says so.

The credit list rides as the LIST seat of `access.control.list`
(acl.md: “The format fixes the place, not what the number means: a
mask, an owner id, a list object … all fit”). The word names a credit
object; the credit object carries the pairs.

## The actors

An AUTHOR is a Face + Impl — versionable like every type: a new email
or signature is a new edition of the same Face, and a work may pin the
edition. A TEAM is an object whose BAG holds the members — the nesting
law of {doc}`tree`, the same as modules; a team inherits nothing and
nothing inherits from it. Actors live in the tree at
`pymergetic.rxf.actors.authors.<name>` and
`pymergetic.rxf.actors.teams.<name>` — the file-is-the-path law
(the plural law, round C2: a module that holds many is plural), and
every actor resolves by `find` like any named object ({doc}`identity`
names the name law).

```{raw} html
<div class="caps-objs">
  <div class="caps-obj">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--a">485</span>
      <span class="caps-obj__name">rouven</span>
      <span class="caps-obj__note">a Face — pymergetic.rxf.actors.authors.rouven</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--face">
        <span class="caps-obj__field">version.face.current</span>
        <span class="caps-obj__value"><span class="caps-id">486</span></span>
      </div>
    </div>
  </div>
  <div class="caps-obj caps-obj--b">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--b">486</span>
      <span class="caps-obj__name">rouven@V1</span>
      <span class="caps-obj__note">Impl — the first edition</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.bind</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">485</span></span>
      </div>
    </div>
  </div>
  <div class="caps-obj caps-obj--c">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--c">488</span>
      <span class="caps-obj__name">core</span>
      <span class="caps-obj__note">a team Face — pymergetic.rxf.actors.teams.core</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--bag">
        <span class="caps-obj__field">tree.bag.head</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">485</span></span>
      </div>
      <div class="caps-obj__row fam--bag">
        <span class="caps-obj__field">tree.bag.count</span>
        <span class="caps-obj__value">1</span>
      </div>
    </div>
  </div>
</div>
```

The team holds its members the way a module holds its doors: ids in a
bag, never a base pair. An Impl never enters a team's bag — a team's
members are Faces (or other teams; nesting, not inherit).

**The membership is a reference (round C2).** A bag entry whose
`tree.link.parent` names another holder is a MEMBERSHIP REFERENCE,
not a tree child: the member hangs in the tree under its own
`tree.link.parent`, and the team's bag only names it. A reader that
builds a tree from the bag words adopts ONLY the entries whose
link.parent is the bag holder itself — the team's detail answers
"who is in" with the member list, and the tree shows the member
exactly once.

## The credit object

The credit object is a child under the credited work — the tree law:
the work's bag holds it like any child. Its payload is the pair list
(the pair-list law of {doc}`../caps/bit-map`, the same shape
`inherit.bases` produces): a count word, then that many pairs, 16
bytes each, two words per pair — the **actor** and the **role**.

| pair word | says |
|---|---|
| first — the actor | the id of an actor Face (an author, a team) |
| second — the role | the role word of the image: what the actor did for this work |

The role words are the image's own small vocabulary — this floor
spells `1` = author, `2` = maintainer — carried as a word, not an id:
the pair names WHO by id and WHAT by word, and the word is part of
the image the way the caps bit names are.

**The edition pin.** An author is versionable, and a credit may pin
the edition it names — `rouven@V1`, not whatever edition is live the
day you read it. The pin rides the pair the `inherit.bases` way: the
pair carries (face-id, impl-id) — the actor word names the actor's
Impl instead of its Face, and the Impl's `version.impl.bind` walks up
to the Face when the name is asked. Both are ids; a reader resolves
either through `identity.me` and reads what it points at.

| shape | pair 0 | says |
|---|---|---|
| live edition | Face <span class="caps-id caps-id--a">485</span> · role <span class="caps-id">1</span> | rouven — author (whatever edition is live) |
| pinned edition | Impl <span class="caps-id caps-id--b">486</span> · role <span class="caps-id">1</span> | rouven@V1 — author (this edition, forever) |

The work sets `access.control.list` (bit 5) naming the credit object;
the credit object itself carries no acl word — one list seat per work,
the child holds the pairs.

```{raw} html
<div class="caps-objs">
  <div class="caps-obj">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--d">2</span>
      <span class="caps-obj__name">rxf</span>
      <span class="caps-obj__note">the work — a module</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--control">
        <span class="caps-obj__field">access.control.list</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--e">489</span></span>
      </div>
    </div>
  </div>
  <div class="caps-obj caps-obj--e">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--e">489</span>
      <span class="caps-obj__name">credit</span>
      <span class="caps-obj__note">the credit object — a child of the work</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--control">
        <span class="caps-obj__field">pairs</span>
        <span class="caps-obj__value">(485, 1) — rouven, author</span>
      </div>
    </div>
  </div>
</div>
```

## Where the words land

A work with credits: `type.face`, the tree words of its kind, and the
list word behind them on caps 3. The credit object: the item/link
words of a tree child and the pair list after its words.

```{raw} html
<div class="caps-bytes">
  <div class="caps-bytes__seg caps-bytes__seg--gate">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>35</b><i>0011 0101</i></span>
    </div>
    <div class="caps-bytes__cap">gate</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--c1">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>01</b><i>0000 0001</i></span>
    </div>
    <div class="caps-bytes__cap">caps 1</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--c3">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>3f</b><i>0011 1111</i></span>
    </div>
    <div class="caps-bytes__cap">caps 3</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--c4">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>07</b><i>0000 0111</i></span>
    </div>
    <div class="caps-bytes__cap">caps 4</div>
  </div>
  <div class="caps-bytes__seg fam--type">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>06</b><i>low</i></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b></span>
      <span class="caps-bytes__cell"><b>00</b><i>high</i></span>
    </div>
    <div class="caps-bytes__cap">type.face: id 6</div>
  </div>
  <div class="caps-bytes__seg caps-bytes__seg--pad">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell"><b>00</b><i>×4</i></span>
    </div>
    <div class="caps-bytes__cap">pad to 16</div>
  </div>
  <div class="caps-bytes__seg fam--bag">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>head</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">at 16</div>
  </div>
  <div class="caps-bytes__seg fam--bag">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>count</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">at 24</div>
  </div>
  <div class="caps-bytes__seg fam--item">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>prev</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">at 32</div>
  </div>
  <div class="caps-bytes__seg fam--item">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>next</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">at 40</div>
  </div>
  <div class="caps-bytes__seg fam--link">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>parent</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">at 48</div>
  </div>
  <div class="caps-bytes__seg fam--control">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>list</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">at 56</div>
  </div>
  <div class="caps-bytes__seg fam--face">
    <div class="caps-bytes__cells">
      <span class="caps-bytes__cell caps-bytes__cell--word"><b>current</b><i>8 bytes</i></span>
    </div>
    <div class="caps-bytes__cap">at 64</div>
  </div>
</div>
```

1. Gate `35` names caps 1, caps 3 and caps 4.
2. Caps 3 `3f` is bits 0–5: the bag, item and link words of the tree,
   then bit 5, `access.control.list`. Caps 4 `07` is the version words
   of a Face.
3. The prefix is 12 bytes (header 4, Face id 8), padded to 16. The
   words sit at 16, 24, 32, 40, 48 — then the list word at 56, behind
   every tree word, and `version.face.current` at 64. The object is
   72 bytes.

The place of a word is the end of the padded prefix plus 8 bytes for
every set word bit before it, caps byte by caps byte ({doc}`../index`)
— the list word rides behind the tree words because bit 5 rides behind
bits 0–4.

## What a reader proves

A reader that meets the bit walks the same three steps every id word
walks ({doc}`index`): the list word names the credit object's id, the
id resolves to an offset, the credit object's pair list names the
actors, and every actor id resolves again. A credit whose actor id
resolves to nothing is a quirk the reader reports — attribution is
band truth, and a dangling credit names a band that outlived its
actor catalog.

The boundary once more, as the law of this page: **attribution is not
authorization**. The viewer, the docs and every tool that renders a
credit render exactly what the pairs say — who made this — and no
door of the floor consults a credit to allow or refuse anything. The
day an authorization policy lands, it lands beside the credits,
reading the same word its own way, and the credits keep meaning what
they mean.
