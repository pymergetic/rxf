//! The bootstrap doors (setup) — from a fresh band's shipped
//! objects: lay every Impl, make the band usable.

use super::{BandResult, Door, refused};
use crate::rxf::ffi;

const SETUP: Door = "pymergetic.rxf.intrinsic.bootstrap.setup";

/// Make a fresh band usable: write the world words (offset —
/// where the loader put it; size — the frontier), rebuild the
/// index pairs from a walk and freeze (the save law).
pub fn setup(band: &mut [u8], frontier: usize, world_offset: u64) -> BandResult<()> {
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_bootstrap_setup(
            band.as_mut_ptr(),
            band.len(),
            frontier,
            world_offset,
        )
    };
    if rc != 0 {
        return refused(SETUP, 0);
    }
    Ok(())
}
