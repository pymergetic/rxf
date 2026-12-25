/* pymergetic.rxf.types.object — an object, its words.
 *
 * The type face of an object (docs/specs/architecture/plan.md —
 * types/ has no code; a type leaf is a header that declares the
 * layout face). This leaf holds the **bit map** of the caps bytes —
 * the grammar of the image (docs/specs/architecture/object/caps/
 * bit-map.md): which bit of which caps byte switches which field,
 * the families, and the three pair lists. A door that walks an
 * object speaks in these names; nothing on the floor hardcodes a
 * bit twice.
 *
 * Naming (docs/specs/architecture/module-layout.md): the C face of
 * pymergetic.rxf.types.object is pymergetic_rxf_types_object; the
 * C++ face is pymergetic::rxf::types::object. The constants carry the
 * path of their field: the bit of `inherit.bases.count` is
 * PYMERGETIC_RXF_TYPES_OBJECT_INHERIT_BASES_COUNT.
 */
#ifndef PYMERGETIC_RXF_TYPES_OBJECT_H
#define PYMERGETIC_RXF_TYPES_OBJECT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---- caps byte 1: the groups `header` (type, size) and `body` ---- */

#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_TYPE_FACE 0x01u       /* bit 0: 8-byte Face id in the prefix */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_TYPE_IMPL 0x02u       /* bit 1: 8-byte Impl id in the prefix */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_SIZE_SHORT 0x04u       /* bit 2: 1-byte gate-to-payload length */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_SIZE_LONG 0x08u       /* bit 3: 8-byte gate-to-payload length */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_PAYLOAD_SHORT 0x10u  /* bit 4: 1-byte payload count */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_PAYLOAD_LONG 0x20u    /* bit 5: 8-byte payload count */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_TRASH_SHORT 0x40u     /* bit 6: 1-byte trash count */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_TRASH_LONG 0x80u      /* bit 7: 8-byte trash count */

/* ---- caps byte 2: the group `alloc` (identity, index) ---- */

#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME 0x01u      /* bit 0: a word */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_PREV 0x02u    /* bit 1: a word */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NEXT 0x04u    /* bit 2: a word */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NAME_LEN 0x08u /* bit 3: 1-byte length, then name bytes at the end */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE 0x10u        /* bit 4: a word */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT 0x20u      /* bit 5: a word */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_PREV 0x40u       /* bit 6: a word */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT 0x80u       /* bit 7: a word */

/* ---- caps byte 3: the groups `tree`, `access`, `inherit` ---- */

#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD 0x01u         /* bit 0: a word */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT 0x02u        /* bit 1: a word */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV 0x04u        /* bit 2: a word */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT 0x08u         /* bit 3: a word */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT 0x10u      /* bit 4: a word */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ACL 0x20u              /* bit 5: a word */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT 0x40u /* bit 6: a word; N Face+Impl pairs after the last word */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_REVERSE_COUNT 0x80u /* bit 7: a word */

/* ---- caps byte 4: version.face, version.impl, hold ---- */

#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD 0x01u /* a word: the Face ring's first Impl id */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT 0x02u /* a word: how many editions the Face holds */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT 0x04u /* a word: the Impl id the Face resolves to today (the live bind reads it) */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV 0x08u /* a word (Impl): the previous edition in the Face ring */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_NEXT 0x10u /* a word (Impl): the next edition in the ring */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND 0x20u /* a word (Impl): the way back to the owning Face */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_HOLD_INST_HEAD 0x40u /* a word: the instances ring's first held object */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_HOLD_INST_COUNT 0x80u /* a word: how many instances the Impl holds */

/* ---- caps byte 5: ring, and the layout family ---- */
/* The layout words carry the member registry of a type: width and the
 * field list on a type Impl, offset/reference/markers on a field
 * object (docs/specs/architecture/language.md — the layout caps
 * family). The family is `layout`, not `type`: type.face/impl on
 * caps 1 say what an object IS, layout.* says what a type or a field
 * DECLARES — the same pin, a different question. The names stay
 * three parts like every field path; the free-bit promise is lifted
 * for this one byte (bit-map.md — Known grammar). */

#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_RING_INST_PREV 0x01u /* a word: the instance ring's previous member */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_RING_INST_NEXT 0x02u /* a word: the instance ring's next member */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_WIDTH 0x04u  /* a word (type Impl): the width the type's instances ride */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT 0x08u  /* bit 3: a word; N field-id+offset pairs after the last word */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_OFFSET 0x10u      /* bit 4: a word (field object) */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_FACE 0x20u    /* bit 5: a word (field object) */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_IMPL 0x40u    /* bit 6: a word (field object) */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_MARKER 0x80u      /* bit 7: a word — the bitmask (1=const 2=static 4=weak) */

