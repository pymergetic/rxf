/* pymergetic.rxf.intrinsic.compress.inflate — the unit.
 *
 * The header is the ABI (inflate.h); this unit includes it and
 * the snippet primitives. The decoder reads the whole RFC 1951:
 * stored blocks (00), fixed Huffman (01), dynamic Huffman (10)
 * — the code-length alphabet, the litlen and distance trees —
 * and refuses the rest (BTYPE 11) as the RFC says. No libc, no
 * builtins: the bit reader walks LSB-first, the Huffman decode
 * is the canonical walk (the counts, the first codes, the
 * symbol table), everything else is arithmetic.
 *
 * The decode shape: a canonical Huffman code is walked bit by
 * bit — the classic count/offset tables (zlib's puff decoder
 * shape, the reference everyone reads) rebuilt per block: the
 * fixed tables from the RFC's constants, the dynamic tables
 * from the stream's own code lengths. The decode is honest and
 * bounded: a code past 15 bits refuses, an over-subscribed or
 * incomplete set refuses (an incomplete set with a single
 * missing code is the one legal corner, the RFC's own).
 */
#include "pymergetic/rxf/intrinsic/compress/inflate.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/compress/__init__.h"
#include <stddef.h>
#include <stdint.h>

/* the bit reader: the stream's bits, least-significant first */
typedef struct {
    const uint8_t *src;
    size_t src_len;
    size_t at;      /* the byte cursor */
    uint32_t acc;   /* the bit accumulator */
    unsigned nbits; /* the bits the accumulator holds */
    int bad;        /* 1 when the stream ran past its end */
} inflate_bits_t;

static unsigned bits_get(inflate_bits_t *b, unsigned n) {
    /* the caller asks for at most 16 bits at once (the tables'
     * extra bits); the accumulator is refilled byte-wise */
    while (b->nbits < n) {
        if (b->at >= b->src_len) {
            b->bad = 1;
            return 0u;
        }
        b->acc |= (uint32_t)pymergetic_rxf_intrinsic_core_byte_get(
            pymergetic_rxf_intrinsic_core_ptr_add(b->src, b->at)
        ) << b->nbits;
        ++b->at;
        b->nbits += 8u;
    }
    unsigned v = (unsigned)(b->acc & ((1u << n) - 1u));
    b->acc >>= n;
    b->nbits -= n;
    return v;
}

/* a Huffman code's bits, MSB-first inside the code (RFC 1951
 * §3.1.1) — the canonical walk reads one bit at a time */
static unsigned bits_get_rev1(inflate_bits_t *b) {
    return bits_get(b, 1u);
}

/* ------------------------------------------------------------------ */
/* the canonical Huffman tables (the puff shape)                       */
/* ------------------------------------------------------------------ */

#define HUFF_MAX_BITS 15u

typedef struct {
    /* the counts per bit length and the symbols sorted by code */
    uint16_t count[HUFF_MAX_BITS + 1u];
    uint16_t symbol[288];
    unsigned nsym; /* how many symbols the table holds */
} inflate_huff_t;

/* Build the decode table from the code lengths (canonical, RFC
 * 1951 §3.2.2). Returns 0 on success; -1 on an over-subscribed
 * set (more codes than the tree holds) or lengths past 15. An
 * INCOMPLETE set is LEGAL here: the RFC's own fixed litlen
 * table leaves two codes unused (286 of 288), and a dynamic
 * distance tree with no matches may hold a single code — the
 * decode walk refuses a code that falls off the tree, so the
 * table builds anyway (puff's law: over-subscription is the
 * error, incompleteness is the stream's own business). */
