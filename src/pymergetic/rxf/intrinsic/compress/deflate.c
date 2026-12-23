/* pymergetic.rxf.intrinsic.compress.deflate — the unit.
 *
 * The header is the ABI (deflate.h); this unit includes it and
 * the snippet primitives. The encoder (RFC 1951, the honest
 * subset): stored blocks for the runs the window cannot use,
 * fixed-Huffman blocks for the rest — a greedy LZ77 (the longest
 * match of a hash chain wins, 3 bytes minimum, the 32 KiB
 * window), literals and (length, distance) pairs through the
 * fixed code tables. No libc, no builtins — a byte is read and
 * written through a uint8_t lvalue, everything else is
 * arithmetic (the snippet law of core/__init__.h).
 *
 * The block law: one DEFLATE stream, its blocks in one pass.
 * A block's bits pack least-significant first (RFC 1951); the
 * block ends with the end-of-block code 256. When a run's bytes
 * do not compress (the window names no match worth the tokens),
 * the block rides stored instead — the honest fallback, never a
 * growth: the encoder buffers one block's worth of source, tries
 * it fixed-Huffman, and falls back to stored when the tokens
 * would outweigh the plain bytes.
 */
#include "pymergetic/rxf/intrinsic/compress/deflate.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/compress/__init__.h"
#include <stddef.h>
#include <stdint.h>

/* the window and the chain (RFC 1951: distance 1..32768) */
#define WINDOW 32768u

/* the hash table: 15 bits over three bytes, one chain head per slot */
#define HASH_BITS 15u
#define HASH_SIZE (1u << HASH_BITS)

/* the match law: 3 bytes minimum, 258 the most (RFC 1951) */
#define MIN_MATCH 3u
#define MAX_MATCH 258u

/* the greedy chain depth: how many candidates the search walks */
#define CHAIN_DEPTH 32u

/* one block's span of the source: 65535 bytes, the most a
 * STORED block may carry (RFC 1951's LEN is 16 bits) — every
 * span is a legal stored block, the stored fallback never has
 * to split. A longer source lays more blocks (the stream law,
 * not the unit's) */
#define BLOCK_SPAN 65535u

/* the token kinds of the buffered block (the encoder's own
 * vocabulary; the bit writer spells them RFC 1951) */
#define TOK_LITERAL 0u
#define TOK_MATCH 1u

/* The working room (round N1 — the floor goes reentrant): the
 * caller owns the state. The heads and the links name positions
 * of the WHOLE source (u32 each — a source past 64 KiB needs
 * them; NO_POS is the empty marker, the position 0 is a real
 * member). The links live in a window-sized ring: a position's
 * link is meaningful only while it sits inside the 32 KiB window
 * — the walk stops before it, the ring's reuse past it is dead
 * state the compare never reaches. The tokens buffer one
 * block's span. ~656 KiB — too big for a call stack, so the
 * context rides a caller-provided struct (stack, static, or
 * heap: the caller's choice, the door races nothing). */
#define DEFLATE_NO_POS 0xFFFFFFFFu

/* one buffered token: a literal byte or a (length, distance) */
typedef struct {
    uint8_t kind;   /* TOK_LITERAL or TOK_MATCH */
    uint8_t lit;    /* the literal byte */
    uint16_t len;   /* the match length (3..258) */
    uint16_t dist;  /* the match distance (1..32768) */
} deflate_token_t;

/* the compressor's working room — pymergetic_rxf_intrinsic_
 * compress_deflate_room() names the size; the caller allocates
 * (align to 8) and hands the pointer to the door */
typedef struct {
    uint32_t chain_head[HASH_SIZE];
    uint32_t chain_link[WINDOW];
    deflate_token_t block_tokens[BLOCK_SPAN];
} pymergetic_rxf_intrinsic_compress_deflate_ctx_t;

/* the three-byte hash (a multiplicative scramble, the classic
 * string hash — plain arithmetic, no builtins) */
static unsigned deflate_hash3(const uint8_t *p) {
    uint32_t v = (uint32_t)p[0] | ((uint32_t)p[1] << 8u) | ((uint32_t)p[2] << 16u);
    return (unsigned)((v * 2654435761u) >> (32u - HASH_BITS));
}

/* ------------------------------------------------------------------ */
/* the bit writer (RFC 1951: least-significant first)                  */
/* ------------------------------------------------------------------ */