/* ---- caps bytes 6 and 7: the first extension byte ---- */
/* gate bit 7 switches the extension byte; its bits 2–6 name caps 6..10.
 * ext byte bit 2 → caps 6 (band: border, world; magic), bit 3 → caps 7
 * (the whole group `code`), bits 4–6 → caps 8..10 (free). */

#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_BORDER_WEIGHT 0x01u /* a word (border): the section's weight */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_BORDER_RESERVE 0x02u /* a word (border): the room the section reserves */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_OFFSET 0x04u /* a word (root): where the band's content starts */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE 0x08u   /* a word (root): the band's whole size in bytes */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_MINT 0x10u  /* a word (root): the next id the mint answers */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_DENSITY 0x20u /* a word (root): the layout density hint */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_END 0x40u   /* a word (root): the frontier the writer grows toward */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_MAGIC_VALUE 0x80u /* a word (root): the stamp `rxf0bj!` a valid band answers */

#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_SOURCE_TEXT 0x01u      /* bit 0: a word */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_INCLUDE_COUNT 0x02u    /* bit 1: a word; N header ids after the last word */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT 0x04u     /* bit 2: a word; N arch+binary pairs after the last word */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ARCH 0x08u      /* bit 3: a word */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ENTRY 0x10u     /* bit 4: a word */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_ALIAS_COUNT 0x20u      /* bit 5: a word; N slot+Impl pairs after the last word */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT 0x40u        /* bit 6: a word — the run count */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_EDITION_BIND 0x80u     /* bit 7: a word — the way back to the Impl */

/* ---- the named mask of each caps byte ---- */
/* The grammar this floor knows: the union of the named bits of
 * each caps byte. A set bit outside the mask is refused — a free
 * bit must be 0, and a bit the grammar does not name is not
 * understood (bit-map.md — Known grammar, unknown bits). New
 * families go into new extension bytes: a later floor names caps
 * 8, 9, … and grows these masks; the free bits of known bytes stay
 * 0 forever. */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_NAMED 0xFFu /* header/body: every bit of byte 1 is named */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_NAMED 0xFFu /* alloc: every bit of byte 2 is named */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_NAMED 0xFFu /* tree/access/inherit: every bit of byte 3 is named */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_NAMED 0xFFu /* version/hold: every bit of byte 4 is named */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_NAMED 0xFFu /* ring + the type layout family; no free bit left */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_NAMED 0xFFu /* border/world/magic: every bit of byte 6 is named */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_NAMED 0xFFu /* code: every bit of byte 7 is named */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_NAMED 0xFFu /* index ranges, tier, placeholder, code.door.* (DS): every bit of byte 8 is named */
/* ---- caps byte 8: the index ranges, the tier mark, the
 * placeholder, the door shape (ROUND DS) ---- */
/* The words the fast readers weigh: an index table names the id range
 * it serves (the walk jumps straight to the table whose range holds
 * the id), a composed Impl names its tier (0 stream, 1 native,
 * 2 auto — the promotion driver's mark), and a placeholder names the
 * CPU register that owns it (the pool mint's series — id-index.md,
 * *The placeholder mint*).
 *
 * ROUND DS — THE DOOR SHAPE: an intrinsic Impl that a composed
 * CALL reaches through its Face carries the DOOR's own C-ABI map
 * (flow.md — The bind law): four words that tell the runner how
 * many argv words cross into the door's argument registers, how
 * the answer maps back, where the scratch out-pointer rides, and
 * which argv word is written back after the call. rdi/rsi are
 * ALWAYS the band and its length — the runner owns them; the
 * argv words cross positionally into rdx, rcx, r8, r9 (bit-map.md
 * — the positional law). */

#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_INDEX_RANGE_LOW 0x01u /* a word (index table): the lowest id the table serves */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_INDEX_RANGE_HIGH 0x02u /* a word (index table): the highest id the table serves */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_TIER_CODE_WORD 0x04u /* a word (Impl): the tier mark — 0 stream, 1 native, 2 auto */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_PLACEHOLDER_OWNER 0x08u /* a word (placeholder): the CPU register that owns it */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_DOOR_ARGV 0x10u /* a word (door Impl): how many argv words cross into rdx, rcx, r8, r9 */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_DOOR_ANSWER 0x20u /* a word (door Impl): the answer mapping, 0 rax, 1 Scratch[0] with rax refusing */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_DOOR_SCRATCH 0x40u /* a word (door Impl): 0 a one-word scratch, nonzero the argv position naming the count */
#define PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_DOOR_INOUT 0x80u /* a word (door Impl): the 1-based argv position written back after the call */


