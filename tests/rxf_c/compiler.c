/* The compiler against the docs: the stages and the proof.
 *
 * lex → parse → emit → compile (docs/specs/architecture/
 * intrinsics.md — The compiler). The proof of round 1: the
 * emitted x86_64 bytes are real machine code — the test lays
 * them into executable memory, calls them through the SysV
 * convention, and compares the answer with the C arithmetic.
 * Built and run by tests/test_rxf_compiler.py in C11 and C++20.
 */

#include "pymergetic/rxf/intrinsic/band/__init__.h"
#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/compiler/__init__.h"
#include "pymergetic/rxf/intrinsic/compiler/compile.h"
#include "pymergetic/rxf/intrinsic/compiler/emit.h"
#include "pymergetic/rxf/intrinsic/compiler/lex.h"
#include "pymergetic/rxf/intrinsic/compiler/parse.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/types/object.h"

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>

static int failures;

static void check(int ok, const char *what) {
    if (!ok) {
        printf("FAIL: %s\n", what);
        ++failures;
    }
}

static void check_eq_u64(uint64_t got, uint64_t want, const char *what) {
    if (got != want) {
        printf("FAIL: %s: got %" PRIu64 ", want %" PRIu64 "\n", what, got, want);
        ++failures;
    }
}

/* the callable: the emitted bytes as a function of two u64s */
typedef uint64_t (*fn2)(uint64_t, uint64_t);

