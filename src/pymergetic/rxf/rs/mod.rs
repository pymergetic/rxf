//! The safe face of the rust seat: thin wrappers over the raw
//! FFI, one per door this round proves.
//!
//! THE ERROR-MAPPING LAW (crate root, spelled once here): the
//! floor's doors answer the house convention — 0 on success, -1
//! on refusal. The safe face maps that onto `Result`:
//!
//! * `0` → `Ok(..)`
//! * `-1` → `Err(BandError { door, word })` — `door` is the C
//!   door's path spelling (`pymergetic.rxf.intrinsic.band.open`),
//!   `word` the refusal word where the API answers one
//!   (lower/print: the construct word; the rest: 0).
//!
//! Wrappers wrap, they never invent: every wrapper calls exactly
//! one C door. No wrapper re-tells a walk the floor already owns
//! (the header walk lives in `core/__init__.h` and is reached
//! through the doors — measure, word_get, len_get, bytes_get).
//!
//! THE WRAPPED SET (the housekeeping round H1 closed the TODO:
//! every door with a linked C unit is wrapped; the wrapper-pin
//! test in tests/ffi_sync.rs holds the list):
//!
//! * core: measure, find, word_get, word_set, len_get, bytes_get,
//!   bytes_set, make (measure+write as one step), init, call_live,
//!   call_pin, call_unpin
//! * band: open, walk, write, save
//! * flow: lower, print (+print_into), run (the runner loop),
//!   run_arch, run_of (the whole-program door — round 15's law:
//!   alias pairs, no stand-in), step, value_make, value_word +
//!   value_word_write (the payload word of an id), compose
//! * index: lookup, mint, next, build_collect, drop, mint_pool,
//!   fill, take (the placeholder mint's pool doors — P2A)
//! * bootstrap: setup, setup_arch, pack, pack_seated, unpack,
//!   seat_scan
//! * compiler: lex, parse, emit, compile, link
//! * edition: make, move, release
//! * alloc: make, free, compact, of (the weight ladder — a
//!   header snippet, spelled from the same constants)
//! * compress: pack, unpack
//! * run: make, grow, park, resume, release
//! * op: the 16 operator doors + name_of
//!
//! The doors NOT wrapped, honestly: the static-inline snippets
//! of the package faces (bootstrap's scan/seat-entry, the
//! value-word helpers) carry no symbol to link — their answers
//! ride through the doors that own the walk (seat_scan IS a
//! linked unit and wrapped; the entry constant answers 0).

use crate::rxf::ffi;

/// The door path of a refusal — the C face's spelling, e.g.
/// `pymergetic.rxf.intrinsic.band.open`.
pub type Door = &'static str;

/// A band error: a door refused.
///
/// The word carries the refusal word where the API answers one
/// (lower's construct words, print's shape/stream/room words);
/// 0 where the door refuses without a word.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct BandError {
    /// The C door that refused, by path spelling.
    pub door: Door,
    /// The refusal word where the door answers one; 0 otherwise.
    pub word: u64,
}

impl std::fmt::Display for BandError {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        write!(f, "{} refused", self.door)?;
        if self.word != 0 {
            write!(f, " (word {})", self.word)?;
        }
        Ok(())
    }
}

impl std::error::Error for BandError {}

/// `BandError::Refused` spelled short — the house convention is
/// 0/-1; the wrappers answer `Result<_, BandError>`.
pub type BandResult<T> = Result<T, BandError>;

/// Refuse shorthand: a door answered -1.
fn refused<T>(door: Door, word: u64) -> BandResult<T> {
    Err(BandError { door, word })
}

/// A word place: (caps byte k, bit) names the word (bit-map.md).
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Word {
    /// Which caps byte (1..7).
    pub caps_k: u8,
    /// Which bit of it.
    pub bit: u8,
}

/// The length fields (len_get.h): size, payload, trash, name.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum LenWhich {
    Size,
    Payload,
    Trash,
    Name,
}

