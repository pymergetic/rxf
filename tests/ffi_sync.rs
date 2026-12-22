//! The bindgen sync law: the committed `src/pymergetic/rxf/rs/
//! ffi.rs` must equal a fresh generation over the C faces.
//!
//! Hermetic builds (the crate root's law): `cargo test` compiles
//! against the COMMITTED ffi.rs and needs no libclang. This test
//! re-runs bindgen (build-dependency, libclang present whenever
//! the crate itself was built) and diffs the fresh output against
//! the committed file — a header change without a regenerated
//! commit fails here, never silently.

use std::path::Path;

#[test]
fn committed_ffi_matches_a_fresh_bindgen() {
    let manifest = Path::new(env!("CARGO_MANIFEST_DIR"));
    let out_dir = std::env::var("OUT_DIR").expect(
        "OUT_DIR is set for integration tests only through the build script; run via cargo",
    );
    // The build script already regenerated ffi.rs into OUT_DIR on
    // this build (its rerun-if-changed covers every header) — diff
    // that fresh generation against the committed copy.
    let fresh = Path::new(&out_dir).join("ffi.rs");
    let committed = manifest.join("src/pymergetic/rxf/rs/ffi.rs");
    let fresh_text = std::fs::read_to_string(&fresh).unwrap_or_else(|e| {
        panic!(
            "the fresh bindgen output is missing at {}: {e}",
            fresh.display()
        )
    });
    let committed_text = std::fs::read_to_string(&committed)
        .unwrap_or_else(|e| panic!("the committed ffi.rs is missing: {e}"));
    assert!(
        normalize(&fresh_text) == normalize(&committed_text),
        concat!(
            "the committed ffi.rs is out of sync with the C faces: regenerate with\n",
            "  cargo build && cp target/.../out/ffi.rs src/pymergetic/rxf/rs/ffi.rs\n",
            "(or run build.rs's copy step) and commit it"
        )
    );
}

/// Compare ignoring line-ending and trailing-whitespace noise.
fn normalize(s: &str) -> String {
    s.lines().map(str::trim_end).collect::<Vec<_>>().join("\n")
}

#[test]
fn the_wrapped_set_is_pinned() {
    // The safe face wraps exactly these C doors this round (the
    // crate docs' list): every wrapper calls exactly one C door,
    // and the FFI face exposes every linked door — the pin keeps
    // a wrapper rename from drifting the seat's law.
    let wrapped: &[&str] = &[
        "pymergetic_rxf_intrinsic_core_measure",
        "pymergetic_rxf_intrinsic_core_find",
        "pymergetic_rxf_intrinsic_core_word_get",
        "pymergetic_rxf_intrinsic_core_word_set",
        "pymergetic_rxf_intrinsic_core_len_get",
        "pymergetic_rxf_intrinsic_core_bytes_get",
        "pymergetic_rxf_intrinsic_core_bytes_set",
        "pymergetic_rxf_intrinsic_core_make_measure",
        "pymergetic_rxf_intrinsic_core_make_write",
        "pymergetic_rxf_intrinsic_band_open",
        "pymergetic_rxf_intrinsic_band_walk",
        "pymergetic_rxf_intrinsic_band_write",
        "pymergetic_rxf_intrinsic_band_save",
        "pymergetic_rxf_intrinsic_index_lookup",
        "pymergetic_rxf_intrinsic_index_mint",
        "pymergetic_rxf_intrinsic_bootstrap_setup",
        "pymergetic_rxf_intrinsic_flow_lower",
        "pymergetic_rxf_intrinsic_flow_print",
        "pymergetic_rxf_intrinsic_flow_run",
        "pymergetic_rxf_intrinsic_flow_run_of",
        "pymergetic_rxf_intrinsic_flow_value_make",
        "pymergetic_rxf_intrinsic_flow_compose_make",
    ];
    // every wrapped door exists in the committed FFI face
    let committed = std::fs::read_to_string(
        Path::new(env!("CARGO_MANIFEST_DIR")).join("src/pymergetic/rxf/rs/ffi.rs"),
    )
    .expect("the committed ffi.rs");
    for door in wrapped {
        assert!(
            committed.contains(&format!("pub fn {door}(")),
            "the wrapped door {door} is missing from the committed FFI face"
        );
    }
    // the count: the wrappers this round
    assert_eq!(
        wrapped.len(),
        22,
        "the wrapper set grew — update the crate docs and this pin"
    );
}
