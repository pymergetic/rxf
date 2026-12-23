//! The compress doors (pack, unpack, deflate, inflate) — a byte
//! range to sealed LZ4 bytes and back, and the DEFLATE law (the
//! round K1 pair: the raw RFC 1951 stream, the default for
//! Source and Header payloads).

use super::{BandResult, Door, refused};
use crate::rxf::ffi;

const PACK: Door = "pymergetic.rxf.intrinsic.compress.pack";
const UNPACK: Door = "pymergetic.rxf.intrinsic.compress.unpack";
const DEFLATE: Door = "pymergetic.rxf.intrinsic.compress.deflate";
const INFLATE: Door = "pymergetic.rxf.intrinsic.compress.inflate";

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

// ---- the DEFLATE law (round K1 — the second compression law,
// the standard for Source/Header payloads) ----

/// The worst-case room deflate may need (the header's cap formula:
/// the stored fallback rides 5 bytes a block, never a growth).
pub fn deflate_room(src_len: usize) -> usize {
    src_len + src_len / 65535 * 5 + 64
}

/// The working room the deflate door's ctx must hold (round N1 —
/// the floor goes reentrant): allocate this many bytes (align 8)
/// and hand the pointer to `deflate_with`.
pub fn deflate_ctx_room() -> usize {
    unsafe { ffi::pymergetic_rxf_intrinsic_compress_deflate_room() }
}

/// Deflate the byte range into raw DEFLATE bytes (RFC 1951, the
/// fixed-Huffman + stored encoder) — the caller's ctx names the
/// working room (`deflate_ctx_room()` bytes). Answers the stream.
/// Two doors with two contexts race nothing; pack/unpack ride
/// unlocked beside them (no cross-call state).
pub fn deflate_with(ctx: &mut [u8], src: &[u8]) -> BandResult<Vec<u8>> {
    assert!(ctx.len() >= deflate_ctx_room(), "the deflate ctx is short");
    let cap = deflate_room(src.len());
    let mut dst = vec![0u8; cap];
    let mut len = 0usize;
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_compress_deflate(
            ctx.as_mut_ptr().cast(),
            src.as_ptr(),
            src.len(),
            dst.as_mut_ptr(),
            dst.len(),
            &mut len,
        )
    };
    if rc != 0 {
        return refused(DEFLATE, 0);
    }
    dst.truncate(len);
    Ok(dst)
}

/// Deflate with the working room allocated per call — the honest
/// default: heap room, freed when the call answers, no lock, no
/// shared state (round N1 — the floor goes reentrant).
pub fn deflate(src: &[u8]) -> BandResult<Vec<u8>> {
    let mut ctx = vec![0u8; deflate_ctx_room()];
    deflate_with(&mut ctx, src)
}

/// Inflate raw DEFLATE bytes into `out`; answers the written
/// length. `out.len()` names the cap (a sealed payload's header
/// names the room; an unknown stream retries with more).
pub fn inflate_into(src: &[u8], out: &mut [u8]) -> BandResult<usize> {
    let mut len = out.len();
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_compress_inflate(
            src.as_ptr(),
            src.len(),
            out.as_mut_ptr(),
            &mut len,
        )
    };
    if rc != 0 {
        return refused(INFLATE, 0);
    }
    Ok(len)
}

/// Inflate raw DEFLATE bytes into a fresh Vec of `room` bytes
/// truncated to the answer.
pub fn inflate(src: &[u8], room: usize) -> BandResult<Vec<u8>> {
    let mut out = vec![0u8; room];
    let len = inflate_into(src, &mut out)?;
    out.truncate(len);
    Ok(out)
}
