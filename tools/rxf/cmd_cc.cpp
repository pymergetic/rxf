/* rxf cc — the floor's C compiler as commands.
 *
 *   rxf cc emit <door.c> [--arch x86_64|aarch64|wasm32] [-o out.bin]
 *   rxf cc call <door.c> [a=6 b=7 | 6 7] [--dry]
 *
 * emit: parse + emit, the bytes to stdout (hex) or the -o file,
 * the report (len, entry, nslots) on stderr.
 * call: the host proof — mmap the bytes, call the SysV entry.
 * The args may bind BY NAME (a=6 b=7 — the parser knows the
 * parameter spellings, only the binary does not) or positionally
 * (6 7). --dry prints the call shape and skips the jump. A
 * slot-calling unit refuses (nslots > 0): the host carries no
 * alias table (the tests' bridge is not a band).
 */

#include "pymergetic/rxf/intrinsic/compiler/__init__.h" /* function_t */
#include "pymergetic/rxf/intrinsic/compiler/emit.h"
#include "pymergetic/rxf/intrinsic/compiler/parse.h"

#include "cli_util.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include <sys/mman.h>

/* ROUND S6 — THE EMIT READS THE NAME: the emit's dispatch branches
 * on the abstract EMIT TARGET (emit.h); the CLI's --arch names the
 * arch NAME, the mapping below is the ONE door's caller (the
 * emit_target_of_name C door could serve too — the tool spells its
 * own table so the usage line owns the spellings it accepts). */
using pymergetic::rxf::intrinsic::compiler::emitted_t;
using pymergetic::rxf::intrinsic::compiler::emit_target_aarch64;
using pymergetic::rxf::intrinsic::compiler::emit_target_wasm32;
using pymergetic::rxf::intrinsic::compiler::emit_target_x86_64;
using pymergetic::rxf::intrinsic::compiler::function_t;

static uint64_t arch_of(const std::string &name) {
    if (name == "x86_64") {
        return emit_target_x86_64;
    }
    if (name == "aarch64") {
        return emit_target_aarch64;
    }
    if (name == "wasm32") {
        return emit_target_wasm32;
    }
    return 0u; /* unknown */
}

int cmd_cc(int argc, char **argv) {
    const std::string verb(argv[0]);
    if (argc < 2 || (verb != "emit" && verb != "call")) {
        std::fprintf(stderr, "usage: rxf cc <emit|call> <door.c> [args ...]\n");
        return 2;
    }

    std::vector<uint8_t> text;
    if (rxf_read_file(argv[1], &text) != 0) {
        return 1;
    }

    uint64_t arch = emit_target_x86_64;
    const char *out_path = nullptr;
    bool dry = false;
    std::vector<std::string> call_args;
    for (int i = 2; i < argc; ++i) {
        if (std::strcmp(argv[i], "--arch") == 0 && i + 1 < argc) {
            arch = arch_of(argv[++i]);
            if (arch == 0u) {
                std::fprintf(stderr, "rxf cc: unknown arch (x86_64|aarch64|wasm32)\n");
                return 2;
            }
        } else if (std::strcmp(argv[i], "-o") == 0 && i + 1 < argc) {
            out_path = argv[++i];
        } else if (std::strcmp(argv[i], "--dry") == 0) {
            dry = true;
        } else {
            call_args.emplace_back(argv[i]);
        }
    }

    function_t fn;
    if (pymergetic::rxf::intrinsic::compiler::parse(text.data(), text.size(), fn) != 0) {
        std::fprintf(stderr, "rxf cc: the unit does not parse\n");
        return 1;
    }
    emitted_t em;
    if (pymergetic_rxf_intrinsic_compiler_emit(arch, &fn, nullptr, nullptr, 0, nullptr, 0, &em)
        != 0) {
        std::fprintf(stderr,
                     "rxf cc: the emit refuses (arch, a call without a bridge, or the tree)\n");
        return 1;
    }

    /* the report: the unit's own signature + the emit facts */
    std::fprintf(stderr, "rxf cc: %s: f(", argv[1]);
    for (unsigned i = 0; i < fn.nparams; ++i) {
        if (i != 0) {
            std::fputs(", ", stderr);
        }
        std::fputs(fn.params[i], stderr);
    }
    std::fprintf(stderr, ") — %zu bytes, entry %zu, nslots %u\n", em.code_len, em.entry,
                 em.nslots);

    if (verb == "emit") {
        if (out_path != nullptr) {
            if (!rxf_write_file(out_path, em.code, em.code_len)) {
                return 1;
            }
        } else {
            for (size_t i = 0; i < em.code_len; ++i) {
                std::printf("%02x", em.code[i]);
            }
            std::printf("\n");
        }
        return 0;
    }

    /* call: the host proof — slot-free, x86_64 host */
    if (em.nslots != 0u) {
        std::fprintf(stderr,
                     "rxf cc call: the unit calls %u slots — the host carries no alias table\n",
                     em.nslots);
        return 1;
    }
    if (arch != emit_target_x86_64) {
        std::fprintf(stderr, "rxf cc call: the host runs x86_64 bytes (use --arch x86_64)\n");
        return 1;
    }

    /* bind the args: named (a=6) or positional (6); named refuses
     * an unknown spelling, positional fills in order */
    uint64_t args[6] = {0, 0, 0, 0, 0, 0};
    bool named_seen = false;
    bool positional_seen = false;
    for (const std::string &a : call_args) {
        const char *eq = std::strchr(a.c_str(), '=');
        if (eq != nullptr) {
            named_seen = true;
            const std::string name(a.c_str(), (size_t)(eq - a.c_str()));
            int slot = -1;
            for (unsigned i = 0; i < fn.nparams; ++i) {
                if (name == fn.params[i]) {
                    slot = (int)i;
                    break;
                }
            }
            if (slot < 0) {
                std::fprintf(stderr, "rxf cc call: the unit has no param %s\n", name.c_str());
                return 1;
            }
            args[slot] = (uint64_t)std::strtoull(eq + 1, nullptr, 0);
        } else {
            positional_seen = true;
        }
    }
    if (named_seen && positional_seen) {
        std::fprintf(stderr, "rxf cc call: bind by name (a=6) or by position (6), not both\n");
        return 2;
    }
    if (positional_seen) {
        unsigned at = 0;
        for (const std::string &a : call_args) {
            if (at >= 6 || at >= fn.nparams) {
                std::fprintf(stderr, "rxf cc call: %u params, %zu args\n", fn.nparams,
                             call_args.size());
                return 1;
            }
            args[at] = (uint64_t)std::strtoull(a.c_str(), nullptr, 0);
            ++at;
        }
    }
    if (dry) {
        std::fprintf(stderr, "rxf cc call: dry — f(");
        for (unsigned i = 0; i < fn.nparams; ++i) {
            if (i != 0) {
                std::fputs(", ", stderr);
            }
            std::fprintf(stderr, "%llu", (unsigned long long)args[i]);
        }
        std::fprintf(stderr, ") — the jump skipped\n");
        return 0;
    }

    void *page = mmap(nullptr, 8192, PROT_READ | PROT_WRITE | PROT_EXEC,
                       MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (page == MAP_FAILED) {
        std::fprintf(stderr, "rxf cc call: the page does not map\n");
        return 1;
    }
    std::memcpy(page, em.code, em.code_len);
    uint64_t (*entry)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t) =
        (uint64_t (*)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t))(
            (uint8_t *)page + em.entry);
    const uint64_t answer = entry(args[0], args[1], args[2], args[3], args[4], args[5]);
    std::printf("%llu\n", (unsigned long long)answer);
    munmap(page, 8192);
    return 0;
}
