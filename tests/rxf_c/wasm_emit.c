/* The wasm32 emit proof: the emitted module bytes run under node.
 *
 * Round 5: the cross-emit for wasm32 (code.md — Compiler: the
 * Binary for that name; intrinsics.md — The compiler). The door
 * bodies compile to real wasm modules — the sum loop, the if,
 * the comparisons — and node executes them. Built and run by
 * tests/test_rxf_wasm.py (which feeds the module to node).
 */

#include "pymergetic/rxf/intrinsic/compiler/__init__.h"
#include "pymergetic/rxf/intrinsic/compiler/emit.h"
#include "pymergetic/rxf/intrinsic/compiler/parse.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: %s <module.bin>\n", argv[0]);
        return 2;
    }
    /* the door-body shapes: locals, the sum loop, an if/else */
    const char *text =
        "uint64_t pick(uint64_t n, uint64_t step) {"
        " uint64_t i = 0;"
        " uint64_t acc = 0;"
        " while (i < n) {"
        "  if (i == 4) {"
        "   acc = acc + 100;"
        "  } else {"
        "   acc = acc + i;"
        "  }"
        "  i = i + step;"
        " }"
        " return acc + step * 2;"
        "}";
    pymergetic_rxf_intrinsic_compiler_function_t fn;
    if (pymergetic_rxf_intrinsic_compiler_parse((const uint8_t *)text, strlen(text), &fn) != 0) {
        fprintf(stderr, "parse failed\n");
        return 1;
    }
    pymergetic_rxf_intrinsic_compiler_emitted_t emitted;
    if (pymergetic_rxf_intrinsic_compiler_emit(
            PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_WASM32, &fn, 0, 0, 0, 0, 0, &emitted
        )
        != 0) {
        fprintf(stderr, "emit failed\n");
        return 1;
    }
    FILE *f = fopen(argv[1], "wb");
    fwrite(emitted.code, 1, emitted.code_len, f);
    fclose(f);
    printf("wrote %zu bytes\n", emitted.code_len);
    return 0;
}
