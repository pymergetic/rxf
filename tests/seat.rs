//! The rust seat's proof: the same tour the C11/C++20/nanobind/
//! python seats run, same text, same answers.
//!
//! * the band reader laws (test_rxf_band_reader.py): open answers
//!   the world words, walk visits every object, find resolves the
//!   doc paths, measure holds on the sample
//! * a band built the doc way THROUGH THE SAFE API ITSELF: make
//!   the root, an object, walk it, find by name (the brief's law)
//! * the flow tour (test_rxf_lower.py / rxf_c/lower.c): lower the
//!   echo_subset text, print it back (the round trip on objects),
//!   run swap through the operator doors WITHOUT the stand-in
//!   (run_of — round 15's law: alias pairs, pure band)
//! * the live bind (rxf_c/flow_live.c): a composed caller's call
//!   names the callee Face, a later edition answers differently on
//!   the next call — the stream bytes never change
//! * the housekeeping nachzug (round H1): the wrapper families the
//!   TODO named — edition, alloc, compress, run, op, compiler,
//!   the bootstrap image doors, the core bind, index next/build/
//!   drop — each proven by a couple of real calls, the seat's law

mod band_builder;

use band_builder::{Builder, WORLD_OFFSET, caps, word};
use pymergetic_rxf::rxf::intrinsic::BytesWhich;
use pymergetic_rxf::rxf::intrinsic::core::MakeSpec;
use pymergetic_rxf::rxf::intrinsic::{band, bootstrap, core, flow, index};
use pymergetic_rxf::rxf::{BandError, LenWhich, Word};

/// The echo subset text (docs/samples/echo_subset.rx, verbatim).
const SUBSET: &[u8] = include_bytes!("../docs/samples/echo_subset.rx");

/// A slice's first 8 bytes as a little-endian word.
fn le64(b: &[u8]) -> u64 {
    u64::from_le_bytes(b[..8].try_into().unwrap())
}

// Round N1 — the floor doors are reentrant: flow.lower keeps
// its working state on the call stack, compress.deflate in the
// caller's context. The proofs below run two lowerings and two
// compressions in PARALLEL THREADS and assert the answers match
// the serial ones — the rust seat's mirror of
// tests/test_rxf_reentrant.py and tests/rxf_c/reentrant.c.

/// THE READER SAMPLE BAND — the python seat's sample_band(): the
/// root, pymergetic and rxf nodes, built through the safe API
/// (make + write + word_set + the pairs in the payload) — the
/// same byte answers.
mod reader {
    use super::*;
    use band_builder::{module_spec, root_spec};

    /// The doc's sample band: root, pymergetic, rxf — two passes,
    /// the writer's way (offsets first, the pairs after).
    fn sample_band() -> Vec<u8> {
        // pass 1: the node sizes (the python seat's probe pass)
        let pymergetic = module_spec(1, b"pymergetic", 0, 2, 1);
        let node1 = core::make(&pymergetic).expect("pymergetic makes");
        let node1_size = node1.len();

        // pass 2: the real band — root first (17 words, 2 pairs)
        let mut band = Vec::new();
        let mut root = root_spec(2, 3);
        root.type_face = Some(12);
        // the pairs as the payload: filled after the offsets stand
        root.payload = Some(vec![0u8; 2 * 16]);
        let root_obj = core::make(&root).expect("the root makes");
        let root_len = root_obj.len();
        band.extend_from_slice(&root_obj);

        let off_pymergetic = band.len();
        band.extend_from_slice(&node1);

        let mut rxf = module_spec(2, b"rxf", 1, 0, 0);
        // rxf has no bag words (an empty bag: head/count absent)
        rxf.words.retain(|w| {
            !(w.caps_k == 3 && (w.bit == caps::C3_BAG_HEAD || w.bit == caps::C3_BAG_COUNT))
        });
        let rxf_obj = core::make(&rxf).expect("rxf makes");
        let off_rxf = band.len();
        band.extend_from_slice(&rxf_obj);
        let _ = off_rxf;

        // fix the root's words: world.size, the pairs
        let world_size = band.len() as u64;
        core::word_set(
            &mut band[..],
            Word {
                caps_k: 6,
                bit: caps::C6_WORLD_SIZE,
            },
            world_size,
        )
        .expect("world.size writes");
        core::word_set(
            &mut band[..],
            Word {
                caps_k: 2,
                bit: caps::C2_INDEX_COUNT,
            },
            2,
        )
        .expect("index.count writes");

        // the pairs: at the payload (make laid the room; the
        // root's words_start is prefix padded to 8 — the python
        // sample's law: pairs ride the payload, the LAST words)
        let root_words_start = 24; // gate(1) + ext(1) + 4 caps + face(8) + payload.long(8), padded
        let _ = root_words_start;
        // the payload starts where the pairs stand: total root len
        // minus the payload size (2 pairs = 32 bytes)
        let payload_off = root_len - 2 * 16;
        band[payload_off..payload_off + 8].copy_from_slice(&1u64.to_le_bytes());
        band[payload_off + 8..payload_off + 16]
            .copy_from_slice(&(off_pymergetic as u64).to_le_bytes());
        band[payload_off + 16..payload_off + 24].copy_from_slice(&2u64.to_le_bytes());
        band[payload_off + 24..payload_off + 32]
            .copy_from_slice(&((off_pymergetic + node1_size) as u64).to_le_bytes());
        band
    }

    #[test]
    fn open_answers_the_world_words() {
        let band = sample_band();
        let opened = band::open(&band).expect("the band opens");
        assert_eq!(opened.root_off, 0);
        assert_eq!(opened.world_offset, WORLD_OFFSET);
        assert_eq!(opened.world_mint, 3);
        assert_eq!(opened.border_weight, 255);
        assert_eq!(opened.world_size, band.len() as u64);
    }

    #[test]
    fn open_refuses_a_band_without_the_stamp() {
        let band = vec![0x05u8, 0x11, 23];
        assert!(band::open(&band).is_err());
    }

    #[test]
    fn open_refuses_the_wrong_stamp() {
        let mut band = sample_band();
        // the magic word sits at words_start + 8*16 (the 17th word of the sample root)
        let place = 24 + 8 * 16;
        band[place..place + 8].copy_from_slice(&0xDEAD_BEEFu64.to_le_bytes());
        match band::open(&band) {
            Ok(_) => panic!("the wrong stamp must refuse"),
            Err(e) => assert_eq!(e.door, "pymergetic.rxf.intrinsic.band.open"),
        }
    }

