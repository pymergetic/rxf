# Version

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
      <div class="caps-lane__fam caps-lane__fam--identity caps-lane__fam--span4">
        <div class="caps-lane__fam-name">identity</div>
        <div class="caps-lane__fam-fields">
          <div class="caps-lane__field">me</div>
          <div class="caps-lane__field">prev</div>
          <div class="caps-lane__field">next</div>
          <div class="caps-lane__field">name_len</div>
        </div>
      </div>
      <div class="caps-lane__fam caps-lane__fam--version caps-lane__fam--focus caps-lane__fam--span4">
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
</div>
```

Bits 4–7 of caps byte 3:

```
bit 4   current   word
bit 5   back      word
bit 6   prev      word
bit 7   next      word
```

## A reader without a lock

`current` is the counter of a holder's ring. It lets readers take no lock
while the ring changes. A writer makes it odd before it changes the ring and
even when it is done, two higher than before. A reader accepts what it read
only if `current` was even before it read and the same after.

A holder with `current` 4. A writer adds a child; three readers come by:

```{raw} html
<table class="caps-steps">
  <thead>
    <tr><th>step</th><th>who</th><th>what happens</th><th>current</th></tr>
  </thead>
  <tbody>
    <tr>
      <td>1</td>
      <td>reader 1</td>
      <td>reads <code>current</code>: even. Starts reading the ring.</td>
      <td><span class="caps-val caps-val--even">4</span></td>
    </tr>
    <tr>
      <td>2</td>
      <td>writer</td>
      <td>makes <code>current</code> odd, then changes the ring.</td>
      <td><span class="caps-val caps-val--odd">5</span></td>
    </tr>
    <tr>
      <td>3</td>
      <td>reader 2</td>
      <td>reads <code>current</code>: odd, a writer is inside.
        <span class="caps-verdict caps-verdict--again">read again</span></td>
      <td><span class="caps-val caps-val--odd">5</span></td>
    </tr>
    <tr>
      <td>4</td>
      <td>writer</td>
      <td>done: makes <code>current</code> even, two higher than at the start.</td>
      <td><span class="caps-val caps-val--even">6</span></td>
    </tr>
    <tr>
      <td>5</td>
      <td>reader 1</td>
      <td>has read the ring and reads <code>current</code> again: 6, not 4. What
        it read may be torn.
        <span class="caps-verdict caps-verdict--again">read again</span></td>
      <td><span class="caps-val caps-val--even">6</span></td>
    </tr>
    <tr>
      <td>6</td>
      <td>reader 3</td>
      <td>reads <code>current</code> 6, reads the ring, reads <code>current</code>
        again: 6.
        <span class="caps-verdict caps-verdict--ok">accepted</span></td>
      <td><span class="caps-val caps-val--even">6</span></td>
    </tr>
  </tbody>
</table>
```

Every object that holds children carries `current`. The root does not,
because its version is the epoch of the whole structure.

## Back, prev, next

The other three words are the places for undo, history and redo: the version
to fall back to, the one before the change, the one to move forward to.

Shares the byte with {doc}`../addressing/identity`.
