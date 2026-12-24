/* The aarch64 emit: the disassembly proof.
 *
 * Round 6: the cross-emit for aarch64 (code.md — Compiler: the
 * Binary for that name). The emitted bytes disassemble as valid
 * aarch64 machine code — llvm-objdump proves every instruction,
 * and the reference sequences match llvm-mc word for word.
 * Built and run by tests/test_rxf_aarch64.py (which feeds the
 * emitted bytes through llvm-mc/llvm-objdump).
 */

#include "pymergetic/rxf/intrinsic/compiler/__init__.h"
#include "pymergetic/rxf/intrinsic/compiler/emit.h"
#include "pymergetic/rxf/intrinsic/compiler/parse.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: %s <text.c> <out.bin>\n", argv[0]);
        return 2;
    }
    FILE *t = fopen(argv[1], "rb");
    static char text[4096];
    size_t n = fread(text, 1, sizeof(text) - 1, t);
    text[n] = 0;
    fclose(t);
    pymergetic_rxf_intrinsic_compiler_function_t fn;
    if (pymergetic_rxf_intrinsic_compiler_parse((const uint8_t *)text, n, &fn) != 0) {
        fprintf(stderr, "parse failed\n");
        return 1;
    }
    pymergetic_rxf_intrinsic_compiler_emitted_t em;
    if (pymergetic_rxf_intrinsic_compiler_emit(
            PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_AARCH64, &fn, 0, 0, 0, 0, 0, &em
        )
        != 0) {
        fprintf(stderr, "emit failed\n");
        return 1;
    }
    FILE *o = fopen(argv[2], "wb");
    fwrite(em.code, 1, em.code_len, o);
    fclose(o);
    printf("wrote %zu bytes\n", em.code_len);
    return 0;
}