    #[test]
    fn walk_visits_every_object() {
        let band = sample_band();
        let steps = band::walk(&band, band.len()).expect("the walk answers");
        assert_eq!(steps.len(), 3);
        assert_eq!(steps[0].off, 0);
        assert!(steps.iter().all(|s| s.len % 8 == 0));
        assert_eq!(
            steps[1].off, steps[0].len,
            "the second stands where the first ends"
        );
        assert_eq!(steps[2].off, steps[1].off + steps[1].len);
        // the ids answer through the walk
        assert_eq!(steps[1].id, Some(1));
        assert_eq!(steps[2].id, Some(2));
    }

    #[test]
    fn find_resolves_the_paths_of_the_docs() {
        let band = sample_band();
        let steps = band::walk(&band, band.len()).unwrap();
        assert_eq!(core::find(&band, b"pymergetic").unwrap(), steps[1].off);
        assert_eq!(core::find(&band, b"pymergetic.rxf").unwrap(), steps[2].off);
        // rxf hangs under pymergetic, not the root
        assert!(core::find(&band, b"rxf").is_err());
        assert!(core::find(&band, b"pymergetic.nope").is_err());
    }

    #[test]
    fn measure_still_holds_on_the_sample() {
        let band = sample_band();
        let size = core::measure(&band[..]).expect("the root measures");
        assert_eq!(size, (24 + 8 * 17 + 16 * 2) as u64);
    }

    #[test]
    fn len_get_answers_the_fields() {
        let band = sample_band();
        // the sample root carries payload.long (the pairs), no size
        // field — len_get(Size) refuses exactly as the python sample
        // (the door answers 0 only where the field IS set)
        assert!(core::len_get(&band[..], LenWhich::Size).is_err());
        let payload = core::len_get(&band[..], LenWhich::Payload).expect("payload reads");
        assert_eq!(payload, 16 * 2);
    }
}

/// THE FLOW TOUR — the band the lowering needs (the python seat's
/// build_lower_band: root + the uint subtree + the module + the op
/// cluster), then lower + print round trip + the pure-band swap run.
mod flow_tour {
    use super::*;
    use band_builder::{arch_spec, face_spec, impl_spec, module_spec, root_spec};

    /// The door unit texts (the op cluster's own bodies — the C
    /// test's DOORS table).
    const DOOR_TEXTS: [&[u8]; 16] = [
        b"uint64_t f(uint64_t a, uint64_t b) { return a + b; }",
        b"uint64_t f(uint64_t a, uint64_t b) { return a - b; }",
        b"uint64_t f(uint64_t a, uint64_t b) { return a * b; }",
        b"uint64_t f(uint64_t a, uint64_t b) { return a / b; }",
        b"uint64_t f(uint64_t a, uint64_t b) { return a % b; }",
        b"uint64_t f(uint64_t a, uint64_t b) { return a < b; }",
        b"uint64_t f(uint64_t a, uint64_t b) { return a > b; }",
        b"uint64_t f(uint64_t a, uint64_t b) { return a <= b; }",
        b"uint64_t f(uint64_t a, uint64_t b) { return a >= b; }",
        b"uint64_t f(uint64_t a, uint64_t b) { return a == b; }",
        b"uint64_t f(uint64_t a, uint64_t b) { return a != b; }",
        b"uint64_t f(uint64_t a) { return !a; }",
        b"uint64_t f(uint64_t a) { return 0 - a; }",
        b"uint64_t f(uint64_t at, uint64_t width) { uint64_t v = 0; uint64_t i = width; while (i > 0) { i = i - 1; v = v * 256 + at[i]; } return v; }",
        b"uint64_t f(uint64_t at, uint64_t width, uint64_t v) { uint64_t i = 0; while (i < width) { at[i] = v % 256; v = v / 256; i = i + 1; } return v; }",
        b"uint64_t f(uint64_t v) { return v; }",
    ];
    const DOOR_NAMES: [&[u8]; 16] = [
        b"word_add",
        b"word_sub",
        b"word_mul",
        b"word_div",
        b"word_mod",
        b"word_lt",
        b"word_gt",
        b"word_le",
        b"word_ge",
        b"word_eq",
        b"word_ne",
        b"word_not",
        b"word_neg",
        b"field_get",
        b"field_set",
        b"value_copy",
    ];

    /// Emit a door's binary for x86_64 through the floor compiler
    /// (parse + emit — the linked doors; the raw FFI shapes are
    /// plain C structs the test fills).
    fn emit_door(text: &[u8]) -> Vec<u8> {
        let mut fn_ = unsafe {
            std::mem::zeroed::<pymergetic_rxf::rxf::ffi::pymergetic_rxf_intrinsic_compiler_function_t>(
            )
        };
        let rc = unsafe {
            pymergetic_rxf::rxf::ffi::pymergetic_rxf_intrinsic_compiler_parse(
                text.as_ptr(),
                text.len(),
                &mut fn_,
            )
        };
        assert_eq!(rc, 0, "the door unit text parses");
        let mut emitted = unsafe {
            std::mem::zeroed::<pymergetic_rxf::rxf::ffi::pymergetic_rxf_intrinsic_compiler_emitted_t>(
            )
        };
        let rc = unsafe {
            pymergetic_rxf::rxf::ffi::pymergetic_rxf_intrinsic_compiler_emit(
                pymergetic_rxf::rxf::ffi::PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_X86_64
                    as u64,
                &fn_,
                None,
                std::ptr::null(),
                0,
                std::ptr::null(),
                0,
                &mut emitted,
            )
        };
        assert_eq!(rc, 0, "the door emits to x86_64");
        emitted.code[..emitted.code_len].to_vec()
    }