typedef struct {
    uint8_t *dst;    /* the stream's end cursor */
    size_t cap;      /* the room behind the cursor */
    size_t put;      /* bytes written */
    uint32_t acc;    /* the bit accumulator, LSB first */
    unsigned nbits;  /* how many bits the accumulator holds (0..7) */
    int overflow;    /* 1 when the room ran out */
} deflate_bits_t;

static void bits_put(deflate_bits_t *b, unsigned nbits, uint32_t value) {
    /* the value's low bits ride first (RFC 1951's packing) */
    b->acc |= (value & ((nbits == 32u) ? 0xFFFFFFFFu : ((1u << nbits) - 1u))) << b->nbits;
    b->nbits += nbits;
    while (b->nbits >= 8u) {
        if (b->put >= b->cap) {
            b->overflow = 1;
            b->nbits = 0u;
            b->acc = 0u;
            return;
        }
        pymergetic_rxf_intrinsic_core_byte_set(
            pymergetic_rxf_intrinsic_core_ptr_add_mut(b->dst, b->put),
            (uint8_t)(b->acc & 0xFFu)
        );
        ++b->put;
        b->acc >>= 8u;
        b->nbits -= 8u;
    }
}

/* the Huffman codes ride MOST-significant bit first inside the
 * LSB-first stream (RFC 1951 §3.1.1) — this writer takes the
 * code as the RFC spells it (MSB-first) and packs its bits in
 * the stream's order (the one reversal; the fixed tables below
 * hand the PLAIN codes, never pre-reversed). */
static void bits_put_rev(deflate_bits_t *b, unsigned nbits, uint32_t value) {
    uint32_t rev = 0u;
    for (unsigned i = 0u; i < nbits; ++i) {
        rev = (rev << 1u) | (value & 1u);
        value >>= 1u;
    }
    bits_put(b, nbits, rev);
}

static void bits_flush(deflate_bits_t *b) {
    if (b->nbits != 0u) {
        bits_put(b, 8u - b->nbits, 0u); /* the pad rides as zero bits */
    }
}

/* ------------------------------------------------------------------ */
/* the fixed Huffman tables (RFC 1951 §3.2.6)                          */
/* ------------------------------------------------------------------ */

/* the literal/length code of a symbol (0..285) — the fixed
 * table as the RFC spells it (the codes MSB-first; the bit
 * writer does the one reversal into the stream's packing):
 * 0..143 eight bits, 144..255 nine, 256..279 seven, 280..285
 * eight. */
static void litlen_code(unsigned sym, uint32_t *out_code, unsigned *out_nbits) {
    if (sym <= 143u) {
        *out_nbits = 8u;
        *out_code = 0x30u + sym;           /* 0011_0000 .. 1010_1111 */
    } else if (sym <= 255u) {
        *out_nbits = 9u;
        *out_code = 0x190u + (sym - 144u); /* 110010000 .. 111111111 */
    } else if (sym <= 279u) {
        *out_nbits = 7u;
        *out_code = sym - 256u;            /* 0000000 .. 0010111 */
    } else {
        *out_nbits = 8u;
        *out_code = 0xC0u + (sym - 280u);  /* 11000000 .. 11000101 */
    }
}

/* the length symbol of a match length (3..258) plus the extra
 * bits (RFC 1951 §3.2.5, the length table) */
static void length_symbol(unsigned len, unsigned *out_sym, unsigned *out_extra_nbits,
                          unsigned *out_extra_val) {
    /* the table's rows: (base, symbol, extra bits) */
    static const unsigned base[29] = {
        3u, 4u, 5u, 6u, 7u, 8u, 9u, 10u, 11u, 13u, 15u, 17u, 19u, 23u, 27u, 31u,
        35u, 43u, 51u, 59u, 67u, 83u, 99u, 115u, 131u, 163u, 195u, 227u, 258u
    };
    static const unsigned nextra[29] = {
        0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 1u, 1u, 1u, 1u, 2u, 2u, 2u, 2u,
        3u, 3u, 3u, 3u, 4u, 4u, 4u, 4u, 5u, 5u, 5u, 5u, 0u
    };
    unsigned row = 0u;
    /* the last row (258) takes no walk past its base */
    while (row < 28u && len >= base[row + 1u]) {
        ++row;
    }
    *out_sym = 257u + row;
    *out_extra_nbits = nextra[row];
    *out_extra_val = len - base[row];
}

/* the distance symbol of a match distance (1..32768) plus the
 * extra bits (RFC 1951 §3.2.5, the distance table) */
