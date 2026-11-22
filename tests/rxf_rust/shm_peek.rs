//! A Rust reader on a shared arena: it maps the file read-only, opens the band without copying it, and lists the
//! objects through the C door of the core, in the lines that `shm_tool peek` and the python reader print.
//!
//! `shm_peek PATH`. Built with the object files of the core and run by `tests/test_rxf_shared.py`.
#![deny(warnings)]

use std::fs::File;
use std::io::Write;
use std::os::raw::{c_int, c_long, c_uint, c_void};
use std::os::unix::io::AsRawFd;
use std::process::ExitCode;

const STATUS_OK: i32 = 0;
const WORLD_FRONTIER: c_uint = 1;
const WORLD_MINT: c_uint = 2;
const WORLD_HOLE_COUNT: c_uint = 4;
const ROLE_IDENTITY_ME: c_uint = 3;
const PROT_READ: c_int = 1;
const MAP_SHARED: c_int = 1;

/// `pymergetic_rxf_object_layout_t` (object/layout.h): 80 bytes.
#[repr(C)]
#[derive(Default)]
struct Layout {
    kind: u64,
    payload_len: u64,
    words_at: u64,
    context_at: u64,
    payload_at: u64,
    name_at: u64,
    size: u64,
    words_mask: u64,
    caps_len: u8,
    type_width: u8,
    payload_width: u8,
    name_len: u8,
    context_len: u8,
    has_payload: u8,
    has_name: u8,
    has_context: u8,
    has_weight: u8,
    weight_at: u8,
    weight: u8,
}

const _: () = assert!(std::mem::size_of::<Layout>() == 80);

extern "C" {
    fn mmap(
        addr: *mut c_void,
        len: usize,
        prot: c_int,
        flags: c_int,
        fd: c_int,
        offset: c_long,
    ) -> *mut c_void;
    fn pymergetic_rxf_arena_open(band: *const u8, size: u64) -> i32;
    fn pymergetic_rxf_arena_world_get(band: *const u8, field: c_uint, value: *mut u64) -> i32;
    fn pymergetic_rxf_arena_layout_at(band: *const u8, at: u64, out: *mut Layout) -> i32;
    fn pymergetic_rxf_object_snippet_word_offset(layout: *const Layout, role: c_uint) -> u64;
}

/// A position or length of the band as an index: the band is mapped, so it fits the address space.
fn index(value: u64) -> usize {
    usize::try_from(value).unwrap_or(usize::MAX)
}

fn world(band: *const u8, field: c_uint) -> u64 {
    let mut value = 0;
    // SAFETY: the band was opened by the core, and `value` is a place for one number.
    unsafe { pymergetic_rxf_arena_world_get(band, field, &raw mut value) };
    value
}

fn main() -> ExitCode {
    let Some(path) = std::env::args().nth(1) else {
        eprintln!("usage: shm_peek PATH");
        return ExitCode::from(2);
    };
    let Ok(file) = File::open(&path) else {
        eprintln!("cannot open {path}");
        return ExitCode::from(1);
    };
    let size = file.metadata().map_or(0, |meta| meta.len());
    // SAFETY: a shared read-only mapping of a whole file; the mapping stays for the life of the process.
    let map = unsafe {
        mmap(
            std::ptr::null_mut(),
            index(size),
            PROT_READ,
            MAP_SHARED,
            file.as_raw_fd(),
            0,
        )
    };
    if map as isize == -1 {
        eprintln!("mmap failed");
        return ExitCode::from(1);
    }
    let band = map as *const u8;
    // SAFETY: `band` points at `size` readable bytes.
    let status = unsafe { pymergetic_rxf_arena_open(band, size) };
    if status != STATUS_OK {
        eprintln!("open: status {status}");
        return ExitCode::from(1);
    }
    let frontier = world(band, WORLD_FRONTIER);
    let mut out = std::io::stdout().lock();
    let _ = writeln!(
        out,
        "world {frontier} {} {}",
        world(band, WORLD_MINT),
        world(band, WORLD_HOLE_COUNT)
    );
    let mut at = 0u64;
    while at < frontier {
        let mut layout = Layout::default();
        // SAFETY: `at` is below the frontier of an arena that the core opened; `layout` is 80 bytes.
        if unsafe { pymergetic_rxf_arena_layout_at(band, at, &raw mut layout) } != STATUS_OK {
            eprintln!("layout at {at}");
            return ExitCode::from(1);
        }
        // SAFETY: the layout is the one the core just made.
        let offset = unsafe {
            pymergetic_rxf_object_snippet_word_offset(&raw const layout, ROLE_IDENTITY_ME)
        };
        if offset != 0 {
            // SAFETY: the word lies inside the object, which lies inside the band.
            let id =
                unsafe { std::ptr::read_unaligned(band.add(index(at + offset)).cast::<u64>()) };
            let kind = if layout.type_width != 0 {
                layout.kind
            } else {
                0
            };
            let _ = write!(out, "{id} {at} {} {kind} ", layout.size);
            if layout.has_name != 0 {
                // SAFETY: the name lies inside the object.
                let name = unsafe {
                    std::slice::from_raw_parts(
                        band.add(index(at + layout.name_at)),
                        usize::from(layout.name_len),
                    )
                };
                let _ = out.write_all(name);
            }
            let _ = writeln!(out);
        }
        at += layout.size;
    }
    ExitCode::SUCCESS
}
