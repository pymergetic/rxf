# Groups

Bits that belong together share one caps byte, so a whole group can stay
off at no cost. The five bytes below are the **gate caps** — named by gate
bits 2–6. Each cell is one bit; a wide cell spans several bits of one field.

## Gate caps

```{raw} html
<div class="caps-lane">
  <div class="caps-lane__row">
    <div class="caps-lane__label">caps 1</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__fam caps-lane__fam--type caps-lane__fam--span2">
        <div class="caps-lane__fam-name">type</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">short</div>
          <div class="caps-lane__field">long</div>
        </div>
      </div>
      <div class="caps-lane__fam caps-lane__fam--length caps-lane__fam--span2">
        <div class="caps-lane__fam-name">payload</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">short</div>
          <div class="caps-lane__field">long</div>
        </div>
      </div>
      <div class="caps-lane__fam caps-lane__fam--trash caps-lane__fam--span2">
        <div class="caps-lane__fam-name">trash</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">short</div>
          <div class="caps-lane__field">long</div>
        </div>
      </div>
      <div class="caps-lane__fam caps-lane__fam--meta caps-lane__fam--span2">
        <div class="caps-lane__fam-name">meta</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">magic</div>
          <div class="caps-lane__field">context</div>
        </div>
      </div>
    </div>
  </div>
  <div class="caps-lane__row">
    <div class="caps-lane__label">caps 2</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__fam caps-lane__fam--alloc caps-lane__fam--span5">
        <div class="caps-lane__fam-name">alloc</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">weight</div>
          <div class="caps-lane__field">span</div>
          <div class="caps-lane__field">prev</div>
          <div class="caps-lane__field">next</div>
          <div class="caps-lane__field">reserve</div>
        </div>
      </div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__fam caps-lane__fam--acl caps-lane__fam--span2">
        <div class="caps-lane__fam-name">acl</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">allow</div>
          <div class="caps-lane__field">deny</div>
        </div>
      </div>
    </div>
  </div>
  <div class="caps-lane__row">
    <div class="caps-lane__label">caps 3</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__fam caps-lane__fam--identity caps-lane__fam--span4">
        <div class="caps-lane__fam-name">identity</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">me</div>
          <div class="caps-lane__field">prev</div>
          <div class="caps-lane__field">next</div>
          <div class="caps-lane__field">name_len</div>
        </div>
      </div>
      <div class="caps-lane__fam caps-lane__fam--version caps-lane__fam--span4">
        <div class="caps-lane__fam-name">version</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">current</div>
          <div class="caps-lane__field">back</div>
          <div class="caps-lane__field">prev</div>
          <div class="caps-lane__field">next</div>
        </div>
      </div>
    </div>
  </div>
  <div class="caps-lane__row">
    <div class="caps-lane__label">caps 4</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__fam caps-lane__fam--ring caps-lane__fam--span3">
        <div class="caps-lane__fam-name">ring</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">parent</div>
          <div class="caps-lane__field">prev</div>
          <div class="caps-lane__field">next</div>
        </div>
      </div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__fam caps-lane__fam--hold caps-lane__fam--span2">
        <div class="caps-lane__fam-name">hold</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">head</div>
          <div class="caps-lane__field">count</div>
        </div>
      </div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
    </div>
  </div>
  <div class="caps-lane__row">
    <div class="caps-lane__label">caps 5</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
    </div>
  </div>
</div>
```

## Shapes

Typical objects only turn some caps bytes on. Each shape lists the bytes it
needs and, inside each byte, which families it uses. Family colours match the
lanes above; the left edge of a byte block marks which caps byte it is.

```{raw} html
<div class="caps-shapes">
  <div class="caps-shape">
    <div class="caps-shape__name">value</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--type">type</span>
        <span class="caps-shape__tag caps-shape__tag--payload">payload</span>
      </div>
    </div>
  </div>

  <div class="caps-shape">
    <div class="caps-shape__name">string</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--type">type</span>
        <span class="caps-shape__tag caps-shape__tag--payload">payload</span>
      </div>
    </div>
  </div>

  <div class="caps-shape">
    <div class="caps-shape__name">list</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--type">type</span>
        <span class="caps-shape__tag caps-shape__tag--payload">payload</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--3">
        <span class="caps-shape__byte-label">caps 3</span>
        <span class="caps-shape__tag caps-shape__tag--identity">identity</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--4">
        <span class="caps-shape__byte-label">caps 4</span>
        <span class="caps-shape__tag caps-shape__tag--ring">ring</span>
      </div>
    </div>
  </div>

  <div class="caps-shape">
    <div class="caps-shape__name">module</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--type">type</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--3">
        <span class="caps-shape__byte-label">caps 3</span>
        <span class="caps-shape__tag caps-shape__tag--identity">identity</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--4">
        <span class="caps-shape__byte-label">caps 4</span>
        <span class="caps-shape__tag caps-shape__tag--ring">ring</span>
        <span class="caps-shape__tag caps-shape__tag--hold">hold</span>
      </div>
    </div>
  </div>

  <div class="caps-shape">
    <div class="caps-shape__name">root</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--type">type</span>
        <span class="caps-shape__tag caps-shape__tag--meta">meta</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--2">
        <span class="caps-shape__byte-label">caps 2</span>
        <span class="caps-shape__tag caps-shape__tag--alloc">alloc</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--3">
        <span class="caps-shape__byte-label">caps 3</span>
        <span class="caps-shape__tag caps-shape__tag--identity">identity</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--4">
        <span class="caps-shape__byte-label">caps 4</span>
        <span class="caps-shape__tag caps-shape__tag--hold">hold</span>
      </div>
    </div>
  </div>

  <div class="caps-shape">
    <div class="caps-shape__name">hole</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--trash">trash</span>
      </div>
    </div>
  </div>
</div>
```

A gap smaller than the smallest hole is trash on the previous object, not a
hole of its own.

## Extension caps

```{raw} html
<div class="caps-placeholder">
  Named by the gate extension (caps 6 and up). No groups assigned yet —
  placeholder until something needs a bit past the gate caps.
</div>
```
