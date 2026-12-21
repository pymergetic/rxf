/* What makes a function a snippet.
 *
 * A snippet is compiled twice: inside the host library, and alone, as flat
 * machine code with nothing around it (object/__impl__.c names the subset of C
 * it may use). Alone it has no neighbour to call, so every helper it uses has
 * to be built into it. The compiler decides that at its own will, unless it is
 * told: this marker tells it, at every optimisation level. */
#ifndef PYMERGETIC_RXF_OBJECT_SNIPPET_H
#define PYMERGETIC_RXF_OBJECT_SNIPPET_H

#if defined(__GNUC__) || defined(__clang__)
#define PYMERGETIC_RXF_OBJECT_SNIPPET static inline __attribute__((always_inline))
#else
#define PYMERGETIC_RXF_OBJECT_SNIPPET static inline
#endif

#endif /* PYMERGETIC_RXF_OBJECT_SNIPPET_H */
