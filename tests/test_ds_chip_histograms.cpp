// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "itksw/pix/ds/ChipHistograms.hpp"
#include "itksw/pix/endec/intf/Errors.hpp"

TEST_CASE("ChipHistograms error code bins stay consistent with endec errors", "[DS]") {
    REQUIRE(itksw::pix::ds::ChipHistograms::ERROR_CODE_BINS == itksw::pix::endec::intf::EVENT_ERROR_COUNT);
}

TEST_CASE("PixelHistogramLayout defines the per-pixel channel assignment", "[DS]") {
    using itksw::pix::ds::PixelHistogramLayout;
    using itksw::pix::ds::PixelHistogramValueType;
    using itksw::pix::ds::PixelStorageMode;

    PixelHistogramLayout hit_count_only(PixelStorageMode::HIT_COUNT);
    REQUIRE(hit_count_only.channel_count() == 1);
    REQUIRE(hit_count_only.hit_count_channel() == 0);
    REQUIRE_FALSE(hit_count_only.has_tot_stats());
    REQUIRE_FALSE(hit_count_only.has_tot_dist());
    REQUIRE(hit_count_only.value_type(0) == PixelHistogramValueType::HIT_COUNT);

    PixelHistogramLayout hit_count_and_stats(PixelStorageMode::HIT_COUNT_AND_STATS);
    REQUIRE(hit_count_and_stats.channel_count() == 3);
    REQUIRE(hit_count_and_stats.hit_count_channel() == 0);
    REQUIRE(hit_count_and_stats.tot_sum_channel() == 1);
    REQUIRE(hit_count_and_stats.totsq_sum_channel() == 2);
    REQUIRE(hit_count_and_stats.has_tot_stats());
    REQUIRE_FALSE(hit_count_and_stats.has_tot_dist());
    REQUIRE(hit_count_and_stats.value_type(0) == PixelHistogramValueType::HIT_COUNT);
    REQUIRE(hit_count_and_stats.value_type(1) == PixelHistogramValueType::TOT_SUM);
    REQUIRE(hit_count_and_stats.value_type(2) == PixelHistogramValueType::TOTSQ_SUM);

    PixelHistogramLayout full(PixelStorageMode::FULL);
    REQUIRE(full.channel_count() == 19);
    REQUIRE(full.hit_count_channel() == 0);
    REQUIRE(full.tot_sum_channel() == 1);
    REQUIRE(full.totsq_sum_channel() == 2);
    REQUIRE(full.tot_dist_base_channel() == 3);
    REQUIRE(full.has_tot_stats());
    REQUIRE(full.has_tot_dist());
    REQUIRE(full.value_type(3) == PixelHistogramValueType::TOT_DIST_BASE);
    REQUIRE(full.value_type(18) == PixelHistogramValueType::TOT_DIST);
    REQUIRE(full.tot_dist_channel(0) == 3);
    REQUIRE(full.tot_dist_channel(15) == 18);
}

