# Sample

A small closed set. Ids are examples only.

## Meta Face

```
id 4   Face «type»     origin of Faces (no type of its own)
                       current.impl → …  (bootstrap Impl of «type», if any)
```

Everyday Faces name «type» with `type.face` so a reader knows they are
catalog holders. Faces stay holders — layout lives only on Impls.

## Everyday Faces

```
id 5    Face «module»    type.face → 4
                         hub.head = 20, current.impl = 22, hub.count = 3

id 23   Face «string»    type.face → 4
                         current.impl = 30, …
```

## Impls of «module»

```
id 20   Impl module@V1   bind.face → 5
                         rev ↔ 21 ↔ 22

id 21   Impl module@V2   bind.face → 5

id 22   Impl module@V3   bind.face → 5     ← live (current.impl)
```

Each Impl’s `type.face` is the meta Face «type» (or whatever bootstrap names
Impl-shaped objects) — **not** Face «module».

## Instances

Both pin an Impl. `current.impl` only chose the default **at create**.

```
id 1   pymergetic     type.face → 5
                      type.impl → 22        pinned when current was 22

id 7   frozen_pkg     type.face → 5
                      type.impl → 21        older pin (still V2)

id 8   "rxf"          type.face → 23
                      type.impl → 30
```

## Graph

Face «module» names meta Face «type»; live Impl is `current.impl`; Impl
binds back. Instances each carry their own pin.

```{raw} html
<div class="caps-objs">
  <div class="caps-obj caps-obj--a">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--a">4</span>
      <span class="caps-obj__name">type</span>
      <span class="caps-obj__note">meta Face</span>
    </div>
  </div>
  <div class="caps-objs__arrow">← type.face</div>
  <div class="caps-obj caps-obj--b">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--b">5</span>
      <span class="caps-obj__name">module</span>
      <span class="caps-obj__note">Face (holder)</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--hub">
        <span class="caps-obj__field">hub.head</span>
        <span class="caps-obj__value"><span class="caps-id">20</span></span>
      </div>
      <div class="caps-obj__row fam--hub">
        <span class="caps-obj__field">hub.count</span>
        <span class="caps-obj__value">3</span>
      </div>
      <div class="caps-obj__row fam--current">
        <span class="caps-obj__field">current.impl</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--c">22</span></span>
      </div>
    </div>
  </div>
  <div class="caps-objs__arrow">current.impl →</div>
  <div class="caps-obj caps-obj--c">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--c">22</span>
      <span class="caps-obj__name">module@V3</span>
      <span class="caps-obj__note">Impl (live)</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--bind">
        <span class="caps-obj__field">bind.face</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">5</span></span>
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
    </div>
  </div>
</div>
```

## Resolve cheat sheet

| object | Face | Impl |
|---|---|---|
| pymergetic | 5 (`type.face`) | 22 (`type.impl`, pinned) |
| frozen_pkg | 5 (`type.face`) | 21 (`type.impl`, pinned) |
| Face 5 | holder | — (`current.impl` = default for *new* creates) |
| Impl 22 | `bind.face` → 5 | this object’s payload / words |
