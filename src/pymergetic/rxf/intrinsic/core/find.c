/* pymergetic.rxf.intrinsic.core.find — the unit.
 *
 * The header is the ABI (find.h); this unit includes it and the
 * package face (the shared header walk). The walk itself follows
 * docs/specs/architecture/object/addressing/index.md — From a
 * path to the bytes: tree (names) → id (identity) → offset (alloc
 * pairs).
 */
#include "pymergetic/rxf/intrinsic/core/find.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/bytes_get.h"
#include "pymergetic/rxf/intrinsic/core/len_get.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

/* The object at an offset: its layout, walked once. Returns 0 on
 * success. */
static int layout_at(const uint8_t *band, size_t band_len, size_t off,
                     pymergetic_rxf_intrinsic_core_layout_t *out) {
    if (off >= band_len) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_layout_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, off), out
        )
        != 0) {
        return -1;
    }
    if (off + out->total_len > band_len) {
        return -1;
    }
    return 0;
}

/* Does the object carry the name, and is it the name? */
static int name_is(const uint8_t *band,
                   const pymergetic_rxf_intrinsic_core_layout_t *lay, size_t obj_off,
                   const uint8_t *name, size_t name_len) {
    if (lay->name_len == 0u) {
        return 0; /* no name: no match */
    }
    uint64_t nlen = 0;
    if (pymergetic_rxf_intrinsic_core_len_get(
            pymergetic_rxf_intrinsic_core_ptr_add(band, obj_off),
            pymergetic_rxf_intrinsic_core_len_name, &nlen
        )
        != 0) {
        return 0;
    }
    if ((size_t)nlen != name_len) {
        return 0;
    }
    uint8_t buf[256];
    int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
        pymergetic_rxf_intrinsic_core_ptr_add(band, obj_off),
        pymergetic_rxf_intrinsic_core_bytes_name, buf, sizeof(buf)
    );
    if (got < 0 || (size_t)got != name_len) {
        return 0;
    }
    for (size_t i = 0; i < name_len; ++i) {
        if (buf[i] != name[i]) {
            return 0;
        }
    }
    return 1;
}

/* The offset of an id through the alloc pairs (id-index.md): walk
 * the alloc objects from the root, read their pairs. Returns 0 on
 * success; -1 when the id is not in the band. */
static int offset_of_id(const uint8_t *band, size_t band_len, uint64_t id, size_t *out_offset) {
    /* the root's index words name the first table; the ring runs
     * through index.next until it closes on the root again */
    size_t table_off = 0u; /* the root is the first alloc object */
    size_t first = table_off;
    for (;;) {
        pymergetic_rxf_intrinsic_core_layout_t table;
        if (layout_at(band, band_len, table_off, &table) != 0) {
            return -1;
        }
        uint8_t c2 = pymergetic_rxf_intrinsic_core_caps_get(&table.header, 2u);
        if ((c2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE) == 0u
            || (c2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT) == 0u) {
            return -1; /* not an alloc object */
        }
        uint64_t count = 0;
        if (pymergetic_rxf_intrinsic_core_word_get(
                pymergetic_rxf_intrinsic_core_ptr_add(band, table_off),
                2u,
                PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT,
                &count
            )
            != 0) {
            return -1;
        }
        /* the pairs ride in the payload: id (8) then offset (8) */
        for (uint64_t i = 0; i < count; ++i) {
            size_t pair = table.payload_off + 16u * (size_t)i;
            if (pair + 16u > table.total_len) {
                return -1; /* a pair past the object */
            }
            uint64_t pid = pymergetic_rxf_intrinsic_core_word_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, table_off + pair), 8u
            );
            if (pid == id) {
                *out_offset = (size_t)pymergetic_rxf_intrinsic_core_word_read(
                    pymergetic_rxf_intrinsic_core_ptr_add(band, table_off + pair + 8u), 8u
                );
                return 0;
            }
        }
        /* the next table in the ring */
        uint64_t next = 0;
        if (pymergetic_rxf_intrinsic_core_word_get(
                pymergetic_rxf_intrinsic_core_ptr_add(band, table_off),
                2u,
                PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT,
                &next
            )
            != 0) {
            return -1;
        }
        if ((size_t)next == first) {
            return -1; /* the ring closed: the id is not in the band */
        }
        table_off = (size_t)next;
    }
}

/* The walk both doors share: the root down, the siblings
 * sideways, one level per name (tree.md — Finding a child by
 * name). Returns 0 on success; -1 on any refused hop. */
