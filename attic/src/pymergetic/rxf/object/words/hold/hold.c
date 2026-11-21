/* The hold words, implemented: the first child and the count. */

#include "hold.h"
#include "../identity/identity.h"

static int32_t hold_word(uint8_t *arena, uint64_t holder,
                         pymergetic_rxf_object_words_header_word_t role, uint64_t *value) {
    uint64_t at;
    pymergetic_rxf_object_head_t head;
    int32_t status = pymergetic_rxf_object_words_identity_locate(arena, holder, &at, &head);
    if (status != pymergetic_rxf_object_status_ok) {
        return status;
    }
    return pymergetic_rxf_object_word_get(arena + at, &head, role, value);
}

int32_t pymergetic_rxf_object_words_hold_first(
    uint8_t *arena, uint64_t holder, uint64_t *head) {
    return hold_word(arena, holder, pymergetic_rxf_object_words_header_word_hold_head, head);
}

int32_t pymergetic_rxf_object_words_hold_count(
    uint8_t *arena, uint64_t holder, uint64_t *count) {
    return hold_word(arena, holder, pymergetic_rxf_object_words_header_word_hold_count, count);
}