TEST_CASE("ChipHistograms accumulates per-pixel and global ToT information", "[DS]") {
    using itksw::pix::ds::ChipHistograms;
    using itksw::pix::ds::TotStatsLayout;
    using itksw::pix::endec::intf::EventErrorCode;

    ChipHistograms hist;

    hist.record_event(12);
    hist.record_hit(17, 23, 4);
    hist.record_hit(17, 23, 4);
    hist.record_hit(17, 23, 7);
    hist.record_error(static_cast<std::size_t>(EventErrorCode::QROW_RANGE_ERROR), 3, 7);

    REQUIRE(hist.num_events == 1);
    REQUIRE(hist.num_errors == 1);
    REQUIRE(hist.cur_tag == 12);
    REQUIRE(hist.tag_dist(12, 0) == 1);
    REQUIRE(hist.has_pixel_tot_stats());
    REQUIRE(hist.has_pixel_tot_dist());

    REQUIRE(hist.pixel_hists(hist.pixel_layout.hit_count_channel(), 17, 23) == 3);
    REQUIRE(hist.pixel_hists(hist.pixel_layout.tot_sum_channel(), 17, 23) == 15);
    REQUIRE(hist.pixel_hists(hist.pixel_layout.totsq_sum_channel(), 17, 23) == 81);
    REQUIRE(hist.pixel_hists(hist.pixel_layout.tot_dist_channel(4), 17, 23) == 2);
    REQUIRE(hist.pixel_hists(hist.pixel_layout.tot_dist_channel(7), 17, 23) == 1);
    REQUIRE(hist.pixel_hit_count(17, 23) == 3);
    REQUIRE(hist.pixel_tot_mean(17, 23) == Catch::Approx(5.0));
    REQUIRE(hist.pixel_tot_variance(17, 23) == Catch::Approx(3.0));
    REQUIRE(hist.pixel_tot_stddev(17, 23) == Catch::Approx(1.7320508075688772));

    REQUIRE(hist.global_tot_stats(TotStatsLayout::COUNT_CHANNEL, 0) == 3);
    REQUIRE(hist.global_tot_stats(TotStatsLayout::SUM_CHANNEL, 0) == 15);
    REQUIRE(hist.global_tot_stats(TotStatsLayout::SUMSQ_CHANNEL, 0) == 81);
    REQUIRE(hist.tot_dist(4, 0) == 2);
    REQUIRE(hist.tot_dist(7, 0) == 1);
    REQUIRE(hist.global_hit_count() == 3);
    REQUIRE(hist.global_tot_mean() == Catch::Approx(5.0));
    REQUIRE(hist.global_tot_variance() == Catch::Approx(3.0));
    REQUIRE(hist.global_tot_stddev() == Catch::Approx(1.7320508075688772));

    REQUIRE(hist.error_dist(static_cast<std::size_t>(EventErrorCode::QROW_RANGE_ERROR), 3, 7) == 1);
    REQUIRE(hist.error_per_basetag_dist(3, 0) == 1);
}

TEST_CASE("ChipHistograms stores out-of-range error positions in overflow bins", "[DS]") {
    using itksw::pix::ds::ChipHistograms;
    using itksw::pix::endec::intf::EventErrorCode;

    ChipHistograms hist;

    hist.record_error(static_cast<std::size_t>(EventErrorCode::QCOL_RANGE_ERROR),
                      ChipHistograms::ERROR_QCOL_OVERFLOW_BIN + 10, ChipHistograms::ERROR_QROW_OVERFLOW_BIN + 10);

    REQUIRE(hist.num_errors == 1);
    REQUIRE(hist.error_dist(static_cast<std::size_t>(EventErrorCode::QCOL_RANGE_ERROR),
                            ChipHistograms::ERROR_QCOL_OVERFLOW_BIN, ChipHistograms::ERROR_QROW_OVERFLOW_BIN) == 1);
}

TEST_CASE("ChipHistograms merge sums events, errors, and all histograms", "[DS]") {
    using itksw::pix::ds::ChipHistograms;
    using itksw::pix::endec::intf::EventErrorCode;

    ChipHistograms a;
    a.record_event(10);
    a.record_hit(3, 4, 5);
    a.record_error(static_cast<std::size_t>(EventErrorCode::QROW_RANGE_ERROR), 3, 7);

    ChipHistograms b;
    b.record_event(12);
    b.record_hit(3, 4, 6);
    b.record_error(static_cast<std::size_t>(EventErrorCode::QROW_RANGE_ERROR), 3, 7);
    b.record_error(static_cast<std::size_t>(EventErrorCode::QCOL_RANGE_ERROR), 2, 1);

    REQUIRE(a.merge(b));

    REQUIRE(a.num_events == 2);
    REQUIRE(a.num_errors == 3);
    REQUIRE(a.pixel_hists(a.pixel_layout.hit_count_channel(), 3, 4) == 2);
    REQUIRE(a.error_dist(static_cast<std::size_t>(EventErrorCode::QROW_RANGE_ERROR), 3, 7) == 2);
    REQUIRE(a.error_dist(static_cast<std::size_t>(EventErrorCode::QCOL_RANGE_ERROR), 2, 1) == 1);
}