static int find_walk(
    const uint8_t *band, size_t band_len, const uint8_t *path, size_t path_len,
    size_t *out_offset
) {
    /* the cursor walks the path, one name at a time */
    size_t cursor_obj = 0u; /* the root */
    pymergetic_rxf_intrinsic_core_layout_t bag;
    if (layout_at(band, band_len, cursor_obj, &bag) != 0) {
        return -1;
    }

    size_t pos = 0u;
    int first = 1;
    while (pos < path_len) {
        /* the next name: up to a dot */
        size_t start = pos;
        while (pos < path_len && path[pos] != (uint8_t)'.') {
            ++pos;
        }
        if (pos == start) {
            return -1; /* an empty name */
        }
        const uint8_t *name = pymergetic_rxf_intrinsic_core_ptr_add(path, start);
        size_t name_len = pos - start;
        ++pos; /* past the dot, when there is one */

        /* down by bag.head */
        uint8_t c3 = pymergetic_rxf_intrinsic_core_caps_get(&bag.header, 3u);
        if ((c3 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD) == 0u) {
            return -1; /* no children: no match */
        }
        uint64_t child = 0;
        if (pymergetic_rxf_intrinsic_core_word_get(
                pymergetic_rxf_intrinsic_core_ptr_add(band, cursor_obj),
                3u,
                PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD,
                &child
            )
            != 0) {
            return -1;
        }
        if (child == 0u) {
            return -1; /* an empty bag (head 0: no match) */
        }

        /* sideways by item.next until the name matches or the ring closes */
        uint64_t cur_id = child;
        for (;;) {
            size_t cur_off = 0;
            if (offset_of_id(band, band_len, cur_id, &cur_off) != 0) {
                return -1;
            }
            pymergetic_rxf_intrinsic_core_layout_t cur;
            if (layout_at(band, band_len, cur_off, &cur) != 0) {
                return -1;
            }
            if (name_is(band, &cur, cur_off, name, name_len)) {
                /* the match: the next level starts here */
                cursor_obj = cur_off;
                bag = cur;
                break;
            }
            /* the next sibling */
            uint8_t cc3 = pymergetic_rxf_intrinsic_core_caps_get(&cur.header, 3u);
            if ((cc3 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT) == 0u) {
                return -1; /* the ring is open: the walk cannot go on */
            }
            uint64_t next = 0;
            if (pymergetic_rxf_intrinsic_core_word_get(
                    pymergetic_rxf_intrinsic_core_ptr_add(band, cur_off),
                    3u,
                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT,
                    &next
                )
                != 0) {
                return -1;
            }
            if (next == child) {
                return -1; /* the ring closed: no match */
            }
            cur_id = next;
        }
        first = 0;
    }
    (void)first;
    *out_offset = cursor_obj;
    return 0;
}

int pymergetic_rxf_intrinsic_core_find(
    const uint8_t *band, size_t band_len, const uint8_t *path, size_t path_len,
    size_t *out_offset
) {
    return find_walk(band, band_len, path, path_len, out_offset);
}

/* ROUND P1 — THE PATH CACHE: the caller-held remember-room (the
 * header spells the premise — the tree is stable while the
 * reader holds no writer lock). The door keeps no static state
 * (the thread law): the caller owns the cache, empties it across
 * writes, drops it when the reading pass ends. */
void pymergetic_rxf_intrinsic_core_find_cache_init(
    pymergetic_rxf_intrinsic_core_find_cache_t *cache
) {
    for (size_t i = 0u; i < PYMERGETIC_RXF_INTRINSIC_CORE_FIND_CACHE; ++i) {
        cache->entries[i].path_len = 0u;
        cache->entries[i].offset = 0u;
        for (size_t j = 0u; j < sizeof(cache->entries[i].path); ++j) {
            cache->entries[i].path[j] = 0u;
        }
    }
    cache->cursor = 0u;
}

/* The cache consult: the entry of a path, or NULL when it is not
 * in (the caller walks and fills). */
static const pymergetic_rxf_intrinsic_core_find_entry_t *cache_find(
    const pymergetic_rxf_intrinsic_core_find_cache_t *cache, const uint8_t *path,
    size_t path_len
) {
    if (path_len == 0u || path_len > sizeof(cache->entries[0].path)) {
        return 0; /* outside the room: never a hit */
    }
    for (size_t i = 0u; i < PYMERGETIC_RXF_INTRINSIC_CORE_FIND_CACHE; ++i) {
        if (cache->entries[i].path_len != path_len) {
            continue;
        }
        int same = 1;
        for (size_t j = 0u; j < path_len; ++j) {
            if (cache->entries[i].path[j] != path[j]) {
                same = 0;
                break;
            }
        }
        if (same != 0) {
            return &cache->entries[i];
        }
    }
    return 0;
}

int pymergetic_rxf_intrinsic_core_find_cached(
    const uint8_t *band, size_t band_len, const uint8_t *path, size_t path_len,
    pymergetic_rxf_intrinsic_core_find_cache_t *cache, size_t *out_offset
) {
    if (cache == 0) {
        return find_walk(band, band_len, path, path_len, out_offset);
    }
    /* the consult: a hit answers without a tree step */
    const pymergetic_rxf_intrinsic_core_find_entry_t *hit = cache_find(cache, path, path_len);
    if (hit != 0) {
        *out_offset = hit->offset;
        return 0;
    }
    /* the walk, then the fill: the oldest entry parts first */
    size_t off = 0u;
    if (find_walk(band, band_len, path, path_len, &off) != 0) {
        return -1; /* a miss is never remembered: only answers ride */
    }
    if (path_len != 0u && path_len <= sizeof(cache->entries[0].path)) {
        pymergetic_rxf_intrinsic_core_find_entry_t *slot = &cache->entries[cache->cursor];
        cache->cursor = (cache->cursor + 1u) % PYMERGETIC_RXF_INTRINSIC_CORE_FIND_CACHE;
        slot->path_len = path_len;
        slot->offset = off;
        for (size_t j = 0u; j < path_len; ++j) {
            slot->path[j] = path[j];
        }
    }
    *out_offset = off;
    return 0;
}
