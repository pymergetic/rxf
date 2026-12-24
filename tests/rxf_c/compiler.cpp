/* The C++ face of the compiler: the stages through the
 * namespaces pymergetic::rxf::intrinsic::compiler and the
 * machine proof. Built and run by tests/test_rxf_compiler.py
 * as C++20. */

#include "pymergetic/rxf/intrinsic/compiler/__init__.h"
#include "pymergetic/rxf/intrinsic/compiler/emit.h"
#include "pymergetic/rxf/intrinsic/compiler/parse.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <sys/mman.h>

namespace cmp = pymergetic::rxf::intrinsic::compiler;

static int failures;

static void check(bool ok, const char *what) {
    if (!ok) {
        std::printf("FAIL: %s\n", what);
        ++failures;
    }
}

/* the callable: the emitted bytes as a function of two u64s */
using fn2 = uint64_t (*)(uint64_t, uint64_t);

int main() {
    /* lex + parse + emit through the namespace faces */
    const char *text = "uint64_t f(uint64_t a, uint64_t b) { return (a + b) * 2; }";
    cmp::function_t fn;
    check(cmp::parse((const uint8_t *)text, std::strlen(text), fn) == 0, "parse: the function reads");
    check(fn.nparams == 2, "parse: two parameters");

    cmp::emitted_t emitted;
    check(cmp::emit(cmp::emit_target_x86_64, fn, emitted) == 0, "emit: x86_64 answers bytes");
    check(cmp::emit(cmp::emit_target_aarch64, fn, emitted) == 0, "emit: aarch64 answers bytes (round 6)");
    check(emitted.code_len > 0, "emit: the aarch64 payload holds bytes");

    /* reparse + emit fresh (the refused call may not clobber) */
    cmp::parse((const uint8_t *)text, std::strlen(text), fn);
    cmp::emit(cmp::emit_target_x86_64, fn, emitted);

    /* the machine proof */
    void *page = mmap(NULL, 4096, PROT_READ | PROT_WRITE | PROT_EXEC,
                      MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    check(page != MAP_FAILED, "emit: the page maps");
    if (page == MAP_FAILED) {
        return 1;
    }
    std::memcpy(page, emitted.code, emitted.code_len);
    union {
        void *data;
        fn2 fn;
    } cast;
    cast.data = page;
    check(cast.fn(3, 4) == 14, "emit: (3+4)*2 answers 14 — the machine runs it");
    munmap(page, 4096);

    if (failures != 0) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("compiler (C++ face): all samples pass\n");
    return 0;
}
