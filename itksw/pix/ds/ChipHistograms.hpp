// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>

#include "itksw/pix/defs/ItkChip.hpp"
#include "itksw/pix/ds/Histogram.hpp"

namespace itksw::pix::ds {

/// \brief Select how much per-pixel information is stored.
enum class PixelStorageMode {
    HIT_COUNT,
    HIT_COUNT_AND_STATS,
    FULL,
};

/// \brief Semantic meaning of one per-pixel histogram channel.
enum class PixelHistogramValueType {
    HIT_COUNT,
    TOT_SUM,
    TOTSQ_SUM,
    EMPTY,  // padding for memory alignment
    TOT_DIST_BASE,
    TOT_DIST,
};

/**
 * \brief Runtime description of the per-pixel channel assignment.
 *
 * Depending on the selected \ref PixelStorageMode, only a subset of channels
 * may exist for a given \ref ChipHistograms instance.
 */
struct PixelHistogramLayout {
    static constexpr std::size_t TOT_DIST_CHANNELS = 16;
    /// \brief value to denote that a channel is not included in the histogram
    static constexpr std::size_t MISSING_CHANNEL = std::numeric_limits<std::size_t>::max();

    /**
     * \brief Construct a per-pixel channel layout for a storage mode.
     * \param[in] mode Requested per-pixel storage mode.
     */
    explicit PixelHistogramLayout(PixelStorageMode mode = PixelStorageMode::FULL) : mode_(mode) {
        hit_count_channel_ = 0;

        if (mode_ != PixelStorageMode::HIT_COUNT) {  // NOLINT(bugprone-branch-clone)
            tot_sum_channel_ = 1;
            totsq_sum_channel_ = 2;
            next_channel_ = 3;
        } else {
            next_channel_ = 1;
        }

        if (mode_ == PixelStorageMode::FULL) {
            tot_dist_base_channel_ = next_channel_;
            next_channel_ += TOT_DIST_CHANNELS;
        }
    }

    /// \brief Return the selected storage mode.
    [[nodiscard]] constexpr PixelStorageMode mode() const {
        return mode_;
    }
    /// \brief Return whether the hit-count channel is present.
    [[nodiscard]] static constexpr bool has_hit_count() {
        return true;
    }
    /// \brief Return whether per-pixel ToT statistics channels are present.
    [[nodiscard]] constexpr bool has_tot_stats() const {
        return tot_sum_channel_ != MISSING_CHANNEL;
    }
    /// \brief Return whether per-pixel ToT distribution channels are present.
    [[nodiscard]] constexpr bool has_tot_dist() const {
        return tot_dist_base_channel_ != MISSING_CHANNEL;
    }
    /// \brief Return the number of channels allocated per pixel.
    [[nodiscard]] constexpr std::size_t channel_count() const {
        return next_channel_;
    }

    /// \brief Return the per-pixel hit-count channel index.
    [[nodiscard]] constexpr std::size_t hit_count_channel() const {
        return hit_count_channel_;
    }
    /// \brief Return the per-pixel ToT-sum channel index.
    [[nodiscard]] constexpr std::size_t tot_sum_channel() const {
        assert(has_tot_stats());
        return tot_sum_channel_;
    }
    /// \brief Return the per-pixel ToT-squared-sum channel index.
    [[nodiscard]] constexpr std::size_t totsq_sum_channel() const {
        assert(has_tot_stats());
        return totsq_sum_channel_;
    }
    /// \brief Return the first per-pixel ToT-distribution channel index.
    [[nodiscard]] constexpr std::size_t tot_dist_base_channel() const {
        assert(has_tot_dist());
        return tot_dist_base_channel_;
    }

    /// \brief Return the per-pixel distribution channel for a given ToT value.
    [[nodiscard]] constexpr std::size_t tot_dist_channel(std::size_t tot) const {
        assert(has_tot_dist());
        return tot_dist_base_channel_ + tot;
    }

