/* rxf — shared driver helpers (the file io + the refuse words). */
#ifndef RXF_CLI_UTIL_HPP
#define RXF_CLI_UTIL_HPP

#include "pymergetic/rxf/intrinsic/flow/lower.h"

#include <cstdint>
#include <cstdio>
#include <vector>

inline int rxf_read_file(const char *path, std::vector<uint8_t> *out) {
    std::FILE *f = std::fopen(path, "rb");
    if (f == nullptr) {
        std::fprintf(stderr, "rxf: cannot open %s\n", path);
        return -1;
    }
    out->clear();
    uint8_t buf[65536];
    size_t n = 0;
    while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0) {
        out->insert(out->end(), buf, buf + n);
    }
    std::fclose(f);
    return 0;
}

inline bool rxf_write_file(const char *path, const uint8_t *data, size_t len) {
    std::FILE *f = std::fopen(path, "wb");
    if (f == nullptr) {
        std::fprintf(stderr, "rxf: cannot write %s\n", path);
        return false;
    }
    bool ok = std::fwrite(data, 1, len, f) == len;
    std::fclose(f);
    return ok;
}

inline const char *rxf_refuse_name(uint64_t refuse) {
    switch (refuse) {
    case PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_TEMPLATE: return "template";
    case PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_CLASS: return "class";
    case PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_WHILE: return "while";
    case PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ELIF: return "elif";
    case PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ENUM: return "enum";
    case PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_STMT: return "statement";
    case PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_TYPE: return "type";
    case PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME: return "name";
    case PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX: return "syntax";
    case PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW: return "overflow";
    case PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_MODULE: return "module";
    case PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM: return "room";
    default: return "unknown";
    }
}

#endif /* RXF_CLI_UTIL_HPP */
