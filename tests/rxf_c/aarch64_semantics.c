/* The aarch64 emit: the semantic proof driver.
 *
 * The emitted bytes go to stdout as words; the Python side runs them
 * through the interpreter (tests/test_rxf_aarch64.py). No aarch64
 * metal here — the interpreter executes the very bytes llvm-objdump
 * disassembles (the two proofs join at the same buffer).
 */

#include "pymergetic/rxf/intrinsic/compiler/__init__.h"
#include "pymergetic/rxf/intrinsic/compiler/emit.h"
#include "pymergetic/rxf/intrinsic/compiler/parse.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: %s <text.c>\n", argv[0]);
        return 2;
    }
    pymergetic_rxf_intrinsic_compiler_function_t fn;
    if (pymergetic_rxf_intrinsic_compiler_parse(
            (const uint8_t *)argv[1], strlen(argv[1]), &fn
        )
        != 0) {
        fprintf(stderr, "parse failed\n");
        return 1;
    }
    pymergetic_rxf_intrinsic_compiler_emitted_t em;
    if (pymergetic_rxf_intrinsic_compiler_emit(
            PYMERGETIC_RXF_INTRINSIC_COMPILER_ARCH_AARCH64, &fn, 0, &em
        )
        != 0) {
        fprintf(stderr, "emit failed\n");
        return 1;
    }
    for (size_t i = 0; i + 3u < em.code_len; i += 4u) {
        uint32_t w = (uint32_t)em.code[i] | ((uint32_t)em.code[i + 1u] << 8)
                   | ((uint32_t)em.code[i + 2u] << 16)
                   | ((uint32_t)em.code[i + 3u] << 24);
        printf("%08x\n", w);
    }
    return 0;
}
