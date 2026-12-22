//! The compress doors (pack, unpack) — a byte range to sealed
//! LZ4 bytes and back.

use super::{BandResult, Door, refused};
use crate::rxf::ffi;

const PACK: Door = "pymergetic.rxf.intrinsic.compress.pack";
const UNPACK: Door = "pymergetic.rxf.intrinsic.compress.unpack";

/// The seal of the law (compress/__init__.h): the 4 bytes every
/// packed range carries in front.
pub const SEAL: u32 = ffi::PYMERGETIC_RXF_INTRINSIC_COMPRESS_SEAL;

/// The worst-case room pack may need (the header's cap formula:
/// literals ride uncompressed).
pub fn pack_room(src_len: usize) -> usize {
    src_len + src_len / 255 + 16
}

/// Pack the byte range into sealed LZ4 bytes. Answers the sealed
/// bytes; incompressible input may exceed the source's length
/// (the literals ride uncompressed).
pub fn pack(src: &[u8]) -> BandResult<Vec<u8>> {
    let cap = pack_room(src.len());
    let mut dst = vec![0u8; cap];
    let mut len = 0usize;
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_compress_pack(
            src.as_ptr(),
            src.len(),
            dst.as_mut_ptr(),
            dst.len(),
            &mut len,
        )
    };
    if rc != 0 {
        return refused(PACK, 0);
    }
    dst.truncate(len);
    Ok(dst)
}

/// Unpack sealed bytes to the original range. `room` names the
/// caller's cap guess; when it is short the door refuses (the
/// caller retries with more). An honest spelling: try `room`,
/// and on refusal grow — the sealed block does not carry its
/// original length.
pub fn unpack_into(src: &[u8], out: &mut [u8]) -> BandResult<usize> {
    let mut len = out.len();
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_compress_unpack(
            src.as_ptr(),
            src.len(),
            out.as_mut_ptr(),
            &mut len,
        )
    };
    if rc != 0 {
        return refused(UNPACK, 0);
    }
    Ok(len)
}

/// Unpack sealed bytes into a fresh Vec of `room` bytes
/// truncated to the answer.
pub fn unpack(src: &[u8], room: usize) -> BandResult<Vec<u8>> {
    let mut out = vec![0u8; room];
    let len = unpack_into(src, &mut out)?;
    out.truncate(len);
    Ok(out)
}