    /// \brief Return the semantic channel type for a channel index.
    [[nodiscard]] constexpr PixelHistogramValueType value_type(std::size_t channel) const {
        assert(channel < channel_count());
        if (channel == hit_count_channel_) {
            return PixelHistogramValueType::HIT_COUNT;
        }
        if (has_tot_stats() && channel == tot_sum_channel_) {
            return PixelHistogramValueType::TOT_SUM;
        }
        if (has_tot_stats() && channel == totsq_sum_channel_) {
            return PixelHistogramValueType::TOTSQ_SUM;
        }
        if (has_tot_dist() && channel == tot_dist_base_channel_) {
            return PixelHistogramValueType::TOT_DIST_BASE;
        }
        return PixelHistogramValueType::TOT_DIST;
    }

   private:
    PixelStorageMode mode_;
    std::size_t hit_count_channel_ = MISSING_CHANNEL;
    std::size_t tot_sum_channel_ = MISSING_CHANNEL;
    std::size_t totsq_sum_channel_ = MISSING_CHANNEL;
    std::size_t tot_dist_base_channel_ = MISSING_CHANNEL;
    std::size_t next_channel_ = 0;
};

/// \brief Channel assignment for global ToT statistics.
struct TotStatsLayout {
    static constexpr std::size_t COUNT_CHANNEL = 0;
    static constexpr std::size_t SUM_CHANNEL = 1;
    static constexpr std::size_t SUMSQ_CHANNEL = 2;
    static constexpr std::size_t CHANNEL_COUNT = 3;
    static constexpr HistogramStatsChannels STATS_CHANNELS{COUNT_CHANNEL, SUM_CHANNEL, SUMSQ_CHANNEL};
};

/**
 * \brief Aggregated per-pixel and global histograms built from decoded hits.
 */
struct ChipHistograms {
    using CountType = uint32_t;
    using HistogramType = Histogram;
    using StatsLayout = TotStatsLayout;

    static constexpr std::size_t TOT_BINS = 16;
    static constexpr std::size_t TAG_BINS = 256;
    static constexpr std::size_t ERROR_CODE_BINS = 14;
    static constexpr std::size_t ERROR_QCOL_BINS = defs::ItkChip::N_C_COL + 1;
    static constexpr std::size_t ERROR_QROW_BINS = defs::ItkChip::N_Q_ROW + 1;
    static constexpr std::size_t ERROR_QCOL_OVERFLOW_BIN = ERROR_QCOL_BINS - 1;
    static constexpr std::size_t ERROR_QROW_OVERFLOW_BIN = ERROR_QROW_BINS - 1;
    static constexpr std::size_t BASE_TAG_BINS = 64;

    /**
     * \brief Construct the histogram container.
     * \param[in] pixel_mode Requested per-pixel storage mode.
     */
    explicit ChipHistograms(PixelStorageMode pixel_mode = PixelStorageMode::FULL)
        : pixel_layout(pixel_mode),
          pixel_hists(pixel_layout.channel_count(), defs::ItkChip::N_COL, defs::ItkChip::N_ROW) {
    }

    /// \brief Runtime layout of the per-pixel channels.
    PixelHistogramLayout pixel_layout;
    /// \brief Per-pixel histogram storage.
    HistogramType pixel_hists;
    /// \brief Global ToT statistics storage.
    HistogramType global_tot_stats{StatsLayout::CHANNEL_COUNT};
    /// \brief Global ToT distribution.
    HistogramType tot_dist{TOT_BINS};
    /// \brief Event-tag distribution.
    HistogramType tag_dist{TAG_BINS};
    /// \brief Decode error distribution (code x qcol x qrow), with one overflow bin per position axis.
    HistogramType error_dist{ERROR_CODE_BINS, ERROR_QCOL_BINS, ERROR_QROW_BINS};
    /// \brief Decode error distribution grouped by base tag.
    HistogramType error_per_basetag_dist{BASE_TAG_BINS};

    /// \brief Number of observed events.
    CountType num_events = 0;
    /// \brief Number of observed decode errors.
    CountType num_errors = 0;
    /// \brief Most recent event tag.
    uint8_t cur_tag = 0;
    /// \brief Optional user-side identifier.
    uint64_t uuid = 0;

