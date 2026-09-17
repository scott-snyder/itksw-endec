// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#include <nanobind/nanobind.h>
#include <nanobind/stl/optional.h>
#include <nanobind/stl/tuple.h>
#include <nanobind/stl/vector.h>

#include <cstdint>
#include <vector>

#include "itksw/pix/defs/BitUtils.hpp"
#include "itksw/pix/defs/ChipUtils.hpp"
#include "itksw/pix/defs/ItkChip.hpp"

namespace nb = nanobind;

using itksw::pix::defs::align_msb;
using itksw::pix::defs::bit_extract;
using itksw::pix::defs::bit_flip;
using itksw::pix::defs::bit_set;
using itksw::pix::defs::check_chip_id;
using itksw::pix::defs::ChipType;
using itksw::pix::defs::find_eos_rd53b;
using itksw::pix::defs::find_eos_rd53c;
using itksw::pix::defs::global_to_qcore;
using itksw::pix::defs::hitmap_count_hits;
using itksw::pix::defs::hitmap_from_qtot;
using itksw::pix::defs::insert_lsb_in_msb;
using itksw::pix::defs::iterate_hitmap;
using itksw::pix::defs::iterate_qtot;
using itksw::pix::defs::ItkChip;
using itksw::pix::defs::lsb_head;
using itksw::pix::defs::mask;
using itksw::pix::defs::qcore_index_to_offset;
using itksw::pix::defs::qcore_offset_to_index;
using itksw::pix::defs::qcore_to_global;
using itksw::pix::defs::QCORE_ZERO_TOT;
using itksw::pix::defs::qtot_get_hit;
using itksw::pix::defs::qtot_set_hit;
using itksw::pix::defs::read_chip_id;
using itksw::pix::defs::read_header;
using itksw::pix::defs::ZERO_TOT;

NB_MODULE(_defs, m) {
    nb::class_<ItkChip>(m, "ItkChip")
        .def_prop_ro_static("nCol", [](nb::handle) -> size_t { return ItkChip::N_COL; })
        .def_prop_ro_static("nRow", [](nb::handle) -> size_t { return ItkChip::N_ROW; })
        .def_prop_ro_static("nColInCCol", [](nb::handle) -> size_t { return ItkChip::N_COL_IN_C_COL; })
        .def_prop_ro_static("nRowInQRow", [](nb::handle) -> size_t { return ItkChip::N_ROW_IN_Q_ROW; })
        .def_prop_ro_static("nCCol", [](nb::handle) -> size_t { return ItkChip::N_C_COL; })
        .def_prop_ro_static("nQRow", [](nb::handle) -> size_t { return ItkChip::N_Q_ROW; })
        .def_prop_ro_static("nPixels", [](nb::handle) -> size_t { return ItkChip::N_PIXELS; })
        .def_prop_ro_static("ZeroToT", [](nb::handle) -> uint8_t { return ZERO_TOT; })
        .def_prop_ro_static("QCoreZeroToT", [](nb::handle) -> uint64_t { return QCORE_ZERO_TOT; });

    nb::enum_<ChipType>(m, "ChipType").value("RD53C", ChipType::RD53C).value("RD53B", ChipType::RD53B).export_values();

    m.attr("ZERO_TOT") = nb::int_(ZERO_TOT);
    m.attr("QCORE_ZERO_TOT") = nb::int_(QCORE_ZERO_TOT);

    m.def("mask", [](size_t n) { return mask(n); });
    m.def("align_msb", [](uint64_t lsb, int lsb_bits) { return align_msb<uint64_t>(lsb, lsb_bits); });
    m.def("lsb_head",
          [](uint64_t bits, int n_bits, int n_extract) { return lsb_head<uint64_t>(bits, n_bits, n_extract); });
    m.def("insert_lsb_in_msb", [](uint64_t dest, int dest_bits, uint64_t insert_lsb, int insert_bits) {
        return insert_lsb_in_msb<uint64_t>(dest, dest_bits, insert_lsb, insert_bits);
    });
    m.def("bit_extract",
          [](uint64_t val, size_t from, size_t downto) { return bit_extract<uint64_t>(val, from, downto); });
    m.def("bit_set", [](uint64_t val, size_t from, size_t downto, uint64_t new_val_lsb) {
        return bit_set<uint64_t>(val, from, downto, new_val_lsb);
    });
    m.def("bit_flip", [](uint64_t val, size_t idx) { return bit_flip<uint64_t>(val, idx); });

    m.def("read_chip_id", &read_chip_id);
    m.def("check_chip_id", &check_chip_id, nb::arg("frame"), nb::arg("allowed_mask"));
    m.def("read_header", &read_header);
    m.def(
        "find_eos_rd53b",
        [](const std::vector<uint64_t>& buffer, size_t start_index, uint8_t chip_id_mask) {
            if (buffer.empty()) {
                return std::optional<size_t>{};
            }
            return find_eos_rd53b(buffer.data(), buffer.size(), start_index, chip_id_mask);
        },
        nb::arg("buffer"), nb::arg("start_index"), nb::arg("chip_id_mask") = 0b1111);
    m.def(
        "find_eos_rd53c",
        [](const std::vector<uint64_t>& buffer, size_t start_index, uint8_t chip_id_mask) {
            if (buffer.empty()) {
                return std::optional<size_t>{};
            }
            return find_eos_rd53c(buffer.data(), buffer.size(), start_index, chip_id_mask);
        },
        nb::arg("buffer"), nb::arg("start_index"), nb::arg("chip_id_mask") = 0b1111);

    m.def("global_to_qcore", &global_to_qcore, nb::arg("col"), nb::arg("row"));
    m.def("qcore_to_global", &qcore_to_global, nb::arg("qcol"), nb::arg("qrow"), nb::arg("qcol_off"),
          nb::arg("qrow_off"));
    m.def("qcore_offset_to_index", &qcore_offset_to_index, nb::arg("qcol_off"), nb::arg("qrow_off"));
    m.def("qcore_index_to_offset", &qcore_index_to_offset, nb::arg("index"));
    m.def("qtot_set_hit", &qtot_set_hit, nb::arg("qtot"), nb::arg("col_off"), nb::arg("row_off"), nb::arg("tot"));
    m.def("qtot_get_hit", &qtot_get_hit, nb::arg("qtot"), nb::arg("col_off"), nb::arg("row_off"));
    m.def("hitmap_from_qtot", &hitmap_from_qtot, nb::arg("qtot"));
    m.def(
        "iterate_hitmap",
        [](uint16_t hitmap, const nb::callable& fn) {
            iterate_hitmap(hitmap, [&](int col_off, int row_off) { fn(col_off, row_off); });
        },
        nb::arg("hitmap"), nb::arg("fn"));
    m.def(
        "iterate_qtot",
        [](uint64_t qtot, const nb::callable& fn) {
            iterate_qtot(qtot, [&](int col_off, int row_off, uint8_t tot) { fn(col_off, row_off, tot); });
        },
        nb::arg("qtot"), nb::arg("fn"));
    m.def("hitmap_count_hits", &hitmap_count_hits, nb::arg("hitmap"));
}
