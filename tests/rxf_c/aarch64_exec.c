/* The aarch64 emit: the execution proof driver.
 *
 * Round 6 (code.md — Binary): the emitted bytes RUN. This driver
 * builds a static ELF for aarch64:
 *
 *   0x401000  the launcher: movz/movk x0/x1 with the two baked
 *             arguments, bl into the function (x30 set), then
 *             mov x8, #93; svc #0 — exit(x0), the answer rides the
 *             exit status
 *   0x401020  the function: the emitted bytes verbatim; the bridge
 *             rides at BRIDGE_ADDR — the host proof pins the one
 *             external word (the binary itself holds no address)
 *   0x402000  the bridge: the test dispatcher. The variant byte at
 *             argv[5] selects its law:
 *               0: slot*10 + a1
 *               1: slot*10 + a1 + 100
 *             the SAME function bytes run against both — the alias
 *             repointing proof (the slot resolves at run time
 *             through the table, never through the bytes)
 *
 * qemu-aarch64 executes the ELF; the exit code is the semantic
 * proof. This unit itself runs on the host (x86_64): it parses,
 * emits and lays the image; the Python side drives qemu through
 * the binfmt mount.
 */

#include "pymergetic/rxf/intrinsic/compiler/__init__.h"
#include "pymergetic/rxf/intrinsic/compiler/emit.h"
#include "pymergetic/rxf/intrinsic/compiler/parse.h"

#include <elf.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* the fixed image law */
#define ELF_BASE     0x400000u
#define ENTRY_ADDR   0x401000u
#define FUNCTION_AT  0x401060u /* the launcher is 64 bytes (four args) */
#define BRIDGE_ADDR  0x404000u
#define DATA_ADDR    0x405000u

/* the aarch64 static image: the header page, the launcher+function
 * page, the bridge page, the data page — one PT_LOAD covers it all */
#define IMAGE_SIZE 0x6000u

/* movz/movk a 64-bit constant into a register (the emitter's law) */
static void put64(uint8_t *at, unsigned rd, uint64_t v) {
    uint32_t movz = 0xD2800000u | ((uint32_t)(v & 0xFFFFu) << 5) | (uint32_t)rd;
    uint32_t movk = 0xF2A00000u | ((uint32_t)((v >> 16) & 0xFFFFu) << 5) | (1u << 21)
                  | (uint32_t)rd;
    at[0] = (uint8_t)movz;
    at[1] = (uint8_t)(movz >> 8);
    at[2] = (uint8_t)(movz >> 16);
    at[3] = (uint8_t)(movz >> 24);
    at[4] = (uint8_t)movk;
    at[5] = (uint8_t)(movk >> 8);
    at[6] = (uint8_t)(movk >> 16);
    at[7] = (uint8_t)(movk >> 24);
}

static void put32(uint8_t *at, uint32_t insn) {
    at[0] = (uint8_t)insn;
    at[1] = (uint8_t)(insn >> 8);
    at[2] = (uint8_t)(insn >> 16);
    at[3] = (uint8_t)(insn >> 24);
}

