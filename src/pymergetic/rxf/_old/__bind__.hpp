/* What the binding files share: how a refusal reaches python, the names of the
 * words, and the one way an object is described as a python dict. */
#ifndef PYMERGETIC_RXF_BIND_HPP
#define PYMERGETIC_RXF_BIND_HPP

#include "object/__init__.hpp"

#include <nanobind/nanobind.h>
#include <nanobind/stl/variant.h>

#include <cstdint>
#include <stdexcept>
#include <string>
#include <variant>

namespace pymergetic::rxf::bind {

namespace nb = nanobind;

/* a status other than ok, as an exception: ObjectError, a ValueError */
struct error : std::runtime_error {
    using std::runtime_error::runtime_error;
};

/* the status `busy` is the one a caller may answer with another try: BusyError, an ObjectError */
struct busy_error : error {
    using error::error;
};

/* a view whose object is no longer where it was: StaleViewError, an ObjectError */
struct stale_error : error {
    using error::error;
};

/* the name of a pymergetic_rxf_object_status_* */
const char *status_name(int32_t status);

/* throw error when the status is not ok */
void check(int32_t status);

/* the name of the role of a word, and back (ValueError for a name that is none) */
const char *word_name(unsigned role);
unsigned role_of(const std::string &name);

/* what an object says, as a dict of names to values */
using described_t = nb::typed<nb::dict, std::string, nb::object>;

/* a name or a payload given as bytes or as str (a str is UTF-8) */
using text_t = std::variant<nb::bytes, nb::str>;
std::string to_bytes(const text_t &text);

/* what the object at `object` says, whose layout is `layout` */
described_t describe(const uint8_t *object, const object::layout_t &layout);

void bind_ids(nb::module_ &m);
void bind_object(nb::module_ &m);
void bind_arena(nb::module_ &m);

} // namespace pymergetic::rxf::bind

#endif /* PYMERGETIC_RXF_BIND_HPP */