    /// THE BAND the lowering needs: root + pymergetic.rxf.types.uint
    /// (u16 21/u32 22, Impls 5/6) + echo_subset (7) + intrinsic(8)
    /// -> op(9) with all 16 doors wired Face + Impl + Binary.
    fn build_lower_band() -> (Vec<u8>, usize, u64) {
        let mut b = Builder::new(32768);

        // the root (mint 100: the op families mint from there —
        // above the laid ids, the arch object's 40 included, so
        // the save's uniqueness law holds)
        b.lay(&root_spec(256, 100));
        // S6: the named arch object — the setup resolves the id to
        // this object's NAME
        b.lay(&arch_spec(40, b"x86_64"));

        // the module chain + the uint Faces and Impls
        b.lay(&module_spec(1, b"pymergetic", 0, 2, 1));
        b.lay(&module_spec(2, b"rxf", 1, 3, 1));
        b.lay(&module_spec(3, b"types", 2, 19, 1));
        b.lay(&module_spec(19, b"uint", 3, 21, 2));
        b.lay(&face_spec(21, b"u16", 19, 5));
        let mut u16_impl = impl_spec(5, 19, 21);
        word(&mut u16_impl, 5, caps::C5_LAYOUT_WIDTH, 2);
        b.lay(&u16_impl);
        b.lay(&face_spec(22, b"u32", 19, 6));
        let mut u32_impl = impl_spec(6, 19, 22);
        word(&mut u32_impl, 5, caps::C5_LAYOUT_WIDTH, 4);
        b.lay(&u32_impl);

        // the lower module node (id 7)
        b.lay(&module_spec(7, b"echo_subset", 0, 0, 0));

        // the op cluster: intrinsic(8) -> op(9)
        b.lay(&module_spec(8, b"intrinsic", 2, 9, 1));
        b.lay(&module_spec(9, b"op", 8, 0, 0));
        b.ring_into(2, 8); // splice intrinsic into rxf's ring (rxf held types)

        // THE OP DOORS: one Face + Impl + Binary per slot
        for slot in 0..16usize {
            let ids = band_builder::mint_family(&mut b.band);
            // the Face under op(9)
            b.lay(&face_spec(ids.face_id, DOOR_NAMES[slot], 9, ids.impl_id));
            b.ring_into(9, ids.face_id);
            // the Impl: binary.count 1 + the (40, binary) pair
            let mut ispec = impl_spec(ids.impl_id, ids.face_id, ids.face_id);
            // the Impl hangs under its FACE (the C test's law)
            ispec
                .words
                .retain(|w| !(w.caps_k == 3 && w.bit == caps::C3_LINK_PARENT));
            word(&mut ispec, 3, caps::C3_LINK_PARENT, ids.face_id);
            word(&mut ispec, 7, caps::C7_BINARY_COUNT, 1);
            let mut pairs = Vec::with_capacity(16);
            pairs.extend_from_slice(&flow::ARCH_X86_64.to_le_bytes());
            pairs.extend_from_slice(&ids.bin_id.to_le_bytes());
            ispec.pairs = Some(pairs);
            b.lay(&ispec);
            // the Binary: arch/entry/use/edition + the payload
            let mut bspec = MakeSpec::default();
            word(&mut bspec, 2, caps::C2_IDENTITY_ME, ids.bin_id);
            word(&mut bspec, 7, caps::C7_BINARY_ARCH, flow::ARCH_X86_64);
            word(&mut bspec, 7, caps::C7_BINARY_ENTRY, 0);
            word(&mut bspec, 7, caps::C7_USE_COUNT, 0);
            word(&mut bspec, 7, caps::C7_EDITION_BIND, ids.impl_id);
            bspec.payload = Some(emit_door(DOOR_TEXTS[slot]));
            bspec.payload_long = true;
            b.lay(&bspec);
        }

        // the u16/u32 ring (uint's bag): u16 <-> u32
        let u16_off = b.off(21);
        let u32_off = b.off(22);
        b.put_word(u16_off, 3, caps::C3_ITEM_PREV, 22);
        b.put_word(u16_off, 3, caps::C3_ITEM_NEXT, 22);
        b.put_word(u32_off, 3, caps::C3_ITEM_PREV, 21);
        b.put_word(u32_off, 3, caps::C3_ITEM_NEXT, 21);

        // the save: the pairs name the tree
        bootstrap::setup(&mut b.band, b.frontier, WORLD_OFFSET).expect("setup builds the pairs");
        (b.band, b.frontier, 7)
    }

    #[test]
    fn lower_lays_the_subset_and_print_round_trips() {
        let (mut band, frontier, module_id) = build_lower_band();
        // THE LOWERING
        let made = flow::lower(&mut band, frontier, module_id, SUBSET).expect("the subset lowers");
        assert!(made.nobjects > 0);
        assert_eq!(made.refuse, 0);

        // the struct words: layout.width 10 (4+4+2)
        let impl_off = index::lookup(&band, made.struct_impl_id).expect("the struct Impl resolves");
        let width = core::word_get(
            &band[impl_off..],
            Word {
                caps_k: 5,
                bit: 0x04,
            },
        )
        .expect("layout.width reads");
        assert_eq!(width, 10);

        // THE PRINT + THE ROUND TRIP: print(O), lower it again on a
        // fresh band — the objects hold (count + the construct ids)
        let printed = flow::print(&band, module_id, 8192).expect("the subset prints");
        assert_eq!(printed.refuse, 0);
        let text = {
            let mut t = vec![0u8; 8192];
            let p = flow::print_into(&band, module_id, &mut t).expect("print_into answers");
            assert_eq!(p.text_len, printed.text_len);
            t.truncate(p.text_len);
            t
        };
        let (mut band2, frontier2, module_id2) = build_lower_band();
        let made2 =
            flow::lower(&mut band2, frontier2, module_id2, &text).expect("the printed text lowers");
        assert_eq!(
            made2.nobjects, made.nobjects,
            "lower(print(O)) == O: the object count holds"
        );
        assert_eq!(made2.doc_id, made.doc_id);
        assert_eq!(made2.struct_face_id, made.struct_face_id);
        assert_eq!(
            made2.first_fn_impl_id, made.first_fn_impl_id,
            "the def Impl id holds"
        );

        // IDEMPOTENCE: print(O2) == print(O1) as text, byte for byte
        let text2 = {
            let mut t = vec![0u8; 8192];
            let p = flow::print_into(&band2, module_id2, &mut t).expect("print 2 answers");
            t.truncate(p.text_len);
            t
        };
        assert_eq!(text2, text, "print(lower(print(O))) == print(O)");
    }

    #[test]
    fn the_swap_stream_runs_pure_band() {
        let (mut band, frontier, module_id) = build_lower_band();
        let made = flow::lower(&mut band, frontier, module_id, SUBSET).expect("the subset lowers");

        // A PACKET INSTANCE: a value object whose payload IS the
        // struct's layout (src, dst, length)
        let pkt_id = index::mint(&mut band).expect("the instance id mints");
        let mut payload = [0u8; 16];
        payload[0..4].copy_from_slice(&0x1111_1111u32.to_le_bytes());
        payload[4..8].copy_from_slice(&0x2222_2222u32.to_le_bytes());
        payload[8..10].copy_from_slice(&100u16.to_le_bytes());
        let mut spec = MakeSpec::default();
        word(&mut spec, 2, caps::C2_IDENTITY_ME, pkt_id);
        spec.payload = Some(payload.to_vec());
        spec.payload_long = true;
        let obj = core::make(&spec).expect("the instance makes");
        let (frontier, _pkt_off) =
            band::write(&mut band, made.frontier, &obj).expect("the instance lays");
        bootstrap::setup(&mut band, frontier, WORLD_OFFSET).expect("the instance resolves");

        // swap's stream: the first fn Impl's payload; the param
        // binding is a0 of the first call (words[3])
        let fn_off = index::lookup(&band, made.first_fn_impl_id).expect("the swap Impl resolves");
        let stream =
            core::bytes_get(&band[fn_off..], BytesWhich::Payload).expect("the stream reads");
        let words: Vec<u64> = stream.chunks_exact(8).map(le64).collect();
        let param_id = words[3];
        flow::value_word_write(&mut band, param_id, pkt_id).expect("the param binds");

        // THE RUN (run_of, answer_for None — round 15's pure-band
        // law): swap runs through the operator doors' binaries
        let ran = flow::run_of(
            &mut band,
            made.first_fn_impl_id,
            None,
            200,
            flow::ARCH_X86_64,
        )
        .expect("the pure-band swap stream runs");
        assert!(ran.ended, "the stream returns");

        // SWAP PROOF: src and dst traded places in the instance payload
        let pkt_off = index::lookup(&band, pkt_id).expect("the instance resolves");
        let inst =
            core::bytes_get(&band[pkt_off..], BytesWhich::Payload).expect("the instance reads");
        let src = u32::from_le_bytes(inst[0..4].try_into().unwrap());
        let dst = u32::from_le_bytes(inst[4..8].try_into().unwrap());
        assert_eq!(src, 0x2222_2222, "swap: src holds the old dst");
        assert_eq!(dst, 0x1111_1111, "swap: dst holds the old src");
    }

