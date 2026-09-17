// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#include <nanobind/nanobind.h>
#include <nanobind/operators.h>
#include <nanobind/stl/optional.h>
#include <nanobind/stl/tuple.h>
#include <nanobind/stl/unique_ptr.h>
#include <nanobind/stl/vector.h>

#include <new>
#include <vector>

#include "itksw/pix/defs/ItkChip.hpp"
#include "itksw/pix/ds/HitMap.hpp"
#include "itksw/pix/ds/HitVec.hpp"
#include "itksw/pix/endec/BitFlipper.hpp"
#include "itksw/pix/endec/DataFormat.hpp"
#include "itksw/pix/endec/Encoder.hpp"
#include "itksw/pix/endec/EncoderOptions.hpp"
#include "itksw/pix/endec/callbacks/EventRecordCallback.hpp"
#include "itksw/pix/endec/callbacks/HistogramCallback.hpp"
#include "itksw/pix/endec/intf/Errors.hpp"
#include "itksw/pix/endec/intf/Options.hpp"
namespace nb = nanobind;

namespace {

using itksw::pix::defs::ChipType;
using itksw::pix::ds::ChipHistograms;
using itksw::pix::ds::Hit;
using itksw::pix::ds::HitMap;
using itksw::pix::ds::HitVec;
using itksw::pix::ds::PixelStorageMode;
using itksw::pix::endec::BitFlipper;
using itksw::pix::endec::DataFormat;
using itksw::pix::endec::Encoder;
using itksw::pix::endec::EncoderOptions;
using itksw::pix::endec::HistogramCallback;
using itksw::pix::endec::HitMapRecordCallback;
using itksw::pix::endec::HitVecRecordCallback;
using itksw::pix::endec::intf::DecCore;
using itksw::pix::endec::intf::ErrorRecoveryStrategy;
using itksw::pix::endec::intf::EVENT_ERROR_COUNT;
using itksw::pix::endec::intf::EventError;
using itksw::pix::endec::intf::EventErrorCode;
using itksw::pix::endec::intf::Options;
using itksw::pix::endec::intf::OUTPUT_ERROR_COUNT;
using itksw::pix::endec::intf::OutputError;
using itksw::pix::endec::intf::OutputErrorCode;

template <typename TCallback>
void bind_record_callback_specialization(nb::module_& m, const char* record_name, const char* drain_result_name,
                                         const char* callback_name) {
    using Record = typename TCallback::Record;
    using Drain = typename TCallback::Drain;

    nb::class_<Record>(m, record_name)
        .def(nb::init<>(), "Create an empty event record.")
        .def_rw("id", &Record::id)
        .def_rw("tag", &Record::tag)
        .def_rw("hits", &Record::hits)
        .def_rw("errors", &Record::errors);

    nb::class_<Drain>(m, drain_result_name)
        .def(nb::init<>(), "Create an empty drain result.")
        .def_rw("records", &Drain::records)
        .def_rw("orphan_errors", &Drain::orphan_errors)
        .def_rw("dropped_count", &Drain::dropped_count);

    nb::class_<TCallback>(m, callback_name)
        .def(nb::init<std::size_t>(), nb::arg("max_pending_records") = TCallback::DEFAULT_MAX_PENDING_RECORDS,
             "Create an event record callback.")
        .def("evt_init", &TCallback::evt_init)
        .def("evt_next", &TCallback::evt_next)
        .def("evt_done", &TCallback::evt_done)
        .def("add_hit", &TCallback::add_hit)
        .def("add_hmap", &TCallback::add_hmap)
        .def("add_qcore", &TCallback::add_qcore)
        .def("on_error", &TCallback::on_error)
        .def("clear", &TCallback::clear)
        .def("reserve", &TCallback::reserve)
        .def("take_records", &TCallback::take_records)
        .def("take_orphan_errors", &TCallback::take_orphan_errors)
        .def("take_dropped_count", &TCallback::take_dropped_count)
        .def("has_decode_errors", &TCallback::has_decode_errors)
        .def("dropped_count", &TCallback::dropped_count)
        .def("max_pending_records", &TCallback::max_pending_records)
        .def("take_all", &TCallback::take_all)
        .def("make_decoder", &TCallback::make_decoder)
        .def("make_decoder",
             [](TCallback& callback, DataFormat fmt) { return callback.make_decoder(fmt.options, fmt.chip_type); })
        .def_prop_ro(
            "records", [](TCallback& callback) -> const std::vector<Record>& { return callback.get_records(); },
            nb::rv_policy::reference_internal)
        .def_prop_ro(
            "orphan_errors",
            [](TCallback& callback) -> const std::vector<EventError>& { return callback.get_orphan_errors(); },
            nb::rv_policy::reference_internal);
}

}  // namespace

