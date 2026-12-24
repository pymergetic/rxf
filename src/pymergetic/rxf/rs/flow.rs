//! The flow doors (lower, print, run, run_of, value, compose,
//! promote) — the tour the rust seat proves: .rx text onto the
//! band, back to text, the pure-band run through the operator
//! doors, and the tier's promotion driver.

use super::{BandError, BandResult, Door, refused};
use crate::rxf::ffi;
use std::ffi::{c_uint, c_void};

const LOWER: Door = "pymergetic.rxf.intrinsic.flow.lower";
const PRINT: Door = "pymergetic.rxf.intrinsic.flow.print";
const PROMOTE: Door = "pymergetic.rxf.intrinsic.flow.promote";
const RUN: Door = "pymergetic.rxf.intrinsic.flow.run";
const RUN_ARCH: Door = "pymergetic.rxf.intrinsic.flow.run_arch";
const RUN_OF: Door = "pymergetic.rxf.intrinsic.flow.run_of";
const STEP: Door = "pymergetic.rxf.intrinsic.flow.step";
const VALUE_MAKE: Door = "pymergetic.rxf.intrinsic.flow.value";
const VALUE_WORD: Door = "pymergetic.rxf.intrinsic.flow.value_word";
const COMPOSE: Door = "pymergetic.rxf.intrinsic.flow.compose";

/// The answer of a lowering: the ids the door laid.
#[derive(Debug, Clone, Copy)]
pub struct Lowered {
    /// How many objects the lowering laid.
    pub nobjects: u64,
    /// The refusal word (0: lowered; else the construct word).
    pub refuse: u64,
    /// The module docstring object (0 when the text has none).
    pub doc_id: u64,
    /// The struct Face (0 when the text has none).
    pub struct_face_id: u64,
    /// The struct Impl.
    pub struct_impl_id: u64,
    /// The first function Face (0 when none).
    pub first_fn_face_id: u64,
    /// The first function Impl.
    pub first_fn_impl_id: u64,
    /// The band frontier after laying.
    pub frontier: usize,
}

/// The answer of a print: the text length (the text rides the
/// caller's buffer).
#[derive(Debug, Clone, Copy)]
pub struct Printed {
    /// The refusal word (0: printed; else shape/stream/room).
    pub refuse: u64,
    /// How many bytes the text holds.
    pub text_len: usize,
}

/// The answer of a run: how many steps ran and what landed.
#[derive(Debug, Clone, Copy)]
pub struct Ran {
    /// How many steps executed.
    pub steps_run: usize,
    /// 1 when the stream returned.
    pub ended: bool,
    /// The last result word that landed.
    pub last_word: u64,
}

/// The arch ids — the SEED band's own words (round S6: the emit
/// reads the NAME, the id is a seed-build detail; the band-side
/// doors resolve the id to its object's identity.name). 40 is
/// x86_64, 41 aarch64, 42 wasm32 (code.md — Compiler: the seed's
/// words).
pub const ARCH_X86_64: u64 = 40;
/// The aarch64 arch id (41, the seed's word).
pub const ARCH_AARCH64: u64 = 41;
/// The wasm32 arch id (42, the seed's word).
pub const ARCH_WASM32: u64 = 42;

/// Lower the .rx text onto the band: the objects land under the
/// module the caller names.
pub fn lower(band: &mut [u8], frontier: usize, module_id: u64, text: &[u8]) -> BandResult<Lowered> {
    let mut front = frontier;
    let mut out = unsafe { std::mem::zeroed::<ffi::pymergetic_rxf_intrinsic_flow_lowered_t>() };
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_flow_lower(
            band.as_mut_ptr(),
            band.len(),
            &mut front,
            module_id,
            text.as_ptr(),
            text.len(),
            &mut out,
        )
    };
    if rc != 0 {
        return refused(LOWER, 0);
    }
    if out.refuse != 0 {
        return Err(BandError {
            door: LOWER,
            word: out.refuse,
        });
    }
    Ok(Lowered {
        nobjects: out.nobjects,
        refuse: out.refuse,
        doc_id: out.doc_id,
        struct_face_id: out.struct_face_id,
        struct_impl_id: out.struct_impl_id,
        first_fn_face_id: out.first_fn_face_id,
        first_fn_impl_id: out.first_fn_impl_id,
        frontier: out.frontier,
    })
}

