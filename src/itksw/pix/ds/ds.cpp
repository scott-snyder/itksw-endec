#include <cstdint>
#include <span>
#include <tuple>
#include <vector>

#include "itksw/pix/ds/ChipHistograms.hpp"
#include "itksw/pix/ds/Histogram.hpp"
#include "itksw/pix/endec/callbacks/HistogramCallback.hpp"
#include "itksw/pix/endec/intf/DecCore.hpp"

#include <nanobind/nanobind.h>
#include <nanobind/ndarray.h>
#include <nanobind/stl/tuple.h>
#include <nanobind/stl/unique_ptr.h>
#include <nanobind/stl/vector.h>

namespace nb = nanobind;

namespace {

using HistogramArray = nb::ndarray<nb::numpy, uint32_t>;

HistogramArray flat_values_array(itksw::pix::ds::Histogram& histogram) {
    return HistogramArray(histogram.values().data(),
                          { histogram.values().size() },
                          nb::find(histogram),
                          { int64_t{1} });
}

HistogramArray shaped_values_array(itksw::pix::ds::Histogram& histogram) {
    return HistogramArray(histogram.values().data(),
                          { histogram.rows(), histogram.columns(), histogram.channels() },
                          nb::find(histogram),
                          { static_cast<int64_t>(histogram.columns() * histogram.channels()),
                            static_cast<int64_t>(histogram.channels()),
                            int64_t{1} });
}

}  // namespace