static int huff_build(inflate_huff_t *h, const uint8_t *lengths, unsigned nsym) {
    for (unsigned i = 0u; i <= HUFF_MAX_BITS; ++i) {
        h->count[i] = 0u;
    }
    h->nsym = nsym;
    for (unsigned i = 0u; i < nsym; ++i) {
        if (lengths[i] > HUFF_MAX_BITS) {
            return -1;
        }
        ++h->count[lengths[i]];
    }
    unsigned left = 1u;
    for (unsigned len = 1u; len <= HUFF_MAX_BITS; ++len) {
        left = (unsigned)(((uint32_t)left << 1u) - h->count[len]);
        if ((int)left < 0) {
            return -1; /* over-subscribed: more codes than the tree holds */
        }
    }

    /* the first codes per length (the canonical order) */
    uint16_t offs[HUFF_MAX_BITS + 1u];
    offs[1] = 0u;
    for (unsigned len = 1u; len < HUFF_MAX_BITS; ++len) {
        offs[len + 1u] = (uint16_t)(offs[len] + h->count[len]);
    }
    /* the symbols sorted by (length, symbol order) */
    for (unsigned i = 0u; i < nsym; ++i) {
        if (lengths[i] != 0u) {
            h->symbol[offs[lengths[i]]] = (uint16_t)i;
            ++offs[lengths[i]];
        }
    }
    return 0;
}

/* Decode one symbol: the canonical walk, one bit at a time. */
static int huff_decode(inflate_bits_t *bits, const inflate_huff_t *h) {
    unsigned code = 0u;
    unsigned first = 0u;
    unsigned index = 0u;
    for (unsigned len = 1u; len <= HUFF_MAX_BITS; ++len) {
        code |= bits_get_rev1(bits);
        if (bits->bad) {
            return -1;
        }
        unsigned count = h->count[len];
        if ((int)(code - first) < (int)count) {
            return h->symbol[index + (code - first)];
        }
        index += count;
        first = (first + count) << 1u;
        code <<= 1u;
    }
    return -1; /* a code past the tree: malformed */
}

/* ------------------------------------------------------------------ */
/* the length and distance tables (RFC 1951 §3.2.5)                   */
/* ------------------------------------------------------------------ */

static const uint16_t LEN_BASE[29] = {
    3u, 4u, 5u, 6u, 7u, 8u, 9u, 10u, 11u, 13u, 15u, 17u, 19u, 23u, 27u, 31u,
    35u, 43u, 51u, 59u, 67u, 83u, 99u, 115u, 131u, 163u, 195u, 227u, 258u
};
static const uint8_t LEN_NEXTRA[29] = {
    0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 1u, 1u, 1u, 1u, 2u, 2u, 2u, 2u,
    3u, 3u, 3u, 3u, 4u, 4u, 4u, 4u, 5u, 5u, 5u, 5u, 0u
};
static const uint16_t DIST_BASE[30] = {
    1u, 2u, 3u, 4u, 5u, 7u, 9u, 13u, 17u, 25u, 33u, 49u, 65u, 97u, 129u, 193u,
    257u, 385u, 513u, 769u, 1025u, 1537u, 2049u, 3073u, 4097u, 6145u, 8193u,
    12289u, 16385u, 24577u
};
static const uint8_t DIST_NEXTRA[30] = {
    0u, 0u, 0u, 0u, 1u, 1u, 2u, 2u, 3u, 3u, 4u, 4u, 5u, 5u, 6u, 6u,
    7u, 7u, 8u, 8u, 9u, 9u, 10u, 10u, 11u, 11u, 12u, 12u, 13u, 13u
};

/* the code-length alphabet (RFC 1951 §3.2.7): the order the
 * code-length code lengths ride in */
static const uint8_t CLC_ORDER[19] = {
    16u, 17u, 18u, 0u, 8u, 7u, 9u, 6u, 10u, 5u, 11u, 4u, 12u, 3u, 13u, 2u, 14u, 1u, 15u
};

/* the fixed tables, built on the caller's stack per call (the
 * RFC's own constants — §3.2.6; the build is a few hundred
 * arithmetic steps, cheaper than any cross-call state — the
 * parallel seats never share a static) */
