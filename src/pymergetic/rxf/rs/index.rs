//! The id & index doors (lookup, mint, next, build_collect, drop)
//! — the fast door behind id addressing, the id source, and
//! the id→offset tables' rebuild and unhook.

use super::{BandResult, Door, refused};
use crate::rxf::ffi;

const LOOKUP: Door = "pymergetic.rxf.intrinsic.index.lookup";
const MINT: Door = "pymergetic.rxf.intrinsic.index.mint";
const NEXT: Door = "pymergetic.rxf.intrinsic.index.next";
const BUILD_COLLECT: Door = "pymergetic.rxf.intrinsic.index.build_collect";
const DROP: Door = "pymergetic.rxf.intrinsic.index.drop";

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

/// The next fresh id of the band — WITHOUT taking it: the
/// reader's peek at world.mint.
pub fn next(band: &[u8]) -> BandResult<u64> {
    let mut id = 0u64;
    let rc =
        unsafe { ffi::pymergetic_rxf_intrinsic_index_next(band.as_ptr(), band.len(), &mut id) };
    if rc != 0 {
        return refused(NEXT, 0);
    }
    Ok(id)
}

/// What build_collect found: how many ids the band holds, the
/// root table's room, and whether the walk's ids rose strictly.
#[derive(Debug, Clone, Copy)]
pub struct Built {
    /// How many ids the band holds.
    pub count: u64,
    /// The room of the root's table (unchanged).
    pub first_table_size: u64,
    /// 1 when the found ids rose strictly.
    pub consistent: bool,
}

/// Walk the band and collect the id/offset pairs in rising id
/// order. Answers the pairs and the plan; the caller hands them
/// to band.write (the tables are objects like the others).
pub fn build_collect(band: &[u8], max_pairs: usize) -> BandResult<(Vec<(u64, u64)>, Built)> {
    let mut pairs = vec![0u64; max_pairs * 2];
    let mut out = unsafe { std::mem::zeroed::<ffi::pymergetic_rxf_intrinsic_index_built_t>() };
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_index_build_collect(
            band.as_ptr(),
            band.len(),
            pairs.as_mut_ptr(),
            max_pairs,
            &mut out,
        )
    };
    if rc != 0 {
        return refused(BUILD_COLLECT, 0);
    }
    // the C door answers count separately; the pairs Vec holds
    // room for max_pairs — truncate to what the walk found
    let flat: Vec<(u64, u64)> = pairs[..out.count as usize * 2]
        .chunks_exact(2)
        .map(|c| (c[0], c[1]))
        .collect();
    Ok((
        flat,
        Built {
            count: out.count,
            first_table_size: out.first_table_size,
            consistent: out.consistent != 0,
        },
    ))
}

/// Drop a table of the index ring: the ring closes over the
/// dropped table. The root (the first table) never drops.
/// Answers the ring's length after the drop.
pub fn drop(band: &mut [u8], table_off: usize) -> BandResult<usize> {
    let mut len = 0usize;
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_index_drop(band.as_mut_ptr(), band.len(), table_off, &mut len)
    };
    if rc != 0 {
        return refused(DROP, 0);
    }
    Ok(len)
}
