/* The form of an object: the caps bytes it will have and the four numbers
 * (type, name length, context length, payload length). That is all the size of
 * an object depends on, so a form gives the exact size before anything is
 * written, and `make` writes the prefix and leaves the rest zeroed.
 *
 * The form is the setter side of the layout (object/layout.h): what a form
 * puts in, `layout` reads back. The form holds the caps bytes as they will lie
 * in the object, and byte 0 is the first of them: caps[0] is the gate. A
 * builder that sets a bit in caps byte n also names that byte in the gate, so
 * a form made by the builders names exactly the bytes it uses. A form that is
 * edited by hand may name an empty byte (it is written as it is), but a bit in
 * a byte the gate does not name contradicts the form, and it is refused.
 *
 * The builders set bits in the right place, so nobody has to know where it is:
 * set the type first, the payload after it (the type may give the length).
 * All doors are snippets (see object/__impl__.c). */
#ifndef PYMERGETIC_RXF_OBJECT_FORM_H
#define PYMERGETIC_RXF_OBJECT_FORM_H

#include "layout.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    /* byte 0 (the gate), the caps bytes 1 to 5, and from 6 the extension bytes 1 to 7 (index 5 + k), as their
     * bits lie in the object: the anchor and the "another follows" bit of an extension byte are the form's
     * to write, they stay 0 here */
    uint8_t caps[16];
    uint64_t type;
    uint64_t payload_len;
    int64_t fixed;  /* the payload length the type gives, -1 when it gives none (see form_payload) */
    uint8_t name_len;
    uint8_t context_len;
} pymergetic_rxf_object_form_t;

typedef char pymergetic_rxf_object_form_is_48_bytes[sizeof(pymergetic_rxf_object_form_t) == 48 ? 1 : -1];

/* the longest prefix there is: byte 0, 5 caps bytes, 7 extension bytes, type 8, three lengths of
 * 1, 1 and 8 bytes, and then some room */
enum { pymergetic_rxf_object_form_prefix_max = 32 };

/* an empty form: the gate with the anchor, no caps byte named */
PYMERGETIC_RXF_OBJECT_SNIPPET void pymergetic_rxf_object_form_init(pymergetic_rxf_object_form_t *form) {
    for (unsigned i = 0; i < 16; i++) {
        form->caps[i] = 0;
    }
    form->caps[0] = 1;
    form->type = 0;
    form->payload_len = 0;
    form->fixed = -1;
    form->name_len = 0;
    form->context_len = 0;
}

/* set bits in caps byte n (1 to 5) and name the byte in the gate; for n from 6 the bits are those of the
 * extension byte n - 5, and the gate and the chain are written when the form is made */
PYMERGETIC_RXF_OBJECT_SNIPPET void pymergetic_rxf_object_form_bits(pymergetic_rxf_object_form_t *form, unsigned n, unsigned mask) {
    if (n >= 1 && n <= 5) {
        form->caps[n] = (uint8_t)(form->caps[n] | mask);
        form->caps[0] = (uint8_t)(form->caps[0] | (1u << n));
    } else if (n >= 6 && n <= 12) {
        form->caps[n] = (uint8_t)(form->caps[n] | mask);
    }
}

/* switch a word on */
PYMERGETIC_RXF_OBJECT_SNIPPET void pymergetic_rxf_object_form_word(pymergetic_rxf_object_form_t *form, unsigned role) {
    if (role < pymergetic_rxf_object_role_limit) {
        pymergetic_rxf_object_form_bits(form, pymergetic_rxf_object_word_byte(role), 1u << pymergetic_rxf_object_word_bit(role));
    }
}

/* has the form switched a word on */
PYMERGETIC_RXF_OBJECT_SNIPPET int pymergetic_rxf_object_form_has_word(const pymergetic_rxf_object_form_t *form, unsigned role) {
    return role < pymergetic_rxf_object_role_limit
        && (((unsigned)form->caps[pymergetic_rxf_object_word_byte(role)] >> pymergetic_rxf_object_word_bit(role)) & 1u);
}

