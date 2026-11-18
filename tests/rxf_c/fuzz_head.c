/* Random bytes into the reader, and random specs through the writer and back.
 * Built and run by tests/test_rxf_object_model.py with the address and the
 * undefined-behaviour sanitizers: the reader never reads past the bytes it is
 * given, and what the writer writes the reader reads back. */

#include "pymergetic/rxf/object/__init__.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint64_t state = 88172645463325252ull;

static uint64_t next_random(void) {
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

int main(void) {
    /* 1. the reader against bytes that are not objects at all */
    uint8_t *heap = malloc(4096);
    if (heap == NULL) {
        return 2;
    }
    for (int round = 0; round < 200000; ++round) {
        uint64_t avail = next_random() % 64;
        uint8_t *buffer = malloc(avail ? avail : 1);
        if (buffer == NULL) {
            return 2;
        }
        for (uint64_t i = 0; i < avail; ++i) {
            buffer[i] = (uint8_t)next_random();
        }
        if (round % 3 == 0 && avail) {
            buffer[0] |= 1; /* give the reader an anchor to work with */
        }
        pymergetic_rxf_object_head_t head;
        int32_t status = pymergetic_rxf_object_head_read(buffer, avail, &head);
        if (status == 0 && head.size > avail) {
            fprintf(stderr, "the reader accepted an object larger than the bytes\n");
            return 1;
        }
        free(buffer);
    }

    /* 2. random specs through the writer and back through the reader */
    for (int round = 0; round < 100000; ++round) {
        pymergetic_rxf_object_spec_t spec;
        pymergetic_rxf_object_spec_init(&spec);
        uint8_t name[300];
        uint8_t payload[300];
        uint64_t context[300];
        for (size_t i = 0; i < sizeof(name); ++i) {
            name[i] = (uint8_t)next_random();
            payload[i] = (uint8_t)next_random();
            context[i] = next_random();
        }
        if (next_random() % 2) {
            spec.has_type = 1;
            spec.type = next_random() >> (next_random() % 64);
        }
        if (next_random() % 2) {
            spec.has_name = 1;
            spec.name = name;
            spec.name_len = next_random() % 280;
        }
        if (next_random() % 2) {
            spec.has_payload = 1;
            spec.payload = payload;
            spec.payload_len = next_random() % 300;
        }
        if (next_random() % 2) {
            spec.has_context = 1;
            spec.context = context;
            spec.context_words = next_random() % 270;
        }
        for (int role = 0; role < (int)pymergetic_rxf_object_words_header_word_count; ++role) {
            if (next_random() % 3 == 0) {
                pymergetic_rxf_object_spec_word(
                    &spec, (pymergetic_rxf_object_words_header_word_t)role, next_random());
            }
        }

        pymergetic_rxf_object_head_t planned;
        int32_t status = pymergetic_rxf_object_spec_plan(&spec, &planned);
        if (status != 0) {
            continue;
        }
        uint8_t *object = malloc(planned.size);
        if (object == NULL) {
            return 2;
        }
        pymergetic_rxf_object_head_t written;
        int64_t size = pymergetic_rxf_object_spec_write(object, planned.size, &spec, &written);
        pymergetic_rxf_object_head_t read;
        status = pymergetic_rxf_object_head_read(object, planned.size, &read);
        if (size != (int64_t)planned.size || status != 0 || read.size != planned.size
            || read.word_mask != planned.word_mask || read.type != planned.type
            || pymergetic_rxf_object_head_padding_clean(object, &read) != 0) {
            fprintf(stderr, "round %d: the spec and what was read disagree\n", round);
            return 1;
        }
        for (int role = 0; role < (int)pymergetic_rxf_object_words_header_word_count; ++role) {
            uint64_t value;
            int has = (spec.word_mask >> role) & 1;
            int got = pymergetic_rxf_object_word_get(
                object, &read, (pymergetic_rxf_object_words_header_word_t)role, &value) == 0;
            if (has != got || (has && value != spec.word[role])) {
                fprintf(stderr, "round %d: word %d disagrees\n", round, role);
                return 1;
            }
        }
        free(object);
    }
    free(heap);
    printf("ok\n");
    return 0;
}
