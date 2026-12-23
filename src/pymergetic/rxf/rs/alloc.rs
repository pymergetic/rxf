//! The allocation & sections doors (make, free, compact) plus
//! the weight arithmetic (`of` — a header snippet the wrapper
//! spells from the same constants).

use super::{BandResult, Door, refused};
use crate::rxf::ffi;

const MAKE: Door = "pymergetic.rxf.intrinsic.alloc.make";
const FREE: Door = "pymergetic.rxf.intrinsic.alloc.free";
const COMPACT: Door = "pymergetic.rxf.intrinsic.alloc.compact";

/// The section weights (alloc/__init__.h): the band's borders
/// stand heaviest first; an object lands in the section of the
/// next heavier border — the border that opens it. Round W1
/// joins the bootstrap weight (240): the boot chain's border
/// between root and core. Round S4 joins the closing weight
/// (0): the band's last object, reserve 0 — the floor.
pub const WEIGHT_ROOT: u64 = ffi::PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_ROOT as u64;
pub const WEIGHT_BOOTSTRAP: u64 = ffi::PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_BOOTSTRAP as u64;
pub const WEIGHT_CORE: u64 = ffi::PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_CORE as u64;
pub const WEIGHT_STDLIB: u64 = ffi::PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_STDLIB as u64;
pub const WEIGHT_DRIVER: u64 = ffi::PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_DRIVER as u64;
pub const WEIGHT_OS: u64 = ffi::PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_OS as u64;
pub const WEIGHT_ORIGINAL: u64 = ffi::PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_ORIGINAL as u64;
pub const WEIGHT_STATE: u64 = ffi::PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_STATE as u64;
pub const WEIGHT_TEMP: u64 = ffi::PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_TEMP as u64;
pub const WEIGHT_CLOSING: u64 = ffi::PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_CLOSING as u64;

/// Find the place for an object of `obj_len` bytes in the range
/// `[from, to)`: the first hole that fits, or the range's end
/// when none does (the caller extends).
pub fn make(band: &[u8], from: usize, to: usize, obj_len: usize) -> BandResult<usize> {
    let mut off = 0usize;
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_alloc_make(
            band.as_ptr(),
            band.len(),
            from,
            to,
            obj_len,
            &mut off,
        )
    };
    if rc != 0 {
        return refused(MAKE, 0);
    }
    Ok(off)
}

/// Release the object (by id): answer its offset (the caller
/// marks it — the gate lock, the trash — through the word doors).
pub fn free(band: &mut [u8], id: u64) -> BandResult<usize> {
    let mut off = 0usize;
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_alloc_free(band.as_mut_ptr(), band.len(), id, &mut off)
    };
    if rc != 0 {
        return refused(FREE, 0);
    }
    Ok(off)
}

/// Compact the range `[from, to)`: every object moves down (new
/// bytes first, rebind last), the answer names the new frontier.
/// Objects with use.count set stay in place.
pub fn compact(band: &mut [u8], from: usize, to: usize) -> BandResult<usize> {
    let mut frontier = 0usize;
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_alloc_compact(
            band.as_mut_ptr(),
            band.len(),
            from,
            to,
            &mut frontier,
        )
    };
    if rc != 0 {
        return refused(COMPACT, 0);
    }
    Ok(frontier)
}

/// The section rank of a weight — `alloc.of`'s arithmetic. The C
/// door is a header snippet (static inline, no symbol to link);
/// this spells the same ladder from the package constants the
/// header holds, so the safe face answers the same law: an
/// object lands in the section of the next heavier border — the
/// border that opens it (of(200) = 208, stdlib; of(230) = 240,
/// bootstrap — round W1). Round S4 — the closing border: of(0) =
/// 0, the floor — the closing border names itself, opens no
/// section; every positive weight at or below temp's border
/// lands in temp.
pub fn of(weight: u64) -> u64 {
    if weight > WEIGHT_ROOT {
        return WEIGHT_ROOT;
    }
    if weight > WEIGHT_BOOTSTRAP {
        return WEIGHT_ROOT;
    }
    if weight > WEIGHT_CORE {
        return WEIGHT_BOOTSTRAP;
    }
    if weight > WEIGHT_STDLIB {
        return WEIGHT_CORE;
    }
    if weight > WEIGHT_DRIVER {
        return WEIGHT_STDLIB;
    }
    if weight > WEIGHT_OS {
        return WEIGHT_DRIVER;
    }
    if weight > WEIGHT_ORIGINAL {
        return WEIGHT_OS;
    }
    if weight > WEIGHT_STATE {
        return WEIGHT_ORIGINAL;
    }
    if weight > WEIGHT_TEMP {
        return WEIGHT_STATE;
    }
    if weight == 0 {
        return 0; // the closing border names itself: the floor
    }
    WEIGHT_TEMP
}
