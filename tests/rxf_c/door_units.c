/* The door-shape round: the REAL floor units through the
 * compiler.
 *
 * Round 7 (plan.md — stage 5: the same sources run from the
 * band as intrinsics): the lexer skips what a real unit carries
 * before its law (comments, preprocessor lines), the parser
 * reads the door types (int, size_t, uint8_t — every door value
 * is a u64, code.md: a pointer is a u64), the pointer words
 * (&slot, *slot, *slot = e) and declarations without
 * initialisers. The proof: run/release.c — a REAL door unit —
 * parses, emits x86_64 and EXECUTES: the slot call rides the
 * bridge, the out-parameter write lands, the answer matches
 * the C original.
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

/* the fake lookup the bridge plays: writes id*1000 through the
 * out pointer, answers 0 (the success law of index.lookup) */
static uint64_t bridge(uint64_t slot, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4,
                       uint64_t a5, uint64_t a6) {
    (void)slot;
    (void)a1;
    (void)a2;
    (void)a5;
    (void)a6;
    uint64_t *out = (uint64_t *)(uintptr_t)a4;
    *out = a3 * 1000u;
    return 0u;
}

typedef int (*release_fn)(uint8_t *, size_t, uint64_t, size_t *);

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: %s <release.c>\n", argv[0]);
        return 2;
    }
    FILE *t = fopen(argv[1], "rb");
    static char text[65536];
    size_t n = fread(text, 1, sizeof(text) - 1, t);
    text[n] = 0;
    fclose(t);

    /* parse: the real unit — comments, includes, the door types */
    pymergetic_rxf_intrinsic_compiler_function_t fn;
    check(
        pymergetic_rxf_intrinsic_compiler_parse((const uint8_t *)text, n, &fn) == 0,
        "parse: the real release.c unit reads"
    );
    check(fn.nparams == 4u, "parse: four door parameters");
    check(fn.nlocals == 1u, "parse: one local (run_off)");
    check(fn.nstmts == 5u, "parse: five statements");
    check(fn.ncalls == 1u, "parse: one slot call");
    if (fn.ncalls == 1u) {
        check(
            strcmp(fn.calls[0], "pymergetic_rxf_intrinsic_index_lookup") == 0,
            "parse: the slot names index.lookup"
        );
    }

    /* emit: the PIC bytes with the bridge */
    pymergetic_rxf_intrinsic_compiler_emitted_t em;
    check(
        pymergetic_rxf_intrinsic_compiler_emit(
            PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_X86_64, &fn, bridge, 0, 0, 0, 0, &em
        )
            == 0,
        "emit: the door lowers to x86_64"
    );
    check(em.code_len > 0u, "emit: the payload holds bytes");
    check(em.nslots == 1u, "emit: one alias-table slot");

    /* execute: the emitted bytes against a real out-pointer */
    void *page = mmap(NULL, 4096, PROT_READ | PROT_WRITE | PROT_EXEC,
                      MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    check(page != MAP_FAILED, "exec: the page maps");
    if (page == MAP_FAILED) {
        printf("%d failures\n", failures);
        return 1;
    }
    memcpy(page, em.code, em.code_len);
    union {
        void *data;
        release_fn fn;
    } cast;
    cast.data = page;

    uint8_t band[16];
    memset(band, 0, sizeof(band));
    size_t out = 0;
    int rc = cast.fn(band, sizeof(band), 7u, &out);
    check(rc == 0, "exec: the door answers 0 (the lookup succeeded)");
    check(out == 7000u, "exec: the out-parameter holds id*1000");

    /* the C original agrees */
    size_t want = 7u * 1000u;
    check(out == want, "exec: the emitted door matches the C law");

    munmap(page, 4096);

    if (failures != 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    printf("door units: all samples pass\n");
    return 0;
}