static void dist_symbol(unsigned dist, unsigned *out_sym, unsigned *out_extra_nbits,
                        unsigned *out_extra_val) {
    static const unsigned base[30] = {
        1u, 2u, 3u, 4u, 5u, 7u, 9u, 13u, 17u, 25u, 33u, 49u, 65u, 97u, 129u, 193u,
        257u, 385u, 513u, 769u, 1025u, 1537u, 2049u, 3073u, 4097u, 6145u, 8193u,
        12289u, 16385u, 24577u
    };
    static const unsigned nextra[30] = {
        0u, 0u, 0u, 0u, 1u, 1u, 2u, 2u, 3u, 3u, 4u, 4u, 5u, 5u, 6u, 6u,
        7u, 7u, 8u, 8u, 9u, 9u, 10u, 10u, 11u, 11u, 12u, 12u, 13u, 13u
    };
    unsigned row = 0u;
    while (row < 29u && dist >= base[row + 1u]) {
        ++row;
    }
    *out_sym = row;
    *out_extra_nbits = nextra[row];
    *out_extra_val = dist - base[row];
}

/* write a fixed-Huffman block's tokens as bits: the header
 * (BFINAL, BTYPE 01), the tokens, the end-of-block code. Returns
 * 0 on success; -1 when the room ran short. */
static int write_fixed_block(
    deflate_bits_t *bits, int bfinal, const deflate_token_t *toks, size_t ntoks
) {
    bits_put(bits, 1u, (uint32_t)(bfinal ? 1u : 0u));
    bits_put(bits, 2u, 1u); /* BTYPE 01: fixed Huffman */
    for (size_t i = 0u; i < ntoks; ++i) {
        uint32_t code = 0u;
        unsigned nbits = 0u;
        if (toks[i].kind == TOK_LITERAL) {
            litlen_code(toks[i].lit, &code, &nbits);
            bits_put_rev(bits, nbits, code);
        } else {
            unsigned sym = 0u, enb = 0u, ev = 0u;
            length_symbol(toks[i].len, &sym, &enb, &ev);
            litlen_code(sym, &code, &nbits);
            bits_put_rev(bits, nbits, code);
            if (enb != 0u) {
                bits_put(bits, enb, (uint32_t)ev);
            }
            unsigned dsym = 0u, denb = 0u, dev = 0u;
            dist_symbol(toks[i].dist, &dsym, &denb, &dev);
            /* the fixed distance code: 5 bits, MSB-first like
             * every Huffman code (RFC 1951 §3.2.6) */
            bits_put_rev(bits, 5u, (uint32_t)dsym);
            if (denb != 0u) {
                bits_put(bits, denb, (uint32_t)dev);
            }
        }
        if (bits->overflow) {
            return -1;
        }
    }
    /* the end-of-block symbol 256 (seven bits, 0000000 reversed) */
    {
        uint32_t code = 0u;
        unsigned nbits = 0u;
        litlen_code(256u, &code, &nbits);
        bits_put_rev(bits, nbits, code);
    }
    return bits->overflow ? -1 : 0;
}

/* write a stored block (BTYPE 00): LEN, NLEN, the plain bytes. */
static int write_stored_block(
    deflate_bits_t *bits, int bfinal, const uint8_t *src, size_t span
) {
    bits_put(bits, 1u, (uint32_t)(bfinal ? 1u : 0u));
    bits_put(bits, 2u, 0u); /* BTYPE 00: stored */
    bits_flush(bits);       /* the block header ends byte-aligned */
    if (bits->overflow) {
        return -1;
    }
    if (bits->put + 4u + span > bits->cap) {
        return -1;
    }
    uint8_t *at = pymergetic_rxf_intrinsic_core_ptr_add_mut(bits->dst, bits->put);
    pymergetic_rxf_intrinsic_core_byte_set(at, (uint8_t)(span & 0xFFu));
    pymergetic_rxf_intrinsic_core_byte_set(at + 1u, (uint8_t)((span >> 8u) & 0xFFu));
    pymergetic_rxf_intrinsic_core_byte_set(at + 2u, (uint8_t)(~span & 0xFFu));
    pymergetic_rxf_intrinsic_core_byte_set(at + 3u, (uint8_t)((~span >> 8u) & 0xFFu));
    for (size_t i = 0u; i < span; ++i) {
        pymergetic_rxf_intrinsic_core_byte_set(
            pymergetic_rxf_intrinsic_core_ptr_add_mut(at, 4u + i),
            pymergetic_rxf_intrinsic_core_byte_get(
                pymergetic_rxf_intrinsic_core_ptr_add(src, i)
            )
        );
    }
    bits->put += 4u + span;
    return 0;
}

