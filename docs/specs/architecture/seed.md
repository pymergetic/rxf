# Seed

The seed is the first RXF image: every object the band holds before a seat
starts. Named objects form the module tree. A Face is the type axis: a type
or a function. The first edition of every Face is an Impl. A type Impl
holds layout. A function Impl holds the unit, the headers and one binary
per architecture ({doc}`code`).

The tree kinds are module, face, impl and border — nothing else
(round S5). The arch objects ARE special, but their specialness
lives in their TYPE: they are Faces whose `type.face` resolves to
the arch Face (id 7), the way every other Face instance names its
type. No door reads a separate arch kind; every door that reads an
arch object already follows `type.face` (the templates.option
precedent: one Face, many children).

Names carry no version suffix. The Face keeps the stable name. The Impl is
the edition, bound with `version.impl.bind`, and the Face names the live
edition with `version.face.current`. In this image every Face has one
edition, so head, current and that Impl are the same object.

Ids run in walk order: the named tree first (root, modules, Faces),
then every Impl, then the Source and Header of each function
Impl, then the binaries of those Impls; the nine section borders
(bootstrap, core, stdlib, driver, os, original, state, temp and
the closing border — round S4) walk
at the section breaks and the
borders module that holds them (round S2) took the mint's next
fresh id at its own round — an id is the mint's answer, never a
position, while the
BAND lays each border as the first object of its section (the index
pairs map every id to its offset, so the two orders may differ;
the closing border is the exception that proves the law — it lays
as the walk's LAST object, the band's end).
The floor counts 110 named objects (round 17: the op cluster's
module and its 16 door Faces join; the round-S2 borders module
rides the mint's last id; the three arch leaves count as Faces —
round S5), 88 Impls (the 16 op door Impls join),
112 Sources and Headers (the op doors' units join), 168 binaries
(the op doors' three per arch join) and 7 borders — 486 objects.
Round C1 joins the **actors** (the authorship axis,
{doc}`object/addressing/credit`): the actors module under rxf
holds author `rouven` (a Face + its first-edition Impl —
versionable like every type) and team `core` (a module object
whose bag holds rouven's Face — the tree's nesting law, never
inherit). Round C2 spells the tree the plural law: a module
that holds MANY is plural — the actors tree names its clusters
`authors` and `teams` (`pymergetic.rxf.actors.authors.<name>`
and `pymergetic.rxf.actors.teams.<name>`), the same objects,
the same ids. The count grows to 492 objects: 486 + 6 named (the
actors, authors and teams modules, the team core module,
rouven's Face, its Impl). Round W1 joins the **bootstrap border** (the
weight boundary): one more border, weight 240, the mint's next
fresh id (492) — 493 objects. Round S4 joins the **closing border**:
one more border, weight 0, reserve 0, the mint's next fresh id
(493) — 494 objects. Round P2A joins the **per-section index
tables** (id-index.md — *The per-section tables*): eight alloc
objects, ids 494–501, one per section border that owns content
(root, bootstrap, core, stdlib, driver, os, original, state — temp
and the closing border carry none), each laid INSIDE its section
as the section's own lookup room, carrying its section's ids
sorted and the caps-8 range words; and the **placeholder mint's
proof objects** (id-index.md — *The placeholder mint*): the CPU
register (id 502) and its 8-placeholder series (ids 503–510), temp
objects — the register holds the series words, each placeholder
carries the owner word naming the register. The mint census: 511
objects. ROUND 21 — THE SEED WIRING (rung 7, the selfhost ladder's
last step) joins the **selfhost**: the module
`pymergetic.rxf.selfhost` with its three submodules
`lower`, `print`, `writer` (ids 511–514, the mint's next fresh
answers past the P2A census), their three Source objects
(ids 515–517, the `.rx` texts riding as `code.source.text`,
sealed deflate like every source) and THE FAMILY the floor
door lowers from those texts at build time (ids 539…, the
mint's answers as the door lays: each def a Face + Impl whose
payload IS the step stream, the frames value objects under the
Impl, the doc and note children — the composed shape, flow.md).
ROUND LX joins the **lay doors** (the composed writer's
own verbs — the operator-doors precedent): the index module gains
mint_pool/fill/take (Faces + Impls + Sources + Headers + one
binary per arch each — ids 518-538), and the family mints from
539. The census: **8259 objects** (522 tree + 17 P2A + 539→8258
family; the writer's stub defs retired with the bridge — three
families fewer than round 22's 6026, the doors' 21 tree objects
more; ROUND DS grew the writer — the lay_one def joins the honest
sequence, the family 539→8258). band.write's Impl rides a REAL x86_64 binary (the unit
text stays inside the floor compiler's subset — the LX rewrite
of band/write.c spells its C semantics in the subset's
constructs). ROUND BX carries the subset the rest of the way:
the emit grows the bitwise AND on values, the address-of-member
read and the word store through a pointer param, and the mint_pool
rewrite rides them — its Impl carries a REAL x86_64 binary whose
CALL slots resolve through alias pairs on the Impl (the real
bridge dispatches each slot to the callee door's own C ABI); fill
and take keep the signature until their bodies join the subset.
ROUND DS lays the **door shape words** on the four writer doors
(bit-map.md — *The door shape*; flow.md — *The door target*):
mint_pool (argv 2 — register_id, n; the scratch names argv
position 2, the n word, so out_ids rides r8; answer 1 —
Scratch[0] is the drew id, a nonzero rax refuses), write
(argv 3 — the frontier rides argv position 1 IN/OUT through rdx,
the obj pointer and its length follow; the one-word scratch
(out_off) rides r9; answer 1 — Scratch[0] is the offset), take
(argv 4 — placeholder_id, dst_off, obj, obj_len; answer 0 on a
bare call — the status lands in the discard), save (argv 1 — the
frontier crosses rdx; answer 0). The words DESCRIBE the doors' C
ABIs — the signatures never change; the seed tree spells them in
the info fields (`code.door.argv → …`) and the builder lays them
as caps-8 words on the Impls. take's and save's x86 Binaries
carry the SEAT TRAMPOLINES (`intrinsic/index/take_seat.c`,
`intrinsic/band/save_seat.c` — the doors' real bodies are
outside the subset today, the trampolines spell the same C ABIs
as one bridge call each, the seat's service; fill keeps the
signature until its body joins the subset).
The seed build
lowers the selfhost texts through the
floor C door ONCE — the last external use of the door on .rx
text; every later band (editions, upgrades) lowers through the
composed path (rung 6's writer).
The works' credit lists ride the
`access.control.list` seat — the credits land with the works that
carry them: the demo band of `tools/apidoc/credit_band.py` proves
the law on the seed's own fresh objects today (the pair list, the
edition pin, the viewer's credits block), and every later work
credits itself the same way.
The op doors ship as seed objects (plan.md's round-15 note
retired): every operator of {doc}`intrinsics` — the operator
doors — carries its unit, its header and one binary per
architecture like every intrinsic of the cluster submodules. Every
intrinsic of {doc}`intrinsics` carries its unit, its
header and one binary per architecture, grouped in the submodules of
`intrinsic`. The `run` Face (`pymergetic.rxf.types.run`) is the type
of a run: one instance per intrinsic call, created in the `temp`
section, its payload the machine stack of that call — the exception
of an otherwise stackless band ({doc}`code`).

```{raw} html
<div class="seed-tools" data-seed-tools>
  <button type="button" data-seed="expand">Expand all</button>
  <button type="button" data-seed="names">Names only</button>
  <button type="button" data-seed="collapse">Collapse</button>
</div>
<div class="seed-legend">
  <span class="seed-legend__item"><span class="seed-kind seed-kind--root">root</span> band start</span>
  <span class="seed-legend__item"><span class="seed-kind seed-kind--module">module</span> name node</span>
  <span class="seed-legend__item"><span class="seed-kind seed-kind--face">Face</span> type or function</span>
  <span class="seed-legend__item"><span class="seed-kind seed-kind--impl">Impl</span> first edition</span>
  <span class="seed-legend__item"><span class="seed-kind seed-kind--source">source</span> unit text</span>
  <span class="seed-legend__item"><span class="seed-kind seed-kind--header">header</span> header text</span>
  <span class="seed-legend__item"><span class="seed-kind seed-kind--binary">binary</span> code for one arch</span>
  <span class="seed-legend__item"><span class="seed-kind seed-kind--border">border</span> opens a section (the closing border ends the band)</span>
  <span class="seed-legend__item"><span class="seed-kind seed-kind--module">actors</span> authors &amp; teams ({doc}`object/addressing/credit`)</span>
</div>
<div class="seed-tree" data-seed-tree>
<details open data-kind="root">
<summary><span class="seed-name">root</span><span class="seed-id">0</span><span class="seed-kind seed-kind--root">root</span><span class="seed-info"></span></summary>
<details open data-kind="module">
<summary><span class="seed-name">pymergetic</span><span class="seed-id">1</span><span class="seed-kind seed-kind--module">module</span><span class="seed-info">type.face → 6 · band.section → bootstrap</span></summary>
<details open data-kind="module">
<summary><span class="seed-name">rxf</span><span class="seed-id">2</span><span class="seed-kind seed-kind--module">module</span><span class="seed-info">type.face → 6 · band.section → bootstrap</span></summary>
<details open data-kind="module">
<summary><span class="seed-name">types</span><span class="seed-id">3</span><span class="seed-kind seed-kind--module">module</span><span class="seed-info">type.face → 6</span></summary>
<details data-kind="face">
<summary><span class="seed-name">object</span><span class="seed-id">4</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 110</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">110</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 4</span></div>
</details>
<details data-kind="face">
<summary><span class="seed-name">index</span><span class="seed-id">5</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 111</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">111</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 5</span></div>
</details>
<details data-kind="face">
<summary><span class="seed-name">module</span><span class="seed-id">6</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 112</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">112</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 6</span></div>
</details>
<details data-kind="face">
<summary><span class="seed-name">arch</span><span class="seed-id">7</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 113</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">113</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 7</span></div>
</details>
<details data-kind="face">
<summary><span class="seed-name">intrinsic</span><span class="seed-id">8</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 114</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">114</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 8</span></div>
</details>
<details data-kind="face">
<summary><span class="seed-name">binary</span><span class="seed-id">9</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 115</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">115</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 9</span></div>
</details>
<details data-kind="face">
<summary><span class="seed-name">source</span><span class="seed-id">10</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 116</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">116</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 10</span></div>
</details>
<details data-kind="face">
<summary><span class="seed-name">header</span><span class="seed-id">11</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 117</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">117</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 11</span></div>
</details>
<details data-kind="face">
<summary><span class="seed-name">border</span><span class="seed-id">12</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 118</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">118</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 12</span></div>
</details>
<details data-kind="face">
<summary><span class="seed-name">field</span><span class="seed-id">13</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 119</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">119</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 13</span></div>
</details>
<details data-kind="face">
<summary><span class="seed-name">bool</span><span class="seed-id">14</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 120</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">120</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 14 · layout.width → 1</span></div>
</details>
<details data-kind="face">
<summary><span class="seed-name">bytes</span><span class="seed-id">15</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 121</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">121</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 15</span></div>
</details>
<details data-kind="face">
<summary><span class="seed-name">string</span><span class="seed-id">16</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 122</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">122</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 16</span></div>
</details>
<details data-kind="face">
<summary><span class="seed-name">none</span><span class="seed-id">17</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 123</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">123</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 17</span></div>
</details>
<details data-kind="face">
<summary><span class="seed-name">ref</span><span class="seed-id">18</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 124</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">124</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 18</span></div>
</details>
<details open data-kind="module">
<summary><span class="seed-name">uint</span><span class="seed-id">19</span><span class="seed-kind seed-kind--module">module</span><span class="seed-info">type.face → 6</span></summary>
<details data-kind="face">
<summary><span class="seed-name">u8</span><span class="seed-id">20</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 125</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">125</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 20 · layout.width → 1</span></div>
</details>
<details data-kind="face">
<summary><span class="seed-name">u16</span><span class="seed-id">21</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 126</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">126</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 21 · layout.width → 2</span></div>
</details>
<details data-kind="face">
<summary><span class="seed-name">u32</span><span class="seed-id">22</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 127</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">127</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 22 · layout.width → 4</span></div>
</details>
<details data-kind="face">
<summary><span class="seed-name">u64</span><span class="seed-id">23</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 128</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">128</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 23 · layout.width → 8</span></div>
</details>
</details>
<details open data-kind="module">
<summary><span class="seed-name">int</span><span class="seed-id">24</span><span class="seed-kind seed-kind--module">module</span><span class="seed-info">type.face → 6</span></summary>
<details data-kind="face">
<summary><span class="seed-name">i8</span><span class="seed-id">25</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 129</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">129</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 25 · layout.width → 1</span></div>
</details>
<details data-kind="face">
<summary><span class="seed-name">i16</span><span class="seed-id">26</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 130</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">130</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 26 · layout.width → 2</span></div>
</details>
<details data-kind="face">
<summary><span class="seed-name">i32</span><span class="seed-id">27</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 131</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">131</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 27 · layout.width → 4</span></div>
</details>
<details data-kind="face">
<summary><span class="seed-name">i64</span><span class="seed-id">28</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 132</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">132</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 28 · layout.width → 8</span></div>
</details>
</details>
<details open data-kind="module">
<summary><span class="seed-name">float</span><span class="seed-id">29</span><span class="seed-kind seed-kind--module">module</span><span class="seed-info">type.face → 6</span></summary>
<details data-kind="face">
<summary><span class="seed-name">f32</span><span class="seed-id">30</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 133</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">133</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 30 · layout.width → 4</span></div>
</details>
<details data-kind="face">
<summary><span class="seed-name">f64</span><span class="seed-id">31</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 134</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">134</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 31 · layout.width → 8</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">list</span><span class="seed-id">32</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 135</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">135</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 32</span></div>
</details>
<details data-kind="face">
<summary><span class="seed-name">mapping</span><span class="seed-id">33</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 136</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">136</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 33</span></div>
</details>
<details data-kind="face">
<summary><span class="seed-name">class</span><span class="seed-id">34</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 137</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">137</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 34</span></div>
</details>
<details data-kind="face">
<summary><span class="seed-name">struct</span><span class="seed-id">35</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 138</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">138</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 35</span></div>
</details>
<details data-kind="face">
<summary><span class="seed-name">function</span><span class="seed-id">36</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 139</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">139</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 36</span></div>
</details>
<details data-kind="face">
<summary><span class="seed-name">method</span><span class="seed-id">37</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 140</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">140</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 37</span></div>
</details>
<details data-kind="face">
<summary><span class="seed-name">run</span><span class="seed-id">38</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 141</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">141</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 38</span></div>
</details>
</details>
<details open data-kind="module">
<summary><span class="seed-name">arch</span><span class="seed-id">39</span><span class="seed-kind seed-kind--module">module</span><span class="seed-info">type.face → 6</span></summary>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">40</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type.face → 7 · the arch Face</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">41</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type.face → 7 · the arch Face</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">42</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type.face → 7 · the arch Face</span></div>
</details>
<details open data-kind="module">
<summary><span class="seed-name">intrinsic</span><span class="seed-id">43</span><span class="seed-kind seed-kind--module">module</span><span class="seed-info">type.face → 6 · band.section → bootstrap</span></summary>
<details open data-kind="module">
<summary><span class="seed-name">core</span><span class="seed-id">44</span><span class="seed-kind seed-kind--module">module</span><span class="seed-info">type.face → 6 · band.section → bootstrap</span></summary>
<details data-kind="face">
<summary><span class="seed-name">init</span><span class="seed-id">45</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 142 · band.section → bootstrap</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">142</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 45 · band.section → bootstrap</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">198</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">199</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">310</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">311</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">312</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42 · band.section → bootstrap</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">call</span><span class="seed-id">46</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 143 · band.section → bootstrap</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">143</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 46 · band.section → bootstrap</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">200</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">201</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">313</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">314</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">315</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42 · band.section → bootstrap</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">measure</span><span class="seed-id">47</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 144</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">144</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 47</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">202</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">203</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">316</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">317</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">318</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">find</span><span class="seed-id">48</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 145 · band.section → bootstrap</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">145</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 48 · band.section → bootstrap</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">204</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">205</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">319</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">320</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">321</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42 · band.section → bootstrap</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">word_get</span><span class="seed-id">49</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 146 · band.section → bootstrap</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">146</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 49 · band.section → bootstrap</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">206</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">207</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">322</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">323</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">324</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42 · band.section → bootstrap</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">word_set</span><span class="seed-id">50</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 147</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">147</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 50</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">208</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">209</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">325</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">326</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">327</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">len_get</span><span class="seed-id">51</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 148 · band.section → bootstrap</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">148</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 51 · band.section → bootstrap</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">210</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">211</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">328</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">329</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">330</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42 · band.section → bootstrap</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">bytes_get</span><span class="seed-id">52</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 149 · band.section → bootstrap</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">149</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 52 · band.section → bootstrap</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">212</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">213</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">331</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">332</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">333</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42 · band.section → bootstrap</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">bytes_set</span><span class="seed-id">53</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 150</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">150</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 53</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">214</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">215</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">334</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">335</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">336</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">make</span><span class="seed-id">54</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 151 · band.section → bootstrap</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">151</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 54 · band.section → bootstrap</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">216</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">217</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">337</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">338</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">339</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42 · band.section → bootstrap</span></div>
</details>
</details>
</details>
<details open data-kind="module">
<summary><span class="seed-name">index</span><span class="seed-id">55</span><span class="seed-kind seed-kind--module">module</span><span class="seed-info">type.face → 6 · band.section → bootstrap</span></summary>
<details data-kind="face">
<summary><span class="seed-name">next</span><span class="seed-id">56</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 152 · band.section → bootstrap</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">152</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 56 · band.section → bootstrap</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">218</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">219</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">340</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">341</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">342</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42 · band.section → bootstrap</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">build</span><span class="seed-id">57</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 153 · band.section → bootstrap</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">153</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 57 · band.section → bootstrap</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">220</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">221</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">343</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">344</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">345</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42 · band.section → bootstrap</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">lookup</span><span class="seed-id">58</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 154 · band.section → bootstrap</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">154</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 58 · band.section → bootstrap</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">222</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">223</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">346</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">347</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">348</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42 · band.section → bootstrap</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">drop</span><span class="seed-id">59</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 155</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">155</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 59</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">224</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">225</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">349</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">350</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">351</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">mint_pool</span><span class="seed-id">518</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 519</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">519</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 518 · code.alias.count → 3 · alias.0 → 154 · alias.1 → 146 · alias.2 → 147 · code.door.argv → 2 · code.door.answer → 1 · code.door.scratch → 2 · code.door.inout → 0</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">520</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">521</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">522</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">523</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">524</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">fill</span><span class="seed-id">525</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 526</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">526</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 525</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">527</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">528</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">529</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">530</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">531</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">take</span><span class="seed-id">532</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 533</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">533</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 532 · code.door.argv → 4 · code.door.answer → 0 · code.door.scratch → 0 · code.door.inout → 0</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">534</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">535</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">536</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">537</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">538</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
</details>
<details open data-kind="module">
<summary><span class="seed-name">band</span><span class="seed-id">60</span><span class="seed-kind seed-kind--module">module</span><span class="seed-info">type.face → 6 · band.section → bootstrap</span></summary>
<details data-kind="face">
<summary><span class="seed-name">open</span><span class="seed-id">61</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 156 · band.section → bootstrap</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">156</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 61 · band.section → bootstrap</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">226</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">227</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">352</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">353</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">354</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42 · band.section → bootstrap</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">walk</span><span class="seed-id">62</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 157 · band.section → bootstrap</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">157</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 62 · band.section → bootstrap</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">228</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">229</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">355</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">356</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">357</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42 · band.section → bootstrap</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">write</span><span class="seed-id">63</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 158 · band.section → bootstrap</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">158</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 63 · band.section → bootstrap · code.door.argv → 3 · code.door.answer → 1 · code.door.scratch → 0 · code.door.inout → 1</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">230</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">231</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">358</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">359</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">360</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42 · band.section → bootstrap</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">save</span><span class="seed-id">64</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 159 · band.section → bootstrap</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">159</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 64 · band.section → bootstrap · code.door.argv → 1 · code.door.answer → 0 · code.door.scratch → 0 · code.door.inout → 0</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">232</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">233</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">361</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">362</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">363</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42 · band.section → bootstrap</span></div>
</details>
</details>
</details>
<details open data-kind="module">
<summary><span class="seed-name">alloc</span><span class="seed-id">65</span><span class="seed-kind seed-kind--module">module</span><span class="seed-info">type.face → 6</span></summary>
<details data-kind="face">
<summary><span class="seed-name">make</span><span class="seed-id">66</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 160</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">160</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 66</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">234</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">235</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">364</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">365</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">366</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">free</span><span class="seed-id">67</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 161</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">161</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 67</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">236</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">237</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">367</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">368</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">369</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">compact</span><span class="seed-id">68</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 162</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">162</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 68</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">238</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">239</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">370</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">371</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">372</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">of</span><span class="seed-id">69</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 163</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">163</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 69</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">240</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">241</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">373</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">374</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">375</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
</details>
<details open data-kind="module">
<summary><span class="seed-name">edition</span><span class="seed-id">70</span><span class="seed-kind seed-kind--module">module</span><span class="seed-info">type.face → 6</span></summary>
<details data-kind="face">
<summary><span class="seed-name">make</span><span class="seed-id">71</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 164</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">164</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 71</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">242</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">243</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">376</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">377</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">378</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">move</span><span class="seed-id">72</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 165</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">165</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 72</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">244</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">245</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">379</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">380</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">381</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">release</span><span class="seed-id">73</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 166</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">166</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 73</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">246</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">247</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">382</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">383</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">384</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
</details>
<details open data-kind="module">
<summary><span class="seed-name">compiler</span><span class="seed-id">74</span><span class="seed-kind seed-kind--module">module</span><span class="seed-info">type.face → 6 · band.section → bootstrap</span></summary>
<details data-kind="face">
<summary><span class="seed-name">compile</span><span class="seed-id">75</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 167 · band.section → bootstrap</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">167</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 75 · band.section → bootstrap</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">248</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">249</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">385</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">386</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">387</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42 · band.section → bootstrap</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">lex</span><span class="seed-id">76</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 168 · band.section → bootstrap</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">168</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 76 · band.section → bootstrap</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">250</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">251</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">388</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">389</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">390</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42 · band.section → bootstrap</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">parse</span><span class="seed-id">77</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 169 · band.section → bootstrap</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">169</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 77 · band.section → bootstrap</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">252</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">253</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">391</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">392</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">393</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42 · band.section → bootstrap</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">emit</span><span class="seed-id">78</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 170 · band.section → bootstrap</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">170</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 78 · band.section → bootstrap</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">254</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">255</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">394</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">395</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">396</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42 · band.section → bootstrap</span></div>
</details>
</details>
</details>
<details open data-kind="module">
<summary><span class="seed-name">bootstrap</span><span class="seed-id">79</span><span class="seed-kind seed-kind--module">module</span><span class="seed-info">type.face → 6 · band.section → bootstrap</span></summary>
<details data-kind="face">
<summary><span class="seed-name">seat</span><span class="seed-id">80</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 171 · band.section → bootstrap</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">171</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 80 · band.section → bootstrap</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">256</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">257</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">397</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">398</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">399</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42 · band.section → bootstrap</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">setup</span><span class="seed-id">81</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 172 · band.section → bootstrap</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">172</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 81 · band.section → bootstrap</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">258</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">259</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">400</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">401</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">402</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42 · band.section → bootstrap</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">pack</span><span class="seed-id">82</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 173 · band.section → bootstrap</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">173</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 82 · band.section → bootstrap</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">260</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">261</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">403</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">404</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">405</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42 · band.section → bootstrap</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">unpack</span><span class="seed-id">83</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 174 · band.section → bootstrap</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">174</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 83 · band.section → bootstrap</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">262</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">263</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">406</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">407</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41 · band.section → bootstrap</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">408</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42 · band.section → bootstrap</span></div>
</details>
</details>
</details>
<details open data-kind="module">
<summary><span class="seed-name">compress</span><span class="seed-id">84</span><span class="seed-kind seed-kind--module">module</span><span class="seed-info">type.face → 6</span></summary>
<details data-kind="face">
<summary><span class="seed-name">pack</span><span class="seed-id">85</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 175</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">175</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 85</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">264</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">265</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">409</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">410</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">411</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">unpack</span><span class="seed-id">86</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 176</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">176</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 86</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">266</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">267</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">412</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">413</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">414</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
</details>
<details open data-kind="module">
<summary><span class="seed-name">run</span><span class="seed-id">87</span><span class="seed-kind seed-kind--module">module</span><span class="seed-info">type.face → 6</span></summary>
<details data-kind="face">
<summary><span class="seed-name">make</span><span class="seed-id">88</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 177</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">177</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 88</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">268</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">269</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">415</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">416</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">417</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">grow</span><span class="seed-id">89</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 178</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">178</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 89</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">270</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">271</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">418</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">419</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">420</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">park</span><span class="seed-id">90</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 179</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">179</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 90</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">272</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">273</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">421</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">422</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">423</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">resume</span><span class="seed-id">91</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 180</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">180</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 91</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">274</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">275</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">424</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">425</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">426</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">release</span><span class="seed-id">92</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 181</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">181</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 92</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">276</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">277</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">427</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">428</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">429</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
</details>
<details open data-kind="module">
<summary><span class="seed-name">op</span><span class="seed-id">93</span><span class="seed-kind seed-kind--module">module</span><span class="seed-info">type.face → 6</span></summary>
<details data-kind="face">
<summary><span class="seed-name">word_add</span><span class="seed-id">94</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 182</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">182</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 94</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">278</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">279</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">430</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">431</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">432</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">word_sub</span><span class="seed-id">95</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 183</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">183</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 95</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">280</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">281</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">433</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">434</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">435</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">word_mul</span><span class="seed-id">96</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 184</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">184</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 96</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">282</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">283</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">436</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">437</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">438</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">word_div</span><span class="seed-id">97</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 185</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">185</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 97</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">284</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">285</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">439</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">440</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">441</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">word_mod</span><span class="seed-id">98</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 186</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">186</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 98</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">286</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">287</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">442</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">443</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">444</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">word_lt</span><span class="seed-id">99</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 187</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">187</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 99</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">288</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">289</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">445</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">446</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">447</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">word_gt</span><span class="seed-id">100</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 188</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">188</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 100</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">290</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">291</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">448</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">449</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">450</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">word_le</span><span class="seed-id">101</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 189</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">189</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 101</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">292</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">293</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">451</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">452</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">453</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">word_ge</span><span class="seed-id">102</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 190</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">190</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 102</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">294</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">295</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">454</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">455</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">456</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">word_eq</span><span class="seed-id">103</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 191</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">191</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 103</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">296</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">297</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">457</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">458</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">459</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">word_ne</span><span class="seed-id">104</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 192</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">192</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 104</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">298</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">299</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">460</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">461</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">462</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">word_not</span><span class="seed-id">105</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 193</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">193</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 105</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">300</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">301</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">463</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">464</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">465</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">word_neg</span><span class="seed-id">106</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 194</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">194</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 106</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">302</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">303</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">466</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">467</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">468</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">field_get</span><span class="seed-id">107</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 195</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">195</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 107</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">304</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">305</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">469</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">470</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">471</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">field_set</span><span class="seed-id">108</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 196</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">196</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 108</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">306</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">307</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">472</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">473</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">474</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
<details data-kind="face">
<summary><span class="seed-name">value_copy</span><span class="seed-id">109</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">function · version.face.current → 197</span></summary>
<details data-kind="impl">
<summary><span class="seed-name">Impl</span><span class="seed-id">197</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 109</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">308</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10</span></div>
<div class="seed-leaf"><span class="seed-name">header</span><span class="seed-id">309</span><span class="seed-kind seed-kind--header">header</span><span class="seed-info">type.face → 11</span></div>
<div class="seed-leaf"><span class="seed-name">x86_64</span><span class="seed-id">475</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 40</span></div>
<div class="seed-leaf"><span class="seed-name">aarch64</span><span class="seed-id">476</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 41</span></div>
<div class="seed-leaf"><span class="seed-name">wasm32</span><span class="seed-id">477</span><span class="seed-kind seed-kind--binary">binary</span><span class="seed-info">type.face → 9 · arch → 42</span></div>
</details>
</details>
</details>
</details>
<details open data-kind="module">
<summary><span class="seed-name">selfhost</span><span class="seed-id">511</span><span class="seed-kind seed-kind--module">module</span><span class="seed-info">type.face → 6 · band.section → stdlib</span></summary>
<details open data-kind="module">
<summary><span class="seed-name">lower</span><span class="seed-id">512</span><span class="seed-kind seed-kind--module">module</span><span class="seed-info">type.face → 6 · band.section → stdlib</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">515</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10 · band.section → stdlib</span></div>
</details>
<details open data-kind="module">
<summary><span class="seed-name">print</span><span class="seed-id">513</span><span class="seed-kind seed-kind--module">module</span><span class="seed-info">type.face → 6 · band.section → stdlib</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">516</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10 · band.section → stdlib</span></div>
</details>
<details open data-kind="module">
<summary><span class="seed-name">writer</span><span class="seed-id">514</span><span class="seed-kind seed-kind--module">module</span><span class="seed-info">type.face → 6 · band.section → stdlib</span></summary>
<div class="seed-leaf"><span class="seed-name">source</span><span class="seed-id">517</span><span class="seed-kind seed-kind--source">source</span><span class="seed-info">type.face → 10 · band.section → stdlib</span></div>
</details>
</details>
<details data-kind="module">
<summary><span class="seed-name">borders</span><span class="seed-id">485</span><span class="seed-kind seed-kind--module">module</span><span class="seed-info">type.face → 6 · band.section → bootstrap</span></summary>
<div class="seed-leaf"><span class="seed-name">bootstrap</span><span class="seed-id">492</span><span class="seed-kind seed-kind--border">border</span><span class="seed-info">type.face → 12 · band.border.weight → 240</span></div>
<div class="seed-leaf"><span class="seed-name">core</span><span class="seed-id">478</span><span class="seed-kind seed-kind--border">border</span><span class="seed-info">type.face → 12 · band.border.weight → 224</span></div>
<div class="seed-leaf"><span class="seed-name">stdlib</span><span class="seed-id">479</span><span class="seed-kind seed-kind--border">border</span><span class="seed-info">type.face → 12 · band.border.weight → 208</span></div>
<div class="seed-leaf"><span class="seed-name">driver</span><span class="seed-id">480</span><span class="seed-kind seed-kind--border">border</span><span class="seed-info">type.face → 12 · band.border.weight → 192</span></div>
<div class="seed-leaf"><span class="seed-name">os</span><span class="seed-id">481</span><span class="seed-kind seed-kind--border">border</span><span class="seed-info">type.face → 12 · band.border.weight → 184</span></div>
<div class="seed-leaf"><span class="seed-name">original</span><span class="seed-id">482</span><span class="seed-kind seed-kind--border">border</span><span class="seed-info">type.face → 12 · band.border.weight → 176</span></div>
<div class="seed-leaf"><span class="seed-name">state</span><span class="seed-id">483</span><span class="seed-kind seed-kind--border">border</span><span class="seed-info">type.face → 12 · band.border.weight → 144</span></div>
<div class="seed-leaf"><span class="seed-name">temp</span><span class="seed-id">484</span><span class="seed-kind seed-kind--border">border</span><span class="seed-info">type.face → 12 · band.border.weight → 80</span></div>
<div class="seed-leaf"><span class="seed-name">closing</span><span class="seed-id">493</span><span class="seed-kind seed-kind--border">border</span><span class="seed-info">type.face → 12 · band.border.weight → 0</span></div>
</details>
<details open data-kind="module">
<summary><span class="seed-name">actors</span><span class="seed-id">486</span><span class="seed-kind seed-kind--module">module</span><span class="seed-info">type.face → 6</span></summary>
<details open data-kind="module">
<summary><span class="seed-name">authors</span><span class="seed-id">487</span><span class="seed-kind seed-kind--module">module</span><span class="seed-info">type.face → 6</span></summary>
<details data-kind="face">
<summary><span class="seed-name">rouven</span><span class="seed-id">489</span><span class="seed-kind seed-kind--face">Face</span><span class="seed-info">type · version.face.current → 491</span></summary>
<div class="seed-leaf"><span class="seed-name">Impl</span><span class="seed-id">491</span><span class="seed-kind seed-kind--impl">Impl</span><span class="seed-info">version.impl.bind → 489</span></div>
</details>
</details>
<details open data-kind="module">
<summary><span class="seed-name">teams</span><span class="seed-id">488</span><span class="seed-kind seed-kind--module">module</span><span class="seed-info">type.face → 6</span></summary>
<details data-kind="module">
<summary><span class="seed-name">core</span><span class="seed-id">490</span><span class="seed-kind seed-kind--module">module</span><span class="seed-info">type.face → 6 · tree.bag.head → 489 · tree.bag.count → 1</span></summary>
</details>
</details>
</details>
</details>
</details>
</details>
</details>
</div>
```

A seat walks names from `root` to `pymergetic.rxf.arch` for its own
architecture, and to `pymergetic.rxf.intrinsic.init`. The live Impl of
`init` then names the binary for that architecture.

## The band of the seed

The objects of the tree sit in the sections of the band
({doc}`object/addressing/id-index`). The root is the first border; the
sections follow, heaviest first. Every seed object has its section:

| section | border weight | holds |
|---|---|---|
| root | 255 | the root itself, first alloc object |
| bootstrap | 240 | the boot chain — the doors the seat reads before setup runs |
| core | 224 | Faces, Impls, Sources, Headers — the catalog never moves again |
| stdlib | 208 | the standard library — composed programs the image ships as content |
| driver | 192 | driver programs — the composed device layer |
| os | 184 | the os program itself — the composed system that boots from the band |
| original | 176 | Binaries — the compiled floor the image ships |
| state | 144 | new editions an upgrade writes beside the old |
| temp | 80 | runs, holes, everything a restart forgets |
| — | 0 | the closing border: the band's end object, reserve 0 — behind it is nothing |

The root border stands first with the highest weight (255). The core
section holds the name tree and every edition that must not drift: a
compact pass never moves a core object. The original section holds the
binaries of the seed; they are big and write-once. New Impls a later
upgrade writes land in state, beside the editions they replace. Runs
are made in temp and released with their call — the lightest section
behind every other, gone on the next restart.

**The per-section tables and the placeholder mint (round P2A).**
Beside the tree's objects the band holds two more families. One
index table per section border that owns content (root, bootstrap,
core, stdlib, driver, os, original, state) lays INSIDE its section,
the section's own lookup room behind its content, carrying the
section's ids sorted and the caps-8 range words (temp and the
closing border carry none — id-index.md, *The per-section tables*,
names the decision). And the placeholder mint's proof objects ride
temp: one CPU register (id 502) and its 8-placeholder series
(ids 503–510), the register naming the series with the holder's
words, every placeholder carrying the owner word back
(id-index.md, *The placeholder mint*). The mint census BEFORE
round 21: 511 objects — the tree's 494 plus 8 tables plus the
register and its 8 placeholders. ROUND 21 grows the tree to 501
(the selfhost module, its three submodules and their three
Sources, ids 511-517); ROUND LX grows it to **522** (the three
lay doors' 21 objects, ids 518-538) and the band to **8259
objects**: the 522-object tree, the 17 P2A objects and the
5469-object family the floor door lowers from the selfhost
texts at build time (the stdlib section's own content — *The
anchor sections* below; the family mints from 539 — the doors
took 518-538 — and the writer's stub defs retired with the
bridge, three families fewer than round 22's 6026).

**The bootstrap section (round W1).** Between root and core stands one
more border — bootstrap (240) — the weight boundary. The section holds
the minimal boot chain: the doors the seat reads before setup compiles
the rest — `bootstrap` itself (`seat`, `setup`, `pack`, `unpack`), the
chain's callees among `core` (`init`, `call`, `find`, `len_get`,
`word_get`, `make`, `bytes_get`), the `band` cluster's read/build doors
(`open`, `walk`, `write`, `save`), the `index` mint (`next`, `build`,
`lookup`) and the `compiler` (`compile`, `lex`, `parse`, `emit`) — the
transitive closure of the boot order `unpack → setup → init` plus the
`pack`/`seat` pair that builds the image. The weight 240 keeps the
ladder strictly monotone (255 > 240 > 224) and reads as the law: the
boot chain is the heaviest working section — everything a seat touches
before the band is a band.

**The anchor sections (round S3, stdlib filled by round 21).**
Between core and original stand three more borders — stdlib
(208), driver (192), os (184) — the room an OS image eventually
carries: a standard library, a driver layer, the os itself.
These are ANCHORS: driver and os ship EMPTY today (like state),
their borders reserve the room so a future image grows into them
without re-bordering — a border added later would split the band
between two weights that never bordered each other; a border laid
now holds the ladder monotone (255 > 240 > 224 > 208 > 192 > 184 >
176 > 144 > 80) and the mint already answers for them. They are
the growable sections par excellence: every anchor carries the
4096 reserve word like core, original and state — the room a
growing image fills before the alloc machinery must look again.
ROUND 21 FILLS THE FIRST ANCHOR: the stdlib section — "composed
programs the image ships as content" (the table's own law) —
carries the selfhost (the module tree, ids 511-517, and the
family the builder lowers, ids 518…): the anchor's reserved room
was grown into exactly as round S3 intended, no re-bordering.

**The reserve words (round K1, the direction flipped by round
S4).** Every border of the seed carries its `border.reserve`
word — the WANTED free room BEHIND the border, the room its OWN
section's objects grow into
({doc}`object/addressing/id-index` — *A border: weight and
reserve*): a border OPENS its section (the section-opener law),
and its reserve names the room THAT section wants behind its
content. About 4 KiB for the growable sections (bootstrap, core,
stdlib, driver, os, original, state — the three anchors are THE
growable sections par excellence, round S3), and about
ten percent of the band ahead of the temp border — the temp
section's own room, the space a restart's writes fill
before the alloc machinery must look again. The root border
carries a real reserve too (round S4: the root section may grow
— new alloc tables the save lays at the frontier land there):
512, small and lawful — the root section is nearly static, one
eighth of the growable sections' word. The closing border
(weight 0, round S4) carries reserve exactly 0 — behind the
band's end is nothing, and it is the one place where 0 is
semantic, not missing. The word is the intention; the room that
is actually there follows from the offsets — the seed writes
the words, the alloc doors consult the reserve of the section
they place INTO when they place.

**The seed lays the borders itself** (round S1): a border object is
the FIRST object of its section, in the band's walk order — the root
border (weight 255) opens the band, the bootstrap border (weight 240,
round W1) stands right behind the root and opens the boot chain (the
moved spine modules, the chain's doors, their Impls, Sources, Headers,
Binaries — the lay policy below), the core border (weight 224) opens
the rest of the catalog (Faces, Impls, Sources, Headers), the stdlib
border (weight 208) stands
right behind the last catalog object and opens the selfhost
(round 21: the section's tree modules, their Sources, the family
the build lowers, and the section's table closing it), the
driver border (weight
192) right behind it (empty), the os border (weight 184) right
behind that (empty), the original border (weight 176)
stands after the os border and before the first Binary — the
binaries are the original section's whole content — the state border
(weight 144) follows the last Binary (the state section ships
empty: no seed object lands there, the border reserves the room for
later upgrades), the temp border (weight 80) opens the temp
section, and the closing border (weight 0, round S4) stands
BEHIND temp's content — the walk's LAST object, the band's end:
the walk order law is heaviest first, the 0-weight closes. That
POSITION law is unchanged by round S2 and round 17
(the op cluster shifted every minted id; the borders walk at
478–484, 492 and 493 now, the borders module at 485 — id ≠ position): an
object's id says nothing about its position — position is band
byte order (the section-opener law), identity is the mint.

**The lay law (round W1).** Within a section the writer lays by
dependency depth — the deeper a thing is read, the earlier it stands:
the tree's containers (modules) first, then the type axis (Faces), then
the editions (Impls), then the unit texts (Sources, Headers), then the
machine code (Binaries) — the same order the mint walks the tree, so
the seed's ids and the band's bytes agree by construction. The borders
keep the section-opener law: every border is the first object of its
section. The law is proven by the ids the builder mints: the writer
refuses a build whose lay order violates the depth ranks.

**Round S2 — the borders module**: in the NAME tree the nine borders
stop hanging as direct children of the root and live under
`pymergetic.rxf.borders` — a module object under rxf (like
`intrinsic`), holding the nine borders in its bag in walk order
(bootstrap, core, stdlib, driver, os, original, state, temp,
closing — round S4 joins the closing border last). Their
`tree.link.parent` words name the borders module; their byte
positions stay exactly what round S1
laid (each stays the first object of its section — the name-tree
move changes zero band physics; the closing border's position is
the walk's end, round S4's law). The borders module itself took
the mint's next fresh id at its own round (485 after round S3 — the
ids of the borders walk at 478–484, 492 and 493: the mint, not the position,
owns identity), so `find` resolves the
borders by their paths —
`pymergetic.rxf.borders.{bootstrap,core,stdlib,driver,os,original,state,temp,closing}` — the payoff of
the arrangement, not a new format law. `world.end` (the root's
word, caps 6 bit 6) names the closing border's id: 493 — the
band's LAST border is the band's end object (round S4) — id, not
position.

A border is a type Face 12 (`pymergetic.rxf.types.border`)
object: alloc identity words, the weight word (`band.border.weight`,
caps 6 — borders pay the extension byte), and the tree words
(`tree.item.{prev,next}`, `tree.link.parent` → the borders module —
the root's own border shape minus world/magic). `world.end` names
the id of the LAST border: the closing border, 493.

**The weight boundary (round W1).** The sections are not just places —
they are a proven law. Three rules hold on every band the writer
answers, and a seed scan refuses a band that breaks them:

1. **The tree law.** A module-tree child sits in a section of
   same-or-lower weight than its parent (child.weight ≤
   parent.weight) — the name tree may refine toward the light, never
   jump toward the heavy. The moved chain's spine (pymergetic, rxf,
   intrinsic, the chain's cluster modules) rides the bootstrap
   section so the chain's doors (240) never hang under a lighter
   parent; the doors that stay in core are lighter children of the
   same modules — lawful.
2. **The call law.** A call resolves only toward heavier-or-equal
   sections: the callee's section weighs at least the caller's
   (callee.weight ≥ caller.weight). A border cut can never break a
   call — everything the chain calls sits with it in bootstrap (240)
   or heavier (root 255); everything that calls INTO the chain
   (flow, edition, run, alloc — core 224) resolves toward
   heavier: lawful.
3. **The type law.** A struct's field types resolve only toward
   heavier-or-equal sections — the same arithmetic as calls, one axis:
   a type a heavier section spells is usable everywhere below it, a
   type a lighter section spells never crosses up into a heavier
   struct.

The scan (the writer's law check) reads the band's own words — the
parent links, the call edges, the field types — and refuses a doctored
band that violates any of the three; the seed itself proves the lawful
case on every object it holds.

The layout words ride the scalar type Impls (round S1): every scalar
Impl — `u8`..`u64`, `i8`..`i64`, `f32`, `f64`, `bool` — carries
`layout.width` (caps 5 bit 2) naming its width in bytes
(1, 2, 4, 8; `bool` is 1). The struct-ish catalog Impls carry no
layout words this round: their layout is the catalog question.

A **run** is temp in both senses: lightest weight and shortest life.
Composed objects that live across calls (values, lists, mappings)
belong to state, not temp — temp is only what a restart may forget.

Face and Impl are {doc}`object/types/face` and {doc}`object/types/impl`.
The version words are {doc}`object/caps/version`. Source, header and
binary are {doc}`code`.
