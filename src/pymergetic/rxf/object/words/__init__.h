/* The words of an object, one group per octet - the header among them.
 *
 * The GROUPS have their own folders and their own umbrellas: this file pulls
 * the seven groups, each group pulls its words. words/header/caps.h is the
 * ONE source of the bit map: every bit that names a word is declared there,
 * in one place, in one order.
 *
 * Include this file to get them all; include one group when you mean one. */
#ifndef PYMERGETIC_RXF_OBJECT_WORDS_H
#define PYMERGETIC_RXF_OBJECT_WORDS_H

#include "acl/__init__.h"
#include "alloc/__init__.h"
#include "header/__init__.h"
#include "hold/__init__.h"
#include "identity/__init__.h"
#include "ring/__init__.h"
#include "version/__init__.h"

#endif /* PYMERGETIC_RXF_OBJECT_WORDS_H */
