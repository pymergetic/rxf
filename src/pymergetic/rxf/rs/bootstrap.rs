//! The bootstrap doors (setup, setup_arch, pack, pack_seated,
//! unpack, seat_scan) — the image law: a band with loader bytes
//! in front, and the save that makes a band usable.

use super::{BandResult, Door, Opened, refused};
use crate::rxf::ffi;

const SETUP: Door = "pymergetic.rxf.intrinsic.bootstrap.setup";
const SETUP_ARCH: Door = "pymergetic.rxf.intrinsic.bootstrap.setup_arch";
const PACK: Door = "pymergetic.rxf.intrinsic.bootstrap.pack";
const PACK_SEATED: Door = "pymergetic.rxf.intrinsic.bootstrap.pack_seated";
const UNPACK: Door = "pymergetic.rxf.intrinsic.bootstrap.unpack";
const SEAT_SCAN: Door = "pymergetic.rxf.intrinsic.bootstrap.seat_scan";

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

/// The self-build half: compile the floor's sources for an arch
/// — every Impl carrying code.source.text names its Source; the
/// unit text runs through the compiler, the Binary lands on
/// fresh space, the (arch id, binary id) pair re-writes the
/// Impl's pair list. Answers how many units compiled.
pub fn setup_arch(
    band: &mut [u8],
    frontier: usize,
    world_offset: u64,
    arch_id: u64,
) -> BandResult<u64> {
    let mut compiled = 0u64;
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_bootstrap_setup_arch(
            band.as_mut_ptr(),
            band.len(),
            frontier,
            world_offset,
            arch_id,
            &mut compiled,
        )
    };
    if rc != 0 {
        return refused(SETUP_ARCH, 0);
    }
    Ok(compiled)
}

/// Lay a band into an image with loader bytes in front: copy the
/// band to `image + seat_len`. The caller wrote its own seat
/// bytes there first; answers where the band starts.
pub fn pack(image: &mut [u8], seat_len: usize, band: &[u8]) -> BandResult<usize> {
    let mut band_off = 0usize;
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_bootstrap_pack(
            image.as_mut_ptr(),
            image.len(),
            seat_len,
            band.as_ptr(),
            band.len(),
            &mut band_off,
        )
    };
    if rc != 0 {
        return refused(PACK, 0);
    }
    Ok(band_off)
}

/// Pack an image the target's own seat opens: parse the seat
/// unit's source text and cross-emit it for `arch_id` through
/// the floor's own compiler, then lay the image as [seat of the
/// target][band]. `arch_id` names the TARGET, not the builder.
pub fn pack_seated(
    image: &mut [u8],
    band: &[u8],
    seat_text: &[u8],
    arch_id: u64,
) -> BandResult<usize> {
    let mut band_off = 0usize;
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_bootstrap_pack_seated(
            image.as_mut_ptr(),
            image.len(),
            band.as_ptr(),
            band.len(),
            seat_text.as_ptr(),
            seat_text.len(),
            arch_id,
            &mut band_off,
        )
    };
    if rc != 0 {
        return refused(PACK_SEATED, 0);
    }
    Ok(band_off)
}

/// What unpack answers: where the band starts inside the image,
/// and the world words of its root.
#[derive(Debug, Clone, Copy)]
pub struct Unpacked {
    /// The band's first byte, as an image offset.
    pub band_off: usize,
    /// The world words of the root.
    pub opened: Opened,
}

/// Open a packed image: scan for the band (the shared scan),
/// check the stamp, answer the band offset and the world words.
pub fn unpack(image: &[u8]) -> BandResult<Unpacked> {
    let mut out =
        unsafe { std::mem::zeroed::<ffi::pymergetic_rxf_intrinsic_bootstrap_unpacked_t>() };
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_bootstrap_unpack(image.as_ptr(), image.len(), &mut out)
    };
    if rc != 0 {
        return refused(UNPACK, 0);
    }
    Ok(Unpacked {
        band_off: out.band_off,
        opened: Opened {
            root_off: out.opened.root_off,
            world_offset: out.opened.world_offset,
            world_size: out.opened.world_size,
            world_mint: out.opened.world_mint,
            world_end: out.opened.world_end,
            border_weight: out.opened.border_weight,
        },
    })
}

/// The seat's door: where the band starts inside the image —
/// the stub's own law (find the magic), the answer the loader
/// hands to init.
pub fn seat_scan(image: &[u8]) -> BandResult<usize> {
    let mut band_off = 0usize;
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_bootstrap_seat_scan(
            image.as_ptr(),
            image.len(),
            &mut band_off,
        )
    };
    if rc != 0 {
        return refused(SEAT_SCAN, 0);
    }
    Ok(band_off)
}