/// Print the module's laid objects back to .rx text (the canonical
/// form). `room` names the text buffer's size; the door writes
/// what fits and refuses with ROOM when it does not.
pub fn print(band: &[u8], module_id: u64, room: usize) -> BandResult<Printed> {
    let mut text = vec![0u8; room];
    let mut out = unsafe { std::mem::zeroed::<ffi::pymergetic_rxf_intrinsic_flow_printed_t>() };
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_flow_print(
            band.as_ptr(),
            band.len(),
            module_id,
            text.as_mut_ptr(),
            room,
            &mut out,
        )
    };
    if rc != 0 {
        return refused(PRINT, 0);
    }
    if out.refuse != 0 {
        return Err(BandError {
            door: PRINT,
            word: out.refuse,
        });
    }
    Ok(Printed {
        refuse: out.refuse,
        text_len: out.text_len,
    })
}

/// Print into a caller-owned buffer (the streaming law): the
/// text lands in `out_text`, the answer says how many bytes.
pub fn print_into(band: &[u8], module_id: u64, out_text: &mut [u8]) -> BandResult<Printed> {
    let mut out = unsafe { std::mem::zeroed::<ffi::pymergetic_rxf_intrinsic_flow_printed_t>() };
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_flow_print(
            band.as_ptr(),
            band.len(),
            module_id,
            out_text.as_mut_ptr(),
            out_text.len(),
            &mut out,
        )
    };
    if rc != 0 {
        return refused(PRINT, 0);
    }
    if out.refuse != 0 {
        return Err(BandError {
            door: PRINT,
            word: out.refuse,
        });
    }
    Ok(Printed {
        refuse: out.refuse,
        text_len: out.text_len,
    })
}

/// The stand-in a run falls back to for targets that resolve
/// neither live nor through the alias table. The band rides the
/// call as a read view — the same C contract the other seats'
/// answer_for callbacks use (flow_live.c reads the argument
/// words while the runner holds the band): the closure reads the
/// band the runner may be writing; a closure that writes must go
/// through the door signatures it owns. `None` names a pure
/// composition: an unresolved target refuses the run.
pub type AnswerFor<'a> = dyn FnMut(u64, &[u8], &[u64]) -> u64 + 'a;

/// The boxed stand-in spelling (clippy's type_complexity factoring).
pub type AnswerForBox<'a> = Option<&'a mut AnswerFor<'a>>;

struct AnswerCtx<'a, 'b> {
    answer_for: Option<&'b mut AnswerFor<'a>>,
    band: *const u8,
    band_len: usize,
}

/// Trampoline: the C callback back into the Rust closure.
unsafe extern "C" fn answer_trampoline(
    target: u64,
    args: *const u64,
    argc: c_uint,
    ctx_v: *mut c_void,
) -> u64 {
    // SAFETY: the runner calls the trampoline synchronously; the
    // ctx pointer is the AnswerCtx the run_* wrapper pinned on
    // its own stack. The band view rebuilds from the same pointer
    // the C door holds — the documented aliasing of the house
    // callback contract.
    let ctx = unsafe { &mut *(ctx_v as *mut AnswerCtx) };
    let args = if argc == 0 || args.is_null() {
        &[][..]
    } else {
        unsafe { std::slice::from_raw_parts(args, argc as usize) }
    };
    let band = unsafe { std::slice::from_raw_parts(ctx.band, ctx.band_len) };
    match ctx.answer_for.as_mut() {
        Some(f) => f(target, band, args),
        None => 0,
    }
}

/// Run the stream from pc 0 — the runner loop. The bind law: a
/// target that resolves as a composed Face runs through the band;
/// a slot the alias table carries runs through the door's binary;
/// anything else falls to `answer_for`.
pub fn run(
    band: &mut [u8],
    steps: &[u64],
    answer_for: AnswerForBox<'_>,
    max_steps: usize,
) -> BandResult<Ran> {
    let mut ctx = AnswerCtx {
        answer_for,
        band: band.as_ptr(),
        band_len: band.len(),
    };
    // the C law (run.h): answer_for NULL names a pure composition —
    // an unresolved target refuses the run. Only a real stand-in
    // rides the trampoline.
    let cb = if ctx.answer_for.is_some() {
        Some(answer_trampoline as unsafe extern "C" fn(u64, *const u64, c_uint, *mut c_void) -> u64)
    } else {
        None
    };
    let mut out = unsafe { std::mem::zeroed::<ffi::pymergetic_rxf_intrinsic_flow_ran_t>() };
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_flow_run(
            band.as_mut_ptr(),
            band.len(),
            steps.as_ptr(),
            steps.len(),
            cb,
            (&mut ctx as *mut AnswerCtx).cast::<c_void>(),
            max_steps,
            &mut out,
        )
    };
    if rc != 0 {
        return refused(RUN, 0);
    }
    Ok(ran_of_raw(out))
}