NB_MODULE(_endec, m) {
    nb::class_<Options>(m, "Options")
        .def(nb::init<>(), "Create default decoder options.")
        .def("__repr__",
             [](Options& opt) {
                 auto str = opt.to_string();
                 return nb::str(str.c_str());
             })
        .def_rw("en_chip_id", &Options::en_chip_id)
        .def_rw("en_l1id", &Options::en_l1id)
        .def_rw("en_bcid", &Options::en_bcid)
        .def_rw("en_crc", &Options::en_crc)
        .def_rw("en_eos", &Options::en_eos)
        .def_rw("drop_tot", &Options::drop_tot)
        .def_rw("raw_hitmap", &Options::raw_hitmap);

    nb::class_<DataFormat>(m, "DataFormat")
        .def(nb::init<>(), "Create a default data format.")
        .def(
            "__init__",
            [](DataFormat* self, ChipType chip_type, Options options) {
                new (self) DataFormat{.chip_type = chip_type, .options = options};
            },
            nb::arg("chip_type"), nb::arg("options"), "Create a data format.")
        .def("__repr__",
             [](DataFormat const& fmt) {
                 const char* chip_type = fmt.chip_type == ChipType::RD53B ? "RD53B" : "RD53C";
                 return nb::str("DataFormat(chip_type=") + nb::str(chip_type) + nb::str(")");
             })
        .def("__eq__", &DataFormat::operator==)
        .def("__ne__", [](const DataFormat& self, const DataFormat& other) { return !(self == other); })
        .def_rw("chip_type", &DataFormat::chip_type)
        .def_rw("options", &DataFormat::options);

    nb::class_<EncoderOptions>(m, "EncoderOptions")
        .def(nb::init<>(), "Create default encoder options.")
        .def_rw("chip_type", &EncoderOptions::chip_type)
        .def_rw("chip_id", &EncoderOptions::chip_id);

    nb::enum_<ErrorRecoveryStrategy>(m, "ErrorRecoveryStrategy")
        .value("ContinueDecoding", ErrorRecoveryStrategy::CONTINUE_DECODING)
        .value("DropEvent", ErrorRecoveryStrategy::DROP_EVENT);

    nb::enum_<OutputErrorCode>(m, "OutputErrorCode")
        .value("UNDEFINED", OutputErrorCode::UNDEFINED)
        .value("QCOL_RANGE_ERROR", OutputErrorCode::QCOL_RANGE_ERROR)
        .value("QROW_RANGE_ERROR", OutputErrorCode::QROW_RANGE_ERROR)
        .value("QROW_ORDER_ERROR", OutputErrorCode::QROW_ORDER_ERROR)
        .value("WRONG_STATE_ERROR", OutputErrorCode::WRONG_STATE_ERROR)
        .value("TOT_NOHIT_ERROR", OutputErrorCode::TOT_NOHIT_ERROR);
    m.def(
        "output_error_code_to_int", [](OutputErrorCode code) { return static_cast<int>(code); }, nb::arg("code"),
        "Return the integer value of an output error code.");
    m.attr("OUTPUT_ERROR_COUNT") = nb::int_(OUTPUT_ERROR_COUNT);

    nb::class_<OutputError>(m, "OutputError")
        .def(nb::init<>(), "Create an empty output error.")
        .def("__repr__",
             [](OutputError& err) {
                 auto str = err.to_string();
                 return nb::str(str.c_str());
             })
        .def_rw("code", &OutputError::code)
        .def_rw("qcol", &OutputError::qcol)
        .def_rw("qrow", &OutputError::qrow);

    nb::enum_<EventErrorCode>(m, "EventErrorCode")
        .value("UNDEFINED", EventErrorCode::UNDEFINED)
        .value("DROPPED_FRAMES", EventErrorCode::DROPPED_FRAMES)
        .value("NO_ZERO_CCOL", EventErrorCode::NO_ZERO_CCOL)
        .value("TRUNCATED_STREAM", EventErrorCode::TRUNCATED_STREAM)
        .value("QCOL_RANGE_ERROR", EventErrorCode::QCOL_RANGE_ERROR)
        .value("QROW_RANGE_ERROR", EventErrorCode::QROW_RANGE_ERROR)
        .value("QROW_NOT_ASSIGNED", EventErrorCode::QROW_NOT_ASSIGNED)
        .value("QROW_ORDER_ERROR", EventErrorCode::QROW_ORDER_ERROR)
        .value("WRONG_STATE_ERROR", EventErrorCode::WRONG_STATE_ERROR)
        .value("DATA_AFTER_EOS", EventErrorCode::DATA_AFTER_EOS)
        .value("TOT_NOHIT_ERROR", EventErrorCode::TOT_NOHIT_ERROR);
    m.def(
        "event_error_code_to_int", [](EventErrorCode code) { return static_cast<int>(code); }, nb::arg("code"),
        "Return the integer value of an event error code.");
    m.attr("EVENT_ERROR_COUNT") = nb::int_(EVENT_ERROR_COUNT);

    nb::class_<EventError>(m, "EventError")
        .def(nb::init<>(), "Create an empty event error.")
        .def("__repr__",
             [](EventError& err) {
                 auto str = err.to_string();
                 return nb::str(str.c_str());
             })
        .def_rw("code", &EventError::code)
        .def_rw("qcol", &EventError::qcol)
        .def_rw("qrow", &EventError::qrow);

    nb::class_<DecCore>(m, "DecCore")
        .def("initialize", &DecCore::initialize)
        .def("finalize", &DecCore::finalize)
        .def("set_chip_id_filter", &DecCore::set_chip_id_filter)
        .def("set_chip_id",
             [](DecCore& decoder, uint8_t chip_id) { decoder.set_chip_id_filter(static_cast<uint8_t>(1U << chip_id)); })
        .def("decode", nb::overload_cast<uint64_t>(&DecCore::decode))
        .def("decode", [](DecCore& decoder, const std::vector<uint64_t>& data) {
            decoder.decode(std::span<const uint64_t>(data.data(), data.size()));
        });

    nb::class_<Encoder>(m, "Encoder")
        .def(nb::init<Options, EncoderOptions>(), nb::arg("options"), nb::arg("encoder_options"), "Create an encoder.")
        .def("initialize", &Encoder::initialize)
        .def("finalize", &Encoder::finalize)
        .def("encode", nb::overload_cast<uint8_t, const HitMap&>(&Encoder::encode))
        .def("encode", nb::overload_cast<uint8_t, const HitVec&>(&Encoder::encode))
        .def("encode", nb::overload_cast<uint8_t, const std::vector<Hit>&>(&Encoder::encode))
        .def("clear", &Encoder::clear)
        .def("get_data", &Encoder::get_data)
        .def("get_errors", &Encoder::get_errors);

    nb::class_<BitFlipper>(m, "BitFlipper")
        .def(nb::init<uint32_t, double>(), nb::arg("seed"), nb::arg("bit_error_rate"), "Create a bit flipper.")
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
        .def(nb::init<PixelStorageMode>(), nb::arg("pixel_mode") = PixelStorageMode::FULL,
             "Create a histogram callback.")
        .def("evt_init", &HistogramCallback::evt_init)
        .def("evt_next", &HistogramCallback::evt_next)
        .def("evt_done", &HistogramCallback::evt_done)
        .def("add_hit", &HistogramCallback::add_hit)
        .def("add_hmap", &HistogramCallback::add_hmap)
        .def("add_qcore", &HistogramCallback::add_qcore)
        .def("on_error", &HistogramCallback::on_error)
        .def("make_decoder", &HistogramCallback::make_decoder, nb::arg("opt"), nb::arg("chip_type") = ChipType::RD53C)
        .def("make_decoder", [](HistogramCallback& callback,
                                DataFormat fmt) { return callback.make_decoder(fmt.options, fmt.chip_type); })
        .def_prop_ro(
            "histograms",
            [](HistogramCallback const& callback) -> ChipHistograms const& { return callback.histograms; },
            nb::rv_policy::reference_internal);

    bind_record_callback_specialization<HitVecRecordCallback>(m, "HitVecRecord", "HitVecDrainResult",
                                                              "HitVecRecordCallback");
    bind_record_callback_specialization<HitMapRecordCallback>(m, "HitMapRecord", "HitMapDrainResult",
                                                              "HitMapRecordCallback");
}
