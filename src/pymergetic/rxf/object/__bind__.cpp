/* The root kind's python face: the arena, the world's doors.
 *
 * THE ARENA STARTS EMPTY. The band is bytes; open() places the ONE root
 * object at byte 0 (the superblock, the magic, the world); every further
 * thing is an OBJECT placed into the band: the root as the handle, the
 * modules as its children. THE FACE: arena.root answers the root's id (0
 * once opened, none before); the tree's things are BUILT, then asked -
 * later the fill is written in our own language, and this face is the
 * machine under it. */

#include "pymergetic/rxf/object/root.h"
#include "pymergetic/rxf/object/module.h"

#include <nanobind/nanobind.h>
#include <nanobind/stl/vector.h>

#include "pymergetic/rxf/__bind__.hpp"

#include <cstring>
#include <memory>
#include <vector>

namespace nb = nanobind;

/* the root's face: the world's doors as methods on the arena (the arena IS
 * the root at byte 0 - open() placed it, the doors answer) */
void pymergetic_rxf_object_bind_root(nb::module_ &m) {
    nb::class_<pymergetic_rxf_band_t>(m, "Arena")
        .def(nb::init<size_t>(), nb::arg("bytes"),
             "an empty band of N bytes - nothing in it yet")
        .def("open", [](pymergetic_rxf_band_t &self) {
            pymergetic_rxf_object_root_open(self.bytes.get(), (uint64_t)self.size);
        }, "place the root object at byte 0: the superblock, the loop-of-one, the world")
        .def("root", [](pymergetic_rxf_band_t &self) {
            /* the root's id: 0 once opened, none before - the band's first
             * thing is the handle everything else hangs on */
            pymergetic_rxf_object_t *header =
                (pymergetic_rxf_object_t *)self.bytes.get();
            if ((header->caps & pymergetic_rxf_object_words_header_caps) == 0) {
                return (uint64_t)PYMERGETIC_RXF_ID_NONE;
            }
            return (uint64_t)0;
        }, "the root object's id (0 once opened, none before)")
        .def("module", [](pymergetic_rxf_band_t &self, uint64_t parent,
                          uint64_t type, uint64_t name) {
            return (uint64_t)pymergetic_rxf_object_module_spawn(
                self.bytes.get(), (pymergetic_rxf_id_t)parent,
                (pymergetic_rxf_id_t)type, (pymergetic_rxf_id_t)name);
        }, nb::arg("parent"), nb::arg("type"), nb::arg("name"),
           "build a module at the parent: its id (the tree grows)")
        .def("module_count", [](pymergetic_rxf_band_t &self, uint64_t module) {
            return pymergetic_rxf_object_module_count(
                self.bytes.get(),
                (pymergetic_rxf_id_t)module);
        }, nb::arg("module"), "the cached count (the ring is the truth)")
        .def("first_child", [](pymergetic_rxf_band_t &self) {
            return (uint64_t)pymergetic_rxf_object_root_first_child(self.bytes.get());
        }, "the root's first child (the hold's head), none when the ring is empty")
        .def("limit", [](pymergetic_rxf_band_t &self) {
            pymergetic_rxf_object_root_world_t *world =
                pymergetic_rxf_object_root_world_at(self.bytes.get());
            return world ? world->limit : 0; /* no root yet: an empty band has no size word */
        }, "the band's bytes - the world's size word")
        .def("frontier", [](pymergetic_rxf_band_t &self) {
            pymergetic_rxf_object_root_world_t *world =
                pymergetic_rxf_object_root_world_at(self.bytes.get());
            return world ? world->frontier : 0; /* no root yet: nothing is carved */
        }, "where the next newborn is carved")
        .def("mint", [](pymergetic_rxf_band_t &self) {
            pymergetic_rxf_object_root_world_t *world =
                pymergetic_rxf_object_root_world_at(self.bytes.get());
            return world ? world->mint : 0; /* no root yet: no counter */
        }, "the world's id counter: the next id to hand out")
        .def("magic", [](pymergetic_rxf_band_t &self) {
            return pymergetic_rxf_object_magic_at(
                (pymergetic_rxf_object_t *)self.bytes.get())->magic;
        }, "the superblock's question, answered: the magic word")
        .def("bytes", [](pymergetic_rxf_band_t &self) {
            return nb::bytes((const char *)self.bytes.get(), self.size);
        }, "the raw band: the word-wise analyst's eye")
        .def("words", [](pymergetic_rxf_band_t &self, uint64_t at, uint64_t count) {
            if (at + count * 8 > self.size) {
                throw nb::value_error("beyond the band");
            }
            std::vector<uint64_t> out;
            out.reserve(count);
            const uint64_t *w = (const uint64_t *)(self.bytes.get() + at);
            for (uint64_t i = 0; i < count; ++i) {
                out.push_back(w[i]);
            }
            return out;
        }, nb::arg("at"), nb::arg("count"),
           "count words from byte at: the raw view");
}
