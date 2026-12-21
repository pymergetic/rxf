# Sample

A small closed set. Ids are examples only.

## Root

```
id 4   Face «object»   root of the catalog (no type of its own)
                       version.face.head = 40, version.face.current = 41,
                       version.face.count = 2

id 40  Impl object@V1  version.impl.bind → 4
                       prev/next ↔ 41
                       inherit.bases.count = 0, inherit.reverse.count = 4
                       hold.inst.head = 0, hold.inst.count = 0

id 41  Impl object@V2  version.impl.bind → 4     ← live (version.face.current)
                       prev/next ↔ 40
                       inherit.bases.count = 0, inherit.reverse.count = 2
                       hold.inst.head = 0, hold.inst.count = 0
```

Everyday Faces name «object» with `type.face` so a reader can walk to the
root. The type of an instance stays its Face: `pymergetic` is a `module`.
`type.face` is that catalog walk, not inheritance.

A Face carries neither inherit counter. An Impl always carries both
({doc}`../caps/inherit`). Instances carry neither. Impl `mapping@V1`
has `inherit.reverse.count` 0 and still carries that word. Impl
`object@V1` has `inherit.bases.count` 0 and still carries both words.

A base pair names Face and Impl. It sits on the Impl. `module@V1`,
`module@V2`, `module@V3` and `string@V1` inherited while `object@V1`
was live, so their pair stays `(face 4, impl 40)`.
`version.face.current` on «object» later moved to `41`; those pairs do
not follow. `list@V1` inherited after that move, so its pair is
`(face 4, impl 41)`. `mapping@V1` has two bases: pair 0 is
`(face 4, impl 41)`, pair 1 is `(face 6, impl 24)`.

`inherit.reverse.count` on Impl `40` is 4: `module@V1`, `module@V2`,
`module@V3` and `string@V1` point at it. On Impl `41` it is 2:
`list@V1` and `mapping@V1`. On Impl `24` it is 1: `mapping@V1`. A Face
carries no inherit counter at all.

## Everyday Faces

```
id 5    Face «module»    type.face → 4
                         version.face.head = 20, version.face.current = 22,
                         version.face.count = 3

id 23   Face «string»    type.face → 4
                         version.face.current = 30, …

id 6    Face «list»      type.face → 4
                         version.face.head = 24, version.face.current = 24,
                         version.face.count = 1

id 9    Face «mapping»   type.face → 4
                         version.face.head = 25, version.face.current = 25,
                         version.face.count = 1
```

## Impls of «module»

```
id 20   Impl module@V1   type.face → 4
                         version.impl.bind → 5
                         prev/next ↔ 21 ↔ 22
                         inherit.bases.count = 1, inherit.reverse.count = 0
                         pair list: (face 4, impl 40)
                         hold.inst.head = 0, hold.inst.count = 0

id 21   Impl module@V2   type.face → 4
                         version.impl.bind → 5
                         prev/next: 20 ← 21 → 22
                         inherit.bases.count = 1, inherit.reverse.count = 0
                         pair list: (face 4, impl 40)
                         hold.inst.head = 7, hold.inst.count = 1

id 22   Impl module@V3   type.face → 4
                         version.impl.bind → 5     ← live (version.face.current)
                         prev/next: 21 ← 22 → 20
                         inherit.bases.count = 1, inherit.reverse.count = 0
                         pair list: (face 4, impl 40)
                         hold.inst.head = 1, hold.inst.count = 1
```

Each Impl’s `type.face` walks to the root «object». The Face this edition
belongs to is `version.impl.bind`: Face «module».

## Impl of «string»

```
id 30   Impl string@V1   type.face → 4
                         version.impl.bind → 23
                         prev/next ↔ 30
                         inherit.bases.count = 1, inherit.reverse.count = 0
                         pair list: (face 4, impl 40)
                         hold.inst.head = 8, hold.inst.count = 1
```

## Impl of «list»

```
id 24   Impl list@V1     type.face → 4
                         version.impl.bind → 6
                         prev/next ↔ 24
                         inherit.bases.count = 1, inherit.reverse.count = 1
                         pair list: (face 4, impl 41)
                         hold.inst.head = 0, hold.inst.count = 0
```

## Impl of «mapping»

```
id 25   Impl mapping@V1  type.face → 4
                         version.impl.bind → 9
                         prev/next ↔ 25
                         inherit.bases.count = 2, inherit.reverse.count = 0
                         pair list: (face 4, impl 41), (face 6, impl 24)
                         hold.inst.head = 0, hold.inst.count = 0
```

