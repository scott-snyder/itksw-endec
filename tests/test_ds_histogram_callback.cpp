// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <optional>

#include "itksw/pix/endec/callbacks/HistogramCallback.hpp"

TEST_CASE("HistogramCallback forwards callback events into ChipHistograms", "[DS]") {
    using itksw::pix::ds::PixelStorageMode;
    using itksw::pix::endec::HistogramCallback;
    using itksw::pix::endec::intf::EventErrorCode;

    HistogramCallback cb(PixelStorageMode::FULL);

    cb.evt_init(12);
    cb.add_hit(17, 23, 4);
    cb.add_hit(17, 23, 7);
    cb.on_error({.code = EventErrorCode::QROW_RANGE_ERROR, .qcol = 2, .qrow = 5}, std::nullopt);
    cb.evt_next(16);
    cb.add_hit(17, 23, 5);
    cb.evt_done();

    REQUIRE(cb.histograms.num_events == 2);
    REQUIRE(cb.histograms.cur_tag == 16);
    REQUIRE(cb.histograms.tag_dist(12, 0) == 1);
    REQUIRE(cb.histograms.tag_dist(16, 0) == 1);
    REQUIRE(cb.histograms.pixel_hit_count(17, 23) == 3);
    REQUIRE(cb.histograms.pixel_tot_mean(17, 23) == Catch::Approx(16.0 / 3.0));
    REQUIRE(cb.histograms.tot_dist(4, 0) == 1);
    REQUIRE(cb.histograms.tot_dist(5, 0) == 1);
    REQUIRE(cb.histograms.tot_dist(7, 0) == 1);
    REQUIRE(cb.histograms.error_dist(static_cast<std::size_t>(EventErrorCode::QROW_RANGE_ERROR), 2, 5) == 1);
    REQUIRE(cb.histograms.error_per_basetag_dist(3, 0) == 1);
}

TEST_CASE("HistogramCallback can create a decoder instance", "[DS]") {
    using itksw::pix::ds::PixelStorageMode;
    using itksw::pix::endec::HistogramCallback;
    using itksw::pix::endec::intf::Options;

    HistogramCallback cb(PixelStorageMode::HIT_COUNT_AND_STATS);
    auto decoder = cb.make_decoder(Options{});

    REQUIRE(decoder != nullptr);
}