int main(int argc, char **argv) {
    if (argc < 5) {
        fprintf(stderr, "usage: %s <text.c> <out.elf> <arg0> <arg1> [arg2] [arg3]"
                        " [bridge-variant]\n",
                argv[0]);
        return 2;
    }
    FILE *t = fopen(argv[1], "rb");
    static char text[65536]; /* round 8: the seat unit is 13k+ of text */
    size_t n = fread(text, 1, sizeof(text) - 1, t);
    text[n] = 0;
    fclose(t);
    uint64_t arg0 = strtoull(argv[3], 0, 0);
    uint64_t arg1 = strtoull(argv[4], 0, 0);
    uint64_t arg2 = 0u;
    uint64_t arg3 = 0u;
    if (argc > 6) {
        arg2 = strtoull(argv[5], 0, 0);
    }
    if (argc > 7) {
        arg3 = strtoull(argv[6], 0, 0);
    }
    unsigned variant = 0u;
    if (argc >= 8) {
        variant = (unsigned)strtoul(argv[7], 0, 0);
    }

    pymergetic_rxf_intrinsic_compiler_function_t fn;
    if (pymergetic_rxf_intrinsic_compiler_parse((const uint8_t *)text, n, &fn) != 0) {
        fprintf(stderr, "parse failed\n");
        return 1;
    }
    /* the bridge rides at BRIDGE_ADDR — the host proof's one external
     * word (the binary itself holds no address) */
    pymergetic_rxf_intrinsic_compiler_emitted_t em;
    pymergetic_rxf_intrinsic_compiler_bridge_t bridge =
        (pymergetic_rxf_intrinsic_compiler_bridge_t)(uintptr_t)BRIDGE_ADDR;
    if (pymergetic_rxf_intrinsic_compiler_emit(
            PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_AARCH64, &fn, bridge, 0, 0, 0, 0, &em
        )
        != 0) {
        fprintf(stderr, "emit failed\n");
        return 1;
    }
    if (em.code_len + 64u > 0x2000u) {
        fprintf(stderr, "the function does not fit its pages\n");
        return 1;
    }

    uint8_t *img = (uint8_t *)calloc(1, IMAGE_SIZE);
    if (img == 0) {
        return 1;
    }

    /* the ELF header */
    Elf64_Ehdr *eh = (Elf64_Ehdr *)img;
    eh->e_ident[EI_MAG0] = 0x7Fu;
    eh->e_ident[EI_MAG1] = 'E';
    eh->e_ident[EI_MAG2] = 'L';
    eh->e_ident[EI_MAG3] = 'F';
    eh->e_ident[EI_CLASS] = ELFCLASS64;
    eh->e_ident[EI_DATA] = ELFDATA2LSB;
    eh->e_ident[EI_VERSION] = 1;
    eh->e_ident[EI_OSABI] = 3; /* the Linux law the loader expects */
    eh->e_type = ET_EXEC;
    eh->e_machine = EM_AARCH64;
    eh->e_version = 1;
    eh->e_entry = ENTRY_ADDR;
    eh->e_phoff = sizeof(Elf64_Ehdr);
    eh->e_ehsize = sizeof(Elf64_Ehdr);
    eh->e_phentsize = sizeof(Elf64_Phdr);
    eh->e_phnum = 2;

    /* two loadable segments: the code pages (R+X), the data page
     * (R+W — the byte stores write it) */
    Elf64_Phdr *ph = (Elf64_Phdr *)(img + sizeof(Elf64_Ehdr));
    ph->p_type = PT_LOAD;
    ph->p_flags = PF_R | PF_X;
    ph->p_offset = 0;
    ph->p_vaddr = ELF_BASE;
    ph->p_paddr = ELF_BASE;
    ph->p_filesz = DATA_ADDR - ELF_BASE;
    ph->p_memsz = DATA_ADDR - ELF_BASE;
    ph->p_align = 0x1000u;
    ++ph;
    ph->p_type = PT_LOAD;
    ph->p_flags = PF_R | PF_W;
    ph->p_offset = DATA_ADDR - ELF_BASE;
    ph->p_vaddr = DATA_ADDR;
    ph->p_paddr = DATA_ADDR;
    ph->p_filesz = 0x1000u;
    ph->p_memsz = 0x1000u;
    ph->p_align = 0x1000u;

    /* the launcher (64 bytes at the entry): the four baked
     * arguments (round 7: the door seats carry four parameters),
     * the call, the exit gate */
    uint8_t *launch = img + (ENTRY_ADDR - ELF_BASE);
    put64(launch + 0u, 0u, arg0);   /* movz/movk x0 */
    put64(launch + 8u, 1u, arg1);   /* movz/movk x1 */
    put64(launch + 16u, 2u, arg2);  /* movz/movk x2 */
    put64(launch + 24u, 3u, arg3);  /* movz/movk x3 */
    /* bl FUNCTION_AT: the bl sits at ENTRY_ADDR+32, the target
     * 0x40 bytes from the entry — imm26 = 16 */
    put32(launch + 32u, 0x94000010u);
    if (variant == 3u || variant == 4u) {
        /* the store proof: after the door answers, load the u64
         * it stored at the data page — ldr x0, [x31-fixed addr]:
         * movz/movk x9, DATA_ADDR; ldr x0, [x9] */
        /* variant 3 reads the store target at DATA_ADDR (the door's
         * fixed store page); variant 4 reads the SEAT's answer at
         * the out pointer the caller baked (arg2) */
        if (variant == 4u) {
            put64(launch + 36u, 9u, arg2); /* movz/movk x9 = the out word */
        } else {
            put64(launch + 36u, 9u, DATA_ADDR); /* movz/movk x9 */
        }
        put32(launch + 44u, 0xF9400120u);  /* ldr x0, [x9] (llvm: 20 01 40 f9) */
        put32(launch + 48u, 0xD2800BA8u);  /* mov x8, #93 (exit) */
        put32(launch + 52u, 0xD4000001u);  /* svc #0 */
        for (unsigned i = 56u; i < 64u; i += 4u) {
            put32(launch + i, 0xD503201Fu);
        }
    } else {
        put32(launch + 36u, 0xD2800BA8u); /* mov x8, #93 (exit) */
        put32(launch + 40u, 0xD4000001u); /* svc #0 */
        for (unsigned i = 44u; i < 64u; i += 4u) {
            put32(launch + i, 0xD503201Fu); /* the nop pad to 64 */
        }
    }

    /* the function: the emitted bytes verbatim */
    memcpy(img + (FUNCTION_AT - ELF_BASE), em.code, em.code_len);

    /* the bridge at BRIDGE_ADDR — the variant selects its law:
     *   0: slot*10 + a1
     *   1: slot*10 + a1 + 100
     *   2: the lookup law (round 7's door proof): write a3*1000
     *       through the pointer in a4, answer 0
     * (the same function bytes; the slot resolves through this
     * table, never through the bytes) */
    uint8_t *gate = img + (BRIDGE_ADDR - ELF_BASE);
    if (variant == 2u || variant == 3u) { /* the lookup law */
        /* the lookup law: *(u64*)x4 = x3 * 1000; return 0.
         * mov x10, #1000; mul x5, x3, x10; str x5, [x4];
         * mov x0, #0; ret */
        put32(gate + 0u, 0xD2807D0Au);  /* mov x10, #1000 (llvm: 0a 7d 80 d2) */
        put32(gate + 4u, 0x9B0A7C65u);  /* mul x5, x3, x10 (llvm: 65 7c 0a 9b) */
        put32(gate + 8u, 0xF9000085u);  /* str x5, [x4] (llvm: 85 00 00 f9) */
        put32(gate + 12u, 0xD2800000u); /* mov x0, #0 */
        put32(gate + 16u, 0xD65F03C0u); /* ret */
    } else {
        put32(gate + 0u, 0xD2801400u);  /* mov x10, #10 */
        put32(gate + 4u, 0x9B0A7C00u);  /* mul x0, x0, x10 */
        put32(gate + 8u, 0x8B010000u);  /* add x0, x0, x1 */
        if (variant == 1u) {
            put32(gate + 12u, 0x91019000u); /* add x0, x0, #100 */
            put32(gate + 16u, 0xD65F03C0u); /* ret */
        } else {
            put32(gate + 12u, 0xD65F03C0u); /* ret */
        }
    }

    /* the data page: byte i = (i*7 + 3) & 0xFF — the known pattern the
     * byte proofs load and the store proofs overwrite */
    uint8_t *data = img + (DATA_ADDR - ELF_BASE);
    for (unsigned i = 0; i < 0x1000u; ++i) {
        data[i] = (uint8_t)((i * 7u + 3u) & 0xFFu);
    }
    if (variant == 4u) {
        /* the seat proof (round 8): lay a minimal root band at the
         * data page — the same shape the bootstrap tests build:
         * gate 0x9d (anchor+caps2+caps3+ext), one ext byte 0x04
         * (caps6), caps 21 31 03 9d, small fields (size.short +
         * payload.long), ten words with the stamp last. The seat
         * (scanning image=data, image_len=0x1000) must find the
         * band at offset 0. */
        uint64_t words[10] = {0u, 8u, 0u, 1u, 1u, 255u, 0u, 0u, 7u,
                              0x216A6230667872ull};
        data[0] = 0x9du;
        data[1] = 0x04u;
        data[2] = 0x21u;
        data[3] = 0x31u;
        data[4] = 0x03u;
        data[5] = 0x9du;
        data[6] = 120u; /* size.short: the payload at +120 */
        for (unsigned i = 7u; i < 15u; ++i) {
            data[i] = 0u; /* payload.long 8 bytes */
        }
        /* the words start where the header walk derives them: the
         * prefix = header(6) + small fields (size.short 1 +
         * payload.long 8 = 9) = 15, padded to 8 -> 24. Ten words
         * ride at 24; the stamp is the last: data[24 + 9*8]. */
        for (unsigned i = 0u; i < 10u * 8u; ++i) {
            data[24u + i] = (uint8_t)(((const uint8_t *)words)[i]);
        }
        /* the out pointer for the seat's answer: a scratch word in
         * the data page (past the band root: the root is 232 bytes,
         * 0x200 is free) */
    }

    FILE *o = fopen(argv[2], "wb");
    if (o == 0) {
        free(img);
        return 1;
    }
    fwrite(img, 1, IMAGE_SIZE, o);
    fclose(o);
    free(img);
    return 0;
}
