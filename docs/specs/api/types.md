# The type faces

pymergetic.rxf.types — the canonical types: the ABI of every call border. The seed's
type faces (docs/specs/architecture/intrinsics.md — Canonical types). Every intrinsic
signature speaks in them, and they are the C-compatible ones, so the floor's C and the
composed world stay symmetric. A border passes values, not structures: at most a few
words in the calling convention of the arch, a pointer plus a length for a range, an id
for a reference. Naming (docs/specs/architecture/module-layout.md): the file is the
path — every name below carries the prefix of this folder.

## `pymergetic.rxf.types.object`

pymergetic.rxf.types.object — an object, its words. The type face of an object
(docs/specs/architecture/plan.md — types/ has no code; a type leaf is a header that
declares the layout face). This leaf holds the **bit map** of the caps bytes — the
grammar of the image (docs/specs/architecture/object/caps/bit-map.md): which bit of
which caps byte switches which field, the families, and the three pair lists. A door
that walks an object speaks in these names; nothing on the floor hardcodes a bit twice.
Naming (docs/specs/architecture/module-layout.md): the C face of
pymergetic.rxf.types.object is pymergetic_rxf_types_object; the C++ face is
pymergetic::rxf::types::object. The constants carry the path of their field: the bit of
`inherit.bases.count` is PYMERGETIC_RXF_TYPES_OBJECT_INHERIT_BASES_COUNT.

The law: {doc}`../architecture/module-layout`,
{doc}`../architecture/object/caps/bit-map`, {doc}`../architecture/plan`.

### `pymergetic_rxf_types_object_named_mask`

```c
static inline uint8_t pymergetic_rxf_types_object_named_mask(unsigned caps_k)
```

The named mask of caps byte k (1..): which bits the grammar of this floor names. 0 for
every byte beyond the named map — the walk refuses a set bit there.

### `pymergetic_rxf_types_object_len_pair`

```c
static inline int pymergetic_rxf_types_object_len_pair(uint8_t bits)
```

the length pair rule (bit-map.md): neither set means off, exactly one means short or
long, both set is refused

### The constants of `pymergetic.rxf.types.object`

