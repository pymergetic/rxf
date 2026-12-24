/* The compiler round 2: the subset a real door body needs.
 *
 * The proof: a byte-copy loop and a find-style scan — written in
 * the subset, compiled to x86_64 machine code, executed, and
 * compared with the C answer. These are the shapes of the doors
 * (band.write's copy loop, find's name walk). Built and run by
 * tests/test_rxf_c_compiler.py in C11.
 */

#include "pymergetic/rxf/intrinsic/compiler/__init__.h"
#include "pymergetic/rxf/intrinsic/compiler/emit.h"
#include "pymergetic/rxf/intrinsic/compiler/parse.h"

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

typedef uint64_t (*fn2)(uint64_t, uint64_t);
typedef uint64_t (*fn3)(uint64_t, uint64_t, uint64_t);

static void *make_page(const uint8_t *code, size_t len) {
    void *page = mmap(NULL, 4096u, PROT_READ | PROT_WRITE | PROT_EXEC,
                      MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (page == MAP_FAILED) {
        return NULL;
    }
    memcpy(page, code, len);
    return page;
}

/* run a 2-argument function of the subset */
static uint64_t run2(const char *text, uint64_t a, uint64_t b) {
    pymergetic_rxf_intrinsic_compiler_function_t fn;
    if (pymergetic_rxf_intrinsic_compiler_parse((const uint8_t *)text, strlen(text), &fn) != 0) {
        return 0xDEAD;
    }
    pymergetic_rxf_intrinsic_compiler_emitted_t emitted;
    if (pymergetic_rxf_intrinsic_compiler_emit(
            PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_X86_64, &fn, 0, 0, 0, 0, 0, &emitted
        )
        != 0) {
        return 0xDEAD;
    }
    void *page = make_page(emitted.code, emitted.code_len);
    if (page == NULL) {
        return 0xDEAD;
    }
    union {
        void *data;
        fn2 fn;
    } cast;
    cast.data = page;
    uint64_t r = cast.fn(a, b);
    munmap(page, 4096u);
    return r;
}

/* run a 3-argument function of the subset */
static uint64_t run3(const char *text, uint64_t a, uint64_t b, uint64_t c) {
    pymergetic_rxf_intrinsic_compiler_function_t fn;
    if (pymergetic_rxf_intrinsic_compiler_parse((const uint8_t *)text, strlen(text), &fn) != 0) {
        return 0xDEAD;
    }
    pymergetic_rxf_intrinsic_compiler_emitted_t emitted;
    if (pymergetic_rxf_intrinsic_compiler_emit(
            PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_X86_64, &fn, 0, 0, 0, 0, 0, &emitted
        )
        != 0) {
        return 0xDEAD;
    }
    void *page = make_page(emitted.code, emitted.code_len);
    if (page == NULL) {
        return 0xDEAD;
    }
    union {
        void *data;
        fn3 fn;
    } cast;
    cast.data = page;
    uint64_t r = cast.fn(a, b, c);
    munmap(page, 4096u);
    return r;
}

/* the copy loop of the subset — the shape of band.write */
static const char COPY_TEXT[] =
    "uint64_t copy(uint64_t dst, uint64_t src, uint64_t n) {"
    "    uint64_t i = 0;"
    "    while (i < n) {"
    "        dst[i] = src[i];"
    "        i = i + 1;"
    "    }"
    "    return n;"
    "}";

/* a scan: how many bytes of src equal c before n — the shape of find */
static const char SCAN_TEXT[] =
    "uint64_t scan(uint64_t src, uint64_t n, uint64_t want) {"
    "    uint64_t i = 0;"
    "    uint64_t hits = 0;"
    "    while (i < n) {"
    "        if (src[i] == want) {"
    "            hits = hits + 1;"
    "        }"
    "        i = i + 1;"
    "    }"
    "    return hits;"
    "}";

/* max of two values through if/else */
static const char MAX_TEXT[] =
    "uint64_t themax(uint64_t a, uint64_t b) {"
    "    if (a < b) {"
    "        return b;"
    "    }"
    "    return a;"
    "}";

/* the sum loop: locals, while, comparisons */
static const char SUM_TEXT[] =
    "uint64_t sumto(uint64_t n, uint64_t step) {"
    "    uint64_t i = 0;"
    "    uint64_t acc = 0;"
    "    while (i < n) {"
    "        acc = acc + i;"
    "        i = i + step;"
    "    }"
    "    return acc;"
    "}";

int main(void) {
    /* the copy loop: real bytes move */
    {
        uint8_t src[16];
        uint8_t dst[16];
        memset(src, 0, sizeof(src));
        memset(dst, 0xAB, sizeof(dst));
        for (unsigned i = 0; i < 16u; ++i) {
            src[i] = (uint8_t)(i * 7u + 1u);
        }
        uint64_t r = run3(COPY_TEXT, (uint64_t)(uintptr_t)dst, (uint64_t)(uintptr_t)src, 16u);
        check_eq_u64(r, 16u, "copy: returns n");
        check(memcmp(dst, src, 16u) == 0, "copy: the bytes moved");
        /* n = 0: the loop does not run */
        memset(dst, 0xCD, sizeof(dst));
        run3(COPY_TEXT, (uint64_t)(uintptr_t)dst, (uint64_t)(uintptr_t)src, 0u);
        check(dst[0] == 0xCD, "copy: n=0 copies nothing");
    }

    /* the scan: a byte load and a comparison per step */
    {
        uint8_t src[8] = {'r', 'x', 'f', 'r', 'x', 'f', '!', '0'};
        uint64_t r = run3(SCAN_TEXT, (uint64_t)(uintptr_t)src, 8u, (uint64_t)'f');
        check_eq_u64(r, 2u, "scan: two f's");
        r = run3(SCAN_TEXT, (uint64_t)(uintptr_t)src, 8u, (uint64_t)'q');
        check_eq_u64(r, 0u, "scan: no q");
    }

    /* if/else and two returns */
    check_eq_u64(run2(MAX_TEXT, 3u, 9u), 9u, "max: b wins");
    check_eq_u64(run2(MAX_TEXT, 12u, 4u), 12u, "max: a wins");

    /* the sum loop */
    check_eq_u64(run2(SUM_TEXT, 10u, 1u), 45u, "sum: 0..9 = 45");
    check_eq_u64(run2(SUM_TEXT, 10u, 2u), 20u, "sum: evens 0+2+..+8 = 20");

    /* round 1 still holds: the expression door */
    check_eq_u64(
        run2("uint64_t f(uint64_t a, uint64_t b) { return a + b * 2; }", 10u, 3u),
        16u,
        "round1: the precedence holds"
    );

    /* refused: an unknown name, a missing semicolon */
    {
        pymergetic_rxf_intrinsic_compiler_function_t fn;
        check(
            pymergetic_rxf_intrinsic_compiler_parse(
                (const uint8_t *)"uint64_t f(uint64_t a) { return b; }", 38u, &fn
            )
                == -1,
            "refused: an unknown name"
        );
        check(
            pymergetic_rxf_intrinsic_compiler_parse(
                (const uint8_t *)"uint64_t f(uint64_t a) { a = 1 return a; }", 48u, &fn
            )
                == -1,
            "refused: a missing semicolon"
        );
    }

    if (failures != 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    printf("compiler round 2: all samples pass\n");
    return 0;
}