## Instances

Both pin an Impl of their actual type. `version.face.current` only chose
the default **at create**. Each instance sits in the `ring.inst` of that
Impl; the Impl holds the ring with `hold.inst.head` / `count`.

```
id 1   pymergetic     type.face → 5
                      type.impl → 22        pinned when current was 22
                      ring.inst.prev = 1, next = 1

id 7   frozen_pkg     type.face → 5
                      type.impl → 21        older pin (still V2)
                      ring.inst.prev = 7, next = 7

id 8   "rxf"          type.face → 23
                      type.impl → 30
                      ring.inst.prev = 8, next = 8
```

## Graph

Face «module» holds the live Impl. Both walk `type.face` to root «object».
Impl binds back to `module`. The pair on `module@V3` still names Impl `40`
«object@V1». Face «object» now has live Impl `41` «object@V2».
`list@V1` inherited that live edition: pair `(4, 41)`. `mapping@V1` has
two bases: `(4, 41)` and `(6, 24)`. Instances each carry their own pin.

```{raw} html
<div class="caps-objs">
  <div class="caps-obj caps-obj--b">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--b">5</span>
      <span class="caps-obj__name">module</span>
      <span class="caps-obj__note">Face (holder)</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--type">
        <span class="caps-obj__field">type.face</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">4</span></span>
      </div>
      <div class="caps-obj__row fam--face">
        <span class="caps-obj__field">version.face.head</span>
        <span class="caps-obj__value"><span class="caps-id">20</span></span>
      </div>
      <div class="caps-obj__row fam--face">
        <span class="caps-obj__field">version.face.count</span>
        <span class="caps-obj__value">3</span>
      </div>
      <div class="caps-obj__row fam--face">
        <span class="caps-obj__field">version.face.current</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--c">22</span></span>
      </div>
    </div>
  </div>
  <div class="caps-objs__arrow">version.face.current →</div>
  <div class="caps-obj caps-obj--c">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--c">22</span>
      <span class="caps-obj__name">module@V3</span>
      <span class="caps-obj__note">Impl (live)</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--type">
        <span class="caps-obj__field">type.face</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">4</span></span>
      </div>
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.bind</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">5</span></span>
      </div>
      <div class="caps-obj__row fam--bases">
        <span class="caps-obj__field">inherit.bases.count</span>
        <span class="caps-obj__value">1</span>
      </div>
      <div class="caps-obj__pairs">
        <div class="caps-obj__pair">
          <span class="caps-obj__field">pair 0</span>
          <span class="caps-obj__pair-ids"><span class="caps-id caps-id--a">4</span><span class="caps-id caps-id--f">40</span></span>
        </div>
      </div>
      <div class="caps-obj__row fam--reverse">
        <span class="caps-obj__field">inherit.reverse.count</span>
        <span class="caps-obj__value">0</span>
      </div>
      <div class="caps-obj__row fam--hold">
        <span class="caps-obj__field">hold.inst.head</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--d">1</span></span>
      </div>
      <div class="caps-obj__row fam--hold">
        <span class="caps-obj__field">hold.inst.count</span>
        <span class="caps-obj__value">1</span>
      </div>
    </div>
  </div>
</div>
<div class="caps-objs">
  <div class="caps-obj caps-obj--a">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--a">4</span>
      <span class="caps-obj__name">object</span>
      <span class="caps-obj__note">root</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--type caps-obj__row--dim">
        <span class="caps-obj__field">type</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--none">none</span></span>
      </div>
      <div class="caps-obj__row fam--face">
        <span class="caps-obj__field">version.face.head</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--f">40</span></span>
      </div>
      <div class="caps-obj__row fam--face">
        <span class="caps-obj__field">version.face.count</span>
        <span class="caps-obj__value">2</span>
      </div>
      <div class="caps-obj__row fam--face">
        <span class="caps-obj__field">version.face.current</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--g">41</span></span>
      </div>
    </div>
  </div>
  <div class="caps-obj caps-obj--f">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--f">40</span>
      <span class="caps-obj__name">object@V1</span>
      <span class="caps-obj__note">Impl, older</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.bind</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">4</span></span>
      </div>
      <div class="caps-obj__row fam--bases">
        <span class="caps-obj__field">inherit.bases.count</span>
        <span class="caps-obj__value">0</span>
      </div>
      <div class="caps-obj__row fam--reverse">
        <span class="caps-obj__field">inherit.reverse.count</span>
        <span class="caps-obj__value">4</span>
      </div>
      <div class="caps-obj__row fam--hold">
        <span class="caps-obj__field">hold.inst.head</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--none">0</span></span>
      </div>
      <div class="caps-obj__row fam--hold">
        <span class="caps-obj__field">hold.inst.count</span>
        <span class="caps-obj__value">0</span>
      </div>
    </div>
  </div>
  <div class="caps-objs__arrow">version.face.current →</div>
  <div class="caps-obj caps-obj--g">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--g">41</span>
      <span class="caps-obj__name">object@V2</span>
      <span class="caps-obj__note">Impl (live)</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.bind</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">4</span></span>
      </div>
      <div class="caps-obj__row fam--bases">
        <span class="caps-obj__field">inherit.bases.count</span>
        <span class="caps-obj__value">0</span>
      </div>
      <div class="caps-obj__row fam--reverse">
        <span class="caps-obj__field">inherit.reverse.count</span>
        <span class="caps-obj__value">2</span>
      </div>
      <div class="caps-obj__row fam--hold">
        <span class="caps-obj__field">hold.inst.head</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--none">0</span></span>
      </div>
      <div class="caps-obj__row fam--hold">
        <span class="caps-obj__field">hold.inst.count</span>
        <span class="caps-obj__value">0</span>
      </div>
    </div>
  </div>
</div>
<div class="caps-objs">
  <div class="caps-obj caps-obj--e">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--e">6</span>
      <span class="caps-obj__name">list</span>
      <span class="caps-obj__note">Face (holder)</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--type">
        <span class="caps-obj__field">type.face</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">4</span></span>
      </div>
      <div class="caps-obj__row fam--face">
        <span class="caps-obj__field">version.face.head</span>
        <span class="caps-obj__value"><span class="caps-id">24</span></span>
      </div>
      <div class="caps-obj__row fam--face">
        <span class="caps-obj__field">version.face.count</span>
        <span class="caps-obj__value">1</span>
      </div>
      <div class="caps-obj__row fam--face">
        <span class="caps-obj__field">version.face.current</span>
        <span class="caps-obj__value"><span class="caps-id">24</span></span>
      </div>
    </div>
  </div>
  <div class="caps-objs__arrow">version.face.current →</div>
  <div class="caps-obj">
    <div class="caps-obj__head">
      <span class="caps-id">24</span>
      <span class="caps-obj__name">list@V1</span>
      <span class="caps-obj__note">Impl (live)</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--type">
        <span class="caps-obj__field">type.face</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">4</span></span>
      </div>
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.bind</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--e">6</span></span>
      </div>
      <div class="caps-obj__row fam--bases">
        <span class="caps-obj__field">inherit.bases.count</span>
        <span class="caps-obj__value">1</span>
      </div>
      <div class="caps-obj__pairs">
        <div class="caps-obj__pair">
          <span class="caps-obj__field">pair 0</span>
          <span class="caps-obj__pair-ids"><span class="caps-id caps-id--a">4</span><span class="caps-id caps-id--g">41</span></span>
        </div>
      </div>
      <div class="caps-obj__row fam--reverse">
        <span class="caps-obj__field">inherit.reverse.count</span>
        <span class="caps-obj__value">1</span>
      </div>
      <div class="caps-obj__row fam--hold">
        <span class="caps-obj__field">hold.inst.head</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--none">0</span></span>
      </div>
      <div class="caps-obj__row fam--hold">
        <span class="caps-obj__field">hold.inst.count</span>
        <span class="caps-obj__value">0</span>
      </div>
    </div>
  </div>
</div>
<div class="caps-objs">
  <div class="caps-obj caps-obj--h">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--h">9</span>
      <span class="caps-obj__name">mapping</span>
      <span class="caps-obj__note">Face (holder)</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--type">
        <span class="caps-obj__field">type.face</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">4</span></span>
      </div>
      <div class="caps-obj__row fam--face">
        <span class="caps-obj__field">version.face.head</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--h">25</span></span>
      </div>
      <div class="caps-obj__row fam--face">
        <span class="caps-obj__field">version.face.count</span>
        <span class="caps-obj__value">1</span>
      </div>
      <div class="caps-obj__row fam--face">
        <span class="caps-obj__field">version.face.current</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--h">25</span></span>
      </div>
    </div>
  </div>
  <div class="caps-objs__arrow">version.face.current →</div>
  <div class="caps-obj caps-obj--h">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--h">25</span>
      <span class="caps-obj__name">mapping@V1</span>
      <span class="caps-obj__note">Impl (live)</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--type">
        <span class="caps-obj__field">type.face</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">4</span></span>
      </div>
      <div class="caps-obj__row fam--impl">
        <span class="caps-obj__field">version.impl.bind</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--h">9</span></span>
      </div>
      <div class="caps-obj__row fam--bases">
        <span class="caps-obj__field">inherit.bases.count</span>
        <span class="caps-obj__value">2</span>
      </div>
      <div class="caps-obj__pairs">
        <div class="caps-obj__pair">
          <span class="caps-obj__field">pair 0</span>
          <span class="caps-obj__pair-ids"><span class="caps-id caps-id--a">4</span><span class="caps-id caps-id--g">41</span></span>
        </div>
        <div class="caps-obj__pair">
          <span class="caps-obj__field">pair 1</span>
          <span class="caps-obj__pair-ids"><span class="caps-id caps-id--e">6</span><span class="caps-id">24</span></span>
        </div>
      </div>
      <div class="caps-obj__row fam--reverse">
        <span class="caps-obj__field">inherit.reverse.count</span>
        <span class="caps-obj__value">0</span>
      </div>
      <div class="caps-obj__row fam--hold">
        <span class="caps-obj__field">hold.inst.head</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--none">0</span></span>
      </div>
      <div class="caps-obj__row fam--hold">
        <span class="caps-obj__field">hold.inst.count</span>
        <span class="caps-obj__value">0</span>
      </div>
    </div>
  </div>
</div>
```

