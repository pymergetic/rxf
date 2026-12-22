//! pymergetic-rxf — the rust seat of the RXF byte-band package.
//!
//! THE FIFTH SEAT (docs/specs/architecture/module-layout.md — the
//! spelling table): rxf already had four seats — C11, C++20,
//! nanobind and python — each building the SAME floor units from
//! the same headers and proving the same tour. This crate is the
//! fifth: Rust over the same C faces, bindgen-generated (the
//! owner's settled choice: bindgen, never handwritten FFI),
//! following the wasmmod precedent (`Cargo.toml` in the package
//! root beside `pyproject.toml`, `crate-type = rlib`, sources
//! under `src/pymergetic/rxf/rs/`).
//!
//! # The crate layout decision (one crate, not a sys-split)
//!
//! One crate, two faces inside it:
//!
//! * [`ffi`] — the raw bindgen output, regenerated into
//!   `src/pymergetic/rxf/rs/ffi.rs` by `build.rs` and COMMITTED
//!   (hermetic builds: `cargo test` never needs libclang; the
//!   `ffi_sync` test re-generates and diffs, so a header change
//!   without a regenerated `ffi.rs` fails the suite).
//! * [`rxf`] — the handwritten safe face: thin wrappers, one per
//!   door this round proves, mapping the house C convention
//!   (0/-1 returns, refusal words) onto `Result`.
//!
//! The house will likely want a `-sys` split later (a bare
//! `pymergetic-rxf-sys` crate that owns the raw bindgen face and
//! the cc build, with this crate holding only the safe wrappers) —
//! the day a second crate links the same floor. Until then one
//! crate keeps the seat simple: one `cargo test` proves the
//! bindings AND the wrappers together, and no consumer of the
//! safe face can accidentally reach the raw FFI without writing
//! `unsafe` first.
//!
//! # The error-mapping law
//!
//! The floor's doors answer the house convention: 0 on success,
//! -1 on refusal — and where the API's answer carries a refusal
//! WORD naming the refused construct (lower's `refuse`, print's
//! `refuse`), the word rides the error. The safe face maps:
//!
//! * `0` → `Ok(answer)`
//! * `-1` → `Err(BandError::Refused { door, word })` — `door` is
//!   the C door's path spelling, `word` the refusal word when the
//!   door answers one (0 when it does not)
//!
//! Wrappers wrap, they never invent: every wrapper calls exactly
//! one C door, no wrapper re-tells a walk the floor already owns.
//!
//! # The linking law
//!
//! `build.rs` compiles the floor with the `cc` crate — the same
//! unit set `bind/CMakeLists.txt` builds for the python wheel
//! (`rxf_floor`), with the same strict flags the C seats use
//! (`-Wall -Wextra -Werror`). The rust seat is INDEPENDENT of the
//! wheel: it links its own copy of the same sources and never
//! touches the built extension.

#[path = "pymergetic/rxf.rs"]
pub mod rxf;
