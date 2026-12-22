//! The core doors (measure, find, word_get/word_set, len_get,
//! bytes_get/bytes_set, make, init, call_live/call_pin/call_unpin)
//! — the object walk every seat proves and the live bind.

use super::{BandResult, BytesWhich, Door, LenWhich, Word, refused};
use crate::rxf::ffi;

const MEASURE: Door = "pymergetic.rxf.intrinsic.core.measure";
const FIND: Door = "pymergetic.rxf.intrinsic.core.find";
const WORD_GET: Door = "pymergetic.rxf.intrinsic.core.word_get";
const WORD_SET: Door = "pymergetic.rxf.intrinsic.core.word_set";
const LEN_GET: Door = "pymergetic.rxf.intrinsic.core.len_get";
const BYTES_GET: Door = "pymergetic.rxf.intrinsic.core.bytes_get";
const BYTES_SET: Door = "pymergetic.rxf.intrinsic.core.bytes_set";
const MAKE: Door = "pymergetic.rxf.intrinsic.core.make";
const INIT: Door = "pymergetic.rxf.intrinsic.core.init";
const CALL_LIVE: Door = "pymergetic.rxf.intrinsic.core.call_live";
const CALL_PIN: Door = "pymergetic.rxf.intrinsic.core.call_pin";
const CALL_UNPIN: Door = "pymergetic.rxf.intrinsic.core.call_unpin";

/// Measure the whole object at `obj`: gate to end, padded to 8.
pub fn measure(obj: &[u8]) -> BandResult<u64> {
    let mut size = 0u64;
    let rc = unsafe { ffi::pymergetic_rxf_intrinsic_core_measure(obj.as_ptr(), &mut size) };
    if rc != 0 {
        return refused(MEASURE, 0);
    }
    Ok(size)
}

/// Resolve a dotted path (e.g. `pymergetic.rxf`) against the band:
/// the band offset of the found object.
pub fn find(band: &[u8], path: &[u8]) -> BandResult<usize> {
    let mut off = 0usize;
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_core_find(
            band.as_ptr(),
            band.len(),
            path.as_ptr(),
            path.len(),
            &mut off,
        )
    };
    if rc != 0 {
        return refused(FIND, 0);
    }
    Ok(off)
}

/// Read the word that the caps bit switches on (little endian).
pub fn word_get(obj: &[u8], w: Word) -> BandResult<u64> {
    let mut value = 0u64;
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_core_word_get(obj.as_ptr(), w.caps_k, w.bit, &mut value)
    };
    if rc != 0 {
        return refused(WORD_GET, 0);
    }
    Ok(value)
}

/// Write the word that the caps bit switches on. The caller holds
/// the gate lock (the house protocol).
pub fn word_set(obj: &mut [u8], w: Word, value: u64) -> BandResult<()> {
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_core_word_set(obj.as_mut_ptr(), w.caps_k, w.bit, value)
    };
    if rc != 0 {
        return refused(WORD_SET, 0);
    }
    Ok(())
}

/// Read a length field of the object (size, payload, trash, name).
pub fn len_get(obj: &[u8], which: LenWhich) -> BandResult<u64> {
    let mut value = 0u64;
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_core_len_get(obj.as_ptr(), which.into(), &mut value)
    };
    if rc != 0 {
        return refused(LEN_GET, 0);
    }
    Ok(value)
}

/// Read a byte range of the object (payload or name) into a Vec.
///
/// The C door copies at most dst_len bytes and answers how many
/// it copied; a range that is off has length 0 (0, not an error).
pub fn bytes_get(obj: &[u8], which: BytesWhich) -> BandResult<Vec<u8>> {
    // The length first: len_get answers the range's true length.
    let len = len_get(obj, which.len_of())? as usize;
    let mut buf = vec![0u8; len];
    if len == 0 {
        return Ok(buf);
    }
    let got = unsafe {
        ffi::pymergetic_rxf_intrinsic_core_bytes_get(
            obj.as_ptr(),
            which.raw(),
            buf.as_mut_ptr(),
            len,
        )
    };
    if got < 0 {
        return refused(BYTES_GET, 0);
    }
    buf.truncate(got as usize);
    Ok(buf)
}

impl BytesWhich {
    /// The length field that names this range's size.
    fn len_of(self) -> LenWhich {
        match self {
            BytesWhich::Payload => LenWhich::Payload,
            BytesWhich::Name => LenWhich::Name,
        }
    }
}

