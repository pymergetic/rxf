# Sample

A small closed set. Ids are examples only.

## Meta Face

```
id 4   Face «type»     origin of Faces (no type of its own)
                       hub.current → …  (bootstrap Impl of «type», if any)
```

Everyday Faces name «type» with `type.face` so a reader knows they are
catalog holders. That does not give them a schema — Faces stay holders.

## Everyday Faces

```
id 5    Face «module»    type.face → 4
                         hub.head = 20, hub.current = 22, hub.count = 3

id 23   Face «string»    type.face → 4
                         hub.current = 30, …
```

## Impls of «module»

```
id 20   Impl module@V1   bind.face → 5
                         rev ↔ 21 ↔ 22

id 21   Impl module@V2   bind.face → 5

id 22   Impl module@V3   bind.face → 5     ← live (hub.current)
```

Each Impl’s `type.face` is the meta Face «type» (or whatever bootstrap names
Impl-shaped objects) — **not** Face «module».

## Instances

```
id 1   pymergetic     type.face → 5              schema = hub.current → 22
                      (no type.impl)

id 7   frozen_pkg     type.face → 5
                      type.impl → 21             schema pinned at V2

id 8   "rxf"          type.face → 23
                      type.impl → 30             (optional pin)
```

## Graph

Catalog line — Face «module» hangs on meta Face «type»; live schema is
`hub.current` → Impl; Impl points back with `bind.face`:

```{raw} html
<div class="caps-objs">
  <div class="caps-obj caps-obj--a">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--a">4</span>
      <span class="caps-obj__name">type</span>
      <span class="caps-obj__note">meta Face</span>
    </div>
  </div>
  <div class="caps-objs__arrow">type.face →</div>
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
        <span class="caps-obj__field">hub.current</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--c">22</span></span>
      </div>
    </div>
  </div>
  <div class="caps-objs__arrow">hub.current →</div>
  <div class="caps-obj caps-obj--c">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--c">22</span>
      <span class="caps-obj__name">module@V3</span>
      <span class="caps-obj__note">Impl (live schema)</span>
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

Two instances — same Face, different schema resolve. Not linked to each
other; both point at Face 5:

```{raw} html
<div class="caps-objs">
  <div class="caps-obj caps-obj--a">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--a">1</span>
      <span class="caps-obj__name">pymergetic</span>
      <span class="caps-obj__note">instance, no pin</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--type">
        <span class="caps-obj__field">type.face</span>
        <span class="caps-obj__value"><span class="caps-id caps-id--b">5</span></span>
      </div>
      <div class="caps-obj__row fam--current">
        <span class="caps-obj__field">schema</span>
        <span class="caps-obj__value">5.hub.current → <span class="caps-id caps-id--c">22</span></span>
      </div>
    </div>
  </div>
  <div class="caps-obj caps-obj--b">
    <div class="caps-obj__head">
      <span class="caps-id caps-id--b">7</span>
      <span class="caps-obj__name">frozen_pkg</span>
      <span class="caps-obj__note">instance, pinned</span>
    </div>
    <div class="caps-obj__rows">
      <div class="caps-obj__row fam--type">
        <span class="caps-obj__field">type.face</span>
        <span class="caps-obj__value"><span class="caps-id">5</span></span>
      </div>
      <div class="caps-obj__row fam--type">
        <span class="caps-obj__field">type.impl</span>
        <span class="caps-obj__value"><span class="caps-id">21</span></span>
      </div>
      <div class="caps-obj__row fam--type">
        <span class="caps-obj__field">schema</span>
        <span class="caps-obj__value">pin → <span class="caps-id">21</span></span>
      </div>
    </div>
  </div>
</div>
```

## Resolve cheat sheet

| object | identity | schema |
|---|---|---|
| pymergetic | Face 5 | Impl 22 via `hub.current` |
| frozen_pkg | Face 5 | Impl 21 via `type.impl` |
| Face 5 | catalog holder | none |
| Impl 22 | edition of Face 5 (`bind`) | its own payload is the schema |
