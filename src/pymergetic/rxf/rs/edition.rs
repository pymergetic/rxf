//! The edition doors (make, move, release) — the upgrade path of
//! a Face: lay a new Impl beside the old, swing current, unhook
//! what no reader uses.

use super::{BandResult, Door, refused};
use crate::rxf::ffi;

const MAKE: Door = "pymergetic.rxf.intrinsic.edition.make";
const MOVE: Door = "pymergetic.rxf.intrinsic.edition.move";
const RELEASE: Door = "pymergetic.rxf.intrinsic.edition.release";

/// The answer of edition.make: where the new Impl landed, its id.
#[derive(Debug, Clone, Copy)]
pub struct EditionMade {
    /// Where band.write laid the Impl.
    pub impl_off: usize,
    /// The id minted for it.
    pub impl_id: u64,
}

/// One caller word appended after the edition's own words: the
/// C door reads `extra_words` as flat (caps_k, bit, value)
/// triplets.
#[derive(Debug, Clone, Copy)]
pub struct ExtraWord {
    /// Which caps byte (2..7).
    pub caps_k: u8,
    /// Which bit of it.
    pub bit: u8,
    /// The word's value.
    pub value: u64,
}

/// Write a new Impl of a Face into the `state` section: mint the
/// id, lay identity + the ring words + the caller's extra words,
/// insert into the Face's edition ring immediately before head.
/// `current` does NOT move (that is `move`'s job).
///
/// `payload` is the Impl's payload bytes — a COMPOSED function's
/// later edition IS a step stream; `None` means no payload.
/// `pairs` is the raw pair-list bytes laid after the last word
/// (round T1 — the binary/alias pairs the count words name);
/// `None` lays no pair list.
pub fn make(
    band: &mut [u8],
    frontier: usize,
    face_id: u64,
    extra_words: &[ExtraWord],
    payload: Option<&[u8]>,
    pairs: Option<&[u8]>,
) -> BandResult<(usize, EditionMade)> {
    // flat (caps_k, bit, value) triplets — the C door's spelling
    let mut flat = Vec::with_capacity(extra_words.len() * 3);
    for w in extra_words {
        flat.push(u64::from(w.caps_k));
        flat.push(u64::from(w.bit));
        flat.push(w.value);
    }
    let mut front = frontier;
    let mut out = unsafe { std::mem::zeroed::<ffi::pymergetic_rxf_intrinsic_edition_made_t>() };
    let (p, n) = match payload {
        Some(bytes) => (bytes.as_ptr(), bytes.len()),
        None => (std::ptr::null(), 0),
    };
    let (pp, pn) = match pairs {
        Some(bytes) => (bytes.as_ptr(), bytes.len()),
        None => (std::ptr::null(), 0),
    };
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_edition_make(
            band.as_mut_ptr(),
            band.len(),
            &mut front,
            face_id,
            flat.as_ptr(),
            extra_words.len() as u32,
            p,
            n,
            pp,
            pn,
            &mut out,
        )
    };
    if rc != 0 {
        return refused(MAKE, 0);
    }
    Ok((
        front,
        EditionMade {
            impl_off: out.impl_off,
            impl_id: out.impl_id,
        },
    ))
}

/// Move version.face.current of the Face (by id) to the Impl
/// (by id). The Impl must carry version.impl.bind naming this
/// Face. The caller holds the Face's lock.
pub fn move_(band: &mut [u8], face_id: u64, impl_id: u64) -> BandResult<()> {
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_edition_move(band.as_mut_ptr(), band.len(), face_id, impl_id)
    };
    if rc != 0 {
        return refused(MOVE, 0);
    }
    Ok(())
}

/// Unhook the Impl (by id) from its Face's edition ring: the
/// reverse count must be 0 and current must name another Impl;
/// the neighbours close the ring, the Face's count drops.
pub fn release(band: &mut [u8], impl_id: u64) -> BandResult<()> {
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_edition_release(band.as_mut_ptr(), band.len(), impl_id)
    };
    if rc != 0 {
        return refused(RELEASE, 0);
    }
    Ok(())
}