| constant | value | says |
|---|---|---|
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_TYPE_FACE` | `0x01u` | bit 0: 8-byte Face id in the prefix |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_TYPE_IMPL` | `0x02u` | bit 1: 8-byte Impl id in the prefix |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_SIZE_SHORT` | `0x04u` | bit 2: 1-byte gate-to-payload length |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_SIZE_LONG` | `0x08u` | bit 3: 8-byte gate-to-payload length |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_PAYLOAD_SHORT` | `0x10u` | bit 4: 1-byte payload count |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_PAYLOAD_LONG` | `0x20u` | bit 5: 8-byte payload count |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_TRASH_SHORT` | `0x40u` | bit 6: 1-byte trash count |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_TRASH_LONG` | `0x80u` | bit 7: 8-byte trash count |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME` | `0x01u` | bit 0: a word |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_PREV` | `0x02u` | bit 1: a word |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NEXT` | `0x04u` | bit 2: a word |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NAME_LEN` | `0x08u` | bit 3: 1-byte length, then name bytes at the end |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE` | `0x10u` | bit 4: a word |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT` | `0x20u` | bit 5: a word |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_PREV` | `0x40u` | bit 6: a word |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT` | `0x80u` | bit 7: a word |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD` | `0x01u` | bit 0: a word |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT` | `0x02u` | bit 1: a word |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV` | `0x04u` | bit 2: a word |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT` | `0x08u` | bit 3: a word |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT` | `0x10u` | bit 4: a word |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ACL` | `0x20u` | bit 5: a word |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT` | `0x40u` | bit 6: a word; N Face+Impl pairs after the last word |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_REVERSE_COUNT` | `0x80u` | bit 7: a word |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD` | `0x01u` | a word: the Face ring's first Impl id |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT` | `0x02u` | a word: how many editions the Face holds |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT` | `0x04u` | a word: the Impl id the Face resolves to today (the live bind reads it) |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV` | `0x08u` | a word (Impl): the previous edition in the Face ring |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_NEXT` | `0x10u` | a word (Impl): the next edition in the ring |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND` | `0x20u` | a word (Impl): the way back to the owning Face |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_HOLD_INST_HEAD` | `0x40u` | a word: the instances ring's first held object |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_HOLD_INST_COUNT` | `0x80u` | a word: how many instances the Impl holds |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_RING_INST_PREV` | `0x01u` | a word: the instance ring's previous member |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_RING_INST_NEXT` | `0x02u` | a word: the instance ring's next member |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_WIDTH` | `0x04u` | a word (type Impl): the width the type's instances ride |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT` | `0x08u` | bit 3: a word; N field-id+offset pairs after the last word |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_OFFSET` | `0x10u` | bit 4: a word (field object) |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_FACE` | `0x20u` | bit 5: a word (field object) |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_IMPL` | `0x40u` | bit 6: a word (field object) |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_MARKER` | `0x80u` | bit 7: a word — the bitmask (1=const 2=static 4=weak) |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_BORDER_WEIGHT` | `0x01u` | a word (border): the section's weight |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_BORDER_RESERVE` | `0x02u` | a word (border): the room the section reserves |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_OFFSET` | `0x04u` | a word (root): where the band's content starts |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE` | `0x08u` | a word (root): the band's whole size in bytes |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_MINT` | `0x10u` | a word (root): the next id the mint answers |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_DENSITY` | `0x20u` | a word (root): the layout density hint |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_END` | `0x40u` | a word (root): the frontier the writer grows toward |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_MAGIC_VALUE` | `0x80u` | a word (root): the stamp `rxf0bj!` a valid band answers |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_SOURCE_TEXT` | `0x01u` | bit 0: a word |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_INCLUDE_COUNT` | `0x02u` | bit 1: a word; N header ids after the last word |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT` | `0x04u` | bit 2: a word; N arch+binary pairs after the last word |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ARCH` | `0x08u` | bit 3: a word |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ENTRY` | `0x10u` | bit 4: a word |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_ALIAS_COUNT` | `0x20u` | bit 5: a word; N slot+Impl pairs after the last word |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT` | `0x40u` | bit 6: a word — the run count |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_EDITION_BIND` | `0x80u` | bit 7: a word — the way back to the Impl |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_NAMED` | `0xFFu` | header/body: every bit of byte 1 is named |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_NAMED` | `0xFFu` | alloc: every bit of byte 2 is named |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_NAMED` | `0xFFu` | tree/access/inherit: every bit of byte 3 is named |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_NAMED` | `0xFFu` | version/hold: every bit of byte 4 is named |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_NAMED` | `0xFFu` | ring + the type layout family; no free bit left |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_NAMED` | `0xFFu` | border/world/magic: every bit of byte 6 is named |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_NAMED` | `0xFFu` | code: every bit of byte 7 is named |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_NAMED` | `0xFFu` | index ranges, tier, placeholder, code.door.* (DS): every bit of byte 8 is named |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_INDEX_RANGE_LOW` | `0x01u` | a word (index table): the lowest id the table serves |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_INDEX_RANGE_HIGH` | `0x02u` | a word (index table): the highest id the table serves |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_TIER_CODE_WORD` | `0x04u` | a word (Impl): the tier mark — 0 stream, 1 native, 2 auto |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_PLACEHOLDER_OWNER` | `0x08u` | a word (placeholder): the CPU register that owns it |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_DOOR_ARGV` | `0x10u` | a word (door Impl): how many argv words cross into rdx, rcx, r8, r9 |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_DOOR_ANSWER` | `0x20u` | a word (door Impl): the answer mapping, 0 rax, 1 Scratch[0] with rax refusing |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_DOOR_SCRATCH` | `0x40u` | a word (door Impl): 0 a one-word scratch, nonzero the argv position naming the count |
| `PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_DOOR_INOUT` | `0x80u` | a word (door Impl): the 1-based argv position written back after the call |
| `PYMERGETIC_RXF_TYPES_OBJECT_GATE_ANCHOR` | `0x01u` | always 1 |
| `PYMERGETIC_RXF_TYPES_OBJECT_GATE_LOCK` | `0x02u` | the writer spinlock |
| `PYMERGETIC_RXF_TYPES_OBJECT_GATE_CAPS1` | `0x04u` | bit 2: caps byte 1 exists |
| `PYMERGETIC_RXF_TYPES_OBJECT_GATE_CAPS2` | `0x08u` | bit 3: caps byte 2 exists |
| `PYMERGETIC_RXF_TYPES_OBJECT_GATE_CAPS3` | `0x10u` | bit 4: caps byte 3 exists |
| `PYMERGETIC_RXF_TYPES_OBJECT_GATE_CAPS4` | `0x20u` | bit 5: caps byte 4 exists |
| `PYMERGETIC_RXF_TYPES_OBJECT_GATE_CAPS5` | `0x40u` | bit 6: caps byte 5 exists |
| `PYMERGETIC_RXF_TYPES_OBJECT_GATE_EXT` | `0x80u` | an extension byte follows the gate |
| `PYMERGETIC_RXF_TYPES_OBJECT_EXT_BASE` | `0x04u` | bit 2: caps byte 6 |

**C++** — `pymergetic::rxf::types::object::named_mask`:

```cpp
static inline uint8_t named_mask(unsigned caps_k)
```

**C++** — `pymergetic::rxf::types::object::len_pair`:

```cpp
static inline int len_pair(uint8_t bits)
```

**Python** — the binding of this package carries no name of this leaf.

## `pymergetic.rxf.types.run`

pymergetic.rxf.types.run — one run: the machine stack an intrinsic runs on — the
exception, not the rule. rxf is stackless (docs/specs/architecture/code.md — rxf is
stackless). The run object is the exception the floor needs, not a concept of the band:
C cannot run without a machine stack, so an intrinsic gets one run per call. A run is
an instance like any other — it pins `type.impl` at create, sits in the `ring.inst` of
that Impl, `hold.inst.head`/`count` on the Impl count the live runs — and its payload
carries the machine stack of this call. This header declares the **layout face** of a
run (docs/specs/architecture/plan.md — types/ has no code): the words a run carries and
the payload law of its stack. The object itself is written by `run.make` (the `run`
cluster); nothing here compiles into a binary — a type Impl holds layout, no code.
Naming (docs/specs/architecture/module-layout.md): the C face of
pymergetic.rxf.types.run is pymergetic_rxf_types_run; the C++ face is
pymergetic::rxf::types::run.

The law: {doc}`../architecture/code`, {doc}`../architecture/module-layout`,
{doc}`../architecture/plan`.

### The constants of `pymergetic.rxf.types.run`

| constant | value | says |
|---|---|---|
| `PYMERGETIC_RXF_TYPES_RUN_CONTINUATION_OFF` | `0u` | the payload offset of the continuation word (code.md — Parking) |
| `PYMERGETIC_RXF_TYPES_RUN_WEIGHT` | `80u` | the run lands in the temp section: a run is per-call, the lightest |

**C++** — the constants `pymergetic::rxf::types::run::continuation_off`,
`pymergetic::rxf::types::run::weight`.

**Python** — the binding of this package carries no name of this leaf.

