#pragma once

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>

#include "itksw/pix/ds/Histogram.hpp"
#include "itksw/pix/endec/ItkChip.hpp"
#include "itksw/pix/endec/intf/errors.hpp"

namespace itksw::pix::ds {

enum class PixelHistogramValueType {
  HIT_COUNT,
  TOT_SUM,
  TOT2_SUM,
  TOT_DIST_BASE,
  TOT_DIST,
};

struct PixelHistogramLayout {
  static constexpr std::size_t kHitCountChannel = 0;
  static constexpr std::size_t kTotSumChannel = 1;
  static constexpr std::size_t kTot2SumChannel = 2;
  static constexpr std::size_t kTotDistBaseChannel = 3;
  static constexpr std::size_t kTotDistChannels = 16;
  static constexpr std::size_t kChannelCount = kTotDistBaseChannel + kTotDistChannels;

  static constexpr std::array<PixelHistogramValueType, kChannelCount> channel_types = {
      PixelHistogramValueType::HIT_COUNT,
      PixelHistogramValueType::TOT_SUM,
      PixelHistogramValueType::TOT2_SUM,
      PixelHistogramValueType::TOT_DIST_BASE,
      PixelHistogramValueType::TOT_DIST,
      PixelHistogramValueType::TOT_DIST,
      PixelHistogramValueType::TOT_DIST,
      PixelHistogramValueType::TOT_DIST,
      PixelHistogramValueType::TOT_DIST,
      PixelHistogramValueType::TOT_DIST,
      PixelHistogramValueType::TOT_DIST,
      PixelHistogramValueType::TOT_DIST,
      PixelHistogramValueType::TOT_DIST,
      PixelHistogramValueType::TOT_DIST,
      PixelHistogramValueType::TOT_DIST,
      PixelHistogramValueType::TOT_DIST,
      PixelHistogramValueType::TOT_DIST,
      PixelHistogramValueType::TOT_DIST,
      PixelHistogramValueType::TOT_DIST,
  };

  [[nodiscard]] static constexpr std::size_t tot_dist_channel(std::size_t tot) {
    return kTotDistBaseChannel + tot;
  }

  [[nodiscard]] static constexpr PixelHistogramValueType value_type(std::size_t channel) {
    return channel_types[channel];
  }
};

struct TotStatsLayout {
  static constexpr std::size_t kCountChannel = 0;
  static constexpr std::size_t kSumChannel = 1;
  static constexpr std::size_t kSum2Channel = 2;
  static constexpr std::size_t kChannelCount = 3;
  static constexpr HistogramStatsChannels kStatsChannels{kCountChannel, kSumChannel, kSum2Channel};
};

struct ChipHistograms {
  using count_type = uint32_t;
  using histogram_type = Histogram;
  using pixel_layout = PixelHistogramLayout;
  using stats_layout = TotStatsLayout;
  static constexpr HistogramStatsChannels kPixelTotStatsChannels{
      pixel_layout::kHitCountChannel, pixel_layout::kTotSumChannel, pixel_layout::kTot2SumChannel};

  static constexpr std::size_t kTotBins = 16;
  static constexpr std::size_t kTagBins = 256;
  static constexpr std::size_t kErrorCodeBins =
      static_cast<std::size_t>(itksw::pix::endec::intf::EventError::TOT_NOHIT_ERROR) + 1;
  static constexpr std::size_t kBaseTagBins = 64;

  histogram_type pixel_hists{pixel_layout::kChannelCount, itksw::pix::endec::ItkChip::nCol,
                             itksw::pix::endec::ItkChip::nRow};
  histogram_type global_tot_stats{stats_layout::kChannelCount};
  histogram_type tot_dist{kTotBins};
  histogram_type tag_dist{kTagBins};
  histogram_type error_code_dist{kErrorCodeBins};
  histogram_type error_per_basetag_dist{kBaseTagBins};

  count_type num_events = 0;
  uint8_t cur_tag = 0;
  uint64_t uuid = 0;

  inline void reset() {
    pixel_hists.fill(0);
    global_tot_stats.fill(0);
    tot_dist.fill(0);
    tag_dist.fill(0);
    error_code_dist.fill(0);
    error_per_basetag_dist.fill(0);
    num_events = 0;
    cur_tag = 0;
  }

  inline void record_event(uint8_t tag) {
    ++num_events;
    cur_tag = tag;
    tag_dist.increment(tag, 0);
  }

  inline void record_hit(uint16_t col, uint16_t row, uint16_t tot) {
    assert(col < itksw::pix::endec::ItkChip::nCol);
    assert(row < itksw::pix::endec::ItkChip::nRow);
    assert(tot < kTotBins);

    pixel_hists.increment(pixel_layout::kHitCountChannel, col, row);
    pixel_hists.increment(pixel_layout::kTotSumChannel, col, row, tot);
    pixel_hists.increment(pixel_layout::kTot2SumChannel, col, row, tot * tot);
    pixel_hists.increment(pixel_layout::tot_dist_channel(tot), col, row);

    global_tot_stats.increment(stats_layout::kCountChannel, 0, 0);
    global_tot_stats.increment(stats_layout::kSumChannel, 0, 0, tot);
    global_tot_stats.increment(stats_layout::kSum2Channel, 0, 0, tot * tot);
    tot_dist.increment(tot, 0);
  }

  inline void record_error(itksw::pix::endec::intf::EventError::error_t code) {
    auto error_code = static_cast<std::size_t>(code);
    assert(error_code < kErrorCodeBins);

    error_code_dist.increment(error_code, 0);
    error_per_basetag_dist.increment(cur_tag >> 2, 0);
  }

  [[nodiscard]] inline double pixel_tot_mean(uint16_t col, uint16_t row) const {
    return pixel_hists.get_mean(kPixelTotStatsChannels, col, row);
  }

  [[nodiscard]] inline double pixel_tot_variance(uint16_t col, uint16_t row) const {
    return pixel_hists.get_variance(kPixelTotStatsChannels, col, row);
  }

  [[nodiscard]] inline double pixel_tot_stddev(uint16_t col, uint16_t row) const {
    return pixel_hists.get_stddev(kPixelTotStatsChannels, col, row);
  }

  [[nodiscard]] inline count_type pixel_hit_count(uint16_t col, uint16_t row) const {
    return pixel_hists.get_count(kPixelTotStatsChannels, col, row);
  }

  [[nodiscard]] inline double global_tot_mean() const {
    return global_tot_stats.get_mean(stats_layout::kStatsChannels);
  }

  [[nodiscard]] inline double global_tot_variance() const {
    return global_tot_stats.get_variance(stats_layout::kStatsChannels);
  }

  [[nodiscard]] inline double global_tot_stddev() const {
    return global_tot_stats.get_stddev(stats_layout::kStatsChannels);
  }

  [[nodiscard]] inline count_type global_hit_count() const {
    return global_tot_stats.get_count(stats_layout::kStatsChannels);
  }
};

}  // namespace itksw::pix::ds