/* The named mask of caps byte k (1..): which bits the grammar of
 * this floor names. 0 for every byte beyond the named map — the
 * walk refuses a set bit there. */
static inline uint8_t pymergetic_rxf_types_object_named_mask(unsigned caps_k) {
    switch (caps_k) {
    case 1u: return PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_NAMED;
    case 2u: return PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_NAMED;
    case 3u: return PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_NAMED;
    case 4u: return PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_NAMED;
    case 5u: return PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_NAMED;
    case 6u: return PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_NAMED;
    case 7u: return PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_NAMED;
    case 8u: return PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_NAMED;
    default: return 0x00u; /* 9–10 free, 11 and up not named yet */
    }
}

/* ---- the gate (docs/specs/architecture/object/header.md) ---- */

#define PYMERGETIC_RXF_TYPES_OBJECT_GATE_ANCHOR 0x01u           /* always 1 */
#define PYMERGETIC_RXF_TYPES_OBJECT_GATE_LOCK 0x02u             /* the writer spinlock */
#define PYMERGETIC_RXF_TYPES_OBJECT_GATE_CAPS1 0x04u            /* bit 2: caps byte 1 exists */
#define PYMERGETIC_RXF_TYPES_OBJECT_GATE_CAPS2 0x08u            /* bit 3: caps byte 2 exists */
#define PYMERGETIC_RXF_TYPES_OBJECT_GATE_CAPS3 0x10u            /* bit 4: caps byte 3 exists */
#define PYMERGETIC_RXF_TYPES_OBJECT_GATE_CAPS4 0x20u            /* bit 5: caps byte 4 exists */
#define PYMERGETIC_RXF_TYPES_OBJECT_GATE_CAPS5 0x40u            /* bit 6: caps byte 5 exists */
#define PYMERGETIC_RXF_TYPES_OBJECT_GATE_EXT 0x80u              /* an extension byte follows the gate */

/* the extension byte: bits 0/1 always 0; bits 2–6 name caps 6..10;
 * bit 7 continues the chain */
#define PYMERGETIC_RXF_TYPES_OBJECT_EXT_BASE 0x04u              /* bit 2: caps byte 6 */

/* the length pair rule (bit-map.md): neither set means off, exactly
 * one means short or long, both set is refused */
