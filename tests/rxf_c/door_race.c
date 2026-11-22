/* The doors of the arena under contention: writer threads make and release children in holders of their own while reader
 * threads ask for the children of those holders and of the root.
 *
 * Every writing door takes the lock of the root for its time, so the writers never lose an update; every reading door
 * reads the epoch around its read, so a reader never gets a torn ring. A holder here has at most one child at a time:
 * an answer with another count, or an answer with an id that is none, is a torn read, and `busy` is the only other
 * answer a reader may get. At the end the band is an arena that `open` accepts (the walk covers it exactly, the world
 * counts what is there) and the epoch is even.
 *
 * Built with -pthread and run by tests/test_rxf_structure.py. */

#include "pymergetic/rxf/arena/__init__.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { writers = 4, readers = 3, rounds = 3000, capacity = 1 << 18 };

static uint8_t *band;
static uint64_t holders[writers];
static int writers_done;
static unsigned long failures;
static unsigned long busy_writes;
static unsigned long busy_reads;
static unsigned long good_reads;
static uint64_t root_children; /* the holders, and the register of the free ids once there is one */

static void fail(const char *what) {
    printf("%s\n", what);
    __atomic_fetch_add(&failures, 1, __ATOMIC_RELAXED);
}

static int32_t make_under(uint64_t parent, int holds, uint64_t *id) {
    pymergetic_rxf_arena_spec_t spec;
    pymergetic_rxf_arena_spec_init(&spec);
    for (unsigned role = pymergetic_rxf_object_word_ring_parent; role <= pymergetic_rxf_object_word_identity_next;
         role++) {
        pymergetic_rxf_object_form_word(&spec.form, role);
    }
    spec.word[pymergetic_rxf_object_word_ring_parent] = parent;
    if (holds) {
        pymergetic_rxf_object_form_word(&spec.form, pymergetic_rxf_object_word_hold_head);
        pymergetic_rxf_object_form_word(&spec.form, pymergetic_rxf_object_word_hold_count);
        pymergetic_rxf_object_form_word(&spec.form, pymergetic_rxf_object_word_version_current);
    }
    pymergetic_rxf_object_form_payload(&spec.form, 16, -1);
    static const uint8_t payload[16] = {0};
    spec.payload = payload;
    return pymergetic_rxf_arena_make(band, &spec, id);
}

/* a door that says busy is asked again: that is what busy means */
#define RETRY(CALL)                                                                                            \
    for (;;) {                                                                                                          \
        status = (CALL);                                                                                                \
        if (status != pymergetic_rxf_object_status_busy) {                                                                     \
            break;                                                                                                      \
        }                                                                                                               \
        mine_busy++;                                                                                                    \
    }

static void *write_work(void *arg) {
    const size_t me = (size_t)(uintptr_t)arg;
    unsigned long mine_busy = 0;
    int32_t status;
    for (int i = 0; i < rounds; i++) {
        uint64_t child = 0;
        RETRY(make_under(holders[me], 0, &child));
        if (status != pymergetic_rxf_object_status_ok || child == 0) {
            fail("a make was refused");
            break;
        }
        RETRY(pymergetic_rxf_arena_release(band, child));
        if (status != pymergetic_rxf_object_status_ok) {
            fail("a release was refused");
            break;
        }
    }
    __atomic_fetch_add(&busy_writes, mine_busy, __ATOMIC_RELAXED);
    return NULL;
}

static void *read_work(void *arg) {
    (void)arg;
    unsigned long mine_busy = 0;
    unsigned long mine_good = 0;
    unsigned long spin = 0;
    while (!__atomic_load_n(&writers_done, __ATOMIC_ACQUIRE)) {
        uint64_t ids[8];
        uint64_t count = 99;
        const uint64_t holder = holders[spin++ % writers];
        const int32_t status = pymergetic_rxf_arena_children(band, holder, ids, 8, &count);
        if (status == pymergetic_rxf_object_status_busy) {
            mine_busy++;
            continue;
        }
        if (status != pymergetic_rxf_object_status_ok || count > 1 || (count == 1 && ids[0] == 0)) {
            fail("a reader got a torn ring");
            break;
        }
        mine_good++;
        /* the ring of the root: the four holders, and nobody else */
        uint64_t root_ids[8];
        uint64_t root_count = 99;
        const int32_t root_status = pymergetic_rxf_arena_children(band, 0, root_ids, 8, &root_count);
        if (root_status == pymergetic_rxf_object_status_busy) {
            mine_busy++;
        } else if (root_status != pymergetic_rxf_object_status_ok || root_count != root_children) {
            fail("a reader got a torn ring of the root");
            break;
        }
    }
    __atomic_fetch_add(&busy_reads, mine_busy, __ATOMIC_RELAXED);
    __atomic_fetch_add(&good_reads, mine_good, __ATOMIC_RELAXED);
    return NULL;
}

int main(void) {
    band = malloc(capacity);
    if (band == NULL || pymergetic_rxf_arena_init(band, capacity) != pymergetic_rxf_object_status_ok) {
        printf("no band\n");
        return 1;
    }
    for (size_t i = 0; i < writers; i++) {
        if (make_under(0, 1, &holders[i]) != pymergetic_rxf_object_status_ok) {
            printf("no holder\n");
            return 1;
        }
    }
    /* one make and release first: the register of the free ids is made then, and is a child of the root from now on */
    uint64_t first = 0;
    uint64_t ids[8];
    if (make_under(holders[0], 0, &first) != pymergetic_rxf_object_status_ok
        || pymergetic_rxf_arena_release(band, first) != pymergetic_rxf_object_status_ok
        || pymergetic_rxf_arena_children(band, 0, ids, 8, &root_children) != pymergetic_rxf_object_status_ok) {
        printf("no start\n");
        return 1;
    }
    uint64_t epoch_at_start = 0;
    pymergetic_rxf_arena_epoch(band, &epoch_at_start);
    pthread_t write_threads[writers];
    pthread_t read_threads[readers];
    for (size_t i = 0; i < readers; i++) {
        pthread_create(&read_threads[i], NULL, read_work, NULL);
    }
    for (size_t i = 0; i < writers; i++) {
        pthread_create(&write_threads[i], NULL, write_work, (void *)(uintptr_t)i);
    }
    for (size_t i = 0; i < writers; i++) {
        pthread_join(write_threads[i], NULL);
    }
    __atomic_store_n(&writers_done, 1, __ATOMIC_RELEASE);
    for (size_t i = 0; i < readers; i++) {
        pthread_join(read_threads[i], NULL);
    }
    uint64_t epoch = 1;
    if (pymergetic_rxf_arena_epoch(band, &epoch) != 0 || epoch % 2 != 0) {
        fail("the epoch is odd at the end");
    }
    /* every make and every release moved it by two */
    if (epoch != epoch_at_start + 4 * (uint64_t)writers * rounds) {
        printf("the epoch is %llu, a write moves it by two\n", (unsigned long long)epoch);
        failures++;
    }
    if (pymergetic_rxf_object_locked((const pymergetic_rxf_object_t *)band)) {
        fail("the lock of the root was not given back");
    }
    if (pymergetic_rxf_arena_open(band, capacity) != pymergetic_rxf_object_status_ok) {
        fail("the band is no arena at the end");
    }
    free(band);
    if (failures != 0) {
        return 1;
    }
    printf("ok writers_busy=%lu readers_busy=%lu reads=%lu\n", busy_writes, busy_reads, good_reads);
    return 0;
}
