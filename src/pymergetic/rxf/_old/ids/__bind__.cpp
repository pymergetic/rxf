/* The ids of the objects that exist from the start, in python: the module `pymergetic.rxf.core.ids`, one number
 * for every name of the C header (ids/__init__.h). */

#include "../__bind__.hpp"
#include "__init__.h"

namespace pymergetic::rxf::bind {

namespace {

struct id_row {
    const char *name;
    uint64_t value;
};

#define ID(NAME, VALUE) {NAME, pymergetic_rxf_ids_##VALUE}
const id_row id_rows[] = {
    ID("ROOT", root), ID("PYMERGETIC", pymergetic), ID("RXF", rxf), ID("TYPES", types),
    ID("TYPE", type), ID("MODULE", module), ID("ROOT_TYPE", root_type), ID("BORDER", border),
    ID("UINT", uint), ID("U8", u8), ID("U16", u16), ID("U32", u32), ID("U64", u64),
    ID("INT", int), ID("I8", i8), ID("I16", i16), ID("I32", i32), ID("I64", i64),
    ID("FLOAT", float), ID("F32", f32), ID("F64", f64), ID("BOOL", bool),
    ID("BYTES", bytes), ID("STRING", string), ID("LIST", list), ID("MAP", map),
    ID("CLASS", class), ID("FUNCTION", function), ID("NONE", none), ID("REF", ref),
    ID("STRUCT", struct), ID("METHOD", method), ID("INTRINSIC", intrinsic), ID("FIELD", field),
    ID("IMAGE", image), ID("CORE", core), ID("ORIGINAL", original), ID("CHANGED", changed),
    ID("STATE", state), ID("REGISTERS", registers), ID("INDEX", index),
    ID("TEMP", temp),
};
#undef ID

} // namespace

void bind_ids(nb::module_ &m) {
    m.doc() = "the ids of the objects that exist from the start";
    for (const id_row &row : id_rows) {
        m.attr(row.name) = row.value;
    }
}

} // namespace pymergetic::rxf::bind