NB_MODULE(_ds, m) {
    using itksw::pix::ds::ChipHistograms;
    using itksw::pix::ds::Histogram;
    using itksw::pix::ds::HistogramCallback;
    using itksw::pix::ds::HistogramStatsChannels;
    using itksw::pix::ds::PixelHistogramLayout;
    using itksw::pix::ds::PixelHistogramValueType;
    using itksw::pix::ds::PixelStorageMode;
    using itksw::pix::ds::TotStatsLayout;
    using itksw::pix::defs::ChipType;
    using itksw::pix::endec::intf::DecCore;

    nb::class_<DecCore>(m, "DecCore")
        .def("initialize", &DecCore::initialize)
        .def("finalize", &DecCore::finalize)
        .def("decode", nb::overload_cast<uint64_t>(&DecCore::decode))
        .def("decode", [](DecCore& decoder, const std::vector<uint64_t>& data) {
            decoder.decode(std::span<const uint64_t>(data.data(), data.size()));
        });

    nb::enum_<PixelStorageMode>(m, "PixelStorageMode")
        .value("HIT_COUNT", PixelStorageMode::HIT_COUNT)
        .value("HIT_COUNT_AND_STATS", PixelStorageMode::HIT_COUNT_AND_STATS)
        .value("FULL", PixelStorageMode::FULL)
        .export_values();

    nb::enum_<PixelHistogramValueType>(m, "PixelHistogramValueType")
        .value("HIT_COUNT", PixelHistogramValueType::HIT_COUNT)
        .value("TOT_SUM", PixelHistogramValueType::TOT_SUM)
        .value("TOTSQ_SUM", PixelHistogramValueType::TOTSQ_SUM)
        .value("TOT_DIST_BASE", PixelHistogramValueType::TOT_DIST_BASE)
        .value("TOT_DIST", PixelHistogramValueType::TOT_DIST)
        .export_values();

    nb::class_<HistogramStatsChannels>(m, "HistogramStatsChannels")
        .def(nb::init<>())
        .def(nb::init<std::size_t, std::size_t, std::size_t>(),
             nb::arg("count"),
             nb::arg("sum"),
             nb::arg("sum2"))
        .def_rw("count", &HistogramStatsChannels::count)
        .def_rw("sum", &HistogramStatsChannels::sum)
        .def_rw("sum2", &HistogramStatsChannels::sum2);

    nb::class_<Histogram>(m, "Histogram")
        .def(nb::init<std::size_t, std::size_t, std::size_t, uint32_t>(),
             nb::arg("channels"),
             nb::arg("columns") = 1,
             nb::arg("rows") = 1,
             nb::arg("init") = 0)
        .def("columns", &Histogram::columns)
        .def("rows", &Histogram::rows)
        .def("channels", &Histogram::channels)
        .def("size", &Histogram::size)
        .def("empty", &Histogram::empty)
        .def_prop_ro("shape", [](const Histogram& histogram) {
            return std::make_tuple(histogram.rows(), histogram.columns(), histogram.channels());
        })
        .def_prop_ro("ndim", [](const Histogram&) {
            return 3;
        })
        .def_prop_ro("dtype", [](const Histogram&) {
            return "uint32";
        })
        .def("clear", &Histogram::clear)
        .def("__eq__", &Histogram::operator==)
        .def("same_dimensions", &Histogram::same_dimensions)
        .def("merge", &Histogram::merge)
        .def("fill", &Histogram::fill, nb::arg("value"))
        .def("resize", &Histogram::resize,
             nb::arg("channels"),
             nb::arg("columns") = 1,
             nb::arg("rows") = 1,
             nb::arg("init") = 0)
        .def("increment", &Histogram::increment,
             nb::arg("channel"),
             nb::arg("column"),
             nb::arg("row") = 0,
             nb::arg("delta") = 1)
        .def("__getitem__", [](const Histogram& histogram, std::tuple<std::size_t, std::size_t, std::size_t> index) {
            return histogram(std::get<0>(index), std::get<1>(index), std::get<2>(index));
        })
        .def("__setitem__", [](Histogram& histogram, std::tuple<std::size_t, std::size_t, std::size_t> index,
                               uint32_t value) {
            histogram(std::get<0>(index), std::get<1>(index), std::get<2>(index)) = value;
        })
        .def("get_count", &Histogram::get_count,
             nb::arg("stats"),
             nb::arg("column") = 0,
             nb::arg("row") = 0)
        .def("get_mean", &Histogram::get_mean,
             nb::arg("stats"),
             nb::arg("column") = 0,
             nb::arg("row") = 0)
        .def("get_variance", &Histogram::get_variance,
             nb::arg("stats"),
             nb::arg("column") = 0,
             nb::arg("row") = 0)
        .def("get_stddev", &Histogram::get_stddev,
             nb::arg("stats"),
             nb::arg("column") = 0,
             nb::arg("row") = 0)
        .def_prop_ro("values", [](Histogram& histogram) {
            return flat_values_array(histogram);
        })
        .def_prop_ro("array", [](Histogram& histogram) {
            return shaped_values_array(histogram);
        });

    nb::class_<PixelHistogramLayout>(m, "PixelHistogramLayout")
        .def(nb::init<PixelStorageMode>(), nb::arg("mode") = PixelStorageMode::FULL)
        .def("mode", &PixelHistogramLayout::mode)
        .def("has_hit_count", &PixelHistogramLayout::has_hit_count)
        .def("has_tot_stats", &PixelHistogramLayout::has_tot_stats)
        .def("has_tot_dist", &PixelHistogramLayout::has_tot_dist)
        .def("channel_count", &PixelHistogramLayout::channel_count)
        .def("hit_count_channel", &PixelHistogramLayout::hit_count_channel)
        .def("tot_sum_channel", &PixelHistogramLayout::tot_sum_channel)
        .def("totsq_sum_channel", &PixelHistogramLayout::totsq_sum_channel)
        .def("tot_dist_base_channel", &PixelHistogramLayout::tot_dist_base_channel)
        .def("tot_dist_channel", &PixelHistogramLayout::tot_dist_channel)
        .def("value_type", &PixelHistogramLayout::value_type)
        .def_prop_ro_static("tot_dist_channels", [](nb::handle) {
            return PixelHistogramLayout::TOT_DIST_CHANNELS;
        });

    nb::class_<TotStatsLayout>(m, "TotStatsLayout")
        .def_prop_ro_static("count_channel", [](nb::handle) {
            return TotStatsLayout::COUNT_CHANNEL;
        })
        .def_prop_ro_static("sum_channel", [](nb::handle) {
            return TotStatsLayout::SUM_CHANNEL;
        })
        .def_prop_ro_static("sum2_channel", [](nb::handle) {
            return TotStatsLayout::SUMSQ_CHANNEL;
        })
        .def_prop_ro_static("channel_count", [](nb::handle) {
            return TotStatsLayout::CHANNEL_COUNT;
        })
        .def_prop_ro_static("stats_channels", [](nb::handle) {
            return TotStatsLayout::STATS_CHANNELS;
        });

    nb::class_<ChipHistograms>(m, "ChipHistograms")
        .def(nb::init<PixelStorageMode>(), nb::arg("pixel_mode") = PixelStorageMode::FULL)
        .def("reset", &ChipHistograms::reset)
        .def("record_event", &ChipHistograms::record_event)
        .def("record_hit", &ChipHistograms::record_hit)
        .def("record_error", &ChipHistograms::record_error)
        .def("has_pixel_tot_stats", &ChipHistograms::has_pixel_tot_stats)
        .def("has_pixel_tot_dist", &ChipHistograms::has_pixel_tot_dist)
        .def("pixel_tot_mean", &ChipHistograms::pixel_tot_mean)
        .def("pixel_tot_variance", &ChipHistograms::pixel_tot_variance)
        .def("pixel_tot_stddev", &ChipHistograms::pixel_tot_stddev)
        .def("pixel_hit_count", &ChipHistograms::pixel_hit_count)
        .def("global_tot_mean", &ChipHistograms::global_tot_mean)
        .def("global_tot_variance", &ChipHistograms::global_tot_variance)
        .def("global_tot_stddev", &ChipHistograms::global_tot_stddev)
        .def("global_hit_count", &ChipHistograms::global_hit_count)
        .def_rw("num_events", &ChipHistograms::num_events)
        .def_rw("cur_tag", &ChipHistograms::cur_tag)
        .def_rw("uuid", &ChipHistograms::uuid)
        .def_prop_ro("pixel_layout", [](ChipHistograms& histograms) -> PixelHistogramLayout& {
            return histograms.pixel_layout;
        }, nb::rv_policy::reference_internal)
        .def_prop_ro("pixel_hists", [](ChipHistograms& histograms) -> Histogram& {
            return histograms.pixel_hists;
        }, nb::rv_policy::reference_internal)
        .def_prop_ro("global_tot_stats", [](ChipHistograms& histograms) -> Histogram& {
            return histograms.global_tot_stats;
        }, nb::rv_policy::reference_internal)
        .def_prop_ro("tot_dist", [](ChipHistograms& histograms) -> Histogram& {
            return histograms.tot_dist;
        }, nb::rv_policy::reference_internal)
        .def_prop_ro("tag_dist", [](ChipHistograms& histograms) -> Histogram& {
            return histograms.tag_dist;
        }, nb::rv_policy::reference_internal)
        .def_prop_ro("error_code_dist", [](ChipHistograms& histograms) -> Histogram& {
            return histograms.error_code_dist;
        }, nb::rv_policy::reference_internal)
        .def_prop_ro("error_per_basetag_dist", [](ChipHistograms& histograms) -> Histogram& {
            return histograms.error_per_basetag_dist;
        }, nb::rv_policy::reference_internal)
        .def_prop_ro("pixel_hists_values", [](ChipHistograms& histograms) {
            return flat_values_array(histograms.pixel_hists);
        })
        .def_prop_ro("pixel_hists_array", [](ChipHistograms& histograms) {
            return shaped_values_array(histograms.pixel_hists);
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
}
