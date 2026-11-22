/* The answers of the doors that can refuse. 0 is ok, everything else is a
 * reason, and nothing was written when a door answers a reason. */
#ifndef PYMERGETIC_RXF_OBJECT_STATUS_H
#define PYMERGETIC_RXF_OBJECT_STATUS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    pymergetic_rxf_object_status_ok = 0,
    pymergetic_rxf_object_status_cut = 1,       /* the bytes end before the object does */
    pymergetic_rxf_object_status_gate = 2,      /* no pointer, or byte 0 has no anchor */
    pymergetic_rxf_object_status_width = 3,     /* a width nibble with more than one bit */
    pymergetic_rxf_object_status_reserved = 4,  /* a bit that is free, or a width without its payload */
    pymergetic_rxf_object_status_length = 5,    /* a payload that has no length: no width bit, no fixed type */
    pymergetic_rxf_object_status_invalid = 6,   /* what was asked contradicts itself */
    pymergetic_rxf_object_status_no_space = 7,  /* the arena has not the room */
    pymergetic_rxf_object_status_missing = 8,   /* the id or the word is not there */
    pymergetic_rxf_object_status_broken = 9,    /* the band breaks its own laws */
    pymergetic_rxf_object_status_busy = 10      /* somebody else holds the structure, or it did not hold still for a read */
};

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_OBJECT_STATUS_H */
