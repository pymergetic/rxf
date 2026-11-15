/* The seat's bind view, the C++ way: the band holder every folder's
 * __bind__.cpp shares.
 *
 * THE SEAT OWNS THE BAND: the arena IS the subject of every door, so its
 * holder is the one thing the bind files share. The .hpp is the C++ side
 * of the seat (the .h law holds everywhere else: .hpp carries the views,
 * never the model) - this is the BIND layer's own type, spelled once
 * here, used by every folder's registration. */

#ifndef PYMERGETIC_RXF_BIND_HPP
#define PYMERGETIC_RXF_BIND_HPP

#include <memory>
#include <cstdint>

struct pymergetic_rxf_band_t {
    pymergetic_rxf_band_t(size_t n)
        : bytes(std::make_unique<uint8_t[]>(n)), size(n) {}
    std::unique_ptr<uint8_t[]> bytes;
    size_t size;
};

#endif /* PYMERGETIC_RXF_BIND_HPP */
