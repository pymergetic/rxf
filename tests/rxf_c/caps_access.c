/* The caps bytes of an object: the setter puts in, the getter gives back.
 *
 * For every combination of caps bytes (all 128 sets of the bytes 1 to 7) an
 * object is built with the setters, each caps byte with a value of its own, and
 * then read with the getters: a named byte answers the value that was put in
 * at the place the gate gives it, an absent byte answers NULL, and nothing is
 * written past the caps. Built and run by tests/test_rxf_caps.py. */

#include "pymergetic/rxf/object/__init__.h"

#include <stdio.h>
#include <string.h>

static int failures;

#define FAIL(...)                \
    do {                         \
        printf(__VA_ARGS__);     \
        printf("\n");            \
        failures++;              \
    } while (0)

/* the getter of caps byte n as a plain byte pointer (the typed ones are casts of it) */
static const uint8_t *getter(const pymergetic_rxf_object_t *object, unsigned n) {
    switch (n) {
    case 1: return (const uint8_t *)pymergetic_rxf_object_caps_1(object);
    case 2: return (const uint8_t *)pymergetic_rxf_object_caps_2(object);
    case 3: return (const uint8_t *)pymergetic_rxf_object_caps_3(object);
    case 4: return (const uint8_t *)pymergetic_rxf_object_caps_4(object);
    case 5: return (const uint8_t *)pymergetic_rxf_object_caps_5(object);
    case 6: return (const uint8_t *)pymergetic_rxf_object_caps_6(object);
    default: return (const uint8_t *)pymergetic_rxf_object_caps_7(object);
    }
}

static uint8_t *setter(pymergetic_rxf_object_t *object, unsigned n) {
    switch (n) {
    case 1: return (uint8_t *)pymergetic_rxf_object_caps_add_1(object);
    case 2: return (uint8_t *)pymergetic_rxf_object_caps_add_2(object);
    case 3: return (uint8_t *)pymergetic_rxf_object_caps_add_3(object);
    case 4: return (uint8_t *)pymergetic_rxf_object_caps_add_4(object);
    case 5: return (uint8_t *)pymergetic_rxf_object_caps_add_5(object);
    case 6: return (uint8_t *)pymergetic_rxf_object_caps_add_6(object);
    default: return (uint8_t *)pymergetic_rxf_object_caps_add_7(object);
    }
}

int main(void) {
    /* no object: every door answers NULL, nothing is dereferenced */
    if (pymergetic_rxf_object_exists(NULL)) {
        FAIL("NULL is an object");
    }
    for (unsigned n = 1; n <= 7; ++n) {
        if (getter(NULL, n) != NULL) {
            FAIL("caps byte %u of NULL is not NULL", n);
        }
        if (setter(NULL, n) != NULL) {
            FAIL("caps byte %u added to NULL", n);
        }
    }

    for (unsigned set = 0; set < 128; ++set) { /* bit k-1: caps byte k is named */
        uint8_t buffer[32];
        memset(buffer, 0xEE, sizeof(buffer)); /* a canary: nothing past the caps may change */
        pymergetic_rxf_object_t *object = pymergetic_rxf_object_place(buffer);

        unsigned named = 0;
        for (unsigned n = 1; n <= 7; ++n) {
            if (set & (1u << (n - 1))) {
                uint8_t *where = setter(object, n);
                if (where == NULL) {
                    FAIL("set %u: caps byte %u could not be added", set, n);
                    continue;
                }
                *where = (uint8_t)(0x10 * n + 1); /* a value of its own */
                named++;
            }
        }

        if (pymergetic_rxf_object_caps_bytes(object) != 1 + named) {
            FAIL("set %u: the caps take %u bytes, %u expected", set,
                 pymergetic_rxf_object_caps_bytes(object), 1 + named);
        }
        for (unsigned n = 1; n <= 7; ++n) {
            const uint8_t *got = getter(object, n);
            if (set & (1u << (n - 1))) {
                if (got == NULL || *got != (uint8_t)(0x10 * n + 1)) {
                    FAIL("set %u: caps byte %u is not what was put in", set, n);
                }
            } else if (got != NULL) {
                FAIL("set %u: caps byte %u is there, it was never added", set, n);
            }
        }
        /* the bytes behind the caps are untouched */
        for (unsigned i = 1 + named; i < sizeof(buffer); ++i) {
            if (buffer[i] != 0xEE) {
                FAIL("set %u: byte %u behind the caps was written", set, i);
                break;
            }
        }
        /* a caps byte cannot be added twice, nor one of a smaller number behind a greater one */
        for (unsigned n = 1; n <= 7; ++n) {
            const int in_the_way = (set >> (n - 1)) != 0; /* itself or a greater one is named */
            if (in_the_way && setter(object, n) != NULL) {
                FAIL("set %u: caps byte %u was added behind itself or a greater one", set, n);
            }
        }
    }

    if (failures) {
        printf("%d failure(s)\n", failures);
        return 1;
    }
    printf("ok\n");
    return 0;
}