    #[test]
    fn two_lowerings_run_parallel_and_match_the_serial_answers() {
        // ROUND N1 — the reentrancy proof: two lowerings in
        // parallel threads over DIFFERENT texts, each on its own
        // band, the answers equal the serial lowerings (the rust
        // seat's mirror of tests/test_rxf_reentrant.py and
        // tests/rxf_c/reentrant.c — the locks came out with the
        // floor's statics)
        let a_text: &[u8] = SUBSET;
        let b_text: &[u8] = b"\"\"\"The parallel module.\"\"\"\n\nfrom pymergetic.rxf.types.uint import u32\n\nu32 LIMIT = 42\n\nstruct Frame:\n    \"\"\"One frame.\"\"\"\n    u32 tag\n\ndef u32 tag_of(Frame f) recursion none:\n    \"\"\"The frame's tag.\"\"\"\n    return f.tag\n";
        let want_a = {
            let (mut band, frontier, module_id) = build_lower_band();
            let made =
                flow::lower(&mut band, frontier, module_id, a_text).expect("A lowers serial");
            (band, made)
        };
        let want_b = {
            let (mut band, frontier, module_id) = build_lower_band();
            let made =
                flow::lower(&mut band, frontier, module_id, b_text).expect("B lowers serial");
            (band, made)
        };

        let a_text_owned = a_text.to_vec();
        let ha = std::thread::spawn(move || {
            let (mut band, frontier, module_id) = build_lower_band();
            let made = flow::lower(&mut band, frontier, module_id, &a_text_owned)
                .expect("A lowers parallel");
            (band, made)
        });
        let b_text_owned = b_text.to_vec();
        let hb = std::thread::spawn(move || {
            let (mut band, frontier, module_id) = build_lower_band();
            let made = flow::lower(&mut band, frontier, module_id, &b_text_owned)
                .expect("B lowers parallel");
            (band, made)
        });
        let got_a = ha.join().expect("thread A");
        let got_b = hb.join().expect("thread B");

        // the parallel answers are the serial answers: the same
        // objects laid (the deterministic id law holds per band)
        assert_eq!(
            got_a.1.nobjects, want_a.1.nobjects,
            "A lays the same objects"
        );
        assert_eq!(got_a.1.refuse, want_a.1.refuse);
        assert_eq!(got_a.1.struct_face_id, want_a.1.struct_face_id);
        assert_eq!(got_a.1.first_fn_impl_id, want_a.1.first_fn_impl_id);
        assert_eq!(
            got_b.1.nobjects, want_b.1.nobjects,
            "B lays the same objects"
        );
        assert_eq!(got_b.1.refuse, want_b.1.refuse);
        assert_eq!(got_b.1.struct_face_id, want_b.1.struct_face_id);
        assert_eq!(got_b.1.first_fn_impl_id, want_b.1.first_fn_impl_id);
        // and the bands agree (the layout is deterministic)
        assert_eq!(got_a.0, want_a.0, "A's band is byte-identical");
        assert_eq!(got_b.0, want_b.0, "B's band is byte-identical");
    }
}

/// THE LIVE BIND — a composed caller's call names the callee Face;
/// a later edition answers differently on the next call (the
/// stream bytes never change).
mod live_bind {
    use super::*;
    use band_builder::{arch_spec, root_spec};

    /// The wide-index root the flow tests lay.
    fn flow_band() -> (Vec<u8>, usize) {
        let mut b = Builder::new(8192);
        let mut root = root_spec(64, 7);
        root.type_face = Some(12);
        b.lay(&root);
        // S6: the named arch object — the save's setup resolves
        // the id to this object's NAME
        b.lay(&arch_spec(40, b"x86_64"));
        (b.band, b.frontier)
    }

    /// A value object + the save (the pairs must name it).
    fn make_value(band: &mut [u8], frontier: usize, v: u64) -> (flow::ValueMade, usize) {
        let made = flow::value_make(band, frontier, v).expect("the value lays");
        let size = core::measure(&band[made.off..]).expect("the value measures") as usize;
        let new_frontier = made.off + size;
        bootstrap::setup(band, new_frontier, WORLD_OFFSET).expect("the save names the value");
        (made, new_frontier)
    }

    /// A composed function + the save.
    fn compose_fn(
        band: &mut [u8],
        frontier: usize,
        name: &[u8],
        steps: &[u64],
    ) -> (flow::Composed, usize) {
        let made = flow::compose(band, frontier, name, steps).expect("the function lays");
        let size = core::measure(&band[made.impl_off..]).expect("the Impl measures") as usize;
        let new_frontier = made.impl_off + size;
        bootstrap::setup(band, new_frontier, WORLD_OFFSET).expect("the save names the function");
        (made, new_frontier)
    }