static inline int pymergetic_rxf_types_object_len_pair(uint8_t bits) {
    if ((bits & 3u) == 3u) {
        return -1; /* both set: undefined, refused */
    }
    return (bits & 3u); /* 0 off, 1 short, 2 long */
}

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::types::object {
inline constexpr uint8_t gate_anchor = PYMERGETIC_RXF_TYPES_OBJECT_GATE_ANCHOR;
inline constexpr uint8_t gate_lock = PYMERGETIC_RXF_TYPES_OBJECT_GATE_LOCK;
inline constexpr uint8_t gate_caps1 = PYMERGETIC_RXF_TYPES_OBJECT_GATE_CAPS1;
inline constexpr uint8_t gate_caps2 = PYMERGETIC_RXF_TYPES_OBJECT_GATE_CAPS2;
inline constexpr uint8_t gate_caps3 = PYMERGETIC_RXF_TYPES_OBJECT_GATE_CAPS3;
inline constexpr uint8_t gate_caps4 = PYMERGETIC_RXF_TYPES_OBJECT_GATE_CAPS4;
inline constexpr uint8_t gate_caps5 = PYMERGETIC_RXF_TYPES_OBJECT_GATE_CAPS5;
inline constexpr uint8_t gate_ext = PYMERGETIC_RXF_TYPES_OBJECT_GATE_EXT;
inline constexpr uint8_t caps1_type_face = PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_TYPE_FACE;
inline constexpr uint8_t caps1_type_impl = PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_TYPE_IMPL;
inline constexpr uint8_t caps1_size_short = PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_SIZE_SHORT;
inline constexpr uint8_t caps1_size_long = PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_SIZE_LONG;
inline constexpr uint8_t caps1_payload_short = PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_PAYLOAD_SHORT;
inline constexpr uint8_t caps1_payload_long = PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_PAYLOAD_LONG;
inline constexpr uint8_t caps1_trash_short = PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_TRASH_SHORT;
inline constexpr uint8_t caps1_trash_long = PYMERGETIC_RXF_TYPES_OBJECT_CAPS1_TRASH_LONG;
inline constexpr uint8_t caps2_identity_me = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
inline constexpr uint8_t caps2_identity_prev = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_PREV;
inline constexpr uint8_t caps2_identity_next = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NEXT;
inline constexpr uint8_t caps2_identity_name_len = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NAME_LEN;
inline constexpr uint8_t caps2_index_size = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE;
inline constexpr uint8_t caps2_index_count = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT;
inline constexpr uint8_t caps2_index_prev = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_PREV;
inline constexpr uint8_t caps2_index_next = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT;
inline constexpr uint8_t caps3_bag_head = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD;
inline constexpr uint8_t caps3_bag_count = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT;
inline constexpr uint8_t caps3_item_prev = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV;
inline constexpr uint8_t caps3_item_next = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT;
inline constexpr uint8_t caps3_link_parent = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT;
inline constexpr uint8_t caps3_acl = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ACL;
inline constexpr uint8_t caps3_inherit_bases_count = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT;
inline constexpr uint8_t caps3_inherit_reverse_count = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_REVERSE_COUNT;
inline constexpr uint8_t caps4_version_face_head = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD;
inline constexpr uint8_t caps4_version_face_count = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT;
inline constexpr uint8_t caps4_version_face_current = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT;
inline constexpr uint8_t caps4_version_impl_prev = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV;
inline constexpr uint8_t caps4_version_impl_next = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_NEXT;
inline constexpr uint8_t caps4_version_impl_bind = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND;
inline constexpr uint8_t caps4_hold_inst_head = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_HOLD_INST_HEAD;
inline constexpr uint8_t caps4_hold_inst_count = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_HOLD_INST_COUNT;
inline constexpr uint8_t caps5_ring_inst_prev = PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_RING_INST_PREV;
inline constexpr uint8_t caps5_ring_inst_next = PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_RING_INST_NEXT;
inline constexpr uint8_t caps6_border_weight = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_BORDER_WEIGHT;
inline constexpr uint8_t caps6_border_reserve = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_BORDER_RESERVE;
inline constexpr uint8_t caps6_world_offset = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_OFFSET;
inline constexpr uint8_t caps6_world_size = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE;
inline constexpr uint8_t caps6_world_mint = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_MINT;
inline constexpr uint8_t caps6_world_density = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_DENSITY;
inline constexpr uint8_t caps6_world_end = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_END;
inline constexpr uint8_t caps6_magic_value = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_MAGIC_VALUE;
inline constexpr uint8_t caps7_source_text = PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_SOURCE_TEXT;
inline constexpr uint8_t caps7_include_count = PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_INCLUDE_COUNT;
inline constexpr uint8_t caps7_binary_count = PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT;
inline constexpr uint8_t caps7_binary_arch = PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ARCH;
inline constexpr uint8_t caps7_binary_entry = PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ENTRY;
inline constexpr uint8_t caps7_alias_count = PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_ALIAS_COUNT;
inline constexpr uint8_t caps7_use_count = PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT;
inline constexpr uint8_t caps7_edition_bind = PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_EDITION_BIND;
inline constexpr uint8_t caps8_index_range_low = PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_INDEX_RANGE_LOW;
inline constexpr uint8_t caps8_index_range_high = PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_INDEX_RANGE_HIGH;
inline constexpr uint8_t caps8_tier_code_word = PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_TIER_CODE_WORD;
inline constexpr uint8_t caps8_placeholder_owner = PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_PLACEHOLDER_OWNER;
inline constexpr uint8_t caps8_door_argv = PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_DOOR_ARGV;
inline constexpr uint8_t caps8_door_answer = PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_DOOR_ANSWER;
inline constexpr uint8_t caps8_door_scratch = PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_DOOR_SCRATCH;
inline constexpr uint8_t caps8_door_inout = PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_DOOR_INOUT;

static inline uint8_t named_mask(unsigned caps_k) {
    return pymergetic_rxf_types_object_named_mask(caps_k);
}

static inline int len_pair(uint8_t bits) {
    return pymergetic_rxf_types_object_len_pair(bits);
}
} /* namespace pymergetic::rxf::types::object */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_TYPES_OBJECT_H */
