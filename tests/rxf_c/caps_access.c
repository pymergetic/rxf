/* The caps bytes of an object: the setter puts in, the getter gives back.
 *
 * For every combination of caps bytes (all 32 sets of the bytes 1 to 5) an
 * object is built with the setters, each caps byte with a value of its own, and
 * then read with the getters: a named byte answers the value that was put in
 * at the place the gate gives it, an absent byte answers NULL, and nothing is
 * written past the caps. The same is read again with the lock of the gate
 * taken (it names no byte and changes no place), and objects with a chain of
 * extension bytes are built and counted. Built and run by tests/test_rxf_caps.py. */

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
    default: return (const uint8_t *)pymergetic_rxf_object_caps_5(object);
    }
}

static uint8_t *setter(pymergetic_rxf_object_t *object, unsigned n) {
    switch (n) {
    case 1: return (uint8_t *)pymergetic_rxf_object_caps_add_1(object);
    case 2: return (uint8_t *)pymergetic_rxf_object_caps_add_2(object);
    case 3: return (uint8_t *)pymergetic_rxf_object_caps_add_3(object);
    case 4: return (uint8_t *)pymergetic_rxf_object_caps_add_4(object);
    default: return (uint8_t *)pymergetic_rxf_object_caps_add_5(object);
    }
}

/* what the getters say of an object whose caps bytes `set` were added (bit k-1: caps byte k) */
static void verify(const pymergetic_rxf_object_t *object, unsigned set, unsigned named, const char *what) {
    if (pymergetic_rxf_object_caps_bytes(object) != 1 + named) {
        FAIL("%s, set %u: the caps take %u bytes, %u expected", what, set,
             pymergetic_rxf_object_caps_bytes(object), 1 + named);
    }
    for (unsigned n = 1; n <= 5; ++n) {
        const uint8_t *got = getter(object, n);
        if (set & (1u << (n - 1))) {
            if (got == NULL || *got != (uint8_t)(0x10 * n + 1)) {
                FAIL("%s, set %u: caps byte %u is not what was put in", what, set, n);
            }
        } else if (got != NULL) {
            FAIL("%s, set %u: caps byte %u is there, it was never added", what, set, n);
        }
    }
}

/* objects with a chain of k extension bytes (0 to 7): every one has its anchor, the last has no "more" */
static void extension(void) {
    for (unsigned k = 0; k <= 7; ++k) {
        uint8_t buffer[32];
        memset(buffer, 0xEE, sizeof(buffer));
        pymergetic_rxf_object_t *object = pymergetic_rxf_object_place(buffer);
        uint8_t *byte1 = pymergetic_rxf_object_caps_add_at(object, 1);
        if (byte1 == NULL) {
            FAIL("extension %u: caps byte 1 could not be added", k);
            return;
        }
        *byte1 = 0x11;
        if (k > 0) {
            buffer[0] = (uint8_t)(buffer[0] | pymergetic_rxf_object_gate_ext);
            for (unsigned i = 1; i <= k; ++i) {
                buffer[1 + i] = (uint8_t)(0x01 | (i < k ? 0x80 : 0x00) | (i << 1)); /* anchor, a role, more */
            }
        }
        if (pymergetic_rxf_object_caps_bytes(object) != 2 + k) {
            FAIL("extension %u: the caps take %u bytes, %u expected", k, pymergetic_rxf_object_caps_bytes(object), 2 + k);
        }
        if (pymergetic_rxf_object_ext_bytes(object) != k) {
            FAIL("extension %u: %u extension bytes counted", k, pymergetic_rxf_object_ext_bytes(object));
        }
        for (unsigned j = 1; j <= 7; ++j) {
            const uint8_t *got = pymergetic_rxf_object_ext_at(object, j);
            if (j <= k ? (got == NULL || got != buffer + 1 + j) : got != NULL) {
                FAIL("extension %u: extension byte %u is in the wrong place", k, j);
            }
        }
        /* the caps byte 1 is where it was, and no caps byte can be added in front of a chain */
        if (getter(object, 1) != buffer + 1) {
            FAIL("extension %u: caps byte 1 moved", k);
        }
        if (k > 0 && setter(object, 2) != NULL) {
            FAIL("extension %u: a caps byte was added in front of the chain", k);
        }
    }
}

int main(void) {
    /* no object: every door answers NULL, nothing is dereferenced */
    if (pymergetic_rxf_object_exists(NULL)) {
        FAIL("NULL is an object");
    }
    for (unsigned n = 1; n <= 5; ++n) {
        if (getter(NULL, n) != NULL) {
            FAIL("caps byte %u of NULL is not NULL", n);
        }
        if (setter(NULL, n) != NULL) {
            FAIL("caps byte %u added to NULL", n);
        }
    }

    for (unsigned set = 0; set < 32; ++set) { /* bit k-1: caps byte k is named */
        uint8_t buffer[32];
        memset(buffer, 0xEE, sizeof(buffer)); /* a canary: nothing past the caps may change */
        pymergetic_rxf_object_t *object = pymergetic_rxf_object_place(buffer);

        unsigned named = 0;
        for (unsigned n = 1; n <= 5; ++n) {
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

        verify(object, set, named, "free");
        /* with the lock taken nothing moves: the lock names no byte */
        if (!pymergetic_rxf_object_try_lock(object) || !pymergetic_rxf_object_locked(object)) {
            FAIL("set %u: the lock could not be taken", set);
        }
        if (pymergetic_rxf_object_try_lock(object)) {
            FAIL("set %u: the lock was taken twice", set);
        }
        verify(object, set, named, "locked");
        pymergetic_rxf_object_unlock(object);
        if (pymergetic_rxf_object_locked(object) || buffer[0] & pymergetic_rxf_object_gate_lock) {
            FAIL("set %u: the lock was not given back", set);
        }
        verify(object, set, named, "unlocked");
        /* the bytes behind the caps are untouched */
        for (unsigned i = 1 + named; i < sizeof(buffer); ++i) {
            if (buffer[i] != 0xEE) {
                FAIL("set %u: byte %u behind the caps was written", set, i);
                break;
            }
        }
        /* a caps byte cannot be added twice, nor one of a smaller number behind a greater one */
        for (unsigned n = 1; n <= 5; ++n) {
            const int in_the_way = (set >> (n - 1)) != 0; /* itself or a greater one is named */
            if (in_the_way && setter(object, n) != NULL) {
                FAIL("set %u: caps byte %u was added behind itself or a greater one", set, n);
            }
        }
    }

    extension();

    if (failures) {
        printf("%d failure(s)\n", failures);
        return 1;
    }
    printf("ok\n");
    return 0;
}