/* give the object a type: the narrowest width that holds the id */
PYMERGETIC_RXF_OBJECT_SNIPPET void pymergetic_rxf_object_form_type(pymergetic_rxf_object_form_t *form, uint64_t type) {
    form->caps[1] = (uint8_t)(form->caps[1] & 0xF0u); /* a type given before is replaced */
    pymergetic_rxf_object_form_bits(form, 1, pymergetic_rxf_object_width_of(type));
    form->type = type;
}

/* give the object a payload. `fixed` is the length the type of the object gives
 * (-1 when it gives none): when the payload has that length, it has no length
 * of its own, otherwise it takes a length of the narrowest width. */
PYMERGETIC_RXF_OBJECT_SNIPPET void pymergetic_rxf_object_form_payload(
    pymergetic_rxf_object_form_t *form, uint64_t length, int64_t fixed) {
    form->fixed = fixed;
    const unsigned width = (fixed >= 0 && (uint64_t)fixed == length)
        ? 0u : pymergetic_rxf_object_width_of(length);
    pymergetic_rxf_object_form_bits(form, 1, 0x10u);
    form->caps[5] = (uint8_t)(form->caps[5] & 0xF0u); /* a length given before is replaced */
    if (width) {
        pymergetic_rxf_object_form_bits(form, 5, width);
    }
    form->payload_len = length;
}

/* give the object a name of this many bytes (0 is an empty name) */
PYMERGETIC_RXF_OBJECT_SNIPPET void pymergetic_rxf_object_form_name(pymergetic_rxf_object_form_t *form, uint8_t length) {
    pymergetic_rxf_object_form_bits(form, 2, 0x08u);
    form->name_len = length;
}

/* give the object a context of this many words */
PYMERGETIC_RXF_OBJECT_SNIPPET void pymergetic_rxf_object_form_context(pymergetic_rxf_object_form_t *form, uint8_t words) {
    pymergetic_rxf_object_form_bits(form, 3, 0x20u);
    form->context_len = words;
}

/* The prefix a form describes, and the size of the whole object. Refused when
 * the form contradicts itself: no anchor, bits in a caps byte the gate does not
 * name, a value that does not fit its width, a length without its bit, a
 * payload with no length. */
