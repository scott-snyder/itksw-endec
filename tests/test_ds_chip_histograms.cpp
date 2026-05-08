#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "itksw/pix/ds/ChipHistograms.hpp"

TEST_CASE("PixelHistogramLayout defines the per-pixel channel assignment", "[DS]") {
  using itksw::pix::ds::PixelHistogramLayout;
  using itksw::pix::ds::PixelHistogramValueType;

  REQUIRE(PixelHistogramLayout::kHitCountChannel == 0);
  REQUIRE(PixelHistogramLayout::kTotSumChannel == 1);
  REQUIRE(PixelHistogramLayout::kTot2SumChannel == 2);
  REQUIRE(PixelHistogramLayout::kTotDistBaseChannel == 3);
  REQUIRE(PixelHistogramLayout::kChannelCount == 19);

  REQUIRE(PixelHistogramLayout::value_type(0) == PixelHistogramValueType::HIT_COUNT);
  REQUIRE(PixelHistogramLayout::value_type(1) == PixelHistogramValueType::TOT_SUM);
  REQUIRE(PixelHistogramLayout::value_type(2) == PixelHistogramValueType::TOT2_SUM);
  REQUIRE(PixelHistogramLayout::value_type(3) == PixelHistogramValueType::TOT_DIST_BASE);
  REQUIRE(PixelHistogramLayout::value_type(18) == PixelHistogramValueType::TOT_DIST);
  REQUIRE(PixelHistogramLayout::tot_dist_channel(0) == 3);
  REQUIRE(PixelHistogramLayout::tot_dist_channel(15) == 18);
}

TEST_CASE("ChipHistograms accumulates per-pixel and global ToT information", "[DS]") {
  itksw::pix::ds::ChipHistograms hist;

  hist.record_event(12);
  hist.record_hit(17, 23, 4);
  hist.record_hit(17, 23, 4);
  hist.record_hit(17, 23, 7);
  hist.record_error(itksw::pix::endec::intf::EventError::QROW_RANGE_ERROR);

  REQUIRE(hist.num_events == 1);
  REQUIRE(hist.cur_tag == 12);
  REQUIRE(hist.tag_dist(12, 0) == 1);

  REQUIRE(hist.pixel_hists(itksw::pix::ds::PixelHistogramLayout::kHitCountChannel, 17, 23) == 3);
  REQUIRE(hist.pixel_hists(itksw::pix::ds::PixelHistogramLayout::kTotSumChannel, 17, 23) == 15);
  REQUIRE(hist.pixel_hists(itksw::pix::ds::PixelHistogramLayout::kTot2SumChannel, 17, 23) == 81);
  REQUIRE(hist.pixel_hists(itksw::pix::ds::PixelHistogramLayout::tot_dist_channel(4), 17, 23) == 2);
  REQUIRE(hist.pixel_hists(itksw::pix::ds::PixelHistogramLayout::tot_dist_channel(7), 17, 23) == 1);
  REQUIRE(hist.pixel_hit_count(17, 23) == 3);
  REQUIRE(hist.pixel_tot_mean(17, 23) == Catch::Approx(5.0));
  REQUIRE(hist.pixel_tot_variance(17, 23) == Catch::Approx(3.0));
  REQUIRE(hist.pixel_tot_stddev(17, 23) == Catch::Approx(1.7320508075688772));

  REQUIRE(hist.global_tot_stats(itksw::pix::ds::TotStatsLayout::kCountChannel, 0) == 3);
  REQUIRE(hist.global_tot_stats(itksw::pix::ds::TotStatsLayout::kSumChannel, 0) == 15);
  REQUIRE(hist.global_tot_stats(itksw::pix::ds::TotStatsLayout::kSum2Channel, 0) == 81);
  REQUIRE(hist.tot_dist(4, 0) == 2);
  REQUIRE(hist.tot_dist(7, 0) == 1);
  REQUIRE(hist.global_hit_count() == 3);
  REQUIRE(hist.global_tot_mean() == Catch::Approx(5.0));
  REQUIRE(hist.global_tot_variance() == Catch::Approx(3.0));
  REQUIRE(hist.global_tot_stddev() == Catch::Approx(1.7320508075688772));

  REQUIRE(hist.error_code_dist(static_cast<std::size_t>(itksw::pix::endec::intf::EventError::QROW_RANGE_ERROR), 0) ==
          1);
  REQUIRE(hist.error_per_basetag_dist(3, 0) == 1);
}
