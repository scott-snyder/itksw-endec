// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

namespace itksw::pix::ds {

/**
 * \brief Channel assignment for derived statistics within a histogram cell.
 */
struct HistogramStatsChannels {
    std::size_t count;
    std::size_t sum;
    std::size_t sum2;
};

namespace detail {

template <typename T>
class Histogram {
   public:
    using ValueType = T;

    /// \brief Construct an empty histogram.
    Histogram() = default;

    /**
     * \brief Construct a histogram with the given geometry.
     * \param[in] channels Number of channels stored per cell.
     * \param[in] columns Number of columns in the histogram.
     * \param[in] rows Number of rows in the histogram.
     * \param[in] init Initial value for every stored bin.
     */
    explicit Histogram(std::size_t channels, std::size_t columns = 1, std::size_t rows = 1,
                       ValueType init = ValueType{})
        : columns_(columns), rows_(rows), channels_(channels), values_(columns * rows * channels, init) {
    }

    /// \brief Return the number of columns.
    [[nodiscard]] std::size_t columns() const {
        return columns_;
    }
    /// \brief Return the number of rows.
    [[nodiscard]] std::size_t rows() const {
        return rows_;
    }
    /// \brief Return the number of channels per cell.
    [[nodiscard]] std::size_t channels() const {
        return channels_;
    }
    /// \brief Return the total number of stored values.
    [[nodiscard]] std::size_t size() const {
        return values_.size();
    }
    /// \brief Return whether the histogram storage is empty.
    [[nodiscard]] bool empty() const {
        return values_.empty();
    }

    /**
     * \brief Access one histogram value without bounds checking.
     * \param[in] channel Channel index.
     * \param[in] column Column index.
     * \param[in] row Row index.
     * \return Const reference to the stored value.
     */
    [[nodiscard]] const ValueType& operator()(std::size_t channel, std::size_t column, std::size_t row = 0) const {
        return values_[flat_index(channel, column, row)];
    }

    /**
     * \brief Access one histogram value without bounds checking.
     * \param[in] channel Channel index.
     * \param[in] column Column index.
     * \param[in] row Row index.
     * \return Mutable reference to the stored value.
     */
    [[nodiscard]] ValueType& operator()(std::size_t channel, std::size_t column, std::size_t row = 0) {
        return values_[flat_index(channel, column, row)];
    }

    /**
     * \brief Access one histogram value with bounds checking.
     * \param[in] channel Channel index.
     * \param[in] column Column index.
     * \param[in] row Row index.
     * \return Const reference to the stored value.
     */
    [[nodiscard]] const ValueType& at(std::size_t channel, std::size_t column, std::size_t row = 0) const {
        return values_.at(flat_index(channel, column, row));
    }

    /**
     * \brief Access one histogram value with bounds checking.
     * \param[in] channel Channel index.
     * \param[in] column Column index.
     * \param[in] row Row index.
     * \return Mutable reference to the stored value.
     */
    [[nodiscard]] ValueType& at(std::size_t channel, std::size_t column, std::size_t row = 0) {
        return values_.at(flat_index(channel, column, row));
    }

    /**
     * \brief Resize and reinitialize the histogram storage.
     * \param[in] channels Number of channels stored per cell.
     * \param[in] columns Number of columns in the histogram.
     * \param[in] rows Number of rows in the histogram.
     * \param[in] init Initial value for every stored bin.
     */
    void resize(std::size_t channels, std::size_t columns = 1, std::size_t rows = 1, ValueType init = ValueType{}) {
        columns_ = columns;
        rows_ = rows;
        channels_ = channels;
        values_.assign(columns * rows * channels, init);
    }

    /// \brief Clear the histogram and reset its geometry to zero.
    void clear() {
        columns_ = 0;
        rows_ = 0;
        channels_ = 0;
        values_.clear();
    }

    /// \brief Fill every stored value with the same constant.
    void fill(ValueType value) {
        std::fill(values_.begin(), values_.end(), value);
    }

    /**
     * \brief Increment one histogram value by a delta.
     * \param[in] channel Channel index.
     * \param[in] column Column index.
     * \param[in] row Row index.
     * \param[in] delta Value to add.
     */
    void increment(std::size_t channel, std::size_t column, std::size_t row = 0, ValueType delta = ValueType{1}) {
        (*this)(channel, column, row) += delta;
    }

    /**
     * \brief Check if dimensions agree with other histogram object
     */
    [[nodiscard]] bool same_dimensions(const Histogram& other) const {
        return other.columns_ == columns_ && other.rows_ == rows_ && other.channels_ == channels_;
    }

