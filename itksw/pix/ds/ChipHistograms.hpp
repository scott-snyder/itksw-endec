#pragma once

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>

#include "itksw/pix/ds/Histogram.hpp"
#include "itksw/pix/endec/ItkChip.hpp"
#include "itksw/pix/endec/intf/errors.hpp"

namespace itksw::pix::ds {

enum class PixelStorageMode {
  HIT_COUNT,
  HIT_COUNT_AND_STATS,
  FULL,
};

enum class PixelHistogramValueType {
  HIT_COUNT,
  TOT_SUM,
  TOT2_SUM,
  TOT_DIST_BASE,
  TOT_DIST,
};

struct PixelHistogramLayout {
  static constexpr std::size_t kTotDistChannels = 16;
  static constexpr std::size_t kMissingChannel = std::numeric_limits<std::size_t>::max();

  explicit PixelHistogramLayout(PixelStorageMode mode = PixelStorageMode::FULL) : mode_(mode) {
    hit_count_channel_ = 0;

    if (mode_ != PixelStorageMode::HIT_COUNT) {
      tot_sum_channel_ = 1;
      tot2_sum_channel_ = 2;
      next_channel_ = 3;
    } else {
      next_channel_ = 1;
    }

    if (mode_ == PixelStorageMode::FULL) {
      tot_dist_base_channel_ = next_channel_;
      next_channel_ += kTotDistChannels;
    }
  }

  [[nodiscard]] constexpr PixelStorageMode mode() const { return mode_; }
  [[nodiscard]] constexpr bool has_hit_count() const { return true; }
  [[nodiscard]] constexpr bool has_tot_stats() const { return tot_sum_channel_ != kMissingChannel; }
  [[nodiscard]] constexpr bool has_tot_dist() const { return tot_dist_base_channel_ != kMissingChannel; }
  [[nodiscard]] constexpr std::size_t channel_count() const { return next_channel_; }

  [[nodiscard]] constexpr std::size_t hit_count_channel() const { return hit_count_channel_; }
  [[nodiscard]] constexpr std::size_t tot_sum_channel() const {
    assert(has_tot_stats());
    return tot_sum_channel_;
  }
  [[nodiscard]] constexpr std::size_t tot2_sum_channel() const {
    assert(has_tot_stats());
    return tot2_sum_channel_;
  }
  [[nodiscard]] constexpr std::size_t tot_dist_base_channel() const {
    assert(has_tot_dist());
    return tot_dist_base_channel_;
  }

  [[nodiscard]] constexpr std::size_t tot_dist_channel(std::size_t tot) const {
    assert(has_tot_dist());
    return tot_dist_base_channel_ + tot;
  }

  [[nodiscard]] constexpr PixelHistogramValueType value_type(std::size_t channel) const {
    assert(channel < channel_count());
    if (channel == hit_count_channel_) {
      return PixelHistogramValueType::HIT_COUNT;
    }
    if (has_tot_stats() && channel == tot_sum_channel_) {
      return PixelHistogramValueType::TOT_SUM;
    }
    if (has_tot_stats() && channel == tot2_sum_channel_) {
      return PixelHistogramValueType::TOT2_SUM;
    }
    if (has_tot_dist() && channel == tot_dist_base_channel_) {
      return PixelHistogramValueType::TOT_DIST_BASE;
    }
    return PixelHistogramValueType::TOT_DIST;
  }

 private:
  PixelStorageMode mode_;
  std::size_t hit_count_channel_ = kMissingChannel;
  std::size_t tot_sum_channel_ = kMissingChannel;
  std::size_t tot2_sum_channel_ = kMissingChannel;
  std::size_t tot_dist_base_channel_ = kMissingChannel;
  std::size_t next_channel_ = 0;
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
  using stats_layout = TotStatsLayout;

  static constexpr std::size_t kTotBins = 16;
  static constexpr std::size_t kTagBins = 256;
  static constexpr std::size_t kErrorCodeBins =
      static_cast<std::size_t>(itksw::pix::endec::intf::EventError::TOT_NOHIT_ERROR) + 1;
  static constexpr std::size_t kBaseTagBins = 64;

  explicit ChipHistograms(PixelStorageMode pixel_mode = PixelStorageMode::FULL)
      : pixel_layout(pixel_mode),
        pixel_hists(pixel_layout.channel_count(), itksw::pix::endec::ItkChip::nCol, itksw::pix::endec::ItkChip::nRow) {}

  PixelHistogramLayout pixel_layout;
  histogram_type pixel_hists;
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

    pixel_hists.increment(pixel_layout.hit_count_channel(), col, row);
    if (pixel_layout.has_tot_stats()) {
      pixel_hists.increment(pixel_layout.tot_sum_channel(), col, row, tot);
      pixel_hists.increment(pixel_layout.tot2_sum_channel(), col, row, tot * tot);
    }
    if (pixel_layout.has_tot_dist()) {
      pixel_hists.increment(pixel_layout.tot_dist_channel(tot), col, row);
    }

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

  [[nodiscard]] inline bool has_pixel_tot_stats() const {
    return pixel_layout.has_tot_stats();
  }

  [[nodiscard]] inline bool has_pixel_tot_dist() const {
    return pixel_layout.has_tot_dist();
  }

  [[nodiscard]] inline double pixel_tot_mean(uint16_t col, uint16_t row) const {
    assert(has_pixel_tot_stats());
    return pixel_hists.get_mean(
        {pixel_layout.hit_count_channel(), pixel_layout.tot_sum_channel(), pixel_layout.tot2_sum_channel()}, col, row);
  }

  [[nodiscard]] inline double pixel_tot_variance(uint16_t col, uint16_t row) const {
    assert(has_pixel_tot_stats());
    return pixel_hists.get_variance(
        {pixel_layout.hit_count_channel(), pixel_layout.tot_sum_channel(), pixel_layout.tot2_sum_channel()}, col, row);
  }

  [[nodiscard]] inline double pixel_tot_stddev(uint16_t col, uint16_t row) const {
    assert(has_pixel_tot_stats());
    return pixel_hists.get_stddev(
        {pixel_layout.hit_count_channel(), pixel_layout.tot_sum_channel(), pixel_layout.tot2_sum_channel()}, col, row);
  }

  [[nodiscard]] inline count_type pixel_hit_count(uint16_t col, uint16_t row) const {
    return pixel_hists(pixel_layout.hit_count_channel(), col, row);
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
