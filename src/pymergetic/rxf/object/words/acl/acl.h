/* The acl: who may touch this object.
 * (object.words.acl.allow, object.words.acl.deny)
 *
 * The words have names, not numbers: `allow` says who may read or write, `deny` says who
 * is refused and names the reason. The reading of the words is the carrier's to define;
 * the pair is the foothold, the policy lives elsewhere. */
#ifndef PYMERGETIC_RXF_OBJECT_WORDS_ACL_H
#define PYMERGETIC_RXF_OBJECT_WORDS_ACL_H

#include "../../../id/__init__.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct pymergetic_rxf_acl {
    uint64_t allow; /* who may read or write */
    uint64_t deny;  /* who is refused, and why */
} pymergetic_rxf_object_words_acl_t;

/* the acl words' accessors - NAMES and SHAPES only, no bodies:
 * pymergetic_rxf_object_words_acl_allows is pymergetic.rxf.acl.allows. The reading of the words is
 * the carrier's to define; these are the door's questions and answers. */

int pymergetic_rxf_object_words_acl_allows(
    pymergetic_rxf_id_t object, pymergetic_rxf_id_t who); /* 1: who may, 0: refused */

uint64_t pymergetic_rxf_object_words_acl_reason(
    pymergetic_rxf_id_t object); /* the deny word: why, as the carrier defines it */

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_OBJECT_WORDS_ACL_H */
