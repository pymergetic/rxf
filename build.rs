//! The rust seat's build: bindgen over the C faces + cc over the
//! floor units. All in one build script because Cargo allows
//! exactly one per crate (the wasmmod precedent).
//!
//! 1. BINDGEN: `wrapper.h` (the package root) includes the same
//!    cluster package faces and leaf headers the C++ seats use;
//!    bindgen writes the FFI to `$OUT_DIR/ffi.rs`. The file is
//!    COMMITTED at `src/pymergetic/rxf/rs/ffi.rs` — the crate
//!    builds against the committed copy (hermetic: `cargo test`
//!    needs no libclang), and the `ffi_sync` test re-runs bindgen
//!    and diffs, so a header edit without a regenerated commit
//!    fails the seat, not a silent stale binding.
//!
//!    Why generate into OUT_DIR and commit a copy, instead of
//!    bindgen writing straight into src/? Because cargo's docs
//!    forbid build scripts mutating the source tree, and because
//!    the sync test needs a fresh generation to diff against —
//!    OUT_DIR is the natural scratch space for both.
//!
//! 2. CC: the floor units — the same set `bind/CMakeLists.txt`
//!    builds into `rxf_floor` for the python wheel, with the same
//!    strict flags the C seats compile under (`-Wall -Wextra
//!    -Werror`; the CMake target also carries `-Wconversion
//!    -Wshadow -Wpedantic` and so does this build). The sources
//!    are freestanding-clean (no libc in the door units), so the
//!    cc build mirrors the C seat builds exactly.

use std::path::Path;