static void fixed_init(inflate_huff_t *litlen, inflate_huff_t *dist) {
    uint8_t lengths[288];
    unsigned i = 0u;
    for (; i < 144u; ++i) {
        lengths[i] = 8u;
    }
    for (; i < 256u; ++i) {
        lengths[i] = 9u;
    }
    for (; i < 280u; ++i) {
        lengths[i] = 7u;
    }
    for (; i < 288u; ++i) {
        lengths[i] = 8u;
    }
    (void)huff_build(litlen, lengths, 288u);
    for (i = 0u; i < 30u; ++i) {
        lengths[i] = 5u;
    }
    (void)huff_build(dist, lengths, 30u);
}

/* the dynamic block's header, decoded (RFC 1951 §3.2.7) */
static int dynamic_tables(
    inflate_bits_t *bits, inflate_huff_t *litlen, inflate_huff_t *dist
) {
    unsigned hlit = bits_get(bits, 5u) + 257u;
    unsigned hdist = bits_get(bits, 5u) + 1u;
    unsigned hclen = bits_get(bits, 4u) + 4u;
    if (bits->bad || hlit > 286u || hdist > 30u) {
        return -1; /* past the RFC's own bounds */
    }

    /* the code-length code: 19 lengths in the CLC order */
    uint8_t clc_lengths[19] = {0u};
    for (unsigned i = 0u; i < hclen; ++i) {
        clc_lengths[CLC_ORDER[i]] = (uint8_t)bits_get(bits, 3u);
    }
    if (bits->bad) {
        return -1;
    }
    inflate_huff_t clc;
    if (huff_build(&clc, clc_lengths, 19u) != 0) {
        return -1;
    }

    /* the litlen and distance lengths, through the CLC code:
     * the runs (16: copy the last 3..6, 17: zeros 3..10,
     * 18: zeros 11..138) */
    uint8_t lengths[288 + 30] = {0u};
    unsigned n = 0u;
    unsigned total = hlit + hdist;
    while (n < total) {
        int sym = huff_decode(bits, &clc);
        if (sym < 0) {
            return -1;
        }
        if ((unsigned)sym < 16u) {
            lengths[n] = (uint8_t)sym;
            ++n;
        } else if ((unsigned)sym == 16u) {
            if (n == 0u) {
                return -1; /* nothing to copy */
            }
            unsigned rep = 3u + bits_get(bits, 2u);
            uint8_t last = lengths[n - 1u];
            while (rep-- != 0u && n < total) {
                lengths[n] = last;
                ++n;
            }
        } else if (sym == 17u) {
            unsigned rep = 3u + bits_get(bits, 3u);
            while (rep-- != 0u && n < total) {
                lengths[n] = 0u;
                ++n;
            }
        } else {
            unsigned rep = 11u + bits_get(bits, 7u);
            while (rep-- != 0u && n < total) {
                lengths[n] = 0u;
                ++n;
            }
        }
        if (bits->bad) {
            return -1;
        }
    }
    if (huff_build(litlen, lengths, hlit) != 0) {
        return -1;
    }
    if (huff_build(dist, lengths + hlit, hdist) != 0) {
        return -1;
    }
    return 0;
}

/* the block body: the tokens through the litlen tree until the
 * end-of-block symbol. Returns 0 on success; -1 on a malformed
 * token or a short room. */
