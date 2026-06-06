#include "itksw/pix/endec/intf/options.hpp"
#include "itksw/pix/endec/intf/errors.hpp"
#include "itksw/pix/endec/DecCore.hpp"
#include "itksw/pix/endec/callbacks/HistogramCallback.hpp"
#include "itksw/pix/ds/Hit.hpp"
#include "itksw/pix/ds/HitMap.hpp"
#include "itksw/pix/ds/HitVec.hpp"
#include "itksw/pix/endec/HitMapGenerator.hpp"
#include "itksw/pix/endec/PrintUtils.hpp"
#include "itksw/pix/endec/Encoder.hpp"
#include "itksw/pix/endec/BitFlipper.hpp"
#include "itksw/pix/endec/callbacks/EventRecordCallback.hpp"

#include <nanobind/nanobind.h>
#include <nanobind/stl/unique_ptr.h>
#include <nanobind/stl/tuple.h>
#include <nanobind/stl/vector.h>
#include <nanobind/stl/optional.h>
#include <nanobind/operators.h>
namespace nb = nanobind;

using namespace itksw::pix::endec::intf;
using namespace itksw::pix::endec;
using namespace itksw::pix::defs;
using namespace itksw::pix::ds;

NB_MODULE(_endec, m) {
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

    nb::class_<intf::DecCore>(m, "DecCore")
        .def("initialize", &intf::DecCore::initialize)
        .def("finalize", &intf::DecCore::finalize)
        .def("decode", nb::overload_cast<uint64_t>(&intf::DecCore::decode))
        .def("decode", [](intf::DecCore& decoder, const std::vector<uint64_t>& data) {
            decoder.decode(std::span<const uint64_t>(data.data(), data.size()));
        });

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

    nb::class_<HistogramCallback>(m, "HistogramCallback")
        .def(nb::init<PixelStorageMode>(), nb::arg("pixel_mode") = PixelStorageMode::FULL)
        .def("evt_init", &HistogramCallback::evt_init)
        .def("evt_next", &HistogramCallback::evt_next)
        .def("evt_done", &HistogramCallback::evt_done)
        .def("add_hit", &HistogramCallback::add_hit)
        .def("add_hmap", &HistogramCallback::add_hmap)
        .def("add_qcore", &HistogramCallback::add_qcore)
        .def("on_error", &HistogramCallback::on_error)
        .def("make_decoder", &HistogramCallback::make_decoder,
             nb::arg("opt"),
             nb::arg("chip_type") = ChipType::RD53C)
        .def_prop_ro("histograms", [](HistogramCallback& callback) -> ChipHistograms& {
            return callback.histograms;
        }, nb::rv_policy::reference_internal);

    nb::class_<EventRecord>(m, "EventRecord")
        .def(nb::init<>())
        .def_rw("tag", &EventRecord::tag)
        .def_rw("hits", &EventRecord::hits)
        .def_rw("errors", &EventRecord::errors);

    nb::class_<DrainResult>(m, "DrainResult")
        .def(nb::init<>())
        .def_rw("records", &DrainResult::records)
        .def_rw("orphan_errors", &DrainResult::orphan_errors)
        .def_rw("dropped_count", &DrainResult::dropped_count);

    nb::class_<EventRecordCallback>(m, "EventRecordCallback")
        .def(nb::init<>())
        .def("evt_init", &EventRecordCallback::evt_init)
        .def("evt_next", &EventRecordCallback::evt_next)
        .def("evt_done", &EventRecordCallback::evt_done)
        .def("add_hit", &EventRecordCallback::add_hit)
        .def("add_hmap", &EventRecordCallback::add_hmap)
        .def("add_qcore", &EventRecordCallback::add_qcore)
        .def("on_error", &EventRecordCallback::on_error)
        .def("clear", &EventRecordCallback::clear)
        .def("reserve", &EventRecordCallback::reserve)
        .def("take_records", &EventRecordCallback::take_records)
        .def("take_orphan_errors", &EventRecordCallback::take_orphan_errors)
        .def("take_dropped_count", &EventRecordCallback::take_dropped_count)
        .def("dropped_count", &EventRecordCallback::dropped_count)
        .def("take_all", &EventRecordCallback::take_all)
        .def("make_decoder", &EventRecordCallback::make_decoder)
        .def_prop_ro("records", [](EventRecordCallback& callback) -> const std::vector<EventRecord>& {
            return callback.get_records();
        }, nb::rv_policy::reference_internal)
        .def_prop_ro("orphan_errors", [](EventRecordCallback& callback) -> const std::vector<intf::EventError>& {
            return callback.get_orphan_errors();
        }, nb::rv_policy::reference_internal);
    
    
    
    m.def("count_hits", nb::overload_cast<const HitVec&>(&count_hits));
    m.def("count_hits", nb::overload_cast<const HitMap&>(&count_hits));
    m.def("occupancy", nb::overload_cast<const HitVec&>(&occupancy));
    m.def("occupancy", nb::overload_cast<const HitMap&>(&occupancy));
}
