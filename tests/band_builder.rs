//! The tour band builders the seat's tests share: make specs,
//! offset tracking, ring splices — the safe API's own writer's
//! way (the python seat's build_lower_band and the C tests'
//! lay_spec/word_put, spelled once for the rust seat).

use pymergetic_rxf::rxf::Word;
use pymergetic_rxf::rxf::intrinsic::core::{self, MakeSpec, MakeWord};
use pymergetic_rxf::rxf::intrinsic::index;

/// The caps bits (types/object.h) the tour's objects carry.
pub mod caps {
    pub const C2_IDENTITY_ME: u8 = 0x01;
    pub const C2_IDENTITY_PREV: u8 = 0x02;
    pub const C2_IDENTITY_NEXT: u8 = 0x04;
    pub const C2_INDEX_SIZE: u8 = 0x10;
    pub const C2_INDEX_COUNT: u8 = 0x20;
    pub const C2_INDEX_PREV: u8 = 0x40;
    pub const C2_INDEX_NEXT: u8 = 0x80;
    pub const C3_BAG_HEAD: u8 = 0x01;
    pub const C3_BAG_COUNT: u8 = 0x02;
    pub const C3_ITEM_PREV: u8 = 0x04;
    pub const C3_ITEM_NEXT: u8 = 0x08;
    pub const C3_LINK_PARENT: u8 = 0x10;
    pub const C4_FACE_HEAD: u8 = 0x01;
    pub const C4_FACE_COUNT: u8 = 0x02;
    pub const C4_FACE_CURRENT: u8 = 0x04;
    pub const C4_IMPL_PREV: u8 = 0x08;
    pub const C4_IMPL_NEXT: u8 = 0x10;
    pub const C4_IMPL_BIND: u8 = 0x20;
    pub const C5_LAYOUT_WIDTH: u8 = 0x04;
    pub const C6_BORDER_WEIGHT: u8 = 0x01;
    pub const C6_BORDER_RESERVE: u8 = 0x02;
    pub const C6_WORLD_OFFSET: u8 = 0x04;
    pub const C6_WORLD_SIZE: u8 = 0x08;
    pub const C6_WORLD_MINT: u8 = 0x10;
    pub const C6_WORLD_DENSITY: u8 = 0x20;
    pub const C6_WORLD_END: u8 = 0x40;
    pub const C6_MAGIC: u8 = 0x80;
    pub const C7_BINARY_COUNT: u8 = 0x04;
    pub const C7_BINARY_ARCH: u8 = 0x08;
    pub const C7_BINARY_ENTRY: u8 = 0x10;
    pub const C7_USE_COUNT: u8 = 0x40;
    pub const C7_EDITION_BIND: u8 = 0x80;
}

/// The magic stamp (band/__init__.h): `rxf0bj!\0`, little endian.
pub const MAGIC: u64 = 0x0021_6A62_3066_7872;

/// The world offset the tests write (the python seat's constant).
pub const WORLD_OFFSET: u64 = 0x4000_0000;

/// A word setter on the safe spec (the C tests' word_put).
pub fn word(spec: &mut MakeSpec, caps_k: u8, bit: u8, value: u64) {
    spec.words.push(MakeWord { caps_k, bit, value });
}

/// The band under construction: the bytes, the frontier, the
/// id→offset table (the writer's own records — the index pairs
/// are the save's business, the tree splices need the offsets
/// BEFORE any pair exists).
pub struct Builder {
    pub band: Vec<u8>,
    pub frontier: usize,
    pub offsets: std::collections::HashMap<u64, usize>,
}

impl Builder {
    /// A fresh band of cap bytes.
    pub fn new(cap: usize) -> Self {
        Builder {
            band: vec![0u8; cap],
            frontier: 0,
            offsets: std::collections::HashMap::new(),
        }
    }