static int block_body(
    inflate_bits_t *bits, const inflate_huff_t *litlen, const inflate_huff_t *dist,
    uint8_t *out, size_t cap, size_t *put
) {
    for (;;) {
        int sym = huff_decode(bits, litlen);
        if (sym < 0) {
            return -1;
        }
        if ((unsigned)sym < 256u) {
            if (*put >= cap) {
                return -1; /* the room is short */
            }
            pymergetic_rxf_intrinsic_core_byte_set(
                pymergetic_rxf_intrinsic_core_ptr_add_mut(out, *put),
                (uint8_t)sym
            );
            ++*put;
        } else if ((unsigned)sym == 256u) {
            return 0; /* the end of the block */
        } else {
            unsigned row = (unsigned)sym - 257u;
            if (row >= 29u) {
                return -1; /* past the length table: malformed */
            }
            unsigned len = LEN_BASE[row] + bits_get(bits, LEN_NEXTRA[row]);
            int dsym = huff_decode(bits, dist);
            if (dsym < 0 || (unsigned)dsym >= 30u) {
                return -1;
            }
            unsigned d = DIST_BASE[dsym] + bits_get(bits, DIST_NEXTRA[dsym]);
            if (bits->bad || d > *put) {
                return -1; /* a distance before the start */
            }
            if (*put + len > cap) {
                return -1; /* the room is short */
            }
            /* the copy: byte by byte — the overlapping runs ride */
            size_t from = *put - d;
            for (unsigned i = 0u; i < len; ++i) {
                pymergetic_rxf_intrinsic_core_byte_set(
                    pymergetic_rxf_intrinsic_core_ptr_add_mut(out, *put),
                    pymergetic_rxf_intrinsic_core_byte_get(
                        pymergetic_rxf_intrinsic_core_ptr_add(out, from + i)
                    )
                );
                ++*put;
            }
        }
        if (bits->bad) {
            return -1;
        }
    }
}

int pymergetic_rxf_intrinsic_compress_inflate(
    const uint8_t *src, size_t src_len, uint8_t *out, size_t *io_out_len
) {
    size_t cap = *io_out_len;
    size_t put = 0u;

    /* the fixed tables, STACK-local (parallel seats never share
     * cross-call state) */
    inflate_huff_t fixed_litlen;
    inflate_huff_t fixed_dist;

    fixed_init(&fixed_litlen, &fixed_dist);
    inflate_bits_t bits;
    bits.src = src;
    bits.src_len = src_len;
    bits.at = 0u;
    bits.acc = 0u;
    bits.nbits = 0u;
    bits.bad = 0;

    int bfinal = 0;
    do {
        bfinal = (int)bits_get(&bits, 1u);
        unsigned btype = bits_get(&bits, 2u);
        if (bits.bad) {
            return -1;
        }
        if (btype == 0u) {
            /* stored: byte-align, LEN, NLEN, the plain bytes */
            bits.acc = 0u;
            bits.nbits = 0u;
            unsigned len = bits_get(&bits, 16u);
            unsigned nlen = bits_get(&bits, 16u);
            if (bits.bad || len != ((~nlen) & 0xFFFFu)) {
                return -1; /* a lying length pair */
            }
            if (put + len > cap) {
                return -1; /* the room is short */
            }
            if (bits.at + len > bits.src_len) {
                return -1; /* past the stream's end */
            }
            for (unsigned i = 0u; i < len; ++i) {
                pymergetic_rxf_intrinsic_core_byte_set(
                    pymergetic_rxf_intrinsic_core_ptr_add_mut(out, put + i),
                    pymergetic_rxf_intrinsic_core_byte_get(
                        pymergetic_rxf_intrinsic_core_ptr_add(bits.src, bits.at + i)
                    )
                );
            }
            put += len;
            bits.at += len;
        } else if (btype == 1u) {
            /* fixed Huffman */
            if (block_body(&bits, &fixed_litlen, &fixed_dist, out, cap, &put) != 0) {
                return -1;
            }
        } else if (btype == 2u) {
            /* dynamic Huffman */
            inflate_huff_t litlen;
            inflate_huff_t dist;
            if (dynamic_tables(&bits, &litlen, &dist) != 0) {
                return -1;
            }
            if (block_body(&bits, &litlen, &dist, out, cap, &put) != 0) {
                return -1;
            }
        } else {
            return -1; /* BTYPE 11: refused, the RFC says so */
        }
    } while (bfinal == 0);

    *io_out_len = put;
    return 0;
}
