//! The compiler doors (lex, parse, emit, compile, link) — the
//! floor's own snippet-C compiler reached through its doors.
//!
//! The raw C shapes (`function_t`, `token_t`, `emitted_t`) are
//! large fixed arrays by value; the wrappers hand them out as
//! plain owned values the caller fills through the doors — the
//! same law the C tests follow (parse fills, emit reads).

use super::{BandResult, Door, refused};
use crate::rxf::ffi;

const LEX: Door = "pymergetic.rxf.intrinsic.compiler.lex";
const PARSE: Door = "pymergetic.rxf.intrinsic.compiler.parse";
const EMIT: Door = "pymergetic.rxf.intrinsic.compiler.emit";
const COMPILE: Door = "pymergetic.rxf.intrinsic.compiler.compile";
const LINK: Door = "pymergetic.rxf.intrinsic.compiler.link";

/// ROUND S6 — THE EMIT READS THE NAME: the emit's dispatch
/// branches on the abstract EMIT TARGET (emit.h), never on a
/// seed mint number. The band-side doors (compile, link) take the
/// arch ID and resolve it to its object's identity.name in C.
pub const EMIT_TARGET_NONE: u64 = ffi::PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_NONE as u64;
pub const EMIT_TARGET_X86_64: u64 =
    ffi::PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_X86_64 as u64;
pub const EMIT_TARGET_AARCH64: u64 =
    ffi::PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_AARCH64 as u64;
pub const EMIT_TARGET_WASM32: u64 =
    ffi::PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_WASM32 as u64;

/// One token kind of the lexer.
pub const TOKEN_END: u8 = ffi::PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_END as u8;
pub const TOKEN_IDENT: u8 = ffi::PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_IDENT as u8;
pub const TOKEN_NUMBER: u8 = ffi::PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_NUMBER as u8;
pub const TOKEN_PUNCT: u8 = ffi::PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_PUNCT as u8;
pub const TOKEN_KEYWORD: u8 = ffi::PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_KEYWORD as u8;

/// One lexed token: what it is, its spelling, its number value.
#[derive(Debug, Clone)]
pub struct Token {
    /// TOKEN_*: the kind.
    pub kind: u8,
    /// The spelling (the C token text, truncated at NUL).
    pub text: String,
    /// TOKEN_NUMBER: the value.
    pub value: u64,
}

/// The lex cursor: where the read stands. Start at pos 0 of the
/// whole text; each step answers one token.
pub struct LexCursor {
    raw: ffi::pymergetic_rxf_intrinsic_compiler_lex_t,
}

impl LexCursor {
    /// A fresh cursor over the text (the door keeps its own
    /// pointer; the caller pins the text for the walk).
    pub fn new(text: &[u8]) -> Self {
        LexCursor {
            raw: ffi::pymergetic_rxf_intrinsic_compiler_lex_t {
                text: text.as_ptr(),
                text_len: text.len(),
                pos: 0,
            },
        }
    }

    /// Read the next token. `None` answers TOKEN_END (the walk
    /// is over); a malformed spelling refuses.
    pub fn read(&mut self) -> BandResult<Option<Token>> {
        let mut raw =
            unsafe { std::mem::zeroed::<ffi::pymergetic_rxf_intrinsic_compiler_token_t>() };
        let rc = unsafe { ffi::pymergetic_rxf_intrinsic_compiler_lex(&mut self.raw, &mut raw) };
        if rc != 0 {
            return refused(LEX, 0);
        }
        if raw.kind == TOKEN_END {
            return Ok(None);
        }
        let text = {
            // the C token's char array is c_char (i8): the bytes
            // answer as u8 for the spelling
            let bytes = unsafe {
                std::slice::from_raw_parts(raw.text.as_ptr().cast::<u8>(), raw.text.len())
            };
            let n = bytes.iter().position(|&b| b == 0).unwrap_or(bytes.len());
            String::from_utf8_lossy(&bytes[..n]).into_owned()
        };
        Ok(Some(Token {
            kind: raw.kind,
            text,
            value: raw.value,
        }))
    }
}

/// A parsed function: the raw C tree (name, params, statements,
/// nodes). The caller reads it through emit (and the band doors
/// once compile lays it); the shape is the ABI.
pub type Function = ffi::pymergetic_rxf_intrinsic_compiler_function_t;

/// The emitted binary: PIC bytes, the entry offset, the slot count.
#[derive(Debug, Clone)]
pub struct Emitted {
    /// The payload bytes.
    pub code: Vec<u8>,
    /// The entry offset into the payload.
    pub entry: usize,
    /// How many distinct callees the unit calls.
    pub nslots: usize,
}

/// Parse one function of the subset out of the text. Answers the
/// tree the emitter reads.
pub fn parse(text: &[u8]) -> BandResult<Function> {
    let mut out = unsafe { std::mem::zeroed::<Function>() };
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_compiler_parse(text.as_ptr(), text.len(), &mut out)
    };
    if rc != 0 {
        return refused(PARSE, 0);
    }
    Ok(out)
}