TEST_CASE("ChipHistograms merge fails and leaves both instances unchanged on layout mismatch", "[DS]") {
    using itksw::pix::ds::ChipHistograms;
    using itksw::pix::ds::PixelStorageMode;

    ChipHistograms a(PixelStorageMode::HIT_COUNT);
    a.record_event(1);
    a.record_hit(3, 4, 5);

    ChipHistograms b(PixelStorageMode::FULL);
    b.record_event(2);
    b.record_hit(3, 4, 5);

    REQUIRE_FALSE(a.merge(b));
    REQUIRE(a.num_events == 1);
}

TEST_CASE("ChipHistograms merge adds nothing when a later histogram mismatches", "[DS]") {
    using itksw::pix::ds::ChipHistograms;
    using itksw::pix::ds::PixelStorageMode;

    ChipHistograms a(PixelStorageMode::HIT_COUNT);
    a.record_event(1);
    a.record_hit(3, 4, 5);

    ChipHistograms b(PixelStorageMode::HIT_COUNT);
    b.record_event(2);
    b.record_hit(3, 4, 5);
    b.error_dist.resize(1);  // pixel_hists still matches; error_dist, merged later, does not

    REQUIRE_FALSE(a.merge(b));
    REQUIRE(a.num_events == 1);
    REQUIRE(a.pixel_hists(a.pixel_layout.hit_count_channel(), 3, 4) == 1);
    REQUIRE(a.tot_dist(5, 0) == 1);
}

TEST_CASE("ChipHistograms supports hit-count-only pixel storage", "[DS]") {
    using itksw::pix::ds::ChipHistograms;
    using itksw::pix::ds::PixelStorageMode;

    ChipHistograms hist(PixelStorageMode::HIT_COUNT);

    hist.record_hit(17, 23, 4);
    hist.record_hit(17, 23, 7);

    REQUIRE(hist.pixel_layout.channel_count() == 1);
    REQUIRE_FALSE(hist.has_pixel_tot_stats());
    REQUIRE_FALSE(hist.has_pixel_tot_dist());
    REQUIRE(hist.pixel_hists(hist.pixel_layout.hit_count_channel(), 17, 23) == 2);
    REQUIRE(hist.pixel_hit_count(17, 23) == 2);

    REQUIRE(hist.global_hit_count() == 2);
    REQUIRE(hist.global_tot_mean() == Catch::Approx(5.5));
    REQUIRE(hist.tot_dist(4, 0) == 1);
    REQUIRE(hist.tot_dist(7, 0) == 1);
}

TEST_CASE("ChipHistograms supports hit-count-plus-stats pixel storage", "[DS]") {
    using itksw::pix::ds::ChipHistograms;
    using itksw::pix::ds::PixelStorageMode;

    ChipHistograms hist(PixelStorageMode::HIT_COUNT_AND_STATS);

    hist.record_hit(17, 23, 4);
    hist.record_hit(17, 23, 7);

    REQUIRE(hist.pixel_layout.channel_count() == 3);
    REQUIRE(hist.has_pixel_tot_stats());
    REQUIRE_FALSE(hist.has_pixel_tot_dist());
    REQUIRE(hist.pixel_hists(hist.pixel_layout.hit_count_channel(), 17, 23) == 2);
    REQUIRE(hist.pixel_hists(hist.pixel_layout.tot_sum_channel(), 17, 23) == 11);
    REQUIRE(hist.pixel_hists(hist.pixel_layout.totsq_sum_channel(), 17, 23) == 65);
    REQUIRE(hist.pixel_hit_count(17, 23) == 2);
    REQUIRE(hist.pixel_tot_mean(17, 23) == Catch::Approx(5.5));
}