fn main() {
    let manifest = std::env::var("CARGO_MANIFEST_DIR").expect("CARGO_MANIFEST_DIR");
    let root = Path::new(&manifest);

    // ---- 1. bindgen: the FFI face --------------------------------
    println!("cargo:rerun-if-changed=wrapper.h");
    // every header the wrapper pulls in decides regeneration too
    for cluster in ["types", "intrinsic"] {
        let dir = root.join("src/pymergetic/rxf").join(cluster);
        collect_headers(&dir, &mut |p| {
            println!("cargo:rerun-if-changed={}", p.display());
        });
    }

    let bindings = bindgen::Builder::default()
        .header("wrapper.h")
        .clang_arg(format!("-I{}", root.join("src").display()))
        .allowlist_item("pymergetic_rxf_.*")
        .allowlist_item("PYMERGETIC_RXF_.*")
        .derive_debug(false)
        .generate()
        .expect("bindgen over the rxf C faces failed");

    let out_dir = std::env::var("OUT_DIR").expect("OUT_DIR");
    let generated = Path::new(&out_dir).join("ffi.rs");
    bindings.write_to_file(&generated).unwrap();

    // ---- 2. cc: the floor units ----------------------------------
    // The unit set of bind/CMakeLists.txt's rxf_floor (the python
    // seat's wheel builds these); the rust seat links its own
    // copy — independent of the wheel.
    let pkg = root.join("src/pymergetic/rxf");
    let units = [
        // core
        "intrinsic/core/measure.c",
        "intrinsic/core/word_get.c",
        "intrinsic/core/word_set.c",
        "intrinsic/core/len_get.c",
        "intrinsic/core/bytes_get.c",
        "intrinsic/core/bytes_set.c",
        "intrinsic/core/find.c",
        "intrinsic/core/make.c",
        "intrinsic/core/call.c",
        // band
        "intrinsic/band/open.c",
        "intrinsic/band/walk.c",
        "intrinsic/band/write.c",
        "intrinsic/band/save.c",
        // index
        "intrinsic/index/lookup.c",
        "intrinsic/index/next.c",
        "intrinsic/index/build.c",
        "intrinsic/index/chain.c",     // the truth chain's resolver (CH)
        "intrinsic/index/mint_pool.c", // the placeholder mint's draw (P2A)
        "intrinsic/index/fill.c",      // the placeholder mint's fill (P2A)
        "intrinsic/index/take.c",      // the placeholder mint's consume/relocation (P2A)
        // bootstrap
        "intrinsic/bootstrap/pack.c",
        "intrinsic/bootstrap/unpack.c",
        "intrinsic/bootstrap/setup.c",
        // compiler
        "intrinsic/compiler/lex.c",
        "intrinsic/compiler/parse.c",
        "intrinsic/compiler/emit.c",
        "intrinsic/compiler/compile.c",
        "intrinsic/compiler/tier.c", // the tier's stream emit (T1)
        // flow
        "intrinsic/flow/value.c",
        "intrinsic/flow/compose.c",
        "intrinsic/flow/step.c",
        "intrinsic/flow/run.c",
        "intrinsic/flow/lower.c",
        "intrinsic/flow/print.c",
        // op
        "intrinsic/op/__init__.c",
        "intrinsic/op/word_add.c",
        "intrinsic/op/word_sub.c",
        "intrinsic/op/word_mul.c",
        "intrinsic/op/word_div.c",
        "intrinsic/op/word_mod.c",
        "intrinsic/op/word_lt.c",
        "intrinsic/op/word_gt.c",
        "intrinsic/op/word_le.c",
        "intrinsic/op/word_ge.c",
        "intrinsic/op/word_eq.c",
        "intrinsic/op/word_ne.c",
        "intrinsic/op/word_not.c",
        "intrinsic/op/word_neg.c",
        "intrinsic/op/field_get.c",
        "intrinsic/op/field_set.c",
        "intrinsic/op/value_copy.c",
        // edition
        "intrinsic/edition/make.c",
        "intrinsic/edition/move.c",
        "intrinsic/edition/release.c",
        // alloc (round H1's nachzug: the placement doors link for the rust seat)
        "intrinsic/alloc/make.c",
        "intrinsic/alloc/free.c",
        "intrinsic/alloc/compact.c",
        "intrinsic/alloc/of.c",
        // compress
        "intrinsic/compress/pack.c",
        "intrinsic/compress/unpack.c",
        "intrinsic/compress/deflate.c",
        "intrinsic/compress/inflate.c",
        // run (the async runner cluster)
        "intrinsic/run/make.c",
        "intrinsic/run/grow.c",
        "intrinsic/run/park.c",
        "intrinsic/run/resume.c",
        "intrinsic/run/release.c",
        // index drop (the table ring's unhook)
        "intrinsic/index/drop.c",
        // bootstrap seat (the image scan door)
        "intrinsic/bootstrap/seat.c",
    ];
    let mut build = cc::Build::new();
    build
        .include(root.join("src"))
        .std("c11")
        // the C seats' strict flags (CMakeLists.txt's rxf_floor
        // target) — this seat compiles under the same law
        .flag_if_supported("-Wall")
        .flag_if_supported("-Wextra")
        .flag_if_supported("-Werror")
        .flag_if_supported("-Wconversion")
        .flag_if_supported("-Wshadow")
        .flag_if_supported("-Wpedantic")
        .warnings(true);
    for unit in units {
        let path = pkg.join(unit);
        println!("cargo:rerun-if-changed={}", path.display());
        build.file(path);
    }
    build.compile("rxf_floor");

    // the FFI links the floor: hand rustc the search path
    let out_dir = std::env::var("OUT_DIR").expect("OUT_DIR");
    println!("cargo:rustc-link-search=native={out_dir}");
    println!("cargo:rustc-link-lib=static=rxf_floor");
}

fn collect_headers(dir: &Path, emit: &mut dyn FnMut(&Path)) {
    let Ok(entries) = std::fs::read_dir(dir) else {
        return;
    };
    for entry in entries.flatten() {
        let path = entry.path();
        if path.is_dir() {
            collect_headers(&path, emit);
        } else if path.extension().is_some_and(|e| e == "h") {
            emit(&path);
        }
    }
}
