/* Random bands through make, unhook and unlink. Built and run by
 * tests/test_rxf_object_model.py with the address and the undefined-behaviour
 * sanitizers: the doors keep to the arena, and the band still walks from
 * byte 0 to the frontier afterwards. */

#include "pymergetic/rxf/object/__init__.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint64_t state = 1234567890123456789ull;

static uint64_t next_random(void) {
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

#define W(name) pymergetic_rxf_object_words_header_word_##name

int main(void) {
    for (int arena_round = 0; arena_round < 40; ++arena_round) {
        const uint64_t capacity = 1u << 16;
        uint8_t *arena = aligned_alloc(16, capacity);
        if (arena == NULL) {
            return 2;
        }
        memset(arena, 0, capacity);
        if (pymergetic_rxf_object_root_make(arena, capacity, 6) != 0) {
            return 1;
        }
        uint64_t holders[512];
        uint64_t holder_count = 1;
        holders[0] = 0;
        uint64_t made = 0;
        for (int i = 0; i < 300; ++i) {
            pymergetic_rxf_object_spec_t spec;
            pymergetic_rxf_object_spec_init(&spec);
            uint8_t name[20];
            for (size_t k = 0; k < sizeof(name); ++k) {
                name[k] = (uint8_t)next_random();
            }
            uint64_t parent = holders[next_random() % holder_count];
            pymergetic_rxf_object_spec_word(&spec, W(identity_me), 0);
            pymergetic_rxf_object_spec_word(&spec, W(identity_prev), 0);
            pymergetic_rxf_object_spec_word(&spec, W(identity_next), 0);
            pymergetic_rxf_object_spec_word(&spec, W(ring_parent), parent);
            pymergetic_rxf_object_spec_word(&spec, W(ring_prev), 0);
            pymergetic_rxf_object_spec_word(&spec, W(ring_next), 0);
            int holds = next_random() % 3 == 0;
            if (holds) {
                pymergetic_rxf_object_spec_word(&spec, W(hold_head), 0);
                pymergetic_rxf_object_spec_word(&spec, W(hold_count), 0);
            }
            spec.has_name = 1;
            spec.name = name;
            spec.name_len = next_random() % 20;
            uint64_t id;
            int32_t status = pymergetic_rxf_object_make(arena, &spec, &id);
            if (status != 0) {
                fprintf(stderr, "make failed: %d\n", status);
                return 1;
            }
            made++;
            if (id != made) {
                fprintf(stderr, "ids are not counted: %llu\n", (unsigned long long)id);
                return 1;
            }
            if (holds && holder_count < 512) {
                holders[holder_count++] = id;
            }
        }
        /* unhook a few children, then release a few objects */
        for (int i = 0; i < 40; ++i) {
            uint64_t id = 1 + next_random() % made;
            uint64_t next;
            if (pymergetic_rxf_object_words_ring_next(arena, id, &next) == 0) {
                (void)pymergetic_rxf_object_words_ring_unhook(arena, id);
            }
        }
        for (int i = 0; i < 40; ++i) {
            (void)pymergetic_rxf_object_words_identity_unlink(arena, 1 + next_random() % made);
        }
        pymergetic_rxf_object_root_world_t *world;
        if (pymergetic_rxf_object_root_world_at(arena, &world) != 0) {
            return 1;
        }
        uint64_t pos = 0;
        while (pos < world->frontier) {
            pymergetic_rxf_object_head_t head;
            if (pymergetic_rxf_object_head_read(arena + pos, world->limit - pos, &head) != 0) {
                fprintf(stderr, "the band does not walk\n");
                return 1;
            }
            pos += head.size;
        }
        if (pos != world->frontier) {
            fprintf(stderr, "the band does not end at the frontier\n");
            return 1;
        }
        free(arena);
    }
    printf("ok\n");
    return 0;
}