/* ------------------------------------------------------------------ */
/* the greedy parser over one span                                     */
/* ------------------------------------------------------------------ */

/* link the position into its hash's chain (the newest first) */
static void chain_put(
    pymergetic_rxf_intrinsic_compress_deflate_ctx_t *cx, size_t pos, unsigned h
) {
    cx->chain_link[pos & (WINDOW - 1u)] = cx->chain_head[h];
    cx->chain_head[h] = (uint32_t)pos;
}

/* Parse the span [0, span) of src (positions absolute): the
 * tokens ride the context's block_tokens; the chain state covers
 * the WHOLE source (the window reaches back past the span
 * start). Answers the token count. `at` names the span's start
 * in the source. */
static size_t parse_span(
    pymergetic_rxf_intrinsic_compress_deflate_ctx_t *cx,
    const uint8_t *src, size_t src_len, size_t at, size_t span
) {
    size_t ntoks = 0u;
    size_t i = 0u; /* the span-relative cursor */
    while (i < span) {
        size_t pos = at + i;
        size_t best_len = 0u;
        size_t best_dist = 0u;
        if (pos + MIN_MATCH <= src_len) {
            unsigned h = deflate_hash3(
                pymergetic_rxf_intrinsic_core_ptr_add(src, pos)
            );
            uint32_t cand = cx->chain_head[h];
            unsigned depth = 0u;
            while (cand != DEFLATE_NO_POS && depth < CHAIN_DEPTH) {
                size_t cpos = (size_t)cand;
                if (cpos >= pos) {
                    break; /* the chain holds only older positions */
                }
                if (pos - cpos > WINDOW) {
                    break; /* past the window: the chain's oldest useful member */
                }
                /* the hash says the first three matched when the
                 * position was linked; the ring's reuse may have
                 * broken the chain behind it — verify the three
                 * bytes before the length runs (an aliased link is
                 * a candidate that simply does not match) */
                if (pymergetic_rxf_intrinsic_core_byte_get(
                        pymergetic_rxf_intrinsic_core_ptr_add(src, cpos)
                    )
                        != pymergetic_rxf_intrinsic_core_byte_get(
                            pymergetic_rxf_intrinsic_core_ptr_add(src, pos)
                    )
                    || pymergetic_rxf_intrinsic_core_byte_get(
                           pymergetic_rxf_intrinsic_core_ptr_add(src, cpos + 1u)
                       )
                           != pymergetic_rxf_intrinsic_core_byte_get(
                               pymergetic_rxf_intrinsic_core_ptr_add(src, pos + 1u)
                           )
                    || pymergetic_rxf_intrinsic_core_byte_get(
                           pymergetic_rxf_intrinsic_core_ptr_add(src, cpos + 2u)
                       )
                           != pymergetic_rxf_intrinsic_core_byte_get(
                               pymergetic_rxf_intrinsic_core_ptr_add(src, pos + 2u)
                           )) {
                    cand = cx->chain_link[cpos & (WINDOW - 1u)];
                    ++depth;
                    continue;
                }
                /* the match length: the first three match, the rest
                 * runs while the bytes agree — and never past the
                 * span's end (a match may not read bytes the next
                 * span parses; the stream's blocks stay whole) */
                size_t len = 0u;
                while (pos + len < at + span
                       && pos + len < src_len
                       && len < MAX_MATCH
                       && pymergetic_rxf_intrinsic_core_byte_get(
                              pymergetic_rxf_intrinsic_core_ptr_add(src, cpos + len)
                          )
                           == pymergetic_rxf_intrinsic_core_byte_get(
                               pymergetic_rxf_intrinsic_core_ptr_add(src, pos + len)
                           )) {
                    ++len;
                }
                if (len >= MIN_MATCH && len > best_len) {
                    best_len = len;
                    best_dist = pos - cpos;
                    if (len >= MAX_MATCH) {
                        break; /* the law's most: no search further */
                    }
                }
                cand = cx->chain_link[cpos & (WINDOW - 1u)];
                ++depth;
            }
        }
        if (best_len >= MIN_MATCH) {
            if (ntoks < BLOCK_SPAN) {
                cx->block_tokens[ntoks].kind = (uint8_t)TOK_MATCH;
                cx->block_tokens[ntoks].len = (uint16_t)best_len;
                cx->block_tokens[ntoks].dist = (uint16_t)best_dist;
                ++ntoks;
            }
            /* the chain gains every position of the match (the
             * parser's forward law — a longer window beats a
             * lazy one at this level) */
            for (size_t k = 0u; k < best_len; ++k) {
                if (pos + k + MIN_MATCH > src_len) {
                    break;
                }
                chain_put(
                    cx, pos + k,
                    deflate_hash3(
                        pymergetic_rxf_intrinsic_core_ptr_add(src, pos + k)
                    )
                );
            }
            i += best_len;
        } else {
            if (ntoks < BLOCK_SPAN) {
                cx->block_tokens[ntoks].kind = (uint8_t)TOK_LITERAL;
                cx->block_tokens[ntoks].lit = pymergetic_rxf_intrinsic_core_byte_get(
                    pymergetic_rxf_intrinsic_core_ptr_add(src, pos)
                );
                ++ntoks;
            }
            if (pos + MIN_MATCH <= src_len) {
                chain_put(
                    cx, pos,
                    deflate_hash3(
                        pymergetic_rxf_intrinsic_core_ptr_add(src, pos)
                    )
                );
            }
            ++i;
        }
    }
    return ntoks;
}