    /**
     * \brief Merge data of other histogram by adding every bin.
     *
     * Both histograms must have the same dimensions and memory order, so the bins are added in memory
     * order: the loop walks both buffers contiguously and can be vectorized.
     * \return Merge succeeded, if false nothing was merged
     */
    bool merge(const Histogram& other) {
        if (!same_dimensions(other)) {
            return false;
        }
        for (std::size_t i = 0; i < values_.size(); ++i) {
            values_[i] += other.values_[i];
        }
        return true;
    }

    /**
     * \brief Check equality
     * \return The histograms are equal
     */
    bool operator==(const Histogram& other) const {
        if (!same_dimensions(other)) {
            return false;
        }

        for (std::size_t col = 0; col < columns_; col++) {
            for (std::size_t row = 0; row < rows_; row++) {
                for (std::size_t ch = 0; ch < channels_; ch++) {
                    if ((*this)(ch, col, row) != other(ch, col, row)) {
                        return false;
                    }
                }
            }
        }
        return true;
    }

    /**
     * \brief Return the count channel for a derived-statistics view.
     * \param[in] stats Channel assignment for count, sum, and sum of squares.
     * \param[in] column Column index.
     * \param[in] row Row index.
     * \return Stored count value.
     */
    [[nodiscard]] ValueType get_count(HistogramStatsChannels stats, std::size_t column = 0, std::size_t row = 0) const {
        return (*this)(stats.count, column, row);
    }

    /**
     * \brief Calculate the mean from assigned count and sum channels.
     * \param[in] stats Channel assignment for count, sum, and sum of squares.
     * \param[in] column Column index.
     * \param[in] row Row index.
     * \return Mean value or zero when the count is zero.
     */
    [[nodiscard]] double get_mean(HistogramStatsChannels stats, std::size_t column = 0, std::size_t row = 0) const {
        const ValueType COUNT = get_count(stats, column, row);
        if (COUNT == 0) {
            return 0.0;
        }
        return static_cast<double>((*this)(stats.sum, column, row)) / static_cast<double>(COUNT);
    }

    /**
     * \brief Calculate the sample variance from assigned statistic channels.
     * \param[in] stats Channel assignment for count, sum, and sum of squares.
     * \param[in] column Column index.
     * \param[in] row Row index.
     * \return Sample variance, NaN for zero count, or zero for a single sample.
     */
    [[nodiscard]] double get_variance(HistogramStatsChannels stats, std::size_t column = 0, std::size_t row = 0) const {
        const ValueType COUNT = get_count(stats, column, row);
        if (COUNT == 0) {
            return std::numeric_limits<double>::quiet_NaN();
        }
        if (COUNT == 1) {
            return 0.0;
        }

        const auto X_SUM = static_cast<double>((*this)(stats.sum, column, row));
        const auto X2_SUM = static_cast<double>((*this)(stats.sum2, column, row));
        const auto COUNT_D = static_cast<double>(COUNT);
        return (X2_SUM - ((X_SUM * X_SUM) / COUNT_D)) / (COUNT_D - 1.0);
    }

    /**
     * \brief Calculate the sample standard deviation from assigned statistic channels.
     * \param[in] stats Channel assignment for count, sum, and sum of squares.
     * \param[in] column Column index.
     * \param[in] row Row index.
     * \return Sample standard deviation.
     */
    [[nodiscard]] double get_stddev(HistogramStatsChannels stats, std::size_t column = 0, std::size_t row = 0) const {
        return std::sqrt(get_variance(stats, column, row));
    }

    /// \brief Return the underlying flat storage.
    [[nodiscard]] const std::vector<ValueType>& values() const {
        return values_;
    }
    /// \brief Return the underlying flat storage.
    [[nodiscard]] std::vector<ValueType>& values() {
        return values_;
    }

   private:
    [[nodiscard]] std::size_t flat_index(std::size_t channel, std::size_t column, std::size_t row) const {
        assert(column < columns_);
        assert(row < rows_);
        assert(channel < channels_);
        assert(columns_ == 0 || rows_ <= std::numeric_limits<std::size_t>::max() / columns_);
        assert(columns_ == 0 || rows_ == 0 ||
               channels_ <= std::numeric_limits<std::size_t>::max() / (columns_ * rows_));
        return (((row * columns_) + column) * channels_) + channel;
    }

    std::size_t columns_ = 0;
    std::size_t rows_ = 0;
    std::size_t channels_ = 0;
    std::vector<ValueType> values_;
};

}  // namespace detail

using Histogram = detail::Histogram<uint32_t>;

}  // namespace itksw::pix::ds