```{raw} html
<div class="caps-objs">
  <div class="caps-obj caps-obj--d">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--d">1</span>
      <span class="caps-obj__name">pymergetic</span>
      <span class="caps-obj__note">pinned at create</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--type">
        <span class="caps-obj__field">type.face</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">5</span></span>
      </div>
      <div class="caps-obj__row fam--type">
        <span class="caps-obj__field">type.impl</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--c">22</span></span>
      </div>
      <div class="caps-obj__row fam--ring">
        <span class="caps-obj__field">ring.inst.prev</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--d">1</span></span>
      </div>
      <div class="caps-obj__row fam--ring">
        <span class="caps-obj__field">ring.inst.next</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--d">1</span></span>
      </div>
    </div>
  </div>
  <div class="caps-obj caps-obj--a">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--a">7</span>
      <span class="caps-obj__name">frozen_pkg</span>
      <span class="caps-obj__note">older pin</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--type">
        <span class="caps-obj__field">type.face</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">5</span></span>
      </div>
      <div class="caps-obj__row fam--type">
        <span class="caps-obj__field">type.impl</span>
        <span class="caps-obj__value"><span class="caps-id">21</span></span>
      </div>
      <div class="caps-obj__row fam--ring">
        <span class="caps-obj__field">ring.inst.prev</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">7</span></span>
      </div>
      <div class="caps-obj__row fam--ring">
        <span class="caps-obj__field">ring.inst.next</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--a">7</span></span>
      </div>
    </div>
  </div>
</div>
```

## Resolve cheat sheet

| object | Face | Impl |
|---|---|---|
| pymergetic | 5 `module` (`type.face`) | 22 (`type.impl`, pinned) |
| frozen_pkg | 5 `module` (`type.face`) | 21 (`type.impl`, pinned) |
| Face 5 | 4 `object` (root walk) | — (`version.face.current` = 22) |
| Impl 22 | bind → 5 `module` | this edition; `type.face` → 4 root |
| Face 4 | — | — (`version.face.current` = 41) |
| Impl 40 | bind → 4 `object` | older edition; `module@Vn` / `string@V1` still inherit it |
| Impl 41 | bind → 4 `object` | live edition; `list@V1` and `mapping@V1` inherit it |
| Face 6 | 4 `object` (root walk) | — (`version.face.current` = 24) |
| Impl 24 | bind → 6 `list` | this edition; pair `(4, 41)` |
| Face 9 | 4 `object` (root walk) | — (`version.face.current` = 25) |
| Impl 25 | bind → 9 `mapping` | pairs `(4, 41)` and `(6, 24)` |
| Impl 30 | bind → 23 `string` | this edition; pair `(4, 40)` |