/* the honest room the fixed-Huffman tokens of a span may need:
 * the worst literal (9 bits) a byte, the worst match ~48 bits a
 * 258-byte gain — the stored block's 5-byte overhead names the
 * fallback, so the caller's cap holds both */
int pymergetic_rxf_intrinsic_compress_deflate(
    void *ctx,
    const uint8_t *src, size_t src_len, uint8_t *dst, size_t dst_cap, size_t *out_len
) {
    pymergetic_rxf_intrinsic_compress_deflate_ctx_t *cx =
        (pymergetic_rxf_intrinsic_compress_deflate_ctx_t *)ctx;
    if (cx == 0 || dst == 0 || out_len == 0 || (src == 0 && src_len != 0u)) {
        return -1;
    }
    if (dst_cap == 0u && src_len != 0u) {
        return -1;
    }
    /* the chain resets: the heads empty (NO_POS names no member —
     * the position 0 is a real chain member); the tokens rewrite
     * themselves, the links only matter inside the window */
    for (unsigned h = 0u; h < HASH_SIZE; ++h) {
        cx->chain_head[h] = DEFLATE_NO_POS;
    }

    deflate_bits_t bits;
    bits.dst = dst;
    bits.cap = dst_cap;
    bits.put = 0u;
    bits.acc = 0u;
    bits.nbits = 0u;
    bits.overflow = 0;

    size_t at = 0u;
    while (at < src_len) {
        size_t span = src_len - at;
        if (span > BLOCK_SPAN) {
            span = BLOCK_SPAN;
        }
        int bfinal = (at + span >= src_len) ? 1 : 0;
        size_t ntoks = parse_span(cx, src, src_len, at, span);

        /* the honest fork: measure the fixed-Huffman cost of the
         * tokens; when it outweighs the plain bytes, ride stored */
        size_t huff_bits = 3u; /* BFINAL + BTYPE */
        for (size_t i = 0u; i < ntoks; ++i) {
            if (cx->block_tokens[i].kind == TOK_LITERAL) {
                huff_bits += 9u; /* the worst literal */
            } else {
                huff_bits += 8u + 5u + 13u + 13u; /* a generous match cost */
            }
        }
        huff_bits += 7u; /* the end-of-block */
        size_t huff_bytes = (huff_bits + 7u) / 8u;
        size_t stored_bytes = ((bits.nbits + 7u) / 8u) + 4u + span;

        if (huff_bytes < stored_bytes) {
            if (write_fixed_block(&bits, bfinal, cx->block_tokens, ntoks) != 0) {
                return -1;
            }
        } else {
            if (write_stored_block(&bits, bfinal, src + at, span) != 0) {
                return -1;
            }
        }
        at += span;
    }

    /* the empty source: one final empty fixed block (the stream
     * is a well-formed empty DEFLATE) */
    if (src_len == 0u) {
        if (write_fixed_block(&bits, 1, cx->block_tokens, 0u) != 0) {
            return -1;
        }
    }

    bits_flush(&bits);
    if (bits.overflow) {
        return -1;
    }
    *out_len = bits.put;
    return 0;
}

/* the working room the door needs (round N1): the caller
 * allocates this many bytes (align 8) and hands the pointer as
 * the door's ctx. The door writes ONLY this room and the dst
 * range — two doors with two contexts race nothing. */
size_t pymergetic_rxf_intrinsic_compress_deflate_room(void) {
    return sizeof(pymergetic_rxf_intrinsic_compress_deflate_ctx_t);
}
