# Flow — composed functions as call steps

Everything above the floor is composition ({doc}`code` — *Intrinsic
and function*): a composed function has no binary and no stack; its
variables are objects in the band, its control flow is call steps.
This page is the design of those steps: the format, the runner, the
bind law, and the continuation that keeps composition stackless.

## The step stream

A composed function's body is the **payload of its Impl**: an array
of steps, each a fixed-width record of u64 words. The Impl carries
no `code.source.text` and no `code.binary.count` — the kind is
readable from the Impl ({doc}`code`): a composed function carries
none of the code objects. The steps ARE the body.

```
Impl of pymergetic.rxf.compiler.fact
  version.impl.bind      → Face fact
  (payload:)  step 0: value.make  (5)      -> n
              step 1: branch     (n, then=2, else=5)
              step 2: call       (lt)      -> c
              ...
```

### Step kinds

| kind | words | what it does |
|---|---|---|
| `call`   | target, argc, argv[], result | bind a function, run it, store the answer |
| `branch` | cond, then_idx, else_idx | read the condition object; the pc becomes then_idx or else_idx |
| `jump`   | idx | the pc becomes idx |
| `return` | — | load the continuation (below); the step stream ends |

Four kinds, no more. A step kind is runner vocabulary — the same
category of law as `word_get` reading a place: trivial, uniform,
not a job anyone re-points.

### References are ids, never places

`argv` and `cond` name **objects by id** — the index pairs answer
their offsets, the runner resolves through the table (never an
absolute address: the band's law, {doc}`code` — *Binary*). A
`result` word names the object the callee's answer lands in. The
objects are ordinary band citizens — a literal boxed by `value.make`,
a call's answer, a word copied out by `word_get`. Composition does
not invent a second value world: **a variable IS an object.**

## The bind law: one step kind, three resolutions

The `call` step binds like {doc}`code` — *Run* names it, with the
binds of the table there:

- **A composed target** binds live: the name resolves to the Face,
  `version.face.current` names the Impl, and the composition follows
  the living band.
- **An intrinsic target** binds through a slot: the step's target
  word carries a slot index, the runner's Impl carries the alias
  pairs (`code.alias.count`), and the slot pins the Impl id.
- **A door target** (round DS) binds live THROUGH the Face onto the
  door's OWN binary: an Impl that carries a binary pair, NO tier
  word (not the native edition) and `code.door.argv` set (caps 8
  bit 4) is a DOOR — the runner calls the door's own C ABI,
  driven by the four shape words on the Impl.

The first two binds are **built** (rounds 12 and 15): the runner
resolves a target that names a composed Face live — lookup,
`version.face.current`, the Impl, whose payload IS the callee's
stream — and the OPERATOR SLOTS resolve through the alias pairs
to the operator doors' binaries: the pair pins the door's Impl
id, the door's Face re-resolves `current` (a re-point — a new
edition plus one `current` move — changes the answer with the
stream bytes unchanged), the binary pair picks the arch, the
runner pins (`code.use.count +1`), calls the entry with the
resolved words or places, and unpins on the way back. The
non-operator targets fall to the runner's answer hook, the
stand-in the callers that mix in doors not yet on the band pass
(the python bridge); `answer_for` NULL names a pure composition
— and, since DS, a composition that CALLS DOORS: a door target
resolves through the runner itself, no stand-in anywhere.
The live bind follows the edition: a later Impl of the callee's
Face (with the stream as its payload) plus one `current` move
changes what the NEXT call reaches — the caller's stream bytes
never change.

### The door target (DS)

