/* The lock of the gate under contention: many threads take it, change a plain counter that only the holder may
 * touch, and give it back. When the lock is mutual exclusion the counter is exactly the number of rounds, and
 * the gate has the bits it had when it ends: nothing of the caps was lost by the atomic steps on byte 0.
 *
 * Built with -pthread (and with the thread sanitizer where the machine has it) and run by tests/test_rxf_caps.py. */

#include "pymergetic/rxf/object/__init__.h"

#include <pthread.h>
#include <stdio.h>
#include <string.h>

enum { threads = 8, rounds = 4000 };

static uint8_t memory[64];
static pymergetic_rxf_object_t *object;
static unsigned long counter; /* a plain variable: the lock is all that protects it */
static unsigned long refused; /* how often a thread found the lock taken */

static void *work(void *arg) {
    (void)arg;
    unsigned long mine_refused = 0;
    for (int i = 0; i < rounds; i++) {
        while (!pymergetic_rxf_object_try_lock(object)) {
            mine_refused++;
        }
        unsigned long seen = counter;
        counter = seen + 1; /* a lost update would show here */
        pymergetic_rxf_object_unlock(object);
    }
    __atomic_fetch_add(&refused, mine_refused, __ATOMIC_RELAXED);
    return NULL;
}

int main(void) {
    memset(memory, 0xEE, sizeof memory);
    object = pymergetic_rxf_object_place(memory);
    uint8_t *byte = pymergetic_rxf_object_caps_add_at(object, 2);
    *byte = 0x0F;
    byte = pymergetic_rxf_object_caps_add_at(object, 3);
    *byte = 0x20;
    const uint8_t gate = memory[0];
    pthread_t workers[threads];
    for (int i = 0; i < threads; i++) {
        pthread_create(&workers[i], NULL, work, NULL);
    }
    for (int i = 0; i < threads; i++) {
        pthread_join(workers[i], NULL);
    }
    int failures = 0;
    if (counter != (unsigned long)threads * rounds) {
        printf("%lu increments of %d: updates were lost\n", counter, threads * rounds);
        failures++;
    }
    if (memory[0] != gate || pymergetic_rxf_object_locked(object)) {
        printf("the gate is 0x%02x, it was 0x%02x, or the lock was not given back\n", memory[0], gate);
        failures++;
    }
    if (memory[1] != 0x0F || memory[2] != 0x20 || memory[3] != 0xEE) {
        printf("a caps byte or the bytes behind them changed\n");
        failures++;
    }
    if (failures) {
        return 1;
    }
    printf("ok (the lock was found taken %lu times)\n", refused);
    return 0;
}
