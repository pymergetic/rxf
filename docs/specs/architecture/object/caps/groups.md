# Groups

Bits that belong together share one caps byte, so a whole group can stay off
at no cost. The top row is the gate. Its switches are no caps bytes: they
decide which caps bytes exist, and each carries the colour of the byte it
turns on. Below the gate are caps 1 to 5. Each small cell is one bit; a block
is one family of fields.

## Gate caps

```{raw} html
<div class="caps-lane">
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
    <div class="caps-lane__label caps-lane__label--gate">gate</div>
    <div class="caps-lane__bits">
      <div class="caps-switch">
        <span class="caps-switch__name">anchor</span>
        <span class="caps-switch__track"></span>
        <span class="caps-switch__note">always 1</span>
      </div>
      <div class="caps-switch">
        <span class="caps-switch__name">lock</span>
        <span class="caps-switch__track"></span>
        <span class="caps-switch__note">locked</span>
      </div>
      <div class="caps-switch caps-switch--c1">
        <span class="caps-switch__name">caps 1</span>
        <span class="caps-switch__track"></span>
        <span class="caps-switch__note">exists</span>
      </div>
      <div class="caps-switch caps-switch--c2">
        <span class="caps-switch__name">caps 2</span>
        <span class="caps-switch__track"></span>
        <span class="caps-switch__note">exists</span>
      </div>
      <div class="caps-switch caps-switch--c3">
        <span class="caps-switch__name">caps 3</span>
        <span class="caps-switch__track"></span>
        <span class="caps-switch__note">exists</span>
      </div>
      <div class="caps-switch caps-switch--c4">
        <span class="caps-switch__name">caps 4</span>
        <span class="caps-switch__track"></span>
        <span class="caps-switch__note">exists</span>
      </div>
      <div class="caps-switch caps-switch--c5">
        <span class="caps-switch__name">caps 4</span>
        <span class="caps-switch__track"></span>
        <span class="caps-switch__note">exists</span>
      </div>
      <div class="caps-switch">
        <span class="caps-switch__name">ext</span>
        <span class="caps-switch__track"></span>
        <span class="caps-switch__note">follows</span>
      </div>
    </div>
  </div>
  <div class="caps-lane__row">
    <div class="caps-lane__label caps-lane__label--c1">caps 1</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__fam caps-lane__fam--type caps-lane__fam--span2">
        <div class="caps-lane__fam-name">type</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">short</div>
          <div class="caps-lane__field">long</div>
        </div>
      </div>
      <div class="caps-lane__fam caps-lane__fam--payload caps-lane__fam--span2">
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
      <div class="caps-lane__fam caps-lane__fam--context caps-lane__fam--span2">
        <div class="caps-lane__fam-name">context</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">short</div>
          <div class="caps-lane__field">long</div>
        </div>
      </div>
    </div>
  </div>
  <div class="caps-lane__row">
    <div class="caps-lane__label caps-lane__label--c2">caps 2</div>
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
    <div class="caps-lane__label caps-lane__label--c3">caps 3</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__fam caps-lane__fam--acl caps-lane__fam--span2">
        <div class="caps-lane__fam-name">acl</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">allow</div>
          <div class="caps-lane__field">deny</div>
        </div>
      </div>
      <div class="caps-lane__fam caps-lane__fam--hold caps-lane__fam--span2">
        <div class="caps-lane__fam-name">hold</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">head</div>
          <div class="caps-lane__field">count</div>
        </div>
      </div>
      <div class="caps-lane__fam caps-lane__fam--ring caps-lane__fam--span3">
        <div class="caps-lane__fam-name">ring</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">parent</div>
          <div class="caps-lane__field">prev</div>
          <div class="caps-lane__field">next</div>
        </div>
      </div>
      <div class="caps-lane__fam caps-lane__fam--magic caps-lane__fam--span1">
        <div class="caps-lane__fam-name">magic</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">value</div>
        </div>
      </div>
    </div>
  </div>
  <div class="caps-lane__row">
    <div class="caps-lane__label caps-lane__label--c4">caps 4</div>
    <div class="caps-lane__bits">
      <div class="caps-lane__fam caps-lane__fam--alloc caps-lane__fam--span4">
        <div class="caps-lane__fam-name">alloc</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">size</div>
          <div class="caps-lane__field">count</div>
          <div class="caps-lane__field">prev</div>
          <div class="caps-lane__field">next</div>
        </div>
      </div>
      <div class="caps-lane__fam caps-lane__fam--arena caps-lane__fam--span2">
        <div class="caps-lane__fam-name">arena</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">offset</div>
          <div class="caps-lane__field">size</div>
        </div>
      </div>
      <div class="caps-lane__fam caps-lane__fam--border caps-lane__fam--span1">
        <div class="caps-lane__fam-name">border</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">reserve</div>
        </div>
      </div>
      <div class="caps-lane__bit caps-lane__bit--free">free</div>
    </div>
  </div>
  <div class="caps-lane__row">
    <div class="caps-lane__label caps-lane__label--c5">caps 4</div>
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

Typical objects turn only some caps bytes on. Each shape lists the bytes it
needs and, inside each byte, the families it uses. Family colours match the
lanes above; the left edge of a byte block marks which caps byte it is. A
dashed tag is optional. The root and the alloc objects carry `alloc`, and the note names the
words of it that they have; only the root carries `arena`, and only the
borders carry `border`. Every other object has none: it
stands in the section between two borders.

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
    <div class="caps-shape__name">list element</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--type">type</span>
        <span class="caps-shape__tag caps-shape__tag--payload">payload</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--2">
        <span class="caps-shape__byte-label">caps 2</span>
        <span class="caps-shape__tag caps-shape__tag--identity">identity</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--3">
        <span class="caps-shape__byte-label">caps 3</span>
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
      <div class="caps-shape__byte caps-shape__byte--2">
        <span class="caps-shape__byte-label">caps 2</span>
        <span class="caps-shape__tag caps-shape__tag--identity">identity</span>
        <span class="caps-shape__tag caps-shape__tag--version">version</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--3">
        <span class="caps-shape__byte-label">caps 3</span>
        <span class="caps-shape__tag caps-shape__tag--hold">hold</span>
        <span class="caps-shape__tag caps-shape__tag--ring">ring</span>
      </div>
    </div>
  </div>

  <div class="caps-shape">
    <div class="caps-shape__name">type</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--type">type</span>
        <span class="caps-shape__tag caps-shape__tag--context">context</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--2">
        <span class="caps-shape__byte-label">caps 2</span>
        <span class="caps-shape__tag caps-shape__tag--identity">identity</span>
        <span class="caps-shape__tag caps-shape__tag--version caps-shape__tag--opt">version</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--3">
        <span class="caps-shape__byte-label">caps 3</span>
        <span class="caps-shape__tag caps-shape__tag--hold caps-shape__tag--opt">hold</span>
        <span class="caps-shape__tag caps-shape__tag--ring">ring</span>
      </div>
    </div>
  </div>

  <div class="caps-shape">
    <div class="caps-shape__name">field</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--type">type</span>
        <span class="caps-shape__tag caps-shape__tag--context">context</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--2">
        <span class="caps-shape__byte-label">caps 2</span>
        <span class="caps-shape__tag caps-shape__tag--identity">identity</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--3">
        <span class="caps-shape__byte-label">caps 3</span>
        <span class="caps-shape__tag caps-shape__tag--ring">ring</span>
      </div>
    </div>
  </div>

  <div class="caps-shape">
    <div class="caps-shape__name">border</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--type">type</span>
        <span class="caps-shape__tag caps-shape__tag--context">context</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--2">
        <span class="caps-shape__byte-label">caps 2</span>
        <span class="caps-shape__tag caps-shape__tag--identity">identity</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--3">
        <span class="caps-shape__byte-label">caps 3</span>
        <span class="caps-shape__tag caps-shape__tag--ring">ring</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--4">
        <span class="caps-shape__byte-label">caps 4</span>
        <span class="caps-shape__tag caps-shape__tag--border">border</span>
      </div>
    </div>
  </div>

  <div class="caps-shape">
    <div class="caps-shape__name">root</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--type">type</span>
        <span class="caps-shape__tag caps-shape__tag--context">context</span>
        <span class="caps-shape__tag caps-shape__tag--payload">payload</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--2">
        <span class="caps-shape__byte-label">caps 2</span>
        <span class="caps-shape__tag caps-shape__tag--identity">identity</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--3">
        <span class="caps-shape__byte-label">caps 3</span>
        <span class="caps-shape__tag caps-shape__tag--hold">hold</span>
        <span class="caps-shape__tag caps-shape__tag--magic">magic</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--4">
        <span class="caps-shape__byte-label">caps 4</span>
        <span class="caps-shape__tag caps-shape__tag--alloc">alloc</span>
        <span class="caps-shape__tag caps-shape__tag--arena">arena</span>
      </div>
      <span class="caps-shape__note">alloc: size, count, prev, next</span>
    </div>
  </div>

  <div class="caps-shape">
    <div class="caps-shape__name">alloc object</div>
    <div class="caps-shape__map">
      <div class="caps-shape__byte caps-shape__byte--1">
        <span class="caps-shape__byte-label">caps 1</span>
        <span class="caps-shape__tag caps-shape__tag--type">type</span>
        <span class="caps-shape__tag caps-shape__tag--payload">payload</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--2">
        <span class="caps-shape__byte-label">caps 2</span>
        <span class="caps-shape__tag caps-shape__tag--identity">identity</span>
      </div>
      <div class="caps-shape__byte caps-shape__byte--4">
        <span class="caps-shape__byte-label">caps 4</span>
        <span class="caps-shape__tag caps-shape__tag--alloc">alloc</span>
      </div>
      <span class="caps-shape__note">alloc: size, count, prev, next</span>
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

## Extension caps

The first extension byte switches caps 6 to 10; byte k switches caps 5k+1 to
5k+5. Its bits 0 and 1 are always 0.

```{raw} html
<div class="caps-lane">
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
    <div class="caps-lane__label caps-lane__label--gate">ext 1</div>
    <div class="caps-lane__bits">
      <div class="caps-switch caps-switch--off">
        <span class="caps-switch__name">0</span>
        <span class="caps-switch__track"></span>
        <span class="caps-switch__note">not a gate</span>
      </div>
      <div class="caps-switch caps-switch--off">
        <span class="caps-switch__name">0</span>
        <span class="caps-switch__track"></span>
        <span class="caps-switch__note">reserved</span>
      </div>
      <div class="caps-switch caps-switch--cx caps-switch--dashed">
        <span class="caps-switch__name">caps 6</span>
        <span class="caps-switch__track"></span>
        <span class="caps-switch__note">exists</span>
      </div>
      <div class="caps-switch caps-switch--cx caps-switch--dashed">
        <span class="caps-switch__name">caps 7</span>
        <span class="caps-switch__track"></span>
        <span class="caps-switch__note">exists</span>
      </div>
      <div class="caps-switch caps-switch--cx caps-switch--dashed">
        <span class="caps-switch__name">caps 8</span>
        <span class="caps-switch__track"></span>
        <span class="caps-switch__note">exists</span>
      </div>
      <div class="caps-switch caps-switch--cx caps-switch--dashed">
        <span class="caps-switch__name">caps 9</span>
        <span class="caps-switch__track"></span>
        <span class="caps-switch__note">exists</span>
      </div>
      <div class="caps-switch caps-switch--cx caps-switch--dashed">
        <span class="caps-switch__name">caps 10</span>
        <span class="caps-switch__track"></span>
        <span class="caps-switch__note">exists</span>
      </div>
      <div class="caps-switch">
        <span class="caps-switch__name">more</span>
        <span class="caps-switch__track"></span>
        <span class="caps-switch__note">next ext byte</span>
      </div>
    </div>
  </div>
</div>
<div class="caps-placeholder">
  Caps 6 and up: no family sits in them yet.
</div>
```