    #[test]
    fn a_later_edition_answers_differently() {
        let (mut band, mut frontier) = flow_band();

        // the argument and the answer objects
        let (n, front) = make_value(&mut band, frontier, 7);
        frontier = front;
        let (result, front) = make_value(&mut band, frontier, 0);
        frontier = front;

        // THE CALLEE, edition A: one slot call (target 100: +1)
        let callee_a: [u64; 6] = [0, 100, 1, n.id, result.id, 3];
        let (callee, front) = compose_fn(&mut band, frontier, b"bump", &callee_a);
        frontier = front;

        // THE CALLER: the call step names the CALLEE'S FACE id
        let caller_steps: [u64; 6] = [0, callee.face_id, 1, n.id, result.id, 3];
        let (caller, front) = compose_fn(&mut band, frontier, b"caller", &caller_steps);
        frontier = front;

        // the stand-in answers ONLY the slot target — the composed
        // target resolves live, inside the runner
        let mut answer_for = |target: u64, band_view: &[u8], args: &[u64]| {
            let w = flow::value_word(band_view, args[0]).expect("the argument resolves");
            match target {
                100 => w + 1,
                200 => w + 1000,
                _ => 0,
            }
        };

        // RUN 1: edition A answers n+1
        let ran = flow::run(&mut band, &caller_steps, Some(&mut answer_for), 100)
            .expect("run 1 finishes");
        assert!(ran.ended);
        assert_eq!(ran.steps_run, 4, "4 steps through two streams");
        let got = flow::value_word(&band, result.id).expect("the result resolves");
        assert_eq!(got, 8, "edition A answers n+1");

        // THE LATER EDITION: edition.make lays a second Impl whose
        // payload IS edition B's stream; the move swings current.
        // (edition.make/move are not wrapped this round — the TODO
        // list names the wrappers; the raw FFI carries the proof.)
        let callee_b: [u64; 6] = [0, 200, 1, n.id, result.id, 3];
        let mut extra_words = [0u64; 4];
        let mut made2 = unsafe {
            std::mem::zeroed::<pymergetic_rxf::rxf::ffi::pymergetic_rxf_intrinsic_edition_made_t>()
        };
        let rc = unsafe {
            pymergetic_rxf::rxf::ffi::pymergetic_rxf_intrinsic_edition_make(
                band.as_mut_ptr(),
                band.len(),
                &mut frontier,
                callee.face_id,
                extra_words.as_mut_ptr(),
                0,
                callee_b.as_ptr().cast(),
                callee_b.len() * 8,
                std::ptr::null(),
                0,
                &mut made2,
            )
        };
        assert_eq!(rc, 0, "edition: the second Impl lays");
        bootstrap::setup(&mut band, frontier, WORLD_OFFSET).expect("the new Impl resolves");
        let rc = unsafe {
            pymergetic_rxf::rxf::ffi::pymergetic_rxf_intrinsic_edition_move(
                band.as_mut_ptr(),
                band.len(),
                callee.face_id,
                made2.impl_id,
            )
        };
        assert_eq!(rc, 0, "move: current swings to edition B");

        // RUN 2: the SAME caller bytes answer through the new edition
        let mut answer_for2 = |target: u64, band_view: &[u8], args: &[u64]| {
            let w = flow::value_word(band_view, args[0]).expect("the argument resolves");
            match target {
                100 => w + 1,
                200 => w + 1000,
                _ => 0,
            }
        };
        let ran2 = flow::run(&mut band, &caller_steps, Some(&mut answer_for2), 100)
            .expect("run 2 finishes");
        assert!(ran2.ended);
        let got2 = flow::value_word(&band, result.id).expect("the result resolves");
        assert_eq!(got2, 1007, "edition B answers n+1000 — the bind follows");

        // THE STREAM BYTES NEVER CHANGED: the caller's Impl payload
        // still names the FACE
        let stream = core::bytes_get(&band[caller.impl_off..], BytesWhich::Payload)
            .expect("the stream reads");
        assert_eq!(
            le64(&stream[8..16]),
            callee.face_id,
            "the stream bytes never changed"
        );
    }

    #[test]
    fn the_dangling_target_refuses() {
        let (mut band, frontier) = flow_band();
        let (result, _frontier) = make_value(&mut band, frontier, 0);
        let dangling: [u64; 5] = [0, 9999, 0, result.id, 3];
        // answer_for None: pure composition — a dangling target refuses
        match flow::run(&mut band, &dangling, None, 10) {
            Ok(_) => panic!("the dangling target must refuse"),
            Err(BandError { door, .. }) => {
                assert_eq!(door, "pymergetic.rxf.intrinsic.flow.run");
            }
        }
    }
}

/// THE HOUSEKEEPING NACHZUG (round H1) — the wrapper families the
/// crate's TODO named, each proven by a couple of real calls.
mod housekeeping {
    use super::*;
    use band_builder::{arch_spec, root_spec};
    use pymergetic_rxf::rxf::intrinsic::{alloc, bootstrap, compiler, compress, edition, op, run};

    /// A plain root band: the reader sample's shape, saved.
    fn plain_band() -> (Vec<u8>, usize) {
        let mut b = Builder::new(8192);
        let root = root_spec(16, 7);
        b.lay(&root);
        // S6: the named arch object — the setup/compile resolve the
        // id to this object's NAME
        b.lay(&arch_spec(40, b"x86_64"));
        bootstrap::setup(&mut b.band, b.frontier, WORLD_OFFSET).expect("the save holds");
        (b.band, b.frontier)
    }

    #[test]
    fn the_operator_doors_answer_their_laws() {
        // the word doors: real operand values
        assert_eq!(op::word_add(3, 4), 7);
        assert_eq!(op::word_sub(10, 3), 7);
        assert_eq!(op::word_mul(6, 7), 42);
        assert_eq!(op::word_div(42, 7), 6);
        assert_eq!(op::word_mod(47, 5), 2);
        assert_eq!(op::word_lt(3, 9), 1);
        assert_eq!(op::word_gt(9, 3), 1);
        assert_eq!(op::word_le(8, 8), 1);
        assert_eq!(op::word_ge(8, 8), 1);
        assert_eq!(op::word_eq(4, 4), 1);
        assert_eq!(op::word_ne(4, 5), 1);
        assert_eq!(op::word_not(0), 1);
        assert_eq!(op::word_neg(5), u64::MAX - 4);
        // the field doors: a little-endian 3-byte field
        let at = [0x11u8, 0x22, 0x33, 0x44];
        assert_eq!(op::field_get(&at, 3), 0x332211);
        let mut into = [0u8; 4];
        // field.set answers the word AFTER the divide-down (v
        // emptied by width bytes of stores) — the C law
        assert_eq!(op::field_set(&mut into, 3, 0x332211), 0);
        assert_eq!(into, [0x11, 0x22, 0x33, 0]);
        // value.copy: the word itself
        assert_eq!(op::value_copy(42), 42);
        // the slot's spelling
        assert_eq!(op::name_of(0), Some("word_add"));
        assert_eq!(op::name_of(15), Some("value_copy"));
        assert_eq!(op::name_of(16), None);
    }

    #[test]
    fn the_compiler_doors_lex_parse_emit() {
        // LEX: the tokens of a tiny unit (the keywords carry
        // their kind — the lexer's law)
        let mut cursor = compiler::LexCursor::new(b"uint64_t f(uint64_t a) { return 42; }");
        let t1 = cursor.read().expect("token 1").expect("the first token");
        assert_eq!(
            (t1.kind, t1.text.as_str()),
            (compiler::TOKEN_KEYWORD, "uint64_t")
        );
        let mut count = 0usize;
        while cursor.read().expect("the lex walks").is_some() {
            count += 1;
        }
        assert!(count >= 8, "the tiny unit lexes to its tokens");

        // PARSE + EMIT: the door shape for x86_64 (a real binary)
        let fn_ = compiler::parse(b"uint64_t f(uint64_t a, uint64_t b) { return a + b; }")
            .expect("the unit parses");
        let emitted = compiler::emit(compiler::EMIT_TARGET_X86_64, &fn_, None, None, None)
            .expect("the unit emits");
        assert!(!emitted.code.is_empty());
        // the canonical a+b prologue: push rbp; mov rbp, rsp
        assert_eq!(&emitted.code[..3], &[0x55, 0x48, 0x89]);
        // a calling unit refuses without a bridge
        let calling = compiler::parse(b"uint64_t f(uint64_t a) { return g(a); }")
            .expect("the calling unit parses");
        assert!(compiler::emit(compiler::EMIT_TARGET_X86_64, &calling, None, None, None).is_err());
    }