/// Write a byte range of the object (payload or name). The range
/// must already have the room; the caller holds the gate lock.
pub fn bytes_set(obj: &mut [u8], which: BytesWhich, src: &[u8]) -> BandResult<()> {
    let got = unsafe {
        ffi::pymergetic_rxf_intrinsic_core_bytes_set(
            obj.as_mut_ptr(),
            which.raw_set(),
            src.as_ptr(),
            src.len(),
        )
    };
    if got < 0 {
        return refused(BYTES_SET, 0);
    }
    if got as usize != src.len() {
        return refused(BYTES_SET, 0); // the room was missing
    }
    Ok(())
}

/// What one word of the object says — the make spec's word.
#[derive(Debug, Clone, Copy)]
pub struct MakeWord {
    /// Which caps byte (2..7).
    pub caps_k: u8,
    /// Which bit of it.
    pub bit: u8,
    /// The word's value.
    pub value: u64,
}

/// The make spec: what the object carries. Mirrors make.h's
/// `pymergetic_rxf_intrinsic_core_make_t` as a safe builder —
/// the bitfields become plain booleans, the pointers slices.
#[derive(Debug, Clone, Default)]
pub struct MakeSpec {
    /// type.face: the 8-byte id in the prefix, when set.
    pub type_face: Option<u64>,
    /// type.impl: the 8-byte id in the prefix, when set.
    pub type_impl: Option<u64>,
    /// size.short (1 byte) or size.long (8 bytes): the gate-to-
    /// payload length field, when set.
    pub size_short: bool,
    pub size_long: bool,
    /// payload.short (1 byte) or payload.long (8 bytes).
    pub payload_short: bool,
    pub payload_long: bool,
    /// trash.short (1 byte) or trash.long (8 bytes).
    pub trash_short: bool,
    pub trash_long: bool,
    /// identity.name_len + the name bytes at the end.
    pub name: Option<Vec<u8>>,
    /// The payload bytes (room only when None — make zeroes the
    /// room, the caller fills; save writes the pairs that way).
    pub payload: Option<Vec<u8>>,
    /// The pair lists the counts produce, after the last word.
    pub pairs: Option<Vec<u8>>,
    /// The words: caps byte k, bit, value — in bit order.
    pub words: Vec<MakeWord>,
}

impl MakeSpec {
    /// Fill the raw C spec from the safe one. Answers how many
    /// words were laid.
    fn to_raw(&self, raw: &mut ffi::pymergetic_rxf_intrinsic_core_make_t) -> usize {
        raw.len.set_face_is_set(u32::from(self.type_face.is_some()));
        raw.len.set_impl_is_set(u32::from(self.type_impl.is_some()));
        if let Some(face) = self.type_face {
            raw.len.type_face = face;
        }
        if let Some(impl_) = self.type_impl {
            raw.len.type_impl = impl_;
        }
        raw.len.set_size_short(u32::from(self.size_short));
        raw.len.set_size_long(u32::from(self.size_long));
        raw.len.set_payload_short(u32::from(self.payload_short));
        raw.len.set_payload_long(u32::from(self.payload_long));
        raw.len.set_trash_short(u32::from(self.trash_short));
        raw.len.set_trash_long(u32::from(self.trash_long));
        raw.len.set_name_len_is_set(u32::from(self.name.is_some()));
        let mut nwords = 0usize;
        for (i, w) in self.words.iter().enumerate() {
            raw.words[i].caps_k = w.caps_k as _;
            raw.words[i].bit = w.bit;
            raw.words[i].value = w.value;
            nwords += 1;
        }
        raw.nwords = self.words.len();
        nwords
    }

    /// The payload/name/pairs borrows into the raw spec. The
    /// slices must outlive the call; the caller pins them.
    fn pin_borrows<'a>(
        &'a self,
        raw: &'a mut ffi::pymergetic_rxf_intrinsic_core_make_t,
    ) -> BorrowPins<'a> {
        if let Some(name) = &self.name {
            raw.len.name = name.as_ptr();
            raw.len.name_bytes = name.len();
        }
        if let Some(payload) = &self.payload {
            raw.len.payload = payload.as_ptr();
            raw.len.payload_bytes = payload.len();
        }
        if let Some(pairs) = &self.pairs {
            raw.pairs = pairs.as_ptr();
            raw.pairs_bytes = pairs.len();
        }
        BorrowPins { _raw: raw }
    }
}

/// The pins of the borrowed slices: a marker that the raw spec
/// holds pointers into the MakeSpec's own fields.
struct BorrowPins<'a> {
    _raw: &'a mut ffi::pymergetic_rxf_intrinsic_core_make_t,
}

