//! The run doors (make, grow, park, resume, release) — the async
//! runner's persistent run objects.

use super::{BandResult, Door, refused};
use crate::rxf::ffi;

const MAKE: Door = "pymergetic.rxf.intrinsic.run.make";
const GROW: Door = "pymergetic.rxf.intrinsic.run.grow";
const PARK: Door = "pymergetic.rxf.intrinsic.run.park";
const RESUME: Door = "pymergetic.rxf.intrinsic.run.resume";
const RELEASE: Door = "pymergetic.rxf.intrinsic.run.release";

/// The answer of run.make/grow: where the run landed, its id,
/// the stack place and the continuation word's place.
#[derive(Debug, Clone, Copy)]
pub struct RunMade {
    /// Where band.write laid the run.
    pub run_off: usize,
    /// The id minted for it.
    pub run_id: u64,
    /// The payload offset: the machine stack.
    pub stack_off: usize,
    /// The continuation word's place in the payload.
    pub continuation_off: usize,
}

fn made_of_raw(raw: ffi::pymergetic_rxf_intrinsic_run_made_t) -> RunMade {
    RunMade {
        run_off: raw.run_off,
        run_id: raw.run_id,
        stack_off: raw.stack_off,
        continuation_off: raw.continuation_off,
    }
}

/// Create a run of the Impl (its binary runs on this stack): mint
/// the id, lay the object, zero the continuation word.
pub fn make(
    band: &mut [u8],
    frontier: usize,
    impl_id: u64,
    stack_bytes: usize,
) -> BandResult<(usize, RunMade)> {
    let mut front = frontier;
    let mut out = unsafe { std::mem::zeroed::<ffi::pymergetic_rxf_intrinsic_run_made_t>() };
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_run_make(
            band.as_mut_ptr(),
            band.len(),
            &mut front,
            impl_id,
            stack_bytes,
            &mut out,
        )
    };
    if rc != 0 {
        return refused(MAKE, 0);
    }
    Ok((front, made_of_raw(out)))
}

/// Grow the run (by id): a new run with `stack_bytes` room, the
/// live frames copied, the id kept.
pub fn grow(
    band: &mut [u8],
    frontier: usize,
    run_id: u64,
    stack_bytes: usize,
) -> BandResult<(usize, RunMade)> {
    let mut front = frontier;
    let mut out = unsafe { std::mem::zeroed::<ffi::pymergetic_rxf_intrinsic_run_made_t>() };
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_run_grow(
            band.as_mut_ptr(),
            band.len(),
            &mut front,
            run_id,
            stack_bytes,
            &mut out,
        )
    };
    if rc != 0 {
        return refused(GROW, 0);
    }
    Ok((front, made_of_raw(out)))
}

/// Park the run (by id): write the continuation offset into the
/// continuation word and drop the pin on the Binary. The caller
/// holds the run's lock. Answers the Binary's use count after
/// the drop.
pub fn park(
    band: &mut [u8],
    run_id: u64,
    binary_id: u64,
    continuation_off: usize,
) -> BandResult<u64> {
    let mut count = 0u64;
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_run_park(
            band.as_mut_ptr(),
            band.len(),
            run_id,
            binary_id,
            continuation_off,
            &mut count,
        )
    };
    if rc != 0 {
        return refused(PARK, 0);
    }
    Ok(count)
}

/// Resume the run (by id): read the continuation word (0: a
/// fresh call), pin the Binary. Answers where the entry jumps to
/// and the Binary's use count after the pin.
pub fn resume(band: &mut [u8], run_id: u64, binary_id: u64) -> BandResult<(usize, u64)> {
    let mut continuation = 0usize;
    let mut count = 0u64;
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_run_resume(
            band.as_mut_ptr(),
            band.len(),
            run_id,
            binary_id,
            &mut continuation,
            &mut count,
        )
    };
    if rc != 0 {
        return refused(RESUME, 0);
    }
    Ok((continuation, count))
}

/// Release the run (by id): answer its offset (the caller frees
/// the bytes through the allocation's law).
pub fn release(band: &mut [u8], run_id: u64) -> BandResult<usize> {
    let mut off = 0usize;
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_run_release(band.as_mut_ptr(), band.len(), run_id, &mut off)
    };
    if rc != 0 {
        return refused(RELEASE, 0);
    }
    Ok(off)
}