    /// Lay a spec at the frontier; record the id's offset (when
    /// the spec carries identity.me).
    pub fn lay(&mut self, spec: &MakeSpec) -> usize {
        let obj = core::make(spec).expect("the object makes");
        let before = self.frontier;
        let (front, off) =
            pymergetic_rxf::rxf::intrinsic::band::write(&mut self.band, self.frontier, &obj)
                .expect("the object lays");
        self.frontier = front;
        for w in &spec.words {
            if w.caps_k == 2 && w.bit == caps::C2_IDENTITY_ME {
                self.offsets.insert(w.value, off);
            }
        }
        let _ = before;
        off
    }

    /// The recorded offset of an id.
    pub fn off(&self, id: u64) -> usize {
        *self
            .offsets
            .get(&id)
            .unwrap_or_else(|| panic!("id {id} was not laid"))
    }

    /// word_set on the object at an offset.
    pub fn put_word(&mut self, off: usize, caps_k: u8, bit: u8, value: u64) {
        core::word_set(&mut self.band[off..], Word { caps_k, bit }, value)
            .expect("the word writes");
    }

    /// Splice child into parent's item ring (the bag law: head/
    /// count on the parent, prev/next on the members — the python
    /// seat's ring_into).
    pub fn ring_into(&mut self, parent_id: u64, child_id: u64) {
        let parent_off = self.off(parent_id);
        let head = core::word_get(
            &self.band[parent_off..],
            Word {
                caps_k: 3,
                bit: caps::C3_BAG_HEAD,
            },
        )
        .expect("bag.head reads");
        let count = core::word_get(
            &self.band[parent_off..],
            Word {
                caps_k: 3,
                bit: caps::C3_BAG_COUNT,
            },
        )
        .expect("bag.count reads");
        let child_off = self.off(child_id);
        if count == 0 {
            self.put_word(parent_off, 3, caps::C3_BAG_HEAD, child_id);
            self.put_word(parent_off, 3, caps::C3_BAG_COUNT, 1);
            self.put_word(child_off, 3, caps::C3_ITEM_PREV, child_id);
            self.put_word(child_off, 3, caps::C3_ITEM_NEXT, child_id);
        } else {
            let head_off = self.off(head);
            let tail = core::word_get(
                &self.band[head_off..],
                Word {
                    caps_k: 3,
                    bit: caps::C3_ITEM_PREV,
                },
            )
            .expect("head.prev reads");
            let tail_off = self.off(tail);
            self.put_word(child_off, 3, caps::C3_ITEM_PREV, tail);
            self.put_word(child_off, 3, caps::C3_ITEM_NEXT, head);
            self.put_word(tail_off, 3, caps::C3_ITEM_NEXT, child_id);
            self.put_word(head_off, 3, caps::C3_ITEM_PREV, child_id);
            self.put_word(parent_off, 3, caps::C3_BAG_COUNT, count + 1);
        }
    }
}

/// A named module node spec: identity me/prev/next self-closed,
/// item prev/next self-closed, link parent, bag head/count, name.
pub fn module_spec(id: u64, name: &[u8], parent: u64, head: u64, count: u64) -> MakeSpec {
    let mut spec = MakeSpec::default();
    if !name.is_empty() {
        spec.name = Some(name.to_vec());
    }
    word(&mut spec, 2, caps::C2_IDENTITY_ME, id);
    word(&mut spec, 2, caps::C2_IDENTITY_PREV, id);
    word(&mut spec, 2, caps::C2_IDENTITY_NEXT, id);
    word(&mut spec, 3, caps::C3_ITEM_PREV, id);
    word(&mut spec, 3, caps::C3_ITEM_NEXT, id);
    word(&mut spec, 3, caps::C3_LINK_PARENT, parent);
    word(&mut spec, 3, caps::C3_BAG_HEAD, head);
    word(&mut spec, 3, caps::C3_BAG_COUNT, count);
    spec
}

