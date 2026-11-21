/* The RXF object: bytes that describe themselves.
 *
 * An object is a run of bytes in an arena that starts on an 8-byte boundary.
 * Its first bytes (byte 0, the caps bytes, the type, the lengths) say which
 * fields follow, and the size laws of head.h say where each of them stands
 * and how big the whole object is. There is one object and one reader: a kind
 * of object (a module, a type, a border) is only a pattern of cap bits plus a
 * type value, never a struct of its own.
 *
 * The arena is plain space. The root at its byte 0 carries what the arena
 * knows about itself (root.h); make.h places an object there and links it
 * into the tree; the words of the groups (identity, ring, hold) are in
 * words/. Positions are bytes from arena byte 0, ids are counters
 * (identity.h) and never places. Everything is little-endian. */
#ifndef PYMERGETIC_RXF_OBJECT_H
#define PYMERGETIC_RXF_OBJECT_H

#include "bootstrap.h"
#include "head.h"
#include "make.h"
#include "root.h"
#include "spec.h"
#include "words/header/caps.h"
#include "words/hold/hold.h"
#include "words/identity/identity.h"
#include "words/ring/ring.h"

#endif /* PYMERGETIC_RXF_OBJECT_H */
