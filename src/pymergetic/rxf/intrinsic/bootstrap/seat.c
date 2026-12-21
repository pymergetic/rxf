/* pymergetic.rxf.intrinsic.bootstrap.seat — the unit.
 *
 * The header is the ABI (seat.h); the source is the SEAT'S OWN
 * LAW in snippet-C (intrinsics.md — Bootstrap: "the stub is the
 * smallest unit the floor has: find the magic, read the root,
 * walk a few names, jump — plain snippet-C (the canonical
 * accessors, no libc), PIC bytes like every binary").
 *
 * Round 8: the unit compiles with the floor's own compiler —
 * the door-shape subset (round 7) plus the seat's two spellings
 * (round 8: the hex literal of the stamp, the const qualifier
 * of the image pointer) covers it whole. One door function per
 * unit (code.md — one intrinsic per logical function): the scan
 * is the seat's law — find the band inside the loader bytes.
 * The entry helper rides the header (the snippet law, a static
 * inline — no second door).
 *
 * THE SCAN (the honest law, the same arithmetic the core's
 * header walk spells — object/index.md): an image is
 * [seat][band] and the band's first object is the root, whose
 * caps-6 magic word holds the stamp. The seat walks 8-byte
 * windows; each window that folds the stamp names a CANDIDATE —
 * then the root validation walks back: from every 8-aligned
 * offset behind the stamp, the candidate's own header (gate,
 * extension chain, caps bytes, small fields, words start)
 * derives the place its magic word must sit — the candidate
 * whose derived place IS the found stamp names the root. No
 * false anchors: an odd byte inside the root's words claims
 * nothing unless the whole header places the stamp exactly
 * there.
 *
 * The subset law (code.md — Binary: a pointer is a u64): no
 * shifts (the fold multiplies by 256), no casts (a byte load IS
 * a u64), no bitwise and (the anchor test reads % 2).
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#include "pymergetic/rxf/intrinsic/bootstrap/seat.h"

#include <stddef.h>
#include <stdint.h>

/* the seat's scan: where the band starts inside the image. */
int pymergetic_rxf_intrinsic_bootstrap_seat_scan(
    const uint8_t *image, size_t image_len, size_t *out_band_off
) {
    /* the stamp: the root's magic word, little-endian bytes
     * (band/__init__.h spells the same value — the seat is the
     * loader-side reader, it cannot include the band's words
     * before it found the band; the literal is the stamp's law) */
    uint64_t stamp = 0x216A6230667872ull;
    size_t at = 0u;
    while (at + 8u <= image_len) {
        /* the window: eight bytes folded into the u64 */
        uint64_t window = 0u;
        uint64_t k = 8u;
        while (k > 0u) {
            k = k - 1u;
            window = window * 256u;
            window = window + image[at + k];
        }
        if (window == stamp) {
            /* the stamp rides inside a root candidate: walk back
             * 8-aligned offsets and validate each candidate's
             * header — the candidate whose derived magic place IS
             * this stamp names the root. */
            uint64_t back = 0u;
            while (back <= at) {
                uint64_t root = at - back;
                /* the validation: does THIS object place its
                 * magic word exactly at the stamp? */
                /* 1. the gate: the anchor bit must show */
                uint64_t gate = image[root];
                if (gate % 2u != 0u) {
                    /* 2. the header: gate, extension chain, caps */
                    uint64_t p = root + 1u;
                    /* the caps bytes the gate names: bits 2..6 ->
                     * caps 1..5 — count the set bits of gate/4 */
                    uint64_t ncaps = 0u;
                    uint64_t gate_rest = gate / 4u;
                    uint64_t bit_i = 0u;
                    while (bit_i < 5u) {
                        if (gate_rest % 2u != 0u) {
                            ncaps = ncaps + 1u;
                        }
                        gate_rest = gate_rest / 2u;
                        bit_i = bit_i + 1u;
                    }
                    /* 3. the extension chain: gate bit 7 names it;
                     *    each ext byte: bit 0/1 = refuse, bits 2..6
                     *    name caps (k+5)-.., bit 7? (the chain law:
                     *    bit 0 = another ext byte follows) */
                    uint64_t nexts = 0u;
                    if (gate >= 128u) {
                        /* the chain (header.md — Extension): gate
                         * bit 7 names the FIRST ext byte; each
                         * byte's bit 0 names the NEXT one; bits 2..6
                         * name the five caps bytes after the gate's
                         * reach. The first byte always counts; the
                         * walk caps at 4 (the demonstrated reach). */
                        nexts = 1u;
                        uint64_t walk = 0u;
                        uint64_t run = 1u;
                        uint64_t eb = image[p];
                        while (walk < 4u && run != 0u) {
                            if (eb % 2u != 0u) {
                                nexts = nexts + 1u;
                                eb = image[p + nexts];
                            } else {
                                run = 0u;
                            }
                            walk = walk + 1u;
                        }
                        /* the caps the chain names: bits 2..6 of
                         * each ext byte — count them per byte */
                        uint64_t wi = 0u;
                        while (wi < nexts) {
                            uint64_t ebyte = image[p + wi];
                            uint64_t erest = ebyte / 4u;
                            uint64_t bj = 0u;
                            while (bj < 5u) {
                                if (erest % 2u != 0u) {
                                    ncaps = ncaps + 1u;
                                }
                                erest = erest / 2u;
                                bj = bj + 1u;
                            }
                            wi = wi + 1u;
                        }
                        p = p + nexts;
                    }
                    /* 4. the caps bytes stand at p: the caps base
                     *    (the small fields and the word bits read
                     *    them) — then skip them */
                    uint64_t caps_base = p;
                    p = p + ncaps;
                    /* 5. the small fields (caps 1): bits 0..7 —
                     *    type.face(8) type.impl(8) size.short(1)
                     *    size.long(8) payload.short(1) payload.
                     *    long(8) trash.short(1) trash.long(8) */
                    uint64_t caps1 = image[caps_base];
                    uint64_t c1 = caps1;
                    uint64_t prefix = p;
                    uint64_t bi = 0u;
                    while (bi < 8u) {
                        if (c1 % 2u != 0u) {
                            /* the field's width: bit 0 -> 8, 1 -> 8,
                             * 2 -> 1, 3 -> 8, 4 -> 1, 5 -> 8,
                             * 6 -> 1, 7 -> 8 (object/index.md) */
                            if (bi == 2u || bi == 4u || bi == 6u) {
                                prefix = prefix + 1u;
                            } else {
                                prefix = prefix + 8u;
                            }
                        }
                        c1 = c1 / 2u;
                        bi = bi + 1u;
                    }
                    /* the name length (caps 2 bit 3): a prefix byte
                     * — the caps2 byte rides at p + 0 (the caps
                     * bytes start): its bit 3 */
                    uint64_t caps2 = image[caps_base + 1u];
                    if ((caps2 / 8u) % 2u != 0u) {
                        prefix = prefix + 1u;
                    }
                    /* 6. the words start: the prefix padded to 8 */
                    uint64_t words_start = prefix;
                    while (words_start % 8u != 0u) {
                        words_start = words_start + 1u;
                    }
                    /* 7. the magic word's place: walk the set word
                     *    bits of caps 2..7 in bit order — the
                     *    place is words_start + nwords_before*8.
                     *    The caps bytes stand in NUMBER ORDER at
                     *    caps_base (the header walk's law): caps
                     *    k's byte index = the present caps below
                     *    it — an absent caps byte names no word. */
                    uint64_t place = words_start;
                    uint64_t found = 0u;
                    /* the present flags: one bit per caps number k at
                     * position (k-1) — the gate names caps 1..5, the
                     * ext bytes name caps 6..10, 11..15, ... The bit
                     * is set by doubling a one to its position (the
                     * subset has no shifts). */
                    uint64_t flags = 0u;
                    uint64_t pow = 1u;
                    uint64_t fg = gate / 4u;
                    uint64_t fk = 0u;
                    while (fk < 5u) {
                        if (fg % 2u != 0u) {
                            flags = flags + pow;
                        }
                        pow = pow * 2u;
                        fg = fg / 2u;
                        fk = fk + 1u;
                    }
                    uint64_t ei = 0u;
                    while (ei < nexts) {
                        uint64_t fb = image[caps_base - nexts + ei];
                        uint64_t erest2 = fb / 4u;
                        uint64_t ej = 0u;
                        while (ej < 5u) {
                            if (erest2 % 2u != 0u) {
                                flags = flags + pow;
                            }
                            pow = pow * 2u;
                            erest2 = erest2 / 2u;
                            ej = ej + 1u;
                        }
                        ei = ei + 1u;
                    }
                    /* the words walk: the caps 1..7 present bytes in
                     * number order — idx counts every present byte
                     * from caps1 on (its byte shares the array).
                     * Flat ifs (round 8's law: no else chains in
                     * the deep walk — each guard runs in its own
                     * step, the walk's own flags carry the state). */
                    uint64_t ci = 1u;
                    uint64_t idx = 0u;
                    uint64_t fwalk = flags;
                    while (ci <= 7u) {
                        if (fwalk % 2u != 0u) {
                            if (ci == 1u) {
                                idx = idx + 1u;
                            }
                            if (ci != 1u) {
                                uint64_t cb = image[caps_base + idx];
                                uint64_t rest = cb;
                                uint64_t wbj = 0u;
                                while (wbj < 8u) {
                                    if (rest % 2u != 0u) {
                                        if (ci != 2u) {
                                            if (ci == 6u && wbj == 7u) {
                                                if (place == at) {
                                                    found = 1u;
                                                }
                                            }
                                            place = place + 8u;
                                        }
                                        if (ci == 2u && wbj == 3u) {
                                            /* name_len: a prefix field */
                                        }
                                        if (ci == 2u && wbj != 3u) {
                                            if (ci == 6u && wbj == 7u) {
                                                if (place == at) {
                                                    found = 1u;
                                                }
                                            }
                                            place = place + 8u;
                                        }
                                    }
                                    rest = rest / 2u;
                                    wbj = wbj + 1u;
                                }
                                idx = idx + 1u;
                            }
                        }
                        fwalk = fwalk / 2u;
                        ci = ci + 1u;
                    }
                    if (found != 0u) {
                        /* the candidate places its magic word
                         * exactly at the stamp — the root */
                        *out_band_off = root;
                        return 0;
                    }
                }
                back = back + 8u;
            }
            return -1; /* the stamp without a valid root: refused */
        }
        at = at + 8u;
    }
    return -1; /* no band in this image */
}
