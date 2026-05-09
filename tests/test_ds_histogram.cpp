#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "itksw/pix/ds/Histogram.hpp"

TEST_CASE("Histogram stores cell-local channels in row-major order", "[DS]") {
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

TEST_CASE("Histogram can be filled, resized, and cleared", "[DS]") {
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
    constexpr itksw::pix::ds::HistogramStatsChannels stats{0, 1, 2};

    hist.increment(0, 1, 0, 3);
    hist.increment(1, 1, 0, 15);
    hist.increment(2, 1, 0, 83);

    REQUIRE(hist.get_count(stats, 1, 0) == 3);
    REQUIRE(hist.get_mean(stats, 1, 0) == Catch::Approx(5.0));
    REQUIRE(hist.get_variance(stats, 1, 0) == Catch::Approx(4.0));
    REQUIRE(hist.get_stddev(stats, 1, 0) == Catch::Approx(2.0));
}
