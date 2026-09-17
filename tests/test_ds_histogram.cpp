// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "itksw/pix/ds/Histogram.hpp"

TEST_CASE("Histogram stores cell-local channels in row-major order",
          "[DS]") {  // NOLINT(readability-function-cognitive-complexity)
    itksw::pix::ds::Histogram hist(4, 3, 2);

    REQUIRE(hist.columns() == 3);
    REQUIRE(hist.rows() == 2);
    REQUIRE(hist.channels() == 4);
    REQUIRE(hist.size() == 24);
    REQUIRE_FALSE(hist.empty());

    for (std::size_t row = 0; row < hist.rows(); ++row) {
        for (std::size_t column = 0; column < hist.columns(); ++column) {
            for (std::size_t channel = 0; channel < hist.channels(); ++channel) {
                REQUIRE(hist(channel, column, row) == 0);
            }
        }
    }

    hist.increment(2, 1, 0);
    hist.increment(2, 1, 0, 3);
    hist(3, 2, 1) = 9;

    REQUIRE(hist(2, 1, 0) == 4);
    REQUIRE(hist.at(3, 2, 1) == 9);

    REQUIRE(hist.values()[0] == 0);
    REQUIRE(hist.values()[6] == 4);
    REQUIRE(hist.values()[23] == 9);
}

TEST_CASE("Histogram can be filled, resized, and cleared",
          "[DS]") {  // NOLINT(readability-function-cognitive-complexity)
    itksw::pix::ds::detail::Histogram<uint64_t> hist(2, 2, 3, 5);

    REQUIRE(hist.columns() == 2);
    REQUIRE(hist.rows() == 3);
    REQUIRE(hist.channels() == 2);
    REQUIRE(hist.size() == 12);
    for (std::size_t row = 0; row < hist.rows(); ++row) {
        for (std::size_t column = 0; column < hist.columns(); ++column) {
            for (std::size_t channel = 0; channel < hist.channels(); ++channel) {
                REQUIRE(hist(channel, column, row) == 5);
            }
        }
    }

    hist.fill(7);
    REQUIRE(hist(0, 0, 0) == 7);
    REQUIRE(hist(1, 1, 2) == 7);

    hist.resize(3, 4, 2, 1);
    REQUIRE(hist.columns() == 4);
    REQUIRE(hist.rows() == 2);
    REQUIRE(hist.channels() == 3);
    REQUIRE(hist.size() == 24);
    for (std::size_t row = 0; row < hist.rows(); ++row) {
        for (std::size_t column = 0; column < hist.columns(); ++column) {
            for (std::size_t channel = 0; channel < hist.channels(); ++channel) {
                REQUIRE(hist(channel, column, row) == 1);
            }
        }
    }

    hist.clear();
    REQUIRE(hist.columns() == 0);
    REQUIRE(hist.rows() == 0);
    REQUIRE(hist.channels() == 0);
    REQUIRE(hist.size() == 0);
    REQUIRE(hist.empty());
}

TEST_CASE("Histogram defaults to a 1D histogram shape", "[DS]") {
    itksw::pix::ds::Histogram hist(3);

    REQUIRE(hist.channels() == 3);
    REQUIRE(hist.columns() == 1);
    REQUIRE(hist.rows() == 1);
    REQUIRE(hist.size() == 3);

    hist.increment(1, 0);
    hist.increment(1, 0, 0, 2);
    REQUIRE(hist(1, 0) == 3);

    hist.resize(5, 4, 1, 9);
    REQUIRE(hist.channels() == 5);
    REQUIRE(hist.columns() == 4);
    REQUIRE(hist.rows() == 1);
    REQUIRE(hist.size() == 20);
    REQUIRE(hist(4, 3) == 9);
}

TEST_CASE("Histogram calculates stats from designated channels", "[DS]") {
    itksw::pix::ds::detail::Histogram<uint64_t> hist(3, 2, 1);
    constexpr itksw::pix::ds::HistogramStatsChannels STATS{0, 1, 2};

    hist.increment(0, 1, 0, 3);
    hist.increment(1, 1, 0, 15);
    hist.increment(2, 1, 0, 83);

    REQUIRE(hist.get_count(STATS, 1, 0) == 3);
    REQUIRE(hist.get_mean(STATS, 1, 0) == Catch::Approx(5.0));
    REQUIRE(hist.get_variance(STATS, 1, 0) == Catch::Approx(4.0));
    REQUIRE(hist.get_stddev(STATS, 1, 0) == Catch::Approx(2.0));
}

TEST_CASE("Histogram merges matching dimensions and rejects mismatches", "[DS]") {
    itksw::pix::ds::detail::Histogram<uint64_t> lhs(2, 3, 2);
    itksw::pix::ds::detail::Histogram<uint64_t> rhs(2, 3, 2);
    itksw::pix::ds::detail::Histogram<uint64_t> different_columns(2, 4, 2);
    itksw::pix::ds::detail::Histogram<uint64_t> different_rows(2, 3, 1);
    itksw::pix::ds::detail::Histogram<uint64_t> different_channels(3, 3, 2);

    lhs(0, 0, 0) = 1;
    lhs(1, 1, 0) = 2;
    lhs(0, 2, 1) = 3;
    lhs(1, 2, 1) = 4;

    rhs(0, 0, 0) = 10;
    rhs(1, 1, 0) = 20;
    rhs(0, 2, 1) = 30;
    rhs(1, 2, 1) = 40;

    REQUIRE(lhs.same_dimensions(rhs));
    REQUIRE_FALSE(lhs.same_dimensions(different_columns));
    REQUIRE_FALSE(lhs.same_dimensions(different_rows));
    REQUIRE_FALSE(lhs.same_dimensions(different_channels));

    REQUIRE(lhs.merge(rhs));
    REQUIRE(lhs(0, 0, 0) == 11);
    REQUIRE(lhs(1, 1, 0) == 22);
    REQUIRE(lhs(0, 2, 1) == 33);
    REQUIRE(lhs(1, 2, 1) == 44);

    REQUIRE_FALSE(lhs.merge(different_columns));
    REQUIRE_FALSE(lhs.merge(different_rows));
    REQUIRE_FALSE(lhs.merge(different_channels));
    REQUIRE(lhs(0, 0, 0) == 11);
    REQUIRE(lhs(1, 1, 0) == 22);
    REQUIRE(lhs(0, 2, 1) == 33);
    REQUIRE(lhs(1, 2, 1) == 44);
}

TEST_CASE("Histogram equality compares stored values", "[DS]") {
    itksw::pix::ds::detail::Histogram<uint64_t> lhs(3, 2, 2);
    itksw::pix::ds::detail::Histogram<uint64_t> rhs(3, 2, 2);
    itksw::pix::ds::detail::Histogram<uint64_t> different_shape(3, 2, 1);

    lhs(0, 0, 0) = 1;
    lhs(1, 0, 0) = 2;
    lhs(2, 1, 0) = 3;
    lhs(0, 0, 1) = 4;
    lhs(1, 1, 1) = 5;

    rhs(0, 0, 0) = 1;
    rhs(1, 0, 0) = 2;
    rhs(2, 1, 0) = 3;
    rhs(0, 0, 1) = 4;
    rhs(1, 1, 1) = 5;

    REQUIRE(lhs == rhs);

    rhs(2, 1, 1) = 6;
    REQUIRE_FALSE(lhs == rhs);

    lhs(2, 1, 1) = 6;
    REQUIRE(lhs == rhs);
    REQUIRE_FALSE(lhs == different_shape);
}
