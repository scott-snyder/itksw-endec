#pragma once

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

namespace itksw::pix::ds {

struct HistogramStatsChannels {
  std::size_t count;
  std::size_t sum;
  std::size_t sum2;
};

namespace detail {

template <typename T>
class Histogram {
 public:
  using value_type = T;
  using size_type = std::size_t;

  Histogram() = default;

  explicit Histogram(size_type channels, size_type columns = 1, size_type rows = 1,
                     value_type init = value_type{})
      : columns_(columns), rows_(rows), channels_(channels), values_(columns * rows * channels, init) {}

  [[nodiscard]] inline size_type columns() const { return columns_; }
  [[nodiscard]] inline size_type rows() const { return rows_; }
  [[nodiscard]] inline size_type channels() const { return channels_; }
  [[nodiscard]] inline size_type size() const { return values_.size(); }
  [[nodiscard]] inline bool empty() const { return values_.empty(); }

  [[nodiscard]] inline const value_type& operator()(size_type channel, size_type column,
                                                    size_type row = 0) const {
    return values_[flat_index(channel, column, row)];
  }

  [[nodiscard]] inline value_type& operator()(size_type channel, size_type column, size_type row = 0) {
    return values_[flat_index(channel, column, row)];
  }

  [[nodiscard]] inline const value_type& at(size_type channel, size_type column, size_type row = 0) const {
    return values_.at(flat_index(channel, column, row));
  }

  [[nodiscard]] inline value_type& at(size_type channel, size_type column, size_type row = 0) {
    return values_.at(flat_index(channel, column, row));
  }

  inline void resize(size_type channels, size_type columns = 1, size_type rows = 1,
                     value_type init = value_type{}) {
    columns_ = columns;
    rows_ = rows;
    channels_ = channels;
    values_.assign(columns * rows * channels, init);
  }

  inline void clear() {
    columns_ = 0;
    rows_ = 0;
    channels_ = 0;
    values_.clear();
  }

  inline void fill(value_type value) { std::fill(values_.begin(), values_.end(), value); }

  inline void increment(size_type channel, size_type column, size_type row = 0,
                        value_type delta = value_type{1}) {
    (*this)(channel, column, row) += delta;
  }

  [[nodiscard]] inline value_type get_count(HistogramStatsChannels stats, size_type column = 0,
                                            size_type row = 0) const {
    return (*this)(stats.count, column, row);
  }

  [[nodiscard]] inline double get_mean(HistogramStatsChannels stats, size_type column = 0,
                                       size_type row = 0) const {
    const value_type count = get_count(stats, column, row);
    if (count == 0) {
      return 0.0;
    }
    return static_cast<double>((*this)(stats.sum, column, row)) / static_cast<double>(count);
  }

  [[nodiscard]] inline double get_variance(HistogramStatsChannels stats, size_type column = 0,
                                           size_type row = 0) const {
    const value_type count = get_count(stats, column, row);
    if (count == 0) {
      return std::numeric_limits<double>::quiet_NaN();
    }
    if (count == 1) {
      return 0.0;
    }

    const double x_sum = static_cast<double>((*this)(stats.sum, column, row));
    const double x2_sum = static_cast<double>((*this)(stats.sum2, column, row));
    const double count_d = static_cast<double>(count);
    return (x2_sum - (x_sum * x_sum) / count_d) / (count_d - 1.0);
  }

  [[nodiscard]] inline double get_stddev(HistogramStatsChannels stats, size_type column = 0,
                                         size_type row = 0) const {
    return std::sqrt(get_variance(stats, column, row));
  }

  [[nodiscard]] inline const std::vector<value_type>& values() const { return values_; }
  [[nodiscard]] inline std::vector<value_type>& values() { return values_; }

 private:
  [[nodiscard]] inline size_type flat_index(size_type channel, size_type column, size_type row) const {
    assert(column < columns_);
    assert(row < rows_);
    assert(channel < channels_);
    assert(columns_ == 0 || rows_ <= std::numeric_limits<size_type>::max() / columns_);
    assert(columns_ == 0 || rows_ == 0 || channels_ <= std::numeric_limits<size_type>::max() / (columns_ * rows_));
    return ((row * columns_) + column) * channels_ + channel;
  }

  size_type columns_ = 0;
  size_type rows_ = 0;
  size_type channels_ = 0;
  std::vector<value_type> values_;
};

}  // namespace detail

using Histogram = detail::Histogram<uint32_t>;

}  // namespace itksw::pix::ds