The runner IS the caller for a door: after the Face → current-Impl
hop, an Impl with a binary pair, no `tier.code.word` and
`code.door.argv` set answers the DOOR SHAPE, and the runner runs
the door's own C ABI (the four shape words, {doc}`object/caps/
bit-map` — *The door shape*):

1. **Bind the binary** (the page cache, the pin law +1).
2. **Resolve the argv words** (each argv id names a value object;
   its payload word crosses).
3. **Fill the registers positionally**: rdi = the band, rsi = the
   band's length, then the argv words in order into rdx, rcx, r8,
   r9; the scratch out-pointer rides the register after the value
   words — a stack buffer of the count `code.door.scratch` names
   (0 a fixed one word; a nonzero value names the argv position
   holding the count), capped at 16 words.
4. **Call the entry through the executable page** (the operator
   doors' own mechanics), unpin on the way back.
5. **Write back**: the argv position `code.door.inout` names has
   its word stored back (write's frontier); the answer lands per
   `code.door.answer` (rax into the result object, or Scratch[0]
   with a nonzero rax REFUSING the call — the same refusal any
   refused hop answers).

The runner's C side carries NO bridge for this hop — it plants
the registers at run time. The door binary's INTERNAL calls still
ride the baked bridge (the seat's service: the python seat's
ctypes dispatch, a later firmware round resolves them from the
band). A promoted caller resolves doors too: the tier bridge's
composed fork spells the same recognition, so a promoted body
calls doors with its stream bytes unchanged.

Both binds pick the binary for the running arch from
`code.binary.count` the same way — except a composed target has no
binary: it has steps. Which is the next law.

## The runner

Machine code can only call machine code. A composed function has no
machine code — so **one** intrinsic runs the steps:
`pymergetic.rxf.intrinsic.flow.run`. It is a floor job like any
other: one unit, one binary per arch, a run per call
({doc}`intrinsics` — the exception of the floor). The run's payload
is the machine stack of the runner's own C frame — the steps never
touch it.

The runner loop:

```
pc := 0
while pc != end:
    step := the Impl's payload at pc
    case call:   bind; pin (+1 use.count); execute; unpin; store result; pc +1
    case branch: c := the condition object's word
                  pc := (c != 0) ? then_idx : else_idx
    case jump:   pc := idx
    case return: load the continuation; end
