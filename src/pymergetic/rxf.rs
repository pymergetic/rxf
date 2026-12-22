//! The pymergetic.rxf module face of the rust seat.
//!
//! Mirrors the tree the other seats speak (module-layout.md: the
//! path is the name): `ffi` is the bindgen output over the C
//! faces, `intrinsic` the safe wrappers split per cluster. The
//! tests (`tests/seat.rs`) hold the tour proof.

// The allow set of the generated face: bindgen spells C names
// verbatim (pymergetic_rxf_*, lower case, snake case) — the law
// is the C face's spelling, not rust style.
#[allow(
    non_camel_case_types,
    non_snake_case,
    non_upper_case_globals,
    dead_code,
    improper_ctypes_definitions,
    clippy::missing_safety_doc,
    clippy::ptr_offset_with_cast,
    clippy::undocumented_unsafe_blocks,
    clippy::transmute_ptr_to_ptr,
    clippy::useless_transmute,
    clippy::too_many_arguments
)]
#[path = "rxf/rs/ffi.rs"]
pub mod ffi;

#[path = "rxf/rs/mod.rs"]
pub mod intrinsic;

pub use intrinsic::{BandError, LenWhich, Opened, Word};