/* lay the bytes into executable memory */
static void *make_page(const uint8_t *code, size_t len) {
    void *page = mmap(NULL, 4096u, PROT_READ | PROT_WRITE | PROT_EXEC,
                      MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (page == MAP_FAILED) {
        return NULL;
    }
    memcpy(page, code, len);
    return page;
}

/* the data pointer becomes a function pointer through a union —
 * POSIX needs the cast, pedantic C11 refuses it directly. */
static fn2 page_as_fn(void *page) {
    union {
        void *data;
        fn2 fn;
    } cast;
    cast.data = page;
    return cast.fn;
}

/* run one expression against the emitted code and C */
static void prove(const char *text, uint64_t a, uint64_t b, uint64_t want, const char *what) {
    pymergetic_rxf_intrinsic_compiler_function_t fn;
    check(
        pymergetic_rxf_intrinsic_compiler_parse((const uint8_t *)text, strlen(text), &fn) == 0,
        what
    );
    pymergetic_rxf_intrinsic_compiler_emitted_t emitted;
    check(
        pymergetic_rxf_intrinsic_compiler_emit(
            PYMERGETIC_RXF_INTRINSIC_COMPILER_ARCH_X86_64, &fn, 0, 0, 0, 0, 0, &emitted
        )
            == 0,
        what
    );
    void *page = make_page(emitted.code, emitted.code_len);
    check(page != NULL, what);
    if (page == NULL) {
        return;
    }
    fn2 f = page_as_fn(page);
    uint64_t got = f(a, b);
    check_eq_u64(got, want, what);
    munmap(page, 4096u);
}

int main(void) {
    /* ---- lex: the cursor and the kinds ---- */
    {
        const char *text = "uint64_t add(uint64_t a) { return a + 2; }";
        pymergetic_rxf_intrinsic_compiler_lex_t cursor;
        cursor.text = (const uint8_t *)text;
        cursor.text_len = strlen(text);
        cursor.pos = 0u;
        pymergetic_rxf_intrinsic_compiler_token_t tok;
        check(pymergetic_rxf_intrinsic_compiler_lex(&cursor, &tok) == 0, "lex: runs");
        check(
            tok.kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_KEYWORD
                && tok.len == 8u && tok.text[0] == 'u',
            "lex: uint64_t is the keyword"
        );
        check(pymergetic_rxf_intrinsic_compiler_lex(&cursor, &tok) == 0, "lex: runs");
        check(
            tok.kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_IDENT && tok.len == 3u
                && tok.text[0] == 'a' && tok.text[1] == 'd' && tok.text[2] == 'd',
            "lex: add is the identifier"
        );
        check(pymergetic_rxf_intrinsic_compiler_lex(&cursor, &tok) == 0, "lex: runs");
        check(
            tok.kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_PUNCT && tok.text[0] == '(',
            "lex: the paren"
        );
    }

    /* ---- parse: the tree of `add` ---- */
    {
        const char *text = "uint64_t add(uint64_t a, uint64_t b) { return a + b * 2; }";
        pymergetic_rxf_intrinsic_compiler_function_t fn;
        check(
            pymergetic_rxf_intrinsic_compiler_parse((const uint8_t *)text, strlen(text), &fn) == 0,
            "parse: the function reads"
        );
        check(fn.nparams == 2u, "parse: two parameters");
        check(fn.params[0][0] == 'a' && fn.params[1][0] == 'b', "parse: the names");
        /* the tree of a + b*2 in post-order: a, b, 2, mul(b,2), add(a,mul)
         * — parse_term loads the left (a) before the * climb builds b*2 */
        check(fn.nnodes == 5u, "parse: five nodes");
        check(
            fn.nodes[0].kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_PARAM
                && fn.nodes[0].param == 0u
                && fn.nodes[1].kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_PARAM
                && fn.nodes[1].param == 1u
                && fn.nodes[2].kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NUMBER
                && fn.nodes[2].number == 2u
                && fn.nodes[3].kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_MUL
                && fn.nodes[4].kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_ADD,
            "parse: the precedence (b*2 before a+)"
        );
    }

    /* ---- refused: a syntax error ---- */
    {
        const char *text = "uint64_t add( { return; }";
        pymergetic_rxf_intrinsic_compiler_function_t fn;
        check(
            pymergetic_rxf_intrinsic_compiler_parse((const uint8_t *)text, strlen(text), &fn) == -1,
            "parse: the broken text is refused"
        );
    }

    /* ---- emit + the machine proof ---- */
    prove("uint64_t add(uint64_t a, uint64_t b) { return a + b; }", 7u, 5u, 12u,
          "emit: a + b runs and answers 12");
    prove("uint64_t f(uint64_t a, uint64_t b) { return a - b; }", 9u, 4u, 5u,
          "emit: a - b runs and answers 5");
    prove("uint64_t f(uint64_t a, uint64_t b) { return a * b; }", 6u, 7u, 42u,
          "emit: a * b runs and answers 42");
    prove("uint64_t f(uint64_t a, uint64_t b) { return a + b * 2; }", 10u, 3u, 16u,
          "emit: the precedence holds (a + b*2)");
    prove("uint64_t f(uint64_t a, uint64_t b) { return (a + b) * 2; }", 3u, 4u, 14u,
          "emit: the parens group ((a+b)*2)");
    prove("uint64_t f(uint64_t a, uint64_t b) { return a * b + a; }", 5u, 3u, 20u,
          "emit: a*b + a");
    prove("uint64_t f(uint64_t a, uint64_t b) { return 2 + 3 * 4; }", 0u, 0u, 14u,
          "emit: the constants fold by evaluation (2 + 3*4)");

    /* round 6: aarch64 answers bytes (the cross-emit) */
    {
        pymergetic_rxf_intrinsic_compiler_function_t fn;
        const char *text = "uint64_t f(uint64_t a) { return a; }";
        pymergetic_rxf_intrinsic_compiler_parse((const uint8_t *)text, strlen(text), &fn);
        pymergetic_rxf_intrinsic_compiler_emitted_t emitted;
        check(
            pymergetic_rxf_intrinsic_compiler_emit(
                PYMERGETIC_RXF_INTRINSIC_COMPILER_ARCH_AARCH64, &fn, 0, 0, 0, 0, 0, &emitted
            )
                == 0,
            "emit: aarch64 answers bytes (round 6 cross-emits)"
        );
        check(emitted.code_len > 0u, "emit: the aarch64 payload holds bytes");
    }

    /* refused: an arch nobody knows */
    {
        pymergetic_rxf_intrinsic_compiler_function_t fn;
        const char *text = "uint64_t f(uint64_t a) { return a; }";
        pymergetic_rxf_intrinsic_compiler_parse((const uint8_t *)text, strlen(text), &fn);
        pymergetic_rxf_intrinsic_compiler_emitted_t emitted;
        check(
            pymergetic_rxf_intrinsic_compiler_emit(99u, &fn, 0, 0, 0, 0, 0, &emitted) == -1,
            "emit: an unknown arch refuses"
        );
    }

    /* ---- compile: the one-shot lays the Binary ---- */
    {
        /* the smallest band: a root with the mint word */
        static uint8_t band[4096];
        memset(band, 0, sizeof(band));
        size_t frontier = 0u;
        uint8_t obj[512];
        size_t obj_len = 0u;
        size_t off = 0u;

        pymergetic_rxf_intrinsic_core_make_t spec;
        memset(&spec, 0, sizeof(spec));
        spec.len.face_is_set = 1;
        spec.len.type_face = 12u;
        spec.len.payload_long = 1;
        spec.len.payload_bytes = 16u * 8u;
        unsigned w = 0u;
        spec.words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, 0u};
        spec.words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE, 8u};
        spec.words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT, 0u};
        spec.words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_BORDER_WEIGHT, 255u};
        spec.words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_MINT, 5u};
        spec.words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_MAGIC_VALUE, PYMERGETIC_RXF_INTRINSIC_BAND_MAGIC};
        spec.nwords = w;
        pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
        pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj));
        pymergetic_rxf_intrinsic_band_write(band, sizeof(band), &frontier, obj, obj_len, &off);

        const char *text = "uint64_t mul(uint64_t a, uint64_t b) { return a * b; }";
        pymergetic_rxf_intrinsic_compiler_compiled_t compiled;
        check(
            pymergetic_rxf_intrinsic_compiler_compile(
                band, sizeof(band), &frontier, PYMERGETIC_RXF_INTRINSIC_COMPILER_ARCH_X86_64,
                (const uint8_t *)text, strlen(text), &compiled
            )
                == 0,
            "compile: the one-shot lays the Binary"
        );
        check_eq_u64(compiled.binary_id, 5u, "compile: the mint named it 5");
        check(compiled.code_len > 0u, "compile: the payload holds bytes");

        /* the Binary walks back: read its code words at the offset */
        pymergetic_rxf_intrinsic_core_layout_t lay;
        check(
            pymergetic_rxf_intrinsic_core_layout_read(band + compiled.binary_off, &lay) == 0,
            "compile: the Binary reads back"
        );
        uint64_t arch = 0u;
        check(
            pymergetic_rxf_intrinsic_core_word_get(
                band + compiled.binary_off, 7u,
                PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ARCH, &arch
            )
                == 0,
            "compile: code.binary.arch answers"
        );
        check_eq_u64(arch, 40u, "compile: the arch id is 40");
        uint64_t use = 99u;
        pymergetic_rxf_intrinsic_core_word_get(
            band + compiled.binary_off, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, &use
        );
        check_eq_u64(use, 0u, "compile: the use count starts at 0");

        /* the payload runs: the machine proof of the laid Binary */
        void *page = make_page(band + compiled.binary_off + lay.payload_off, compiled.code_len);
        check(page != NULL, "compile: the payload is executable");
        if (page != NULL) {
            fn2 f = page_as_fn(page);
            check_eq_u64(f(6u, 7u), 42u, "compile: the laid Binary answers 6*7=42");
            munmap(page, 4096u);
        }

        /* refused: the broken text */
        pymergetic_rxf_intrinsic_compiler_compiled_t bad;
        check(
            pymergetic_rxf_intrinsic_compiler_compile(
                band, sizeof(band), &frontier, PYMERGETIC_RXF_INTRINSIC_COMPILER_ARCH_X86_64,
                (const uint8_t *)"uint64_t ( {", 13u, &bad
            )
                == -1,
            "compile: the broken text is refused"
        );
    }

    if (failures != 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    printf("compiler: all samples pass\n");
    return 0;
}
