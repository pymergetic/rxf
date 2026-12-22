//! The operator doors (word.*, field.*, value.copy) — one thin
//! wrapper per door of the op cluster. The doors answer plain
//! words (no Result: the C doors never refuse — an operator is
//! total), matching their C ABI.

use crate::rxf::ffi;

/// word.add: the two operand words summed.
pub fn word_add(a: u64, b: u64) -> u64 {
    unsafe { ffi::pymergetic_rxf_intrinsic_op_word_add(a, b) }
}

/// word.sub: the second subtracted from the first.
pub fn word_sub(a: u64, b: u64) -> u64 {
    unsafe { ffi::pymergetic_rxf_intrinsic_op_word_sub(a, b) }
}

/// word.mul: the product.
pub fn word_mul(a: u64, b: u64) -> u64 {
    unsafe { ffi::pymergetic_rxf_intrinsic_op_word_mul(a, b) }
}

/// word.div: the quotient.
pub fn word_div(a: u64, b: u64) -> u64 {
    unsafe { ffi::pymergetic_rxf_intrinsic_op_word_div(a, b) }
}

/// word.mod: the remainder.
pub fn word_mod(a: u64, b: u64) -> u64 {
    unsafe { ffi::pymergetic_rxf_intrinsic_op_word_mod(a, b) }
}

/// word.lt: 1 when the first is less.
pub fn word_lt(a: u64, b: u64) -> u64 {
    unsafe { ffi::pymergetic_rxf_intrinsic_op_word_lt(a, b) }
}

/// word.gt: 1 when the first is greater.
pub fn word_gt(a: u64, b: u64) -> u64 {
    unsafe { ffi::pymergetic_rxf_intrinsic_op_word_gt(a, b) }
}

/// word.le: 1 when the first is less or equal.
pub fn word_le(a: u64, b: u64) -> u64 {
    unsafe { ffi::pymergetic_rxf_intrinsic_op_word_le(a, b) }
}

/// word.ge: 1 when the first is greater or equal.
pub fn word_ge(a: u64, b: u64) -> u64 {
    unsafe { ffi::pymergetic_rxf_intrinsic_op_word_ge(a, b) }
}

/// word.eq: 1 when the words are equal.
pub fn word_eq(a: u64, b: u64) -> u64 {
    unsafe { ffi::pymergetic_rxf_intrinsic_op_word_eq(a, b) }
}

/// word.ne: 1 when the words differ.
pub fn word_ne(a: u64, b: u64) -> u64 {
    unsafe { ffi::pymergetic_rxf_intrinsic_op_word_ne(a, b) }
}

/// word.not: 1 when the word is 0.
pub fn word_not(a: u64) -> u64 {
    unsafe { ffi::pymergetic_rxf_intrinsic_op_word_not(a) }
}

/// word.neg: 0 - a.
pub fn word_neg(a: u64) -> u64 {
    unsafe { ffi::pymergetic_rxf_intrinsic_op_word_neg(a) }
}

/// field.get: the little-endian word of `width` bytes at the
/// front of `at`.
pub fn field_get(at: &[u8], width: u64) -> u64 {
    unsafe { ffi::pymergetic_rxf_intrinsic_op_field_get(at.as_ptr(), width) }
}

/// field.set: the word into the `width` front bytes of `at`,
/// little-endian. Answers `v` — the word it wrote.
pub fn field_set(at: &mut [u8], width: u64, v: u64) -> u64 {
    unsafe { ffi::pymergetic_rxf_intrinsic_op_field_set(at.as_mut_ptr(), width, v) }
}

/// value.copy: the word itself (the shallow copy).
pub fn value_copy(v: u64) -> u64 {
    unsafe { ffi::pymergetic_rxf_intrinsic_op_value_copy(v) }
}

/// The name of the door a slot names ("word_add", …), the C
/// package face's own spelling door. Answers `None` when the
/// slot is not one of the operator doors.
pub fn name_of(slot: u64) -> Option<&'static str> {
    let raw = unsafe { ffi::pymergetic_rxf_intrinsic_op_name_of(slot) };
    if raw.is_null() {
        return None;
    }
    // SAFETY: the C door answers a static table entry — a
    // NUL-terminated literal the package owns for the process's
    // lifetime.
    let bytes = unsafe { std::ffi::CStr::from_ptr(raw) };
    bytes.to_str().ok()
}