/// Run a lowered function FROM THE BAND (round 15's law): the
/// Impl's payload IS the stream, its alias pairs ARE the table —
/// the slot calls resolve through the operator doors' binaries,
/// no stand-in anywhere. `answer_for: None` proves pure-band runs.
pub fn run_of(
    band: &mut [u8],
    impl_id: u64,
    answer_for: AnswerForBox<'_>,
    max_steps: usize,
    arch_id: u64,
) -> BandResult<Ran> {
    let mut ctx = AnswerCtx {
        answer_for,
        band: band.as_ptr(),
        band_len: band.len(),
    };
    let cb = if ctx.answer_for.is_some() {
        Some(answer_trampoline as unsafe extern "C" fn(u64, *const u64, c_uint, *mut c_void) -> u64)
    } else {
        None
    };
    let mut out = unsafe { std::mem::zeroed::<ffi::pymergetic_rxf_intrinsic_flow_ran_t>() };
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_flow_run_of(
            band.as_mut_ptr(),
            band.len(),
            impl_id,
            cb,
            (&mut ctx as *mut AnswerCtx).cast::<c_void>(),
            max_steps,
            arch_id,
            &mut out,
        )
    };
    if rc != 0 {
        return refused(RUN_OF, 0);
    }
    Ok(ran_of_raw(out))
}

fn ran_of_raw(out: ffi::pymergetic_rxf_intrinsic_flow_ran_t) -> Ran {
    Ran {
        steps_run: out.steps_run,
        ended: out.ended != 0,
        last_word: out.last_word,
    }
}

/// Run the stream for a NAMED ARCH — the operator-door bind of
/// the run law: the slot targets call their door's binary for
/// `arch_id`. Same law, same answers, same refusals as `run`.
pub fn run_arch(
    band: &mut [u8],
    steps: &[u64],
    answer_for: AnswerForBox<'_>,
    max_steps: usize,
    arch_id: u64,
) -> BandResult<Ran> {
    let mut ctx = AnswerCtx {
        answer_for,
        band: band.as_ptr(),
        band_len: band.len(),
    };
    let cb = if ctx.answer_for.is_some() {
        Some(answer_trampoline as unsafe extern "C" fn(u64, *const u64, c_uint, *mut c_void) -> u64)
    } else {
        None
    };
    let mut out = unsafe { std::mem::zeroed::<ffi::pymergetic_rxf_intrinsic_flow_ran_t>() };
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_flow_run_arch(
            band.as_mut_ptr(),
            band.len(),
            steps.as_ptr(),
            steps.len(),
            cb,
            (&mut ctx as *mut AnswerCtx).cast::<c_void>(),
            max_steps,
            arch_id,
            &mut out,
        )
    };
    if rc != 0 {
        return refused(RUN_ARCH, 0);
    }
    Ok(ran_of_raw(out))
}

/// The answer of one step (step.h's `stepped_t`): where the pc
/// stands, whether the stream ended, the CALL result word.
#[derive(Debug, Clone, Copy)]
pub struct Stepped {
    /// The next pc (in words); == end after a return.
    pub pc: usize,
    /// 1 when the step was a return (the stream ended).
    pub ended: bool,
    /// CALL: the answer that landed in the result object.
    pub result: u64,
}

/// Execute one step of the stream at pc (a word index into the
/// Impl's payload): CALL, BRANCH, JUMP or RETURN. `value_off`
/// answers a value object's payload word place through the band
/// walk — pass the band and the step's id words resolve.
pub fn step(band: &mut [u8], steps: &[u64], pc: usize, answer: u64) -> BandResult<Stepped> {
    let mut out = unsafe { std::mem::zeroed::<ffi::pymergetic_rxf_intrinsic_flow_stepped_t>() };
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_flow_step(
            band.as_mut_ptr(),
            band.len(),
            steps.as_ptr(),
            steps.len(),
            pc,
            answer,
            &mut out,
        )
    };
    if rc != 0 {
        return refused(STEP, 0);
    }
    Ok(Stepped {
        pc: out.pc,
        ended: out.ended != 0,
        result: out.result,
    })
}

/// The answer of value.make: where the value landed.
#[derive(Debug, Clone, Copy)]
pub struct ValueMade {
    /// The minted id.
    pub id: u64,
    /// The band offset.
    pub off: usize,
}