    #[test]
    fn the_compiler_compile_lays_a_binary() {
        let (mut band, frontier) = plain_band();
        let (frontier, compiled) = compiler::compile(
            &mut band,
            frontier,
            40, // the seed's x86_64 word — the door resolves the NAME (S6)
            b"uint64_t f(uint64_t a) { return a + 1; }",
        )
        .expect("compile lays the Binary");
        assert!(compiled.binary_id != 0);
        assert!(compiled.code_len > 0);
        bootstrap::setup(&mut band, frontier, WORLD_OFFSET).expect("the save names it");
        // the Binary resolves through the index
        assert!(index::lookup(&band, compiled.binary_id).is_ok());
        // a bad arch refuses
        assert!(compiler::compile(&mut band, frontier, 99, b"uint64_t f() { return 0; }").is_err());
    }

    #[test]
    fn the_compress_doors_round_trip() {
        // a compressible range: the seal + the LZ4 block
        let mut src = Vec::new();
        for i in 0..200 {
            src.push((i % 7) as u8);
        }
        let packed = compress::pack(&src).expect("the range packs");
        assert_eq!(&packed[..4], &compress::SEAL.to_le_bytes());
        assert!(packed.len() < src.len(), "the pattern compresses");
        let back = compress::unpack(&packed, src.len()).expect("the sealed bytes unpack");
        assert_eq!(back, src, "pack/unpack answers the original range");
    }

    #[test]
    fn the_deflate_doors_round_trip() {
        // round K1: the second compression law — deflate a
        // match-rich range, inflate it back, and the stored
        // fallback holds on the incompressible case
        let text: Vec<u8> = b"the band is the law, the band is the answer; ".repeat(24);
        let stream = compress::deflate(&text).expect("the range deflates");
        assert!(stream.len() < text.len(), "a match-rich range shrinks");
        let back = compress::inflate(&stream, text.len()).expect("the stream inflates");
        assert_eq!(back, text, "deflate/inflate answers the original");

        // the subset text (a real floor source) round-trips too
        let stream = compress::deflate(SUBSET).expect("the subset deflates");
        let back = compress::inflate(&stream, SUBSET.len()).expect("it inflates");
        assert_eq!(back, SUBSET, "the subset round-trips");

        // the incompressible case: stored blocks, never a growth
        let mut flat = Vec::new();
        for i in 0..1000u32 {
            flat.push((i % 251) as u8);
        }
        let stored = compress::deflate(&flat).expect("the flat range deflates");
        assert!(stored.len() <= flat.len() + flat.len() / 65535 * 5 + 16);
        let back = compress::inflate(&stored, flat.len()).expect("the stored stream inflates");
        assert_eq!(back, flat, "the stored fallback round-trips");
    }

    #[test]
    fn two_deflates_run_parallel_and_match_the_serial_answers() {
        // ROUND N1 — the reentrancy proof: two compressions in
        // parallel threads over DIFFERENT texts, each through its
        // own context, byte-identical to the serial answers (the
        // C seat's mirror: tests/rxf_c/reentrant.c)
        let text_a: Vec<u8> = b"the band is the law, the band is the answer; ".repeat(64);
        // a second match-rich range of a different shape (the
        // import law keeps the test hermetic — no file reads)
        let mut text_b = Vec::new();
        for i in 0..4096u32 {
            text_b.push((i % 11) as u8);
            text_b.push((i % 3) as u8);
        }
        let want_a = compress::deflate(&text_a).expect("A deflates serial");
        let want_b = compress::deflate(&text_b).expect("B deflates serial");

        let a = text_a.clone();
        let ha = std::thread::spawn(move || compress::deflate(&a));
        let b = text_b.clone();
        let hb = std::thread::spawn(move || compress::deflate(&b));
        let got_a = ha.join().expect("thread A").expect("A deflates parallel");
        let got_b = hb.join().expect("thread B").expect("B deflates parallel");

        assert_eq!(got_a, want_a, "parallel A is byte-identical to serial");
        assert_eq!(got_b, want_b, "parallel B is byte-identical to serial");
        // and both streams open back to their sources
        let back = compress::inflate(&got_a, text_a.len()).expect("A inflates");
        assert_eq!(back, text_a);
        let back = compress::inflate(&got_b, text_b.len()).expect("B inflates");
        assert_eq!(back, text_b);
    }

    #[test]
    fn the_alloc_doors_place_and_reclaim() {
        // of: the weight ladder (the header snippet's law — round
        // S3: an object lands in the section of the NEXT HEAVIER
        // border, the border that opens it; of(200) = 208 stdlib;
        // round W1 joins the bootstrap border: of(230) = 240 —
        // the boot chain's section between root and core; round
        // S4 joins the closing border: of(0) = 0 — the floor, the
        // closing border names itself, opens no section; every
        // positive weight at or below temp's border lands in temp)
        assert_eq!(alloc::of(255), 255);
        assert_eq!(alloc::of(256), 255); // heavier than root is root's
        assert_eq!(alloc::of(250), 255); // between root and bootstrap: root's
        assert_eq!(alloc::of(240), 240); // the bootstrap border's own weight
        assert_eq!(alloc::of(230), 240); // round W1: bootstrap opens
        assert_eq!(alloc::of(225), 240);
        assert_eq!(alloc::of(224), 224); // the core border's own weight
        assert_eq!(alloc::of(200), 208); // the S3 anchors: stdlib opens
        assert_eq!(alloc::of(208), 208);
        assert_eq!(alloc::of(190), 192); // driver opens
        assert_eq!(alloc::of(180), 184); // os opens
        assert_eq!(alloc::of(150), 176); // original opens
        assert_eq!(alloc::of(100), 144); // state opens
        assert_eq!(alloc::of(81), 144);
        assert_eq!(alloc::of(80), 80); // the temp border's own weight
        assert_eq!(alloc::of(50), 80); // a positive weight below temp lands in temp
        assert_eq!(alloc::of(1), 80); // never behind the closing border
        assert_eq!(alloc::of(0), 0); // round S4: the closing border names itself — the floor

        let (mut band, frontier) = plain_band();
        // make: a hole search over the range behind the frontier
        let place = alloc::make(&band, 0, frontier, 16).expect("the first fit answers");
        assert_eq!(place, frontier, "an empty range ends at its frontier");

        // a live object through the doors: lay a value, free it
        // (value.make mints its own id — the pair the save names)
        let made = flow::value_make(&mut band, frontier, 5).expect("the value lays");
        let size = core::measure(&band[made.off..]).expect("the value measures") as usize;
        bootstrap::setup(&mut band, made.off + size, WORLD_OFFSET).expect("the save names it");
        let off = alloc::free(&mut band, made.id).expect("the id resolves");
        assert_eq!(off, made.off);
        // a missing id refuses
        assert!(alloc::free(&mut band, 9999).is_err());
    }