/// Emit the function for an emit target (S6: the NAME decides —
/// the caller resolved the arch object's identity.name to the
/// abstract branch; EMIT_TARGET_* above). `bridge` rides
/// every CALL (a calling unit refuses without one); the members
/// and types tables register the struct layout knowledge (round
/// 12b's law: offsets are REGISTERED, never guessed).
pub fn emit(
    emit_target: u64,
    fn_: &Function,
    bridge: Option<ffi::pymergetic_rxf_intrinsic_compiler_bridge_t>,
    members: Option<&[ffi::pymergetic_rxf_intrinsic_compiler_member_t]>,
    types: Option<&[ffi::pymergetic_rxf_intrinsic_compiler_type_t]>,
) -> BandResult<Emitted> {
    let mut out = unsafe { std::mem::zeroed::<ffi::pymergetic_rxf_intrinsic_compiler_emitted_t>() };
    let (mp, ml) = members.map_or((std::ptr::null(), 0), |m| (m.as_ptr(), m.len()));
    let (tp, tl) = types.map_or((std::ptr::null(), 0), |t| (t.as_ptr(), t.len()));
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_compiler_emit(
            emit_target,
            fn_,
            bridge.unwrap_or(None),
            mp,
            ml,
            tp,
            tl,
            &mut out,
        )
    };
    if rc != 0 {
        return refused(EMIT, 0);
    }
    Ok(Emitted {
        code: out.code[..out.code_len].to_vec(),
        entry: out.entry,
        nslots: out.nslots as usize,
    })
}

/// The answer of compile: where the Binary landed and its entry.
#[derive(Debug, Clone, Copy)]
pub struct Compiled {
    /// Where band.write laid the Binary.
    pub binary_off: usize,
    /// The id minted for it.
    pub binary_id: u64,
    /// code.binary.entry of the Binary.
    pub entry: usize,
    /// How many PIC bytes the payload holds.
    pub code_len: usize,
}

/// Compile the unit text for an arch and lay the Binary onto the
/// band: lex + parse + emit + make + write. Answers the frontier
/// and where the Binary landed.
pub fn compile(
    band: &mut [u8],
    frontier: usize,
    arch_id: u64,
    text: &[u8],
) -> BandResult<(usize, Compiled)> {
    let mut front = frontier;
    let mut out =
        unsafe { std::mem::zeroed::<ffi::pymergetic_rxf_intrinsic_compiler_compiled_t>() };
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_compiler_compile(
            band.as_mut_ptr(),
            band.len(),
            &mut front,
            arch_id,
            text.as_ptr(),
            text.len(),
            &mut out,
        )
    };
    if rc != 0 {
        return refused(COMPILE, 0);
    }
    Ok((
        front,
        Compiled {
            binary_off: out.binary_off,
            binary_id: out.binary_id,
            entry: out.entry,
            code_len: out.code_len,
        },
    ))
}

/// The answer of link: the Impl, the Source and the Binary, laid.
#[derive(Debug, Clone, Copy)]
pub struct Linked {
    /// The Impl link wrote.
    pub impl_id: u64,
    /// Where it landed.
    pub impl_off: usize,
    /// The Source object.
    pub source_id: u64,
    /// Where it landed.
    pub source_off: usize,
    /// The Binary object.
    pub binary_id: u64,
    /// Where it landed.
    pub binary_off: usize,
    /// code.binary.entry.
    pub entry: usize,
    /// The PIC bytes in the Binary's payload.
    pub code_len: usize,
    /// The alias table's size (slot -> Impl id).
    pub nslots: usize,
}

/// Link one function: parse + emit the unit text, write the
/// Source object, the Impl and the Binary. `alias_impls` names
/// the Impl id of every slot the parse found (in slot order).
pub fn link(
    band: &mut [u8],
    frontier: usize,
    arch_id: u64,
    text: &[u8],
    alias_impls: &[u64],
    bridge: Option<ffi::pymergetic_rxf_intrinsic_compiler_bridge_t>,
) -> BandResult<(usize, Linked)> {
    let mut front = frontier;
    let mut out = unsafe { std::mem::zeroed::<ffi::pymergetic_rxf_intrinsic_compiler_linked_t>() };
    let rc = unsafe {
        ffi::pymergetic_rxf_intrinsic_compiler_link(
            band.as_mut_ptr(),
            band.len(),
            &mut front,
            arch_id,
            text.as_ptr(),
            text.len(),
            alias_impls.as_ptr(),
            alias_impls.len() as u32,
            bridge.unwrap_or(None),
            &mut out,
        )
    };
    if rc != 0 {
        return refused(LINK, 0);
    }
    Ok((
        front,
        Linked {
            impl_id: out.impl_id,
            impl_off: out.impl_off,
            source_id: out.source_id,
            source_off: out.source_off,
            binary_id: out.binary_id,
            binary_off: out.binary_off,
            entry: out.entry,
            code_len: out.code_len,
            nslots: out.nslots as usize,
        },
    ))
}
