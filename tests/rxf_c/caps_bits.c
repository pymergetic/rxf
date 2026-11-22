/* The bits of the caps bytes, each in its place.
 *
 * C leaves the order of bit-fields to the compiler, so this holds every field
 * of every caps byte to the bit the format gives it: set one field, read the
 * byte, compare. Built and run by tests/test_rxf_caps.py. */

#include "pymergetic/rxf/object/words/header/caps/__init__.h"

#include <stdio.h>

static int failures;

/* set one field of a caps byte to `value`: the byte has to read `expected` */
#define CHECK(type, field, value, expected)                                     \
    do {                                                                        \
        union {                                                                 \
            type s;                                                             \
            uint8_t b;                                                          \
        } u;                                                                    \
        u.b = 0;                                                                \
        u.s.field = (value);                                                    \
        if (u.b != (expected)) {                                                \
            printf("%s.%s = %d reads 0x%02X, the format says 0x%02X\n", #type,  \
                   #field, (int)(value), u.b, (unsigned)(expected));            \
            failures++;                                                         \
        }                                                                       \
    } while (0)

/* the named bits of a byte, all set, read as `expected` (the free bits stay 0) */
#define CHECK_ALL(type, expected, ...)                                          \
    do {                                                                        \
        union {                                                                 \
            type s;                                                             \
            uint8_t b;                                                          \
        } u;                                                                    \
        u.b = 0;                                                                \
        __VA_ARGS__                                                             \
        if (u.b != (expected)) {                                                \
            printf("%s: all named bits read 0x%02X, the format says 0x%02X\n",  \
                   #type, u.b, (unsigned)(expected));                           \
            failures++;                                                         \
        }                                                                       \
    } while (0)

#define T0 pymergetic_rxf_object_words_header_caps_0_t
#define T1 pymergetic_rxf_object_words_header_caps_1_t
#define T2 pymergetic_rxf_object_words_header_caps_2_t
#define T3 pymergetic_rxf_object_words_header_caps_3_t
#define T4 pymergetic_rxf_object_words_header_caps_4_t
#define T5 pymergetic_rxf_object_words_header_caps_5_t
#define TX pymergetic_rxf_object_words_header_caps_ext_t

int main(void) {
    /* byte 0: the gate */
    CHECK(T0, anchor, 1, 0x01);
    CHECK(T0, has_1, 1, 0x02);
    CHECK(T0, has_2, 1, 0x04);
    CHECK(T0, has_3, 1, 0x08);
    CHECK(T0, has_4, 1, 0x10);
    CHECK(T0, has_5, 1, 0x20);
    CHECK(T0, lock, 1, 0x40);
    CHECK(T0, ext, 1, 0x80);

    /* byte 1: the width is a number, the other fields are single bits */
    CHECK(T1, type_width, 1, 0x01);
    CHECK(T1, type_width, 2, 0x02);
    CHECK(T1, type_width, 4, 0x04);
    CHECK(T1, type_width, 8, 0x08);
    CHECK(T1, payload, 1, 0x10);
    CHECK(T1, ring_parent, 1, 0x20);
    CHECK(T1, ring_prev, 1, 0x40);
    CHECK(T1, ring_next, 1, 0x80);

    /* byte 2: bits 6 and 7 are free */
    CHECK(T2, identity_me, 1, 0x01);
    CHECK(T2, identity_prev, 1, 0x02);
    CHECK(T2, identity_next, 1, 0x04);
    CHECK(T2, name_len, 1, 0x08);
    CHECK(T2, hold_head, 1, 0x10);
    CHECK(T2, hold_count, 1, 0x20);
    CHECK_ALL(T2, 0x3F, u.s.identity_me = 1; u.s.identity_prev = 1; u.s.identity_next = 1;
              u.s.name_len = 1; u.s.hold_head = 1; u.s.hold_count = 1;);

    /* byte 3: bit 6 is free (the lock is in the gate) */
    CHECK(T3, alloc_weight, 1, 0x01);
    CHECK(T3, alloc_span, 1, 0x02);
    CHECK(T3, alloc_prev, 1, 0x04);
    CHECK(T3, alloc_next, 1, 0x08);
    CHECK(T3, magic, 1, 0x10);
    CHECK(T3, context, 1, 0x20);
    CHECK(T3, alloc_reserve, 1, 0x80);
    CHECK_ALL(T3, 0xBF, u.s.alloc_weight = 1; u.s.alloc_span = 1; u.s.alloc_prev = 1; u.s.alloc_next = 1;
              u.s.magic = 1; u.s.context = 1; u.s.alloc_reserve = 1;);

    /* byte 4: bits 6 and 7 are free */
    CHECK(T4, version_current, 1, 0x01);
    CHECK(T4, version_back, 1, 0x02);
    CHECK(T4, version_prev, 1, 0x04);
    CHECK(T4, version_next, 1, 0x08);
    CHECK(T4, acl_allow, 1, 0x10);
    CHECK(T4, acl_deny, 1, 0x20);
    CHECK_ALL(T4, 0x3F, u.s.version_current = 1; u.s.version_back = 1; u.s.version_prev = 1;
              u.s.version_next = 1; u.s.acl_allow = 1; u.s.acl_deny = 1;);

    /* byte 5: the width is a number, the upper nibble is free */
    CHECK(T5, payload_len_width, 1, 0x01);
    CHECK(T5, payload_len_width, 2, 0x02);
    CHECK(T5, payload_len_width, 4, 0x04);
    CHECK(T5, payload_len_width, 8, 0x08);
    CHECK_ALL(T5, 0x0F, u.s.payload_len_width = 15;);

    /* an extension byte: its own anchor, six roles of words, and the bit that says another follows */
    CHECK(TX, anchor, 1, 0x01);
    CHECK(TX, role_1, 1, 0x02);
    CHECK(TX, role_2, 1, 0x04);
    CHECK(TX, role_3, 1, 0x08);
    CHECK(TX, role_4, 1, 0x10);
    CHECK(TX, role_5, 1, 0x20);
    CHECK(TX, role_6, 1, 0x40);
    CHECK(TX, more, 1, 0x80);

    if (failures) {
        printf("%d field(s) in the wrong place\n", failures);
        return 1;
    }
    printf("ok\n");
    return 0;
}