    /// \brief Reset all stored histograms and counters.
    void reset() {
        pixel_hists.fill(0);
        global_tot_stats.fill(0);
        tot_dist.fill(0);
        tag_dist.fill(0);
        error_dist.fill(0);
        error_per_basetag_dist.fill(0);
        num_events = 0;
        num_errors = 0;
        cur_tag = 0;
    }

    /**
     * \brief Record the start of a new event.
     * \param[in] tag Trigger tag of the event.
     */
    void record_event(uint8_t tag) {
        ++num_events;
        cur_tag = tag;
        tag_dist.increment(tag, 0);
    }

    /**
     * \brief Record a decoded hit.
     * \param[in] col Pixel column.
     * \param[in] row Pixel row.
     * \param[in] tot Pixel ToT.
     */
    void record_hit(uint16_t col, uint16_t row, uint16_t tot) {
        assert(col < defs::ItkChip::N_COL);
        assert(row < defs::ItkChip::N_ROW);
        assert(tot < TOT_BINS);

        pixel_hists.increment(pixel_layout.hit_count_channel(), col, row);
        if (pixel_layout.has_tot_stats()) {
            pixel_hists.increment(pixel_layout.tot_sum_channel(), col, row, tot);
            pixel_hists.increment(pixel_layout.totsq_sum_channel(), col, row, tot * tot);
        }
        if (pixel_layout.has_tot_dist()) {
            pixel_hists.increment(pixel_layout.tot_dist_channel(tot), col, row);
        }

        global_tot_stats.increment(StatsLayout::COUNT_CHANNEL, 0, 0);
        global_tot_stats.increment(StatsLayout::SUM_CHANNEL, 0, 0, tot);
        global_tot_stats.increment(StatsLayout::SUMSQ_CHANNEL, 0, 0, tot * tot);
        tot_dist.increment(tot, 0);
    }

    /**
     * \brief Record a decode error.
     * \param[in] error_code Error code reported by the decoder.
     * \param[in] qcol Quarter-core column where the error was reported.
     * \param[in] qrow Quarter-core row where the error was reported.
     */
    void record_error(size_t error_code, size_t qcol, size_t qrow) {
        assert(error_code < ERROR_CODE_BINS);

        const std::size_t QCOL_BIN = qcol < defs::ItkChip::N_C_COL ? qcol : ERROR_QCOL_OVERFLOW_BIN;
        const std::size_t QROW_BIN = qrow < defs::ItkChip::N_Q_ROW ? qrow : ERROR_QROW_OVERFLOW_BIN;
        num_errors += 1;
        error_dist.increment(error_code, QCOL_BIN, QROW_BIN);
        error_per_basetag_dist.increment(cur_tag >> 2, 0);
    }

    /**
     * \brief Merge another set of histograms into this one by summing all bins.
     *
     * All per-pixel and global histograms are additive, so a combined result over multiple
     * decoded shards is obtained by summing them bin-by-bin. This enables a parallel
     * decode-then-reduce: each worker fills a private \ref ChipHistograms, and the parent
     * merges them. The layouts (and hence histogram dimensions) must match.
     *
     * All six dimensions are checked before anything is added. The pixel storage mode only changes the
     * channel count of \c pixel_hists, so a layout mismatch is one of these dimension mismatches.
     *
     * \param[in] other Histograms to add into this instance.
     * \return \c true on success; \c false if any histogram dimension mismatches (nothing merged).
     */
    bool merge(const ChipHistograms& other) {
        const auto mine = flat_members();
        const auto theirs = other.flat_members();
        for (std::size_t i = 0; i < mine.size(); ++i) {
            if (!mine[i]->same_dimensions(*theirs[i])) {
                return false;
            }
        }
        for (std::size_t i = 0; i < mine.size(); ++i) {
            [[maybe_unused]] const bool ok = mine[i]->merge(*theirs[i]);
            // merge fails only if dimensions do not match. Since this was checked
            //  just above, should never happen
            assert(ok);
        }
        num_events += other.num_events;
        num_errors += other.num_errors;
        return true;
    }

    /// \brief The six additive histograms, in a fixed order, for (de)serialization.
    std::array<HistogramType*, 6> flat_members() {
        return {&pixel_hists, &global_tot_stats, &tot_dist, &tag_dist, &error_dist, &error_per_basetag_dist};
    }
    /// \brief Const overload of \ref flat_members.
    std::array<const HistogramType*, 6> flat_members() const {
        return {&pixel_hists, &global_tot_stats, &tot_dist, &tag_dist, &error_dist, &error_per_basetag_dist};
    }