    #[test]
    fn the_run_doors_park_and_resume() {
        // the run family needs a live Impl: the live-bind band's
        // law — the save after each object, the pairs name what
        // the next door looks up.
        let mut b = Builder::new(8192);
        let mut root = root_spec(64, 7);
        root.type_face = Some(12);
        b.lay(&root);
        // S6: the named arch object — the save's setup resolves
        // the id to this object's NAME
        b.lay(&arch_spec(40, b"x86_64"));
        let mut band = b.band;
        let mut frontier = b.frontier;
        let n = flow::value_make(&mut band, frontier, 7).expect("the value lays");
        frontier = n.off + core::measure(&band[n.off..]).expect("the value measures") as usize;
        bootstrap::setup(&mut band, frontier, WORLD_OFFSET).expect("the save names the value");
        // a composed Impl to run against (its id names the run)
        let steps: [u64; 6] = [0, 100, 1, n.id, 0, 3];
        let callee = flow::compose(&mut band, frontier, b"bump", &steps).expect("the fn lays");
        frontier = callee.impl_off
            + core::measure(&band[callee.impl_off..]).expect("the Impl measures") as usize;
        bootstrap::setup(&mut band, frontier, WORLD_OFFSET).expect("the save names the function");

        // MAKE: a run of the composed Impl
        let (_frontier, made) =
            run::make(&mut band, frontier, callee.impl_id, 128).expect("the run makes");
        let frontier = _frontier;
        // the continuation word's PLACE: the payload offset the
        // run's own layout answers (stack_off == continuation_off,
        // the word at the payload start — types/run.h)
        assert_eq!(made.continuation_off, made.stack_off);

        // GROW: the stack doubles, the id keeps. grow lays the new
        // run at the frontier but keeps the OLD pair (the index
        // still names the old place — the docs' law: the old
        // bytes are the allocation's business); park/resume walk
        // through lookup, so they see the OLD run. Prove grow's
        // answer, then park/resume on the OLD run's own binary
        // id (0: the pin target of this proof).
        let (frontier, grown) =
            run::grow(&mut band, frontier, made.run_id, 256).expect("the run grows");
        assert_eq!(grown.run_id, made.run_id, "the grown run keeps the id");
        assert!(
            grown.run_off > made.run_off,
            "the grown run lands on fresh space"
        );

        // PARK + RESUME on the run the INDEX names (the old
        // place — grow kept the pair). The law of use.md: a pin
        // that is not there is not unpinned — park drops an
        // in-flight pin, so the honest proof pins FIRST. The pin
        // target must carry a use.count word: compose's Impl
        // lays none, but an edition.make Impl takes it as an
        // extra word — lay edition B of the callee (the same law
        // the living_band proof follows) and pin THAT. Grow
        // moved the frontier; edition B lays there.
        let callee_b: [u64; 6] = [0, 100, 1, n.id, 0, 3];
        let callee_b_bytes: Vec<u8> = callee_b.iter().flat_map(|w| w.to_le_bytes()).collect();
        let extra = [edition::ExtraWord {
            caps_k: 7,
            bit: caps::C7_USE_COUNT,
            value: 0,
        }];
        let (_frontier, ed2) = edition::make(
            &mut band,
            frontier,
            callee.face_id,
            &extra,
            Some(&callee_b_bytes),
            None,
        )
        .expect("edition B lays (the pin target)");

        let _pin = core::call_pin(&mut band, ed2.impl_id).expect("the call pins its binary");
        let count = run::park(&mut band, made.run_id, ed2.impl_id, 16).expect("the run parks");
        assert_eq!(count, 0, "park drops the in-flight pin");
        let (cont, count) =
            run::resume(&mut band, made.run_id, ed2.impl_id).expect("the run resumes");
        assert_eq!(cont, 16, "the continuation answers what park wrote");
        assert_eq!(count, 1, "resume's pin rises");

        // RELEASE: the offset answers (the index's place)
        let off = run::release(&mut band, made.run_id).expect("the run releases");
        assert_eq!(off, made.run_off);
        // a missing run refuses
        assert!(run::release(&mut band, 9999).is_err());
    }

    #[test]
    fn the_edition_doors_make_move_release() {
        // the live-bind shape through the SAFE wrappers (the raw
        // FFI proof moves up a layer — H1's law). The save after
        // each object is the live-bind test's own law: the pairs
        // must name what the next door looks up.
        let mut b = Builder::new(8192);
        let mut root = root_spec(64, 7);
        root.type_face = Some(12);
        b.lay(&root);
        // S6: the named arch object — the save's setup resolves
        // the id to this object's NAME
        b.lay(&arch_spec(40, b"x86_64"));
        let mut band = b.band;
        let mut frontier = b.frontier;
        let n = flow::value_make(&mut band, frontier, 7).expect("the value lays");
        frontier = n.off + core::measure(&band[n.off..]).expect("the value measures") as usize;
        bootstrap::setup(&mut band, frontier, WORLD_OFFSET).expect("the save names the value");
        let callee_a: [u64; 6] = [0, 100, 1, n.id, 0, 3];
        let callee = flow::compose(&mut band, frontier, b"bump", &callee_a).expect("the fn lays");
        frontier = callee.impl_off
            + core::measure(&band[callee.impl_off..]).expect("the Impl measures") as usize;
        bootstrap::setup(&mut band, frontier, WORLD_OFFSET).expect("the save names the function");

        // MAKE: a second edition of the callee Face (a new stream)
        let callee_b: [u64; 6] = [0, 200, 1, n.id, 0, 3];
        let callee_b_bytes: Vec<u8> = callee_b.iter().flat_map(|w| w.to_le_bytes()).collect();
        let (frontier, made2) = edition::make(
            &mut band,
            frontier,
            callee.face_id,
            &[],
            Some(&callee_b_bytes),
            None,
        )
        .expect("the second edition lays");
        assert_ne!(made2.impl_id, callee.impl_id);
        bootstrap::setup(&mut band, frontier, WORLD_OFFSET).expect("the save names it");

        // MOVE: current swings to edition B
        edition::move_(&mut band, callee.face_id, made2.impl_id).expect("current moves");
        // a move at an Impl of another Face refuses
        assert!(edition::move_(&mut band, callee.face_id, callee.face_id).is_err());

        // RELEASE: the first edition unhooks (not current, no
        // readers — edition.make lays the reverse word: 0).
        // NOTE: compose's Impl predates the ring round and
        // carries no reverse word; the E2 Impl (edition.make's
        // own) does — release proves on IT after current moves.
        edition::move_(&mut band, callee.face_id, made2.impl_id).expect("current moved first");
        assert!(
            edition::release(&mut band, made2.impl_id).is_err(),
            "the CURRENT edition never unhooks"
        );
        // the first edition (compose's Impl) has no reverse word:
        // release refuses it honestly (the law's shape)
        assert!(edition::release(&mut band, callee.impl_id).is_err());
    }

