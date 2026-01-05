#include "itksw/pix/endec/intf/options.hpp"
#include "itksw/pix/endec/intf/errors.hpp"
#include "itksw/pix/endec/DecCore.hpp"
#include "itksw/pix/endec/ItkChip.hpp"
#include "itksw/pix/endec/Hit.hpp"
#include "itksw/pix/endec/HitMap.hpp"
#include "itksw/pix/endec/HitVec.hpp"
#include "itksw/pix/endec/HitMapGenerator.hpp"
#include "itksw/pix/endec/PrintUtils.hpp"
#include "itksw/pix/endec/Encoder.hpp"
#include "itksw/pix/endec/Decoder.hpp"
#include "itksw/pix/endec/BitFlipper.hpp"

#include <nanobind/nanobind.h>
#include <nanobind/stl/tuple.h>
#include <nanobind/stl/vector.h>
#include <nanobind/stl/optional.h>
#include <nanobind/operators.h>
namespace nb = nanobind;

using namespace itksw::pix::endec::intf;
using namespace itksw::pix::endec;

NB_MODULE(_endec, m) {
    nb::class_<ItkChip>(m, "ItkChip")
        .def_prop_ro_static("nCol", [](nb::handle) -> size_t {
            return ItkChip::nCol;
        })
        .def_prop_ro_static("nRow", [](nb::handle) -> size_t {
            return ItkChip::nRow;
        })
        .def_prop_ro_static("nColInCCol", [](nb::handle) -> size_t {
            return ItkChip::nColInCCol;
        })
        .def_prop_ro_static("nRowInQRow", [](nb::handle) -> size_t {
            return ItkChip::nRowInQRow;
        })
        .def_prop_ro_static("nCCol", [](nb::handle) -> size_t {
            return ItkChip::nCCol;
        })
        .def_prop_ro_static("nQRow", [](nb::handle) -> size_t {
            return ItkChip::nQRow;
        });
    
    nb::class_<Options>(m, "Options")
        .def(nb::init<>())
        .def("__repr__", [](Options& opt) {
                 auto str = options_to_string(opt);
                 return nb::str(str.c_str());
             })
        .def_rw("en_chip_id", &Options::en_chip_id)
        .def_rw("en_l1id", &Options::en_l1id)
        .def_rw("en_bcid", &Options::en_bcid)
        .def_rw("en_crc", &Options::en_crc)
        .def_rw("en_eos", &Options::en_eos)
        .def_rw("drop_tot", &Options::drop_tot)
        .def_rw("raw_hitmap", &Options::raw_hitmap);

    nb::enum_<ChipType>(m, "ChipType")
        .value("RD53C", ChipType::RD53C)
        .value("RD53B", ChipType::RD53B)
        .export_values();

    nb::class_<EncoderOptions>(m, "EncoderOptions")
        .def(nb::init<>())
        .def_rw("chip_type", &EncoderOptions::chip_type)
        .def_rw("chip_id", &EncoderOptions::chip_id);

    nb::class_<OutputError>(m, "OutputError")
        .def(nb::init<>())
        .def("__repr__", [](OutputError& err) {
                    auto str = out_error_to_string(err);
                    return nb::str(str.c_str());
                })
        .def_rw("code", &OutputError::code)
        .def_rw("qcol", &OutputError::qcol)
        .def_rw("qrow", &OutputError::qrow);

    nb::class_<EventError>(m, "EventError")
        .def(nb::init<>())
        .def("__repr__", [](EventError& err) {
                    auto str = evt_error_to_string(err);
                    return nb::str(str.c_str());
                })
        .def_rw("code", &EventError::code)
        .def_rw("qcol", &EventError::qcol)
        .def_rw("qrow", &EventError::qrow);

    nb::class_<Hit>(m, "Hit")
        .def(nb::init<>())
        .def(nb::init<uint16_t, uint16_t, uint16_t>())
        .def(nb::init<Hit>())
        .def("clear", &Hit::clear)
        .def("get_col", &Hit::get_col)
        .def("get_row", &Hit::get_row)
        .def("get_tot", &Hit::get_tot)
        .def("set_col", &Hit::set_col)
        .def("set_row", &Hit::set_row)
        .def("set_tot", &Hit::set_tot)
        .def_rw("col", &Hit::col)
        .def_rw("row", &Hit::row)
        .def_rw("tot", &Hit::tot);

    nb::class_<HitMap>(m, "HitMap")
        .def(nb::init<>())
        .def(nb::init<const HitVec&>())
        .def(nb::init<const HitMap&>())
        .def("__getitem__", [](const HitMap &hmap, std::tuple<size_t, size_t> index) {
                return hmap(std::get<0>(index), std::get<1>(index));
            }, nb::is_operator())
        .def("__setitem__", [](HitMap &hmap, std::tuple<size_t, size_t> index, uint16_t value) {
                hmap(std::get<0>(index), std::get<1>(index)) = value;
            }, nb::is_operator())
        .def("__repr__", [](HitMap& hmap) {
                    auto str = hitmap_to_string(hmap);
                    return nb::str(str.c_str());
                })
        .def("__eq__", &HitMap::operator==)
        .def("__ne__", &HitMap::operator!=)
        .def("set_hit", nb::overload_cast<uint16_t, uint16_t, uint16_t>(&HitMap::set_hit))
        .def("set_hit", [](HitMap& hmap, Hit&& hit) {
                hmap.set_hit(std::move(hit));
            })
        .def("set_hit", [](HitMap& hmap, Hit& hit) {
                hmap.set_hit(hit);
            })
        .def("get_hit", &HitMap::get_hit)
        .def("clear", &HitMap::clear);

    nb::class_<HitVec>(m, "HitVec")
        .def(nb::init<>())
        .def(nb::init<const HitMap&>())
        .def(nb::init<const HitVec&>())
        .def("__getitem__", [](const HitVec& hvec, std::tuple<uint16_t, uint16_t> index) {
                return hvec.get_hit(std::get<0>(index), std::get<1>(index));
            }, nb::is_operator())
        .def("__setitem__", [](HitVec& hvec, std::tuple<uint16_t, uint16_t> index, uint16_t value) {
                hvec.set_hit(std::get<0>(index), std::get<1>(index), value);
            }, nb::is_operator())
        .def("__repr__", [](HitVec& hvec) {
                    auto str = hitvec_to_string(hvec);
                    return nb::str(str.c_str());
                })
        .def("__eq__", &HitVec::operator==)
        .def("__ne__", &HitVec::operator!=)
        .def("set_hit", nb::overload_cast<uint16_t, uint16_t, uint16_t>(&HitVec::set_hit))
        .def("set_hit", [](HitVec& hvec, Hit&& hit) {
                hvec.set_hit(std::move(hit));
            })
        .def("set_hit", [](HitVec& hvec, Hit& hit) {
                hvec.set_hit(hit);
            })
        .def("get_hit", &HitVec::get_hit)
        // .def("get_hit", &HitMap::get_hit)
        .def("clear", &HitMap::clear);

    nb::class_<FixedOccHitGen>(m, "FixedOccHitGen")
        .def(nb::init<uint32_t, int>())
        .def("gen_next", [](FixedOccHitGen& hgen, HitMap& map) {
                 HitMapView view(map);
                 hgen.gen_next(view);
             })
        .def("gen_next", [](FixedOccHitGen& hgen, HitVec& vec) {
                 HitMapView view(vec);
                 hgen.gen_next(view);
             });

    nb::class_<FixedProbHitGen>(m, "FixedProbHitGen")
        .def(nb::init<uint32_t, float>())
        .def("gen_next", [](FixedProbHitGen& hgen, HitMap& map) {
                 HitMapView view(map);
                 hgen.gen_next(view);
             })
        .def("gen_next", [](FixedProbHitGen& hgen, HitVec& vec) {
                 HitMapView view(vec);
                 hgen.gen_next(view);
             });

    nb::class_<Encoder>(m, "Encoder")
        .def(nb::init<intf::Options, EncoderOptions>())
        .def("initialize", &Encoder::initialize)
        .def("finalize", &Encoder::finalize)
        .def("encode", nb::overload_cast<uint8_t, const HitMap&>(&Encoder::encode))
        .def("encode", nb::overload_cast<uint8_t, const HitVec&>(&Encoder::encode))
        .def("encode", nb::overload_cast<uint8_t, const std::vector<Hit>&>(&Encoder::encode))
        .def("clear", &Encoder::clear)
        .def("get_data", &Encoder::get_data)
        .def("get_errors", &Encoder::get_errors);

    nb::class_<Decoder>(m, "Decoder")
        .def(nb::init<intf::Options>())
        .def(nb::init<intf::Options, ChipType>())
        .def(nb::init<intf::Options, ChipType, uint8_t>())
        .def("initialize", &Decoder::initialize)
        .def("finalize", &Decoder::finalize)
        .def("decode", nb::overload_cast<uint64_t>(&Decoder::decode))
        .def("decode", [](Decoder& dec, const std::vector<uint64_t>& vec) {
                 dec.decode(std::span(vec));
             })
        .def("clear", &Decoder::clear)
        .def("get_hitvecs", &Decoder::get_hitvecs)
        .def("get_errors", &Decoder::get_errors);

    nb::class_<BitFlipper>(m, "BitFlipper")
        .def(nb::init<uint32_t, double>())
        .def("set_ber", &BitFlipper::set_ber)
        .def("get_flip_count", &BitFlipper::get_flip_count)
        .def("get_bit_count", &BitFlipper::get_bit_count)
        // Need to copy for now, as in-place doesn't work with nanobind,
        // at least not for vectors
        .def("flip", [](BitFlipper& flipper, std::vector<uint64_t>& frames) {
                 flipper.flip(std::span(frames));
                 return frames;
             });
    
    m.def("count_hits", nb::overload_cast<const HitVec&>(&count_hits));
    m.def("count_hits", nb::overload_cast<const HitMap&>(&count_hits));
    m.def("occupancy", nb::overload_cast<const HitVec&>(&occupancy));
    m.def("occupancy", nb::overload_cast<const HitMap&>(&occupancy));
}