impl From<LenWhich> for ffi::pymergetic_rxf_intrinsic_core_len_which_t {
    fn from(w: LenWhich) -> Self {
        match w {
            LenWhich::Size => ffi::pymergetic_rxf_intrinsic_core_len_which_t_pymergetic_rxf_intrinsic_core_len_size,
            LenWhich::Payload => ffi::pymergetic_rxf_intrinsic_core_len_which_t_pymergetic_rxf_intrinsic_core_len_payload,
            LenWhich::Trash => ffi::pymergetic_rxf_intrinsic_core_len_which_t_pymergetic_rxf_intrinsic_core_len_trash,
            LenWhich::Name => ffi::pymergetic_rxf_intrinsic_core_len_which_t_pymergetic_rxf_intrinsic_core_len_name,
        }
    }
}

/// The byte ranges (bytes_get.h): payload, name.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum BytesWhich {
    Payload,
    Name,
}

impl BytesWhich {
    fn raw(self) -> ffi::pymergetic_rxf_intrinsic_core_bytes_which_t {
        match self {
            BytesWhich::Payload => ffi::pymergetic_rxf_intrinsic_core_bytes_which_t_pymergetic_rxf_intrinsic_core_bytes_payload,
            BytesWhich::Name => ffi::pymergetic_rxf_intrinsic_core_bytes_which_t_pymergetic_rxf_intrinsic_core_bytes_name,
        }
    }

    fn raw_set(self) -> ffi::pymergetic_rxf_intrinsic_core_bytes_set_which_t {
        match self {
            BytesWhich::Payload => ffi::pymergetic_rxf_intrinsic_core_bytes_set_which_t_pymergetic_rxf_intrinsic_core_bytes_set_payload,
            BytesWhich::Name => ffi::pymergetic_rxf_intrinsic_core_bytes_set_which_t_pymergetic_rxf_intrinsic_core_bytes_set_name,
        }
    }
}

/// The opened band (band/__init__.h): the world words.
#[derive(Debug, Clone, Copy)]
pub struct Opened {
    /// The offset of the root: always 0 (the root is the band's start).
    pub root_off: usize,
    /// band.world.offset: where the loader put the band.
    pub world_offset: u64,
    /// band.world.size: the size of the band in bytes.
    pub world_size: u64,
    /// band.world.mint: the next fresh id.
    pub world_mint: u64,
    /// band.world.end: the id of the last border.
    pub world_end: u64,
    /// border.weight of the root: the highest.
    pub border_weight: u64,
}

/// One walk step (band/walk.h): where the object stands, its size, its id.
#[derive(Debug, Clone, Copy)]
pub struct Walked {
    /// The band offset of the object's gate.
    pub off: usize,
    /// Its size, gate to end, padded.
    pub len: usize,
    /// identity.me, when the object carries it.
    pub id: Option<u64>,
}

/// The allocation & sections doors — make, free, compact, of.
pub mod alloc;
/// The band tour: every door the rust seat proves, one wrapper per door.
pub mod band;
/// The bootstrap doors — setup, setup_arch, pack, pack_seated,
/// unpack, seat_scan.
pub mod bootstrap;
/// The compiler doors — lex, parse, emit, compile, link.
pub mod compiler;
/// The compress doors — pack, unpack.
pub mod compress;
/// The object doors (core) — measure, words, bytes, find, make,
/// init, the call bind/pin/unpin.
pub mod core;
/// The edition doors — make, move, release.
pub mod edition;
/// The flow doors — lower, print, run, run_arch, run_of, step,
/// value, compose.
pub mod flow;
/// The id & index doors — lookup, mint, next, build_collect, drop.
pub mod index;
/// The operator doors — word.*, field.*, value.copy, name_of.
pub mod op;
/// The run doors — make, grow, park, resume, release.
pub mod run;