```

`execute` differs per kind of target:

- **Intrinsic target**: bind through the alias table, pin, jump to
  the binary entry with a fresh `run` (the ordinary four-step call —
  {doc}`code` — *Run*). The answer comes back in the run.
- **Composed target**: **no nesting of runners.** The callee's steps
  run by the SAME loop, in the same runner call — the frame of the
  callee is a continuation object, not a machine frame:

## Continuation: composition parks, it does not recurse

A composed function calling a composed function does not grow the
machine stack. The call step parks a **continuation** —
(caller Impl id, pc after the call, result target) — and the runner
switches its stream to the callee; the callee's `return` step loads
the continuation and the runner resumes the caller's stream at the
stored pc. A chain of continuations is a chain of ordinary objects
in the band — the same law that keeps binaries movable
({doc}`object/caps/use`): no absolute address, no hidden frame.

Round 12 spells the chain in the runner's own frame: a fixed array
of frames, one entry per composed call, refused past the depth cap
(the malformed-graph guard; a graph declaring `recursion none`
never reaches it). Round 16 adds the **argv bind**: a composed
call's argument words cross the call through the band — the runner
writes each argument object's word into the callee's param frame
object (the first N named frames under the callee's Impl, after
the reserved recursion/status pair) at the moment of the live
bind. **Tail recursion rides the same chain**: every call parks
one frame, every return pops it, the machine stack never grows —
a self-call (hop's `return hop(seen + 1, budget)`) answers through
the live bind with nothing held. The band-laid continuation objects — the
parkable, movable spelling this section names — are the later
round that makes a composed call survivable across a restart; the
frame the runner keeps today holds the same three words.

### The continuation pool (P2B)

The pool law: **a composed-to-composed call does not pay a fresh
continuation per call.** The chain's frames live in a POOL owned
by the run context — the push at a composed call takes a frame
from the pool, the pop at the callee's return gives it back, and
the next call takes the same storage again. A frame below the
pool's high-water mark is a REUSED frame: repeated composed calls
(a fold calling the same callee, tail recursion) park on the same
pool slots, never a fresh one. The depth cap keeps its exact
semantics — depth counts the frames the run holds now, the take
refuses past `FLOW_MAX_CONTINUATIONS` exactly as before — and
every answer stays byte-identical: the pool is a performance law,
never a semantics change. The proofs ride the runner's own seats:
the hop/tail-recursion proof, the depth-cap proof, and the C
seat's pool unit (`tests/rxf_c/flow_pool.c` — the reuse fold, the
nested LIFO chain, the cap refusal).

This is the step-world's spelling of the parking law
({doc}`code` — *Parking*): the machine-code half parks a run by
writing a payload offset into the run object; the composed half
parks by writing a continuation object. One idea at two levels —
the state to resume is on the band, so a park, a compact and a
restart are all just object moves. A long-lived composed loop can
therefore park between ANY two steps: write the continuation, unpin,
return; the resume enters at the stored pc with nothing held.

## Why branch is a step kind, not a Face

The alternative — `branch` as a composed function — regresses:
a composed branch could not evaluate its own condition without a
branch, so the branch would have to be an intrinsic with the
machine power to move the runner's pc. That intrinsic needs a
convention for "the pc of the running step stream" — which is this
design, reached through one extra machine call per branch.

The decision is the same one the floor makes for `word_get`
({doc}`code` — *Intrinsic and function*): reading a word's place is
runner vocabulary, not a job anyone re-points. The decision logic
itself stays composed — the condition object comes from a `call`
step (`lt`, `eq`, any function); only "read it, move the pc" is
mechanism.

The door stays open for re-pointable control later: when a floor
edition wants swappable branch semantics (tracing, probabilistic),
the runner grows an alias slot pointing at a `flow.branch` intrinsic
and the step format does not change — the slot law
({doc}`object/caps/code` — the alias table) is the upgrade path.

## The tier: the promotion (T1, the composed call and auto in T2)

A composed body that runs hot stops paying the interpreter. The
tier is the promotion pipeline: the heat counts the runs, the
driver emits the stream to machine code, a new Impl edition
carries the binary, and the Face's `current` moves — the seamless
switch the bind law already promises (Binary↔Stream, no caller
notices except the speed).

### The promote law: heat → emit → edition → current

1. **HEAT**: every `flow.run_of` of a composed body counts —
   `code.use.count +1` on the stream Impl, MONOTONIC, never
   unpinned. The `+1/−1` pin pair is the BINARY's holder count;
   this word is the RUN count — the heat signal. A composed Impl
   without a `use.count` word keeps its answers (the runner
   counts nothing; the driver refuses it).
2. **EMIT**: `flow.promote(face_id)` checks the heat against the
   threshold (`PROMOTE_HEAT`, 1000 runs — a policy word, not a
   format law), the tier word (1 refuses — the already-native
   mark; 2 proceeds as the auto consent; 0/absent proceeds) and
   the arch (x86_64, aarch64 and wasm32 — T3 grew the second
   back end, W3 the third: the wasm arm's Binary payload is a
   WASM module, the cuts the module arm carries are named
   below), then emits the current Impl's step stream to the
   arch's machine code (`compiler.tier` — the arch fork): the
   step chain as native control flow, one C bridge call per CALL
   step, one C cond call per BRANCH — the operator doors' own
   pin/page/call/unpin run under the bridge, the emit's win is
   the DISPATCH LOOP and the per-step resolution overhead, not
   a re-emit of the operators. Round S6 — the emit reads the
   NAME: the promote's arch word resolves to its object's
   `identity.name` first (the law `code.md`'s compiler
   paragraph spells), the name decides the back end; a band
   whose arch objects carry shifted ids promotes the same.
3. **EDITION**: the driver lays a Binary carrying the bytes
   (`code.edition.bind` names the origin Impl — the body
   addresses the origin's stream words and alias pairs through
   it), then `edition.make` a new Impl: the binary pair
   `(arch, binary)`, the stream's alias pairs (the same slots),
   `code.use.count 0`, `tier.code.word 1` (native). The stream
   Impl keeps its bytes and its tier (0/absent — the stream is
   the stream).
4. **CURRENT**: one `edition.move` — the Face's live bind swings
   to the native Impl. The NEXT `run_of` (or a composed caller's
   CALL, through the live bind) recognizes the promoted shape —
   a binary pair and `tier.code.word 1` — and enters the body
   through the operator doors' own mechanics (bind the pair,
   pin, page, call, unpin). The answers stay byte-identical.

### The tier.code.word values

| value | says | who |
|---|---|---|
| `0` | stream — the body is the step stream | the lowering's Impls (absent word reads the same) |
| `1` | native — the body is the emitted binary | the promote driver's edition |
| `2` | auto — the driver's pass may fire | the promote driver READS it (T2): a hot tier-2 body promotes on the driver's own pass, no explicit caller's intent needed |

THE AUTO POLICY'S EXACT LAW (T2): the word names WHO MAY PULL THE
TRIGGER, never a shorter fuse. `flow.promote` (the driver's own
pass — the lawful reading of "a periodic door" this round; a
timer-driven door can call it later without any change to the
word's semantics) checks, in order: the heat first (a tier-2 body
below `PROMOTE_HEAT` refuses exactly like a tier-0 one — auto never
bypasses heat), the binary pair (already-promoted or intrinsic
refuses), the stream payload, and then the word itself: `1` refuses
(the ALREADY-NATIVE mark — the driver never re-promotes), `0`/
absent and `2` both proceed. The observable difference between 0
and 2 is the CONTRACT, not the mechanism: a tier-2 body is the
operator's standing consent to the driver's pass.

THE LANGUAGE BOUNDARY (the honest scope): this round is the OBJECT
side — the word's semantics and the driver's read. The `.rx`
language side (a `tier auto` clause in def heads that LAYS the word
at lowering time) is a later round; today the word rides an
edition's extra words (`edition.make`), which is exactly how the
tests lay it.

### The rollback

The bind law's both directions hold: a `current` move BACK to the
stream Impl makes the very next call walk the stream again —
the answers stay identical, the native Impl's tier word stays 1
(the BODY is native; the move only picks which Impl a call
binds). The stream Impl's bytes never change through any of it.
T2 extends the law to the CALLEE side: a promoted caller whose
CALL names a composed Face follows the callee's `current` on
every call (the bridge reads `version.face.current` per call,
never caches it) — promote the callee and the next call enters
its native body; move it back and the next call walks its stream
again; the caller's bytes never change through any of it.

### The composed callee (T2 — the T1 cut closed)

A promoted body may CALL composed callees. The emit accepts a
CALL step whose target is a Face id and lays the SAME bridge call
a slot target lays — the BRIDGE forks at run time on the target
word:

- **A slot 0..15**: the CURRENT Impl's alias pair resolves the
  door, the operator mechanics run exactly as T1 spelled.
- **A Face id**: the bridge performs the LIVE BIND itself — the
  Face's `current` read EVERY call (the re-point law holds
  through the promotion), the argv words bound through the
  callee's param frames (`composed_argv_bind` resolves the
  frames' OWNER: the callee ring's member without a binary pair
  — the frames hang under the lowering's own Impl, never under
  a frame-less hot edition), then the callee runs ITS OWN SHAPE:
  a stream edition through the runner's own loop (a fresh run
  room per call — the thread law), a promoted edition through
  the native entry. The answer lands in the caller's result
  object by the same law the interpreter's composed call writes
  it.

THE BRIDGE-PER-CALL COST is the honest floor (the perf record's
T2 row): the fork's own overhead over the interpreter's composed
hop is ~9.3 µs per call (the C bridge walk, the fresh run room,
the callee's own page fills) — the callee's own cost dominates
every real body. A promoted caller calling a COLD callee can be
slower than the interpreter's pool-frame hop; the promotion pays
where the caller's own dispatch dominates (T1's win) and on
callees promoted in their own turn (the whole chain native).

### The honest cuts (T2, documented)

- **What runs native**: the pc arithmetic, the step dispatch,
  the control flow (branch/jump as `jne`/`jmp`, return as the
  epilogue), the argument/alias plumbing of the dispatch. What
  calls back: every CALL step (one C bridge call — the slot
  resolves through the CURRENT Impl's alias table, the operator
  door's binary pins/pages/enters/unpins exactly as
  `operator_call` spells; the Face target resolves through the
  live bind and the callee's own shape runs), every BRANCH
  condition read (one C cond call — the payload word). The win:
  P1's benchmark named the per-step floor at ~6.4 µs of
  resolution + dispatch; the native body takes the dispatch
  and the resolution off the path and keeps the operator calls
  the doors already own.
- **x86_64, aarch64 and wasm32 — the trilogy closed (W3)**:
   T1/T2 laid x86_64 (arch 40 — the band's own host arch); T3
   grew the AARCH64 back end (arch 41 — the AAPCS64 law: the
   callee-saved x19..x26 carry the pc, the stream base, the five
   entry words and the last word; the spilled x30 rides home
   through the epilogue's `ldp x19, x30`; the bridge call lowers
   to `blr` through the same C signature; the branch fork is
   `cbnz` after the cond call; the result-id word is re-read from
   the stream per call — the no-bake law both native arches
   keep). W3 grew the WASM32 back end (arch 42 — the module
   law: a promoted body on wasm32 is a WASM MODULE whose
   exported function IS the entry — the same envelope the
   door-body emit spells; the dispatch loop is a BLOCK nest
   whose `br_table` lands on each step's start pad, the pc a
   local; the bridge's band work — the argv/result/cond
   value-word resolutions — is an IN-MODULE FUNCTION the module
   spells (place_of: the root pair table walked linearly, then
   the found object's own header walk within its reach), and
   the operator doors are called through the module's IMPORT
   TABLE — one import per DISTINCT slot the stream calls, the
   SEAT binds each door module at instantiation (a re-point
   re-instantiates, the bytes unchanged); the memory section
   grows to hold the band bytes, the seat seeds them through the
   `mem` export before the call). The promote door REFUSES any
   other arch BEFORE anything is laid (T2's honest reading — the
   check is the driver's own word, not a later refusal in the
   emit). THE WASM ARM'S OWN CUTS (the module's honest
   boundaries, W4's named work): a CALL step whose target is a
   Face id (16..) refuses the wasm emit (the composed-callee
   law — the live bind, the argv bind through the callee's
   param frames, the callee's own shape — stays the
   interpreter's work); the field doors (slots 13/14) refuse the
   same way (the field-place walk); a slot whose call sites
   carry two arities refuses (one slot, one word shape — the
   door's law). The word-door half ships whole: place_of, the
   import calls, the result writes, the branch loop — the
   pow256 fold answers through the module byte-identically to
   the stream (tests/test_rxf_tier_wasm.py under node). The
   arch objects are Faces (S5), the pair table already carries
   any arch the emit grows.
- **The native body's steps are not the stream's steps**: a
  promoted `run_of` answers `steps_run 0` (the body's steps
  are machine code, not step records — the honest count).

## The doors this needs

| door | job | status |
|---|---|---|
| `value.make` | box a u64 as an object (a literal, a variable's first value) | built (round 11) |
| `word.get`/`word.set` on any object | read/write a payload word | `word_get`/`word_set` cover header words; the payload word of a value object is its one word — the package face of `flow` carries the two helpers (`__init__.h`), no new door |
| `compose.make` | lay a Face + Impl whose payload is a step stream | built (round 11) |
| `flow.run` | the runner loop above; one intrinsic, a run per call; the live bind through `version.face.current`, the continuation chain for composed calls, the alias-table bind for the operator slots (round 15 — the slot path resolves through the band), the door target (round DS — the shape words drive the door's own C ABI, no bridge), the answer hook for the doors not yet on the band | built (rounds 11–15, DS; round 15 is the operator slots, DS the doors) |
| `flow.step` | execute exactly one step and answer the next pc | built (round 11) — the proof door: a step at a time, every kind checkable |
| `flow.lower` | the read door of the rxf language: text to band objects (language.md — the translator) | built (round 17 — the full tour, no cuts): every construct of docs/samples/echo.rx — the while loop (the exit IS a branch back: BRANCH + JUMP, no new step kind), the elif chain (nested branch else indices), the enum, the Fn<> bare binding, the number literals, the double member paths, the tail-recursive calls through the live bind, the class (markers, defaults, the nested class, methods with self on the argv), the template instantiation (Option<Packet> — same arguments, same object), the constructor call (the instance-as-defaults + run-time field.sets), the copy builtin, the method call, the nested def, the none literal, the block note; the print door `flow.print` is its twin (the round trip) |
| `flow.print` | the print door: the laid objects back to text, the canonical form (language.md — the round-trip law) | built (round 16 — the mirror): the same constructs, the same order — the while line, the elif chain, the enum block, the binding, the folds with their parens; the round trip proven on the objects (`lower(print(O)) == O`), the printer idempotent on its own output. ROUND 22 — THE COMPOSED TWIN: print.rx (the print door's own logic in the rxf language, `pymergetic.rxf.selfhost.print`) spells the def bodies back through the composed path — the round trip proven THROUGH THE COMPOSED DOOR on the statements (both laws: lower(print(O)) == O on the records, print(lower(print(O))) == print(O) byte-exact), the printed text matching this door's own canonical output byte for byte on the round-19 statement subset (tests/test_rxf_selfhost22.py) |
| `flow.promote` | the tier's promotion driver: a hot composed Face emits to the arch's bytes, the native edition lands, current moves (T1 — The tier above) | built (rounds T1/T2/T3/W3): the heat check, the AUTO policy (tier word 2 read, 1 refused), the arch law (x86_64, aarch64 and wasm32 — T3 grew the second back end, W3 the third: the wasm Binary's payload is a module, the cuts flow.md names), the arch-forked stream emit (`compiler.tier`, composed-callee CALL targets accepted on the native arms; the wasm arm's cuts documented), the Binary + the native Impl (`edition.make`), the `current` move — the rollback is the bind law's own both-directions |

`flow.step` exists for the same reason every door exists: the band
walks one object at a time. A whole program's flow is visible,
checkable and re-pointable step by step — nothing hides.

## The rxf language rides on top

A translator from the rxf language lays call steps onto the band
from source ({doc}`code` — *Intrinsic and function*: "a program
written in the rxf language is translated into them; the translator
itself is composed of intrinsics"). The grammar of the language is
not this page's business; the fit is: `if`/`else`/`while` lower to
`branch` steps, calls lower to `call` steps, variables lower to
objects made by `value.make`. The translator composes from
`lex`, `parse`, `emit`'s faces — the compiler cluster already
exists as intrinsics for exactly this.