PYMERGETIC_RXF_OBJECT_SNIPPET int32_t pymergetic_rxf_object_form_plan(
    const pymergetic_rxf_object_form_t *form, uint8_t *prefix, uint32_t *prefix_len, uint64_t *size) {
    unsigned gate = form->caps[0];
    if (!(gate & 1u)) {
        return pymergetic_rxf_object_status_gate;
    }
    if (gate & (pymergetic_rxf_object_gate_lock | pymergetic_rxf_object_gate_ext)) {
        return pymergetic_rxf_object_status_invalid; /* the lock is no part of a form, and the chain is written below */
    }
    prefix[0] = (uint8_t)gate;
    unsigned pos = 1;
    for (unsigned n = 1; n < 6; n++) {
        if (gate & (1u << n)) {
            prefix[pos++] = form->caps[n];
        } else if (form->caps[n]) {
            return pymergetic_rxf_object_status_invalid; /* bits in a byte the gate does not name */
        }
    }
    /* the extension bytes: as many as the highest one that has a bit, each with its anchor, and the bit
     * that says another follows on all of them but the last */
    unsigned last_ext = 0;
    for (unsigned k = 1; k <= pymergetic_rxf_object_ext_max; k++) {
        if (form->caps[5u + k] & 0x81u) {
            return pymergetic_rxf_object_status_invalid; /* the anchor and the chain bit are the form's to write */
        }
        if (form->caps[5u + k]) {
            last_ext = k;
        }
    }
    for (unsigned i = 13; i < 16; i++) {
        if (form->caps[i]) {
            return pymergetic_rxf_object_status_invalid;
        }
    }
    if (last_ext) {
        gate |= pymergetic_rxf_object_gate_ext;
        prefix[0] = (uint8_t)gate;
        for (unsigned k = 1; k <= last_ext; k++) {
            prefix[pos++] = (uint8_t)(form->caps[5u + k] | 1u | (k < last_ext ? 0x80u : 0u));
        }
    }
    const unsigned type_width = form->caps[1] & 0x0Fu;
    const unsigned payload_width = form->caps[5] & 0x0Fu;
    if (!pymergetic_rxf_object_width_ok(type_width) || !pymergetic_rxf_object_width_ok(payload_width)) {
        return pymergetic_rxf_object_status_width;
    }
    const unsigned has_payload = (form->caps[1] >> 4) & 1u;
    const unsigned has_name = (form->caps[2] >> 3) & 1u;
    const unsigned has_context = (form->caps[3] >> 5) & 1u;

    if (type_width == 0 ? form->type != 0 : (type_width < 8 && (form->type >> (8u * type_width)) != 0)) {
        return pymergetic_rxf_object_status_invalid;
    }
    if ((!has_name && form->name_len) || (!has_context && form->context_len)) {
        return pymergetic_rxf_object_status_invalid;
    }
    if (!has_payload && (payload_width || form->payload_len)) {
        return pymergetic_rxf_object_status_invalid;
    }
    if (payload_width) {
        if (payload_width < 8 && (form->payload_len >> (8u * payload_width)) != 0) {
            return pymergetic_rxf_object_status_invalid;
        }
    } else if (has_payload) {
        if (form->fixed < 0) {
            return pymergetic_rxf_object_status_length;
        }
        if ((uint64_t)form->fixed != form->payload_len) {
            return pymergetic_rxf_object_status_invalid;
        }
    }

    pymergetic_rxf_object_store(prefix + pos, type_width, form->type);
    pos += type_width;
    if (has_name) {
        prefix[pos++] = form->name_len;
    }
    if (has_context) {
        prefix[pos++] = form->context_len;
    }
    pymergetic_rxf_object_store(prefix + pos, payload_width, form->payload_len);
    pos += payload_width;
    if (form->caps[3] & 1u) {
        prefix[pos++] = 0; /* the byte of the weight: the value is the maker's, written through the layout */
    }
    *prefix_len = pos;

    /* the size is what the reader makes of the prefix: one law, read, not repeated */
    pymergetic_rxf_object_layout_t layout;
    const int32_t status = pymergetic_rxf_object_layout(
        (const pymergetic_rxf_object_t *)prefix, 0x7FFFFFFFFFFFFFFFu, form->fixed, &layout);
    if (status == pymergetic_rxf_object_status_cut) {
        return pymergetic_rxf_object_status_no_space;
    }
    if (status != pymergetic_rxf_object_status_ok) {
        return status;
    }
    *size = layout.size;
    return pymergetic_rxf_object_status_ok;
}

/* the exact size of the object a form describes */
PYMERGETIC_RXF_OBJECT_SNIPPET int32_t pymergetic_rxf_object_form_size(const pymergetic_rxf_object_form_t *form, uint64_t *size) {
    uint8_t prefix[pymergetic_rxf_object_form_prefix_max];
    uint32_t prefix_len;
    return pymergetic_rxf_object_form_plan(form, prefix, &prefix_len, size);
}

/* Make the object of a form at `at`, which has `avail` bytes: the prefix is
 * written, every other byte of the object is 0. The words, the context, the
 * payload and the name are then set through the layout. */
PYMERGETIC_RXF_OBJECT_SNIPPET int32_t pymergetic_rxf_object_form_make(
    uint8_t *at, uint64_t avail, const pymergetic_rxf_object_form_t *form, uint64_t *size) {
    uint8_t prefix[pymergetic_rxf_object_form_prefix_max];
    uint32_t prefix_len;
    uint64_t total;
    const int32_t status = pymergetic_rxf_object_form_plan(form, prefix, &prefix_len, &total);
    if (status != pymergetic_rxf_object_status_ok) {
        return status;
    }
    if (total > avail) {
        return pymergetic_rxf_object_status_no_space;
    }
    for (uint64_t i = 0; i < total; i++) {
        at[i] = 0;
    }
    for (unsigned i = 0; i < prefix_len; i++) {
        at[i] = prefix[i];
    }
    *size = total;
    return pymergetic_rxf_object_status_ok;
}

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_OBJECT_FORM_H */
