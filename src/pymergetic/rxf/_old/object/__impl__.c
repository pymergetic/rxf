/* The snippets of the object library: the functions that are also machine code.
 *
 * The same functions serve twice: as the host library (nanobind, the tests) and,
 * compiled one by one, as the flat machine code that lies in the band as an
 * intrinsic object. For that a function has to be a SNIPPET, written in the
 * subset of C below. Compiled freestanding it is then only bytes: no
 * relocation, no data, no call into a runtime library, so it runs at any
 * address.
 *
 *   allowed    fixed-width integers, structs and bit-fields, enums, pointers,
 *              if, loops, switch with few cases, calls to snippet helpers
 *              (PYMERGETIC_RXF_OBJECT_SNIPPET, they are built into the caller)
 *   forbidden  the C library, globals and string literals, function pointers,
 *              floating point, varargs, and the compiler's builtins that can
 *              become a library call (popcount, memcpy, memset)
 *
 * The compile that makes the blobs also switches off what could turn code into
 * data: jump tables, tables for a switch, vector registers, and the merging of
 * neighbouring byte operations into one with a constant from memory
 * (tests/test_rxf_snippets.py holds the flags).
 *
 * Each wrapper below names one function of the library with external linkage,
 * so that one compile turns it into one section (-ffunction-sections), which is
 * one blob. tests/test_rxf_snippets.py builds this file freestanding, checks
 * that every blob is flat, runs the bytes, and compares them with the same
 * function built the usual way and with the law of the format. */

#include "form.h"

const uint8_t *pymergetic_rxf_object_snippet_caps_at(const pymergetic_rxf_object_t *object, unsigned n) {
    return pymergetic_rxf_object_caps_at(object, n);
}

uint8_t *pymergetic_rxf_object_snippet_caps_add_at(pymergetic_rxf_object_t *object, unsigned n) {
    return pymergetic_rxf_object_caps_add_at(object, n);
}

const pymergetic_rxf_object_words_header_caps_2_t *pymergetic_rxf_object_snippet_caps_2(
    const pymergetic_rxf_object_t *object) {
    return pymergetic_rxf_object_caps_2(object);
}

unsigned pymergetic_rxf_object_snippet_caps_bytes(const pymergetic_rxf_object_t *object) {
    return pymergetic_rxf_object_caps_bytes(object);
}

pymergetic_rxf_object_t *pymergetic_rxf_object_snippet_place(uint8_t *at) {
    return pymergetic_rxf_object_place(at);
}

int pymergetic_rxf_object_snippet_exists(const pymergetic_rxf_object_t *object) {
    return pymergetic_rxf_object_exists(object);
}

uint64_t pymergetic_rxf_object_snippet_words_mask(const pymergetic_rxf_object_t *object) {
    return pymergetic_rxf_object_words_mask(object);
}

int32_t pymergetic_rxf_object_snippet_layout(
    const pymergetic_rxf_object_t *object, uint64_t avail, int64_t fixed, pymergetic_rxf_object_layout_t *out) {
    return pymergetic_rxf_object_layout(object, avail, fixed, out);
}

uint64_t pymergetic_rxf_object_snippet_word_offset(const pymergetic_rxf_object_layout_t *layout, unsigned role) {
    return pymergetic_rxf_object_word_offset(layout, role);
}

int32_t pymergetic_rxf_object_snippet_word_set(
    pymergetic_rxf_object_t *object, const pymergetic_rxf_object_layout_t *layout, unsigned role,
    uint64_t value) {
    return pymergetic_rxf_object_word_set(object, layout, role, value);
}

int32_t pymergetic_rxf_object_snippet_weight_set(
    pymergetic_rxf_object_t *object, const pymergetic_rxf_object_layout_t *layout, uint64_t value) {
    return pymergetic_rxf_object_weight_set(object, layout, value);
}

int32_t pymergetic_rxf_object_snippet_type_set(
    pymergetic_rxf_object_t *object, const pymergetic_rxf_object_layout_t *layout, uint64_t value) {
    return pymergetic_rxf_object_type_set(object, layout, value);
}

void pymergetic_rxf_object_snippet_form_init(pymergetic_rxf_object_form_t *form) {
    pymergetic_rxf_object_form_init(form);
}

void pymergetic_rxf_object_snippet_form_bits(pymergetic_rxf_object_form_t *form, unsigned n, unsigned mask) {
    pymergetic_rxf_object_form_bits(form, n, mask);
}

void pymergetic_rxf_object_snippet_form_word(pymergetic_rxf_object_form_t *form, unsigned role) {
    pymergetic_rxf_object_form_word(form, role);
}

void pymergetic_rxf_object_snippet_form_type(pymergetic_rxf_object_form_t *form, uint64_t type) {
    pymergetic_rxf_object_form_type(form, type);
}

void pymergetic_rxf_object_snippet_form_payload(pymergetic_rxf_object_form_t *form, uint64_t length, int64_t fixed) {
    pymergetic_rxf_object_form_payload(form, length, fixed);
}

void pymergetic_rxf_object_snippet_form_name(pymergetic_rxf_object_form_t *form, uint8_t length) {
    pymergetic_rxf_object_form_name(form, length);
}

void pymergetic_rxf_object_snippet_form_context(pymergetic_rxf_object_form_t *form, uint8_t words) {
    pymergetic_rxf_object_form_context(form, words);
}

int32_t pymergetic_rxf_object_snippet_form_size(const pymergetic_rxf_object_form_t *form, uint64_t *size) {
    return pymergetic_rxf_object_form_size(form, size);
}

int32_t pymergetic_rxf_object_snippet_form_make(
    uint8_t *at, uint64_t avail, const pymergetic_rxf_object_form_t *form, uint64_t *size) {
    return pymergetic_rxf_object_form_make(at, avail, form, size);
}