    /**
     * \brief Number of \ref CountType values needed to serialize all histogram bins.
     *
     * This is the flat buffer size for \ref flatten_into / \ref accumulate_from. It excludes the
     * scalars \c num_events and \c num_errors (carried separately). Determined solely by the
     * layout, so all instances with the same \ref PixelStorageMode agree.
     */
    [[nodiscard]] std::size_t flat_size() const {
        std::size_t n = 0;
        for (const auto* h : flat_members()) {
            n += h->size();
        }
        return n;
    }

    /**
     * \brief Serialize all histogram bins into a flat buffer (for IPC / MPI reduction).
     * \param[out] out Destination of at least \ref flat_size values.
     */
    void flatten_into(CountType* out) const {
        for (const auto* h : flat_members()) {
            const auto& v = h->values();
            std::copy(v.begin(), v.end(), out);
            out += v.size();
        }
    }

    /**
     * \brief Add a flat buffer produced by \ref flatten_into (from another process) into this one.
     * \param[in] in Source of at least \ref flat_size values, same layout as this instance.
     */
    void accumulate_from(const CountType* in) {
        for (auto* h : flat_members()) {
            auto& v = h->values();
            for (auto& bin : v) {
                bin += *in++;
            }
        }
    }

    /// \brief Return whether per-pixel ToT statistics are stored.
    [[nodiscard]] bool has_pixel_tot_stats() const {
        return pixel_layout.has_tot_stats();
    }

    /// \brief Return whether per-pixel ToT distributions are stored.
    [[nodiscard]] bool has_pixel_tot_dist() const {
        return pixel_layout.has_tot_dist();
    }

    /// \brief Calculate the per-pixel mean ToT.
    [[nodiscard]] double pixel_tot_mean(uint16_t col, uint16_t row) const {
        assert(has_pixel_tot_stats());
        return pixel_hists.get_mean(
            {pixel_layout.hit_count_channel(), pixel_layout.tot_sum_channel(), pixel_layout.totsq_sum_channel()}, col,
            row);
    }

    /// \brief Calculate the per-pixel sample variance of ToT.
    [[nodiscard]] double pixel_tot_variance(uint16_t col, uint16_t row) const {
        assert(has_pixel_tot_stats());
        return pixel_hists.get_variance(
            {pixel_layout.hit_count_channel(), pixel_layout.tot_sum_channel(), pixel_layout.totsq_sum_channel()}, col,
            row);
    }

    /// \brief Calculate the per-pixel sample standard deviation of ToT.
    [[nodiscard]] double pixel_tot_stddev(uint16_t col, uint16_t row) const {
        assert(has_pixel_tot_stats());
        return pixel_hists.get_stddev(
            {pixel_layout.hit_count_channel(), pixel_layout.tot_sum_channel(), pixel_layout.totsq_sum_channel()}, col,
            row);
    }

    /// \brief Return the per-pixel hit count.
    [[nodiscard]] CountType pixel_hit_count(uint16_t col, uint16_t row) const {
        return pixel_hists(pixel_layout.hit_count_channel(), col, row);
    }

    /// \brief Calculate the global mean ToT.
    [[nodiscard]] double global_tot_mean() const {
        return global_tot_stats.get_mean(StatsLayout::STATS_CHANNELS);
    }

    /// \brief Calculate the global sample variance of ToT.
    [[nodiscard]] double global_tot_variance() const {
        return global_tot_stats.get_variance(StatsLayout::STATS_CHANNELS);
    }

    /// \brief Calculate the global sample standard deviation of ToT.
    [[nodiscard]] double global_tot_stddev() const {
        return global_tot_stats.get_stddev(StatsLayout::STATS_CHANNELS);
    }

    /// \brief Return the global hit count.
    [[nodiscard]] CountType global_hit_count() const {
        return global_tot_stats.get_count(StatsLayout::STATS_CHANNELS);
    }
};

}  // namespace itksw::pix::ds
