#include <cstdint>
#include <new>
#include <tuple>

#include "itksw/pix/ds/ChipHistograms.hpp"
#include "itksw/pix/ds/FixedOccHitGen.hpp"
#include "itksw/pix/ds/FixedProbHitGen.hpp"
#include "itksw/pix/ds/Histogram.hpp"
#include "itksw/pix/ds/Hit.hpp"
#include "itksw/pix/ds/HitMap.hpp"
#include "itksw/pix/ds/HitMapView.hpp"
#include "itksw/pix/ds/HitVec.hpp"

#include <nanobind/nanobind.h>
#include <nanobind/ndarray.h>
#include <nanobind/stl/string.h>
#include <nanobind/stl/tuple.h>
#include <nanobind/stl/vector.h>
#include <nanobind/operators.h>

namespace nb = nanobind;

namespace {

using HistogramArray = nb::ndarray<nb::numpy, uint32_t>;
using HitTuple = std::tuple<uint16_t, uint16_t, uint16_t>;

using itksw::pix::ds::Histogram;

HistogramArray flat_values_array(Histogram& histogram) {
    return HistogramArray(histogram.values().data(),
                          { histogram.values().size() },
                          nb::find(histogram),
                          { int64_t{1} });
}

HistogramArray shaped_values_array(Histogram& histogram) {
    return HistogramArray(histogram.values().data(),
                          { histogram.rows(), histogram.columns(), histogram.channels() },
                          nb::find(histogram),
                          { static_cast<int64_t>(histogram.columns() * histogram.channels()),
                            static_cast<int64_t>(histogram.channels()),
                            int64_t{1} });
}

template <typename THits>
nb::list hits_to_list(const THits& hits) {
    nb::list data;
    hits.iterate_hits([&](itksw::pix::ds::Hit hit) {
        nb::list item;
        item.append(hit.col);
        item.append(hit.row);
        item.append(hit.tot);
        data.append(item);
    });
    return data;
}

std::vector<itksw::pix::ds::Hit> hits_from_tuples(const std::vector<HitTuple>& data) {
    std::vector<itksw::pix::ds::Hit> hits;
    hits.reserve(data.size());
    for (const auto& [col, row, tot] : data) {
        hits.emplace_back(col, row, tot);
    }
    return hits;
}

}  // namespace