    #[test]
    fn the_bootstrap_image_doors_pack_and_scan() {
        let (band, _frontier) = plain_band();
        // PACK: a fake seat of 16 bytes in front
        let seat: &[u8] = &[0xAAu8; 16];
        let mut image = vec![0u8; seat.len() + band.len()];
        image[..seat.len()].copy_from_slice(seat);
        let band_off = bootstrap::pack(&mut image, seat.len(), &band).expect("the image packs");
        assert_eq!(band_off, seat.len());

        // SEAT_SCAN finds the band (the magic walk)
        let found = bootstrap::seat_scan(&image).expect("the scan finds the band");
        assert_eq!(found, band_off);

        // UNPACK answers the same world words the band open does
        let unpacked = bootstrap::unpack(&image).expect("the image unpacks");
        assert_eq!(unpacked.band_off, band_off);
        assert_eq!(unpacked.opened.world_offset, WORLD_OFFSET);
        // an image without a band refuses
        let junk = vec![0u8; 64];
        assert!(bootstrap::seat_scan(&junk).is_err());
    }

    #[test]
    fn the_core_bind_doors_pin_and_unpin() {
        // call_live/pin/unpin over the lower band's operator door
        let mut b = Builder::new(32768);
        // mint 100: the door family mints above the laid ids (the
        // arch object's 40 included — the save's uniqueness law)
        b.lay(&root_spec(256, 100));
        // S6: the named arch object — the save's setup resolves
        // the id to this object's NAME
        b.lay(&arch_spec(40, b"x86_64"));
        b.lay(&band_builder::module_spec(1, b"pymergetic", 0, 2, 1));
        b.lay(&band_builder::module_spec(2, b"rxf", 1, 3, 1));
        b.lay(&band_builder::module_spec(3, b"intrinsic", 2, 9, 1));
        b.lay(&band_builder::module_spec(9, b"op", 3, 0, 0));
        // one operator door: word_add
        let ids = band_builder::mint_family(&mut b.band);
        b.lay(&band_builder::face_spec(
            ids.face_id,
            b"word_add",
            9,
            ids.impl_id,
        ));
        b.ring_into(9, ids.face_id);
        let mut ispec = band_builder::impl_spec(ids.impl_id, ids.face_id, ids.face_id);
        ispec
            .words
            .retain(|w| !(w.caps_k == 3 && w.bit == caps::C3_LINK_PARENT));
        word(&mut ispec, 3, caps::C3_LINK_PARENT, ids.face_id);
        word(&mut ispec, 7, caps::C7_BINARY_COUNT, 1);
        let mut pairs = Vec::new();
        pairs.extend_from_slice(&flow::ARCH_X86_64.to_le_bytes());
        pairs.extend_from_slice(&ids.bin_id.to_le_bytes());
        ispec.pairs = Some(pairs);
        b.lay(&ispec);
        let mut bspec = MakeSpec::default();
        word(&mut bspec, 2, caps::C2_IDENTITY_ME, ids.bin_id);
        word(&mut bspec, 7, caps::C7_BINARY_ARCH, flow::ARCH_X86_64);
        word(&mut bspec, 7, caps::C7_BINARY_ENTRY, 0);
        word(&mut bspec, 7, caps::C7_USE_COUNT, 0);
        word(&mut bspec, 7, caps::C7_EDITION_BIND, ids.impl_id);
        bspec.payload = Some(b"stub".to_vec());
        bspec.payload_long = true;
        b.lay(&bspec);
        bootstrap::setup(&mut b.band, b.frontier, WORLD_OFFSET).expect("the save holds");
        let band = b.band;

        // CALL_LIVE: the path resolves the Face, current names the Impl
        let bind = core::call_live(
            &band,
            b"pymergetic.rxf.intrinsic.op.word_add",
            flow::ARCH_X86_64,
        )
        .expect("the bind resolves");
        assert_eq!(bind.impl_id, ids.impl_id);
        assert_eq!(bind.binary_id, ids.bin_id);
        // a wrong arch refuses (no pair for it on the Impl)
        assert!(core::call_live(&band, b"pymergetic.rxf.intrinsic.op.word_add", 41).is_err());

        // PIN/UNPIN: the use count moves 0 -> 1 -> 0
        let mut band = band;
        assert_eq!(core::call_pin(&mut band, ids.bin_id).expect("pin"), 1);
        assert_eq!(core::call_unpin(&mut band, ids.bin_id).expect("unpin"), 0);
        // a missing binary refuses
        assert!(core::call_pin(&mut band, 9999).is_err());
    }

    #[test]
    fn the_index_doors_next_build_drop() {
        let (mut band, frontier) = plain_band();
        // NEXT: the mint peek — answers without taking
        let next_id = index::next(&band).expect("the peek answers");
        assert_eq!(next_id, 7, "the root's mint word names 7");
        let minted = index::mint(&mut band).expect("the mint takes");
        assert_eq!(minted, next_id, "mint takes what next peeked");
        let after = index::next(&band).expect("the peek answers again");
        assert_eq!(after, next_id + 1, "the mint moved the frontier");

        // BUILD_COLLECT: the walk's pairs in rising id order. The
        // plain band holds TWO objects (the root, identity.me 0,
        // and the named arch object id 40 — S6: the band carries
        // it for the emit's name resolution); mint above took an
        // id but laid no object. The save law: pairs name what
        // stands, not what minted.
        let (pairs, built) =
            index::build_collect(&band[..frontier], 16).expect("the walk collects");
        assert!(built.consistent, "the minted ids rise strictly");
        assert_eq!(built.count as usize, pairs.len());
        assert_eq!(built.count, 2, "the root and the named arch stand");
        assert_eq!(pairs[0].0, 0, "the root's pair");
        assert_eq!(pairs[1].0, 40, "the arch object's pair (S6)");

        // DROP: the root (the first table) never drops; a place
        // outside the band refuses too
        assert!(index::drop(&mut band, 0).is_err());
    }
}
