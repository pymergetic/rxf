//! The band doors (open, walk, write, save) — the seat's minimum
//! and the writer's primitive.

use super::{BandResult, Door, Opened, Walked, refused};
use crate::rxf::ffi;

const OPEN: Door = "pymergetic.rxf.intrinsic.band.open";
const WALK: Door = "pymergetic.rxf.intrinsic.band.walk";
const WRITE: Door = "pymergetic.rxf.intrinsic.band.write";
const SAVE: Door = "pymergetic.rxf.intrinsic.band.save";

/// Open a band: check the magic stamp, answer the world words.
///
/// `Band::open(band)` is the seat's first door — the same law the
/// python seat's `band_open` proves (test_rxf_band_reader.py).
pub fn open(band: &[u8]) -> BandResult<Opened> {
    let mut out = ffi::pymergetic_rxf_intrinsic_band_opened_t {
        band: std::ptr::null(),
        band_len: 0,
        root_off: 0,
        world_offset: 0,
        world_size: 0,
        world_mint: 0,
        world_end: 0,
        border_weight: 0,
    };
    let rc =
        unsafe { ffi::pymergetic_rxf_intrinsic_band_open(band.as_ptr(), band.len(), &mut out) };
    if rc != 0 {
        return refused(OPEN, 0);
    }
    Ok(Opened {
        root_off: out.root_off,
        world_offset: out.world_offset,
        world_size: out.world_size,
        world_mint: out.world_mint,
        world_end: out.world_end,
        border_weight: out.border_weight,
    })
}

/// Walk the whole band: every object, gate to gate. The C door
/// steps one object per call; this collects the tour into a Vec
/// (the python binding's `walk` answers the same list).
pub fn walk(band: &[u8], bound: usize) -> BandResult<Vec<Walked>> {
    let mut cursor = ffi::pymergetic_rxf_intrinsic_band_walk_t { off: 0, end: bound };
    let mut steps = Vec::new();
    loop {
        let mut step = ffi::pymergetic_rxf_intrinsic_band_step_t {
            off: 0,
            len: 0,
            id: 0,
            has_id: 0,
        };
        let rc = unsafe {
            ffi::pymergetic_rxf_intrinsic_band_walk(
                band.as_ptr(),
                band.len(),
                &mut cursor,
                &mut step,
            )
        };
        match rc {
            0 => break, // the walk is over
            1 => steps.push(Walked {
                off: step.off,
                len: step.len,
                id: if step.has_id != 0 {
                    Some(step.id)
                } else {
                    None
                },
            }),
            _ => return refused(WALK, 0), // malformed: the walk stops
        }
    }
    Ok(steps)
}

/// Append one made object at the frontier; answers where it landed.
pub fn write(band: &mut [u8], frontier: usize, obj: &[u8]) -> BandResult<(usize, usize)> {
    let mut front = frontier;
    let mut off = 0usize;
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_band_write(
            band.as_mut_ptr(),
            band.len(),
            &mut front,
            obj.as_ptr(),
            obj.len(),
            &mut off,
        )
    };
    if rc != 0 {
        return refused(WRITE, 0);
    }
    Ok((front, off))
}

/// Freeze the band: rebuild the root's index pairs from a walk,
/// rewrite world.size to the frontier.
pub fn save(band: &mut [u8], frontier: usize) -> BandResult<()> {
    let rc =
        unsafe { ffi::pymergetic_rxf_intrinsic_band_save(band.as_mut_ptr(), band.len(), frontier) };
    if rc != 0 {
        return refused(SAVE, 0);
    }
    Ok(())
}