NB_MODULE(_ds, m) {
    using itksw::pix::ds::ChipHistograms;
    using itksw::pix::ds::FixedOccHitGen;
    using itksw::pix::ds::FixedProbHitGen;
    using itksw::pix::ds::Histogram;
    using itksw::pix::ds::HistogramStatsChannels;
    using itksw::pix::ds::Hit;
    using itksw::pix::ds::HitMap;
    using itksw::pix::ds::HitMapView;
    using itksw::pix::ds::HitVec;
    using itksw::pix::ds::PixelHistogramLayout;
    using itksw::pix::ds::PixelHistogramValueType;
    using itksw::pix::ds::PixelStorageMode;
    using itksw::pix::ds::TotStatsLayout;
    nb::class_<Hit>(m, "Hit")
        .def(nb::init<>(), "Create an empty hit.")
        .def(nb::init<uint16_t, uint16_t, uint16_t>(),
             nb::arg("col"),
             nb::arg("row"),
             nb::arg("tot"),
             "Create a hit from column, row, and ToT.")
        .def(nb::init<Hit>(),
             nb::arg("hit"),
             "Copy a hit.")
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
        .def(nb::init<>(), "Create an empty hit map.")
        .def("__init__", [](HitMap* self, const std::vector<HitTuple>& hits) {
            new (self) HitMap(hits_from_tuples(hits));
        }, nb::arg("hits"), "Create a hit map from ``(col, row, tot)`` tuples.")
        .def(nb::init<const HitVec&>(),
             nb::arg("hits"),
             "Create a hit map from a hit vector.")
        .def(nb::init<const HitMap&>(),
             nb::arg("hits"),
             "Copy a hit map.")
        .def("__getitem__", [](const HitMap& hmap, std::tuple<size_t, size_t> index) {
            return hmap(std::get<0>(index), std::get<1>(index));
        }, nb::is_operator())
        .def("__setitem__", [](HitMap& hmap, std::tuple<size_t, size_t> index, uint16_t value) {
            hmap(std::get<0>(index), std::get<1>(index)) = value;
        }, nb::is_operator())
        .def("__repr__", [](HitMap& hmap) {
            auto str = hmap.to_string();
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
        .def("iterate_hits", [](const HitMap& hmap, nb::callable fn) {
            hmap.iterate_hits([&](Hit hit) {
                fn(hit);
            });
        })
        .def("to_list", &hits_to_list<HitMap>)
        .def("count_hits", &HitMap::count_hits)
        .def("occupancy", &HitMap::occupancy)
        .def("clear", &HitMap::clear)
        .def("to_string", &HitMap::to_string);

    nb::class_<HitVec>(m, "HitVec")
        .def(nb::init<>(), "Create an empty hit vector.")
        .def("__init__", [](HitVec* self, const std::vector<HitTuple>& hits) {
            new (self) HitVec(hits_from_tuples(hits));
        }, nb::arg("hits"), "Create a hit vector from ``(col, row, tot)`` tuples.")
        .def(nb::init<const HitMap&>(),
             nb::arg("hits"),
             "Create a hit vector from a hit map.")
        .def(nb::init<const HitVec&>(),
             nb::arg("hits"),
             "Copy a hit vector.")
        .def("__getitem__", [](const HitVec& hvec, std::tuple<uint16_t, uint16_t> index) {
            return hvec.get_hit(std::get<0>(index), std::get<1>(index));
        }, nb::is_operator())
        .def("__setitem__", [](HitVec& hvec, std::tuple<uint16_t, uint16_t> index, uint16_t value) {
            hvec.set_hit(std::get<0>(index), std::get<1>(index), value);
        }, nb::is_operator())
        .def("__repr__", [](HitVec& hvec) {
            auto str = hvec.to_string();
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
        .def("iterate_hits", [](const HitVec& hvec, nb::callable fn) {
            hvec.iterate_hits([&](Hit hit) {
                fn(hit);
            });
        })
        .def("to_list", &hits_to_list<HitVec>)
        .def("count_hits", &HitVec::count_hits)
        .def("occupancy", &HitVec::occupancy)
        .def("clear", &HitVec::clear)
        .def("to_string", &HitVec::to_string);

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
        .def(nb::init<>(), "Create an empty stats channel layout.")
        .def(nb::init<std::size_t, std::size_t, std::size_t>(),
             nb::arg("count"),
             nb::arg("sum"),
             nb::arg("sum2"),
             "Create a stats channel layout.")
        .def_rw("count", &HistogramStatsChannels::count)
        .def_rw("sum", &HistogramStatsChannels::sum)
        .def_rw("sum2", &HistogramStatsChannels::sum2);

    nb::class_<Histogram>(m, "Histogram")
        .def(nb::init<std::size_t, std::size_t, std::size_t, uint32_t>(),
             nb::arg("channels"),
             nb::arg("columns") = 1,
             nb::arg("rows") = 1,
             nb::arg("init") = 0,
             "Create a histogram.")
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
        .def(nb::init<PixelStorageMode>(),
             nb::arg("mode") = PixelStorageMode::FULL,
             "Create a pixel histogram layout.")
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
        .def(nb::init<PixelStorageMode>(),
             nb::arg("pixel_mode") = PixelStorageMode::FULL,
             "Create chip histogram storage.")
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

    nb::class_<FixedOccHitGen>(m, "FixedOccHitGen")
        .def(nb::init<uint32_t, int>(),
             nb::arg("seed"),
             nb::arg("occupancy"),
             "Create a fixed-occupancy hit generator.")
        .def("reset", &FixedOccHitGen::reset)
        .def("gen_next", [](FixedOccHitGen& hgen, HitMap& map) {
            HitMapView view(map);
            return hgen.gen_next(view);
        })
        .def("gen_next", [](FixedOccHitGen& hgen, HitVec& vec) {
            HitMapView view(vec);
            return hgen.gen_next(view);
        })
        .def("apply", nb::overload_cast<HitMap&>(&FixedOccHitGen::apply))
        .def("apply", nb::overload_cast<HitVec&>(&FixedOccHitGen::apply));

    nb::class_<FixedProbHitGen>(m, "FixedProbHitGen")
        .def(nb::init<uint32_t, float>(),
             nb::arg("seed"),
             nb::arg("occupancy"),
             "Create a fixed-probability hit generator.")
        .def("reset", &FixedProbHitGen::reset)
        .def("gen_next", [](FixedProbHitGen& hgen, HitMap& map) {
            HitMapView view(map);
            return hgen.gen_next(view);
        })
        .def("gen_next", [](FixedProbHitGen& hgen, HitVec& vec) {
            HitMapView view(vec);
            return hgen.gen_next(view);
        })
        .def("apply", nb::overload_cast<HitMap&>(&FixedProbHitGen::apply))
        .def("apply", nb::overload_cast<HitVec&>(&FixedProbHitGen::apply));
}