/// A scalar Face spec (a module node + the version.face words).
pub fn face_spec(id: u64, name: &[u8], parent: u64, impl_id: u64) -> MakeSpec {
    let mut spec = module_spec(id, name, parent, 0, 0);
    word(&mut spec, 4, caps::C4_FACE_HEAD, impl_id);
    word(&mut spec, 4, caps::C4_FACE_COUNT, 1);
    word(&mut spec, 4, caps::C4_FACE_CURRENT, impl_id);
    spec
}

/// An Impl spec (identity, tree words, version.impl words).
pub fn impl_spec(id: u64, parent: u64, face_id: u64) -> MakeSpec {
    let mut spec = MakeSpec::default();
    word(&mut spec, 2, caps::C2_IDENTITY_ME, id);
    word(&mut spec, 2, caps::C2_IDENTITY_PREV, id);
    word(&mut spec, 2, caps::C2_IDENTITY_NEXT, id);
    word(&mut spec, 3, caps::C3_ITEM_PREV, id);
    word(&mut spec, 3, caps::C3_ITEM_NEXT, id);
    word(&mut spec, 3, caps::C3_LINK_PARENT, parent);
    word(&mut spec, 4, caps::C4_IMPL_PREV, id);
    word(&mut spec, 4, caps::C4_IMPL_NEXT, id);
    word(&mut spec, 4, caps::C4_IMPL_BIND, face_id);
    spec
}

/// The root spec: the full world word set (17 words — the doc
/// sample's root: identity, index, bag, border, world, magic).
pub fn root_spec(index_size: u64, mint: u64) -> MakeSpec {
    let mut root = MakeSpec {
        payload: Some(vec![0u8; index_size as usize * 16]),
        payload_long: true,
        ..Default::default()
    };
    word(&mut root, 2, caps::C2_IDENTITY_ME, 0);
    word(&mut root, 2, caps::C2_IDENTITY_PREV, 0);
    word(&mut root, 2, caps::C2_IDENTITY_NEXT, 0);
    word(&mut root, 2, caps::C2_INDEX_SIZE, index_size);
    word(&mut root, 2, caps::C2_INDEX_COUNT, 0);
    word(&mut root, 2, caps::C2_INDEX_PREV, 0);
    word(&mut root, 2, caps::C2_INDEX_NEXT, 0);
    word(&mut root, 3, caps::C3_BAG_HEAD, 1);
    word(&mut root, 3, caps::C3_BAG_COUNT, 1);
    word(&mut root, 6, caps::C6_BORDER_WEIGHT, 255);
    word(&mut root, 6, caps::C6_BORDER_RESERVE, 0);
    word(&mut root, 6, caps::C6_WORLD_OFFSET, WORLD_OFFSET);
    word(&mut root, 6, caps::C6_WORLD_SIZE, 0);
    word(&mut root, 6, caps::C6_WORLD_MINT, mint);
    word(&mut root, 6, caps::C6_WORLD_DENSITY, 0);
    word(&mut root, 6, caps::C6_WORLD_END, 0);
    word(&mut root, 6, caps::C6_MAGIC, MAGIC);
    root
}

/// ROUND S6 — THE EMIT READS THE NAME: the named arch object the
/// band must carry for the emit-side doors (compile, setup, the
/// tier) to resolve an arch id to its object's identity.name.
/// The id is the seed's word; the NAME decides the emit branch.
pub fn arch_spec(id: u64, name: &[u8]) -> MakeSpec {
    let mut arch = MakeSpec {
        name: Some(name.to_vec()),
        ..Default::default()
    };
    word(&mut arch, 2, caps::C2_IDENTITY_ME, id);
    arch
}

/// The offsets the op door family mints: face, impl, binary, in
/// order — minted through the index door on the built band.
pub struct MintedIds {
    pub face_id: u64,
    pub impl_id: u64,
    pub bin_id: u64,
}

/// Mint the three ids of a door family on the band.
pub fn mint_family(band: &mut [u8]) -> MintedIds {
    MintedIds {
        face_id: index::mint(band).expect("the face mints"),
        impl_id: index::mint(band).expect("the impl mints"),
        bin_id: index::mint(band).expect("the binary mints"),
    }
}
