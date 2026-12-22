//! The id & index doors (lookup, mint) — the fast door behind id
//! addressing and the id source.

use super::{BandResult, Door, refused};
use crate::rxf::ffi;

const LOOKUP: Door = "pymergetic.rxf.intrinsic.index.lookup";
const MINT: Door = "pymergetic.rxf.intrinsic.index.mint";

/// The offset of an id through the alloc pairs.
pub fn lookup(band: &[u8], id: u64) -> BandResult<usize> {
    let mut off = 0usize;
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_index_lookup(band.as_ptr(), band.len(), id, &mut off)
    };
    if rc != 0 {
        return refused(LOOKUP, 0);
    }
    Ok(off)
}

/// Mint: take the next id and move the frontier (world.mint).
pub fn mint(band: &mut [u8]) -> BandResult<u64> {
    let mut id = 0u64;
    let rc =
        unsafe { ffi::pymergetic_rxf_intrinsic_index_mint(band.as_mut_ptr(), band.len(), &mut id) };
    if rc != 0 {
        return refused(MINT, 0);
    }
    Ok(id)
}
