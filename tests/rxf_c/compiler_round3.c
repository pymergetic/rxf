/* The compiler round 3: the call, the logic words, div/mod.
 *
 * The proof of the call is the alias table (code.md): the unit
 * calls SLOTS — the binary holds only slot numbers, the bridge
 * resolves them. The test compiles a function that calls two
 * callees through slots, the bridge dispatches by slot to C
 * functions, and the answers prove the whole law: the binary
 * runs unchanged when the table re-points (the second half of
 * the proof swaps the bridge's table — the same bytes, another
 * target). Built and run by tests/test_rxf_c_compiler.py in C11.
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

/* ---- the alias table of the test: slot -> C function ---- */

static uint64_t c_double(uint64_t a) {
    return a * 2u;
}

static uint64_t c_inc(uint64_t a) {
    return a + 1u;
}

/* the re-point: slot 1 moves to another target (an edition) */
static uint64_t c_triple(uint64_t a) {
    return a * 3u;
}

/* the bridge: the binary's calls land here with (slot, args...).
 * The bridge resolves the slot through the table — the band's
 * law, the host's proof. */
static uint64_t table_a[8] = {0, 0, 0, 0, 0, 0, 0, 0}; /* slot -> function address (as u64) */
static uint64_t g_slot;

static uint64_t bridge(uint64_t slot, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4,
                       uint64_t a5, uint64_t a6) {
    (void)a2; (void)a3; (void)a4; (void)a5; (void)a6;
    g_slot = slot;
    /* resolve through the table: the address is a word the
     * binary never held */
    uint64_t target = table_a[slot];
    union {
        uint64_t addr;
        uint64_t (*fn)(uint64_t);
    } cast;
    cast.addr = target;
    return cast.fn(a1);
}

typedef uint64_t (*fn2)(uint64_t, uint64_t);

static uint64_t run2(const char *text, uint64_t a, uint64_t b) {
    pymergetic_rxf_intrinsic_compiler_function_t fn;
    if (pymergetic_rxf_intrinsic_compiler_parse((const uint8_t *)text, strlen(text), &fn) != 0) {
        return 0xDEAD;
    }
    pymergetic_rxf_intrinsic_compiler_emitted_t emitted;
    if (pymergetic_rxf_intrinsic_compiler_emit(
            PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_X86_64, &fn, bridge, 0, 0, 0, 0, &emitted
        )
        != 0) {
        return 0xDEAD;
    }
    void *page = mmap(NULL, 4096u, PROT_READ | PROT_WRITE | PROT_EXEC,
                      MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (page == MAP_FAILED) {
        return 0xDEAD;
    }
    memcpy(page, emitted.code, emitted.code_len);
    union {
        void *data;
        fn2 fn;
    } cast;
    cast.data = page;
    uint64_t r = cast.fn(a, b);
    munmap(page, 4096u);
    return r;
}

int main(void) {
    /* the call: pipe(x, inc) — two callees, slots 0 and 1 */
    const char *TEXT =
        "uint64_t pipe(uint64_t x, uint64_t y) {"
        "    uint64_t a = double(x);"
        "    uint64_t b = inc(a);"
        "    return b + y;"
        "}";

    /* the alias table: slot 0 -> double, slot 1 -> inc */
    {
        union { uint64_t (*fn)(uint64_t); uint64_t addr; } u;
        u.fn = c_double;
        table_a[0] = u.addr;
        u.fn = c_inc;
        table_a[1] = u.addr;
    }

    /* the parse answers the slot count and the callee names */
    {
        pymergetic_rxf_intrinsic_compiler_function_t fn;
        check(
            pymergetic_rxf_intrinsic_compiler_parse((const uint8_t *)TEXT, strlen(TEXT), &fn) == 0,
            "parse: the calling unit reads"
        );
        check(fn.ncalls == 2u, "parse: two callees");
        check(fn.calls[0][0] == 'd' && fn.calls[1][0] == 'i', "parse: the callee names");
    }

    /* the emitted bytes hold only the slots: run and check */
    uint64_t r = run2(TEXT, 10u, 5u);
    check_eq_u64(r, 26u, "call: double(10)=20, inc(20)=21, +5 = 26");
    check_eq_u64(g_slot, 1u, "call: the last call was slot 1 (the binary held only the slot)");

    /* THE RE-POINT: the same bytes, the table moves slot 1 to
     * triple — the binary runs unchanged (code.md: the table is
     * re-pointable, the binary stays untouched) */
    {
        union { uint64_t (*fn)(uint64_t); uint64_t addr; } u;
        u.fn = c_triple;
        table_a[1] = u.addr;
    }
    r = run2(TEXT, 10u, 5u);
    check_eq_u64(r, 65u, "re-point: slot 1 -> triple: double(10)=20, triple(20)=60, +5 = 65");

    /* ---- the logic words and div/mod ---- */
    check_eq_u64(
        run2("uint64_t f(uint64_t a, uint64_t b) { return a > 5 && b > 5; }", 7u, 8u),
        1u,
        "and: both true"
    );
    check_eq_u64(
        run2("uint64_t f(uint64_t a, uint64_t b) { return a > 5 && b > 5; }", 7u, 4u),
        0u,
        "and: one false"
    );
    check_eq_u64(
        run2("uint64_t f(uint64_t a, uint64_t b) { return a > 5 || b > 5; }", 7u, 4u),
        1u,
        "or: one true"
    );
    check_eq_u64(
        run2("uint64_t f(uint64_t a) { return !a; }", 0u, 0u),
        1u,
        "not: !0 = 1"
    );
    check_eq_u64(
        run2("uint64_t f(uint64_t a) { return !a; }", 42u, 0u),
        0u,
        "not: !42 = 0"
    );
    check_eq_u64(
        run2("uint64_t f(uint64_t a, uint64_t b) { return a / b; }", 47u, 5u),
        9u,
        "div: 47/5 = 9"
    );
    check_eq_u64(
        run2("uint64_t f(uint64_t a, uint64_t b) { return a % b; }", 47u, 5u),
        2u,
        "mod: 47%5 = 2"
    );
    check_eq_u64(
        run2("uint64_t f(uint64_t a) { return -a; }", 5u, 0u),
        (uint64_t)-5,
        "neg: -5"
    );
    /* the full door-body shape: a scan with logic and a call */
    check_eq_u64(
        run2(
            "uint64_t f(uint64_t src, uint64_t n) {"
            "    uint64_t i = 0;"
            "    uint64_t hits = 0;"
            "    while (i < n) {"
            "        if (src[i] % 2 == 0 && src[i] > 10) {"
            "            hits = hits + 1;"
            "        }"
            "        i = i + 1;"
            "    }"
            "    return hits + inc(0);"
            "}",
            (uint64_t)(uintptr_t)"\x0C\x19\x02\x0E\x63",
            5u
        ),
        2u,
        "the door-body shape: even and >10, plus a call"
    );

    /* refused: a unit that calls without a bridge */
    {
        pymergetic_rxf_intrinsic_compiler_function_t fn;
        pymergetic_rxf_intrinsic_compiler_parse(
            (const uint8_t *)"uint64_t f(uint64_t a) { return g(a); }", 40u, &fn
        );
        pymergetic_rxf_intrinsic_compiler_emitted_t emitted;
        check(
            pymergetic_rxf_intrinsic_compiler_emit(
                PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_X86_64, &fn, 0, 0, 0, 0, 0, &emitted
            )
                == -1,
            "refused: a call without a bridge"
        );
    }

    if (failures != 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    printf("compiler round 3: all samples pass\n");
    return 0;
}