/// Measure the bytes make will write: the whole object, padded.
pub fn make_measure(spec: &MakeSpec) -> BandResult<usize> {
    let raw = raw_of(spec);
    let mut len = 0usize;
    let rc = unsafe { ffi::pymergetic_rxf_intrinsic_core_make_measure(&raw, &mut len) };
    if rc != 0 {
        return refused(MAKE, 0);
    }
    Ok(len)
}

/// Write the object into dst (room for `make_measure` bytes).
/// Answers the bytes written (dst's used prefix).
pub fn make_write(spec: &MakeSpec, dst: &mut [u8]) -> BandResult<usize> {
    let want = make_measure(spec)?;
    if dst.len() < want {
        return refused(MAKE, 0);
    }
    let raw = raw_of(spec);
    let rc =
        unsafe { ffi::pymergetic_rxf_intrinsic_core_make_write(&raw, dst.as_mut_ptr(), dst.len()) };
    if rc != 0 {
        return refused(MAKE, 0);
    }
    Ok(want)
}

/// Make the object: measure, write into a fresh Vec, answer it.
pub fn make(spec: &MakeSpec) -> BandResult<Vec<u8>> {
    let want = make_measure(spec)?;
    let mut out = vec![0u8; want];
    let got = make_write(spec, &mut out)?;
    out.truncate(got);
    Ok(out)
}

/// Build the raw C spec from the safe one (self-contained: the
/// MakeSpec's own fields back the pointers).
fn raw_of(spec: &MakeSpec) -> ffi::pymergetic_rxf_intrinsic_core_make_t {
    let mut raw: ffi::pymergetic_rxf_intrinsic_core_make_t = unsafe { std::mem::zeroed() };
    spec.to_raw(&mut raw);
    let _ = spec.pin_borrows(&mut raw);
    raw
}

/// The bind answer: the Impl the call reaches, the Binary for
/// the arch, and its entry word (call.h's `call_t`).
#[derive(Debug, Clone, Copy)]
pub struct CallBind {
    /// The Impl the call binds.
    pub impl_id: u64,
    /// The Binary for the arch.
    pub binary_id: u64,
    /// The arch of the binary.
    pub arch_id: u64,
    /// code.binary.entry of the Binary.
    pub entry: u64,
}

/// Bind live: a dotted path names the Face, version.face.current
/// names the Impl, the wanted arch's pair names the Binary.
pub fn call_live(band: &[u8], path: &[u8], arch_id: u64) -> BandResult<CallBind> {
    let mut out = unsafe { std::mem::zeroed::<ffi::pymergetic_rxf_intrinsic_core_call_t>() };
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_core_call_live(
            band.as_ptr(),
            band.len(),
            path.as_ptr(),
            path.len(),
            arch_id,
            &mut out,
        )
    };
    if rc != 0 {
        return refused(CALL_LIVE, 0);
    }
    Ok(CallBind {
        impl_id: out.impl_id,
        binary_id: out.binary_id,
        arch_id: out.arch_id,
        entry: out.entry,
    })
}

/// Pin: code.use.count +1 on the Binary. The caller of the jump
/// holds the pin. Answers the use count after the pin.
pub fn call_pin(band: &mut [u8], binary_id: u64) -> BandResult<u64> {
    let mut count = 0u64;
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_core_call_pin(
            band.as_mut_ptr(),
            band.len(),
            binary_id,
            &mut count,
        )
    };
    if rc != 0 {
        return refused(CALL_PIN, 0);
    }
    Ok(count)
}

/// Unpin: code.use.count −1 on the Binary — the way back.
pub fn call_unpin(band: &mut [u8], binary_id: u64) -> BandResult<u64> {
    let mut count = 0u64;
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_core_call_unpin(
            band.as_mut_ptr(),
            band.len(),
            binary_id,
            &mut count,
        )
    };
    if rc != 0 {
        return refused(CALL_UNPIN, 0);
    }
    Ok(count)
}

/// The hand-off: resolve the arch, bind the init Face live for
/// it, pin it once (the seat pins init and never unpins).
/// Answers the bind and the use count after the pin (1).
pub fn init(band: &mut [u8], arch_id: u64) -> BandResult<(CallBind, u64)> {
    let mut bind = unsafe { std::mem::zeroed::<ffi::pymergetic_rxf_intrinsic_core_call_t>() };
    let mut pin = 0u64;
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_core_init(
            band.as_mut_ptr(),
            band.len(),
            arch_id,
            &mut bind,
            &mut pin,
        )
    };
    if rc != 0 {
        return refused(INIT, 0);
    }
    Ok((
        CallBind {
            impl_id: bind.impl_id,
            binary_id: bind.binary_id,
            arch_id: bind.arch_id,
            entry: bind.entry,
        },
        pin,
    ))
}