/// Make a value object: mint the id, lay identity.me + the u64 as
/// the one-word payload on fresh space.
pub fn value_make(band: &mut [u8], frontier: usize, v: u64) -> BandResult<ValueMade> {
    let mut front = frontier;
    let mut out = unsafe { std::mem::zeroed::<ffi::pymergetic_rxf_intrinsic_flow_value_made_t>() };
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_flow_value_make(
            band.as_mut_ptr(),
            band.len(),
            &mut front,
            v,
            &mut out,
        )
    };
    if rc != 0 {
        return refused(VALUE_MAKE, 0);
    }
    Ok(ValueMade {
        id: out.id,
        off: out.off,
    })
}

/// Read one payload word of the value object the id names.
///
/// The C header's `pymergetic_rxf_intrinsic_flow_value_word` is a
/// static-inline helper (compiled into every C unit that needs
/// it — no symbol to link); the rust seat reaches the same answer
/// through the DOORS: lookup resolves the id, bytes_get reads the
/// payload range, the word is its first 8 bytes.
pub fn value_word(band: &[u8], id: u64) -> BandResult<u64> {
    let off = super::index::lookup(band, id)?;
    let payload = super::core::bytes_get(&band[off..], super::BytesWhich::Payload)?;
    if payload.len() < 8 {
        return refused(VALUE_WORD, 0); // a value object holds one word
    }
    let mut buf = [0u8; 8];
    buf.copy_from_slice(&payload[..8]);
    Ok(u64::from_le_bytes(buf))
}

/// Write one payload word into the value object the id names.
pub fn value_word_write(band: &mut [u8], id: u64, v: u64) -> BandResult<()> {
    let off = super::index::lookup(band, id)?;
    super::core::bytes_set(
        &mut band[off..],
        super::BytesWhich::Payload,
        &v.to_le_bytes(),
    )
}

/// The answer of compose.make: the Face and the Impl.
#[derive(Debug, Clone, Copy)]
pub struct Composed {
    /// The Face's id.
    pub face_id: u64,
    /// Where the Face landed.
    pub face_off: usize,
    /// The Impl's id.
    pub impl_id: u64,
    /// Where the Impl landed.
    pub impl_off: usize,
}

/// The answer of a promotion (round T1): the pieces the driver
/// laid — the new native Impl and its Binary.
#[derive(Debug, Clone, Copy)]
pub struct Promoted {
    /// The new native Impl's id.
    pub impl_id: u64,
    /// Where it landed.
    pub impl_off: usize,
    /// The Binary the emit produced.
    pub binary_id: u64,
    /// Where the Binary landed.
    pub binary_off: usize,
    /// The band's frontier after the lay.
    pub frontier: usize,
}

/// THE TIER'S PROMOTION DRIVER (round T1 — flow.md — The tier):
/// a HOT composed Face (code.use.count >= the threshold, a
/// step-stream payload, no binary yet, tier 0) emits its stream
/// to x86_64 machine code, lays the Binary, edition.makes a new
/// Impl carrying the binary pair + tier.code.word 1, and moves
/// version.face.current — the next run enters the promoted body.
pub fn promote(
    band: &mut [u8],
    frontier: usize,
    face_id: u64,
    arch_id: u64,
) -> BandResult<Promoted> {
    let mut front = frontier;
    let mut out = unsafe { std::mem::zeroed::<ffi::pymergetic_rxf_intrinsic_flow_promoted_t>() };
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_flow_promote(
            band.as_mut_ptr(),
            band.len(),
            &mut front,
            face_id,
            arch_id,
            &mut out,
        )
    };
    if rc != 0 {
        return refused(PROMOTE, 0);
    }
    Ok(Promoted {
        impl_id: out.impl_id,
        impl_off: out.impl_off,
        binary_id: out.binary_id,
        binary_off: out.binary_off,
        frontier: out.frontier,
    })
}

/// Lay a composed function: a Face (the name bytes) and its first
/// Impl, the step stream as the Impl's payload.
pub fn compose(
    band: &mut [u8],
    frontier: usize,
    name: &[u8],
    steps: &[u64],
) -> BandResult<Composed> {
    let mut front = frontier;
    let mut out = unsafe { std::mem::zeroed::<ffi::pymergetic_rxf_intrinsic_flow_composed_t>() };
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_flow_compose_make(
            band.as_mut_ptr(),
            band.len(),
            &mut front,
            name.as_ptr(),
            name.len(),
            steps.as_ptr(),
            steps.len(),
            &mut out,
        )
    };
    if rc != 0 {
        return refused(COMPOSE, 0);
    }
    Ok(Composed {
        face_id: out.face_id,
        face_off: out.face_off,
        impl_id: out.impl_id,
        impl_off: out.impl_off,
    })
}
