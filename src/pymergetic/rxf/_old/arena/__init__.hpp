/* The arena, the C++ way: the pointer to arena byte 0 as a view with the .h's doors as methods.
 * The view owns nothing: whoever owns the bytes keeps them. */
#ifndef PYMERGETIC_RXF_ARENA_HPP
#define PYMERGETIC_RXF_ARENA_HPP

#include "../object/__init__.hpp"
#include "../object/form.hpp"
#include "../object/status.h"
#include "__init__.h"

#include <cstdint>
#include <optional>

#ifdef __cplusplus

namespace pymergetic::rxf::arena {

struct spec_t : pymergetic_rxf_arena_spec_t {
    spec_t() { pymergetic_rxf_arena_spec_init(this); }
};

struct band_t {
    uint8_t *base;

    /* pymergetic_rxf_arena_init: the root, and nothing else */
    int32_t init(uint64_t capacity) { return pymergetic_rxf_arena_init(base, capacity); }

    /* pymergetic_rxf_arena_open: check a band made elsewhere, once, before it is trusted */
    int32_t open(uint64_t size) const { return pymergetic_rxf_arena_open(base, size); }
    int32_t open_as_it_lies(uint64_t size) const { return pymergetic_rxf_arena_open_as_it_lies(base, size); }

    /* pymergetic_rxf_arena_world_get / _set */
    std::optional<uint64_t> world(unsigned field) const {
        uint64_t value;
        if (pymergetic_rxf_arena_world_get(base, field, &value) != pymergetic_rxf_object_status_ok) {
            return std::nullopt;
        }
        return value;
    }
    int32_t world_set(unsigned field, uint64_t value) {
        return pymergetic_rxf_arena_world_set(base, field, value);
    }

    /* pymergetic_rxf_arena_reserve / _commit */
    int32_t reserve(uint64_t bound, uint64_t &at) { return pymergetic_rxf_arena_reserve(base, bound, &at); }
    int32_t commit(uint64_t at, uint64_t actual) { return pymergetic_rxf_arena_commit(base, at, actual); }

    /* pymergetic_rxf_arena_layout_at, _next, _locate */
    int32_t layout_at(uint64_t at, object::layout_t &out) const {
        return pymergetic_rxf_arena_layout_at(base, at, &out);
    }
    int32_t next(uint64_t at, uint64_t &out) const { return pymergetic_rxf_arena_next(base, at, &out); }
    int32_t locate(uint64_t id, uint64_t &at) const { return pymergetic_rxf_arena_locate(base, id, &at); }

    /* pymergetic_rxf_arena_fixed_length, _fixed_length_set: what a type gives as the length of a payload */
    int32_t fixed_length(uint64_t type, int64_t &fixed) const {
        return pymergetic_rxf_arena_fixed_length(base, type, &fixed);
    }
    int32_t fixed_length_set(uint64_t type, uint64_t length) {
        return pymergetic_rxf_arena_fixed_length_set(base, type, length);
    }

    /* pymergetic_rxf_arena_free_ranges_get, _set: the register of the free ids */
    int32_t free_ranges(uint64_t *ranges, uint64_t capacity, uint64_t &count) const {
        return pymergetic_rxf_arena_free_ranges_get(base, ranges, capacity, &count);
    }
    int32_t free_ranges_set(const uint64_t *ranges, uint64_t count) {
        return pymergetic_rxf_arena_free_ranges_set(base, ranges, count);
    }

    /* pymergetic_rxf_arena_children, _epoch, _freeze, _thaw, _recover: the structure, its lock and its epoch */
    int32_t children(uint64_t holder, uint64_t *out, uint64_t capacity, uint64_t &count) const {
        return pymergetic_rxf_arena_children(base, holder, out, capacity, &count);
    }
    int32_t epoch(uint64_t &value) const { return pymergetic_rxf_arena_epoch(base, &value); }
    int32_t freeze() { return pymergetic_rxf_arena_freeze(base); }
    void thaw() { pymergetic_rxf_arena_thaw(base); }
    int32_t recover(int &changed) { return pymergetic_rxf_arena_recover(base, &changed); }

    /* pymergetic_rxf_arena_find, _move, _release */
    int32_t find(uint64_t holder, const uint8_t *name, uint64_t name_len, uint64_t &id) const {
        return pymergetic_rxf_arena_find(base, holder, name, name_len, &id);
    }
    int32_t move(uint64_t child, uint64_t holder, uint64_t before = 0) {
        return pymergetic_rxf_arena_move(base, child, holder, before);
    }
    int32_t release(uint64_t id) { return pymergetic_rxf_arena_release(base, id); }
    int32_t compact(uint64_t weight, uint64_t &saved) { return pymergetic_rxf_arena_compact(base, weight, &saved); }
    int32_t index_build(int &made) { return pymergetic_rxf_arena_index_build(base, &made); }
    int32_t index_drop() { return pymergetic_rxf_arena_index_drop(base); }

    /* pymergetic_rxf_arena_make */
    int32_t make(const spec_t &spec, uint64_t &id) {
        return pymergetic_rxf_arena_make(base, &spec, &id);
    }

    /* the object at a position, as the object view */
    object::object_t *at(uint64_t position) const {
        return reinterpret_cast<object::object_t *>(base + position);
    }
};

} // namespace pymergetic::rxf::arena

#endif /* __cplusplus */
#endif /* PYMERGETIC_RXF_ARENA_HPP */
