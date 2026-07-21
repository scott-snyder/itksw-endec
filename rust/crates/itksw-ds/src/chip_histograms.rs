//! Aggregated per-pixel and global histograms. Rust port of
//! `itksw/pix/ds/ChipHistograms.hpp`.

use crate::histogram::{Histogram, HistogramStatsChannels};
use itksw_defs::{N_CCOL, N_COL, N_QROW, N_ROW};

/// How much per-pixel information is stored.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum PixelStorageMode {
    /// Only per-pixel hit counts.
    HitCount,
    /// Hit counts plus ToT sum/sum-of-squares.
    HitCountAndStats,
    /// Hit counts, stats, and the full ToT distribution.
    Full,
}

/// Semantic meaning of one per-pixel histogram channel.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum PixelHistogramValueType {
    /// Hit-count channel.
    HitCount,
    /// ToT-sum channel.
    TotSum,
    /// ToT-squared-sum channel.
    TotsqSum,
    /// Padding for memory alignment.
    Empty,
    /// First ToT-distribution channel.
    TotDistBase,
    /// A ToT-distribution channel.
    TotDist,
}

/// Runtime description of the per-pixel channel assignment.
#[derive(Debug, Clone, Copy)]
pub struct PixelHistogramLayout {
    mode: PixelStorageMode,
    hit_count_channel: Option<usize>,
    tot_sum_channel: Option<usize>,
    totsq_sum_channel: Option<usize>,
    tot_dist_base_channel: Option<usize>,
    next_channel: usize,
}

impl PixelHistogramLayout {
    /// Number of ToT-distribution channels in `Full` mode.
    pub const TOT_DIST_CHANNELS: usize = 16;

    /// Construct the layout for a storage mode.
    #[must_use]
    pub fn new(mode: PixelStorageMode) -> Self {
        let hit_count_channel = Some(0usize);
        let (tot_sum_channel, totsq_sum_channel, mut next_channel);
        if mode != PixelStorageMode::HitCount {
            tot_sum_channel = Some(1);
            totsq_sum_channel = Some(2);
            next_channel = 3;
        } else {
            tot_sum_channel = None;
            totsq_sum_channel = None;
            next_channel = 1;
        }

        let tot_dist_base_channel = if mode == PixelStorageMode::Full {
            let base = next_channel;
            next_channel += Self::TOT_DIST_CHANNELS;
            Some(base)
        } else {
            None
        };

        Self {
            mode,
            hit_count_channel,
            tot_sum_channel,
            totsq_sum_channel,
            tot_dist_base_channel,
            next_channel,
        }
    }

    /// Selected storage mode.
    #[must_use]
    pub fn mode(&self) -> PixelStorageMode {
        self.mode
    }
    /// Whether the hit-count channel is present (always true).
    #[must_use]
    pub fn has_hit_count(&self) -> bool {
        true
    }
    /// Whether per-pixel ToT statistics channels are present.
    #[must_use]
    pub fn has_tot_stats(&self) -> bool {
        self.tot_sum_channel.is_some()
    }
    /// Whether per-pixel ToT distribution channels are present.
    #[must_use]
    pub fn has_tot_dist(&self) -> bool {
        self.tot_dist_base_channel.is_some()
    }
    /// Number of channels allocated per pixel.
    #[must_use]
    pub fn channel_count(&self) -> usize {
        self.next_channel
    }

    /// Per-pixel hit-count channel index.
    #[must_use]
    pub fn hit_count_channel(&self) -> usize {
        self.hit_count_channel.expect("hit count channel always present")
    }
    /// Per-pixel ToT-sum channel index.
    #[must_use]
    pub fn tot_sum_channel(&self) -> usize {
        self.tot_sum_channel.expect("tot stats present")
    }
    /// Per-pixel ToT-squared-sum channel index.
    #[must_use]
    pub fn totsq_sum_channel(&self) -> usize {
        self.totsq_sum_channel.expect("tot stats present")
    }
    /// First per-pixel ToT-distribution channel index.
    #[must_use]
    pub fn tot_dist_base_channel(&self) -> usize {
        self.tot_dist_base_channel.expect("tot dist present")
    }
    /// Per-pixel distribution channel for a given ToT value.
    #[must_use]
    pub fn tot_dist_channel(&self, tot: usize) -> usize {
        self.tot_dist_base_channel() + tot
    }

    /// Semantic channel type for a channel index.
    #[must_use]
    pub fn value_type(&self, channel: usize) -> PixelHistogramValueType {
        debug_assert!(channel < self.channel_count());
        if Some(channel) == self.hit_count_channel {
            return PixelHistogramValueType::HitCount;
        }
        if self.has_tot_stats() && Some(channel) == self.tot_sum_channel {
            return PixelHistogramValueType::TotSum;
        }
        if self.has_tot_stats() && Some(channel) == self.totsq_sum_channel {
            return PixelHistogramValueType::TotsqSum;
        }
        if self.has_tot_dist() && Some(channel) == self.tot_dist_base_channel {
            return PixelHistogramValueType::TotDistBase;
        }
        PixelHistogramValueType::TotDist
    }
}

/// Channel assignment for global ToT statistics.
pub struct TotStatsLayout;

impl TotStatsLayout {
    /// Count channel.
    pub const COUNT_CHANNEL: usize = 0;
    /// Sum channel.
    pub const SUM_CHANNEL: usize = 1;
    /// Sum-of-squares channel.
    pub const SUMSQ_CHANNEL: usize = 2;
    /// Number of channels.
    pub const CHANNEL_COUNT: usize = 3;
    /// The stats-channel triple.
    pub const STATS_CHANNELS: HistogramStatsChannels = HistogramStatsChannels {
        count: Self::COUNT_CHANNEL,
        sum: Self::SUM_CHANNEL,
        sum2: Self::SUMSQ_CHANNEL,
    };
}

/// Aggregated per-pixel and global histograms built from decoded hits.
#[derive(Debug, Clone)]
pub struct ChipHistograms {
    /// Runtime layout of the per-pixel channels.
    pub pixel_layout: PixelHistogramLayout,
    /// Per-pixel histogram storage.
    pub pixel_hists: Histogram,
    /// Global ToT statistics storage.
    pub global_tot_stats: Histogram,
    /// Global ToT distribution.
    pub tot_dist: Histogram,
    /// Event-tag distribution.
    pub tag_dist: Histogram,
    /// Decode error distribution (code x qcol x qrow), with one overflow bin per position axis.
    pub error_dist: Histogram,
    /// Decode error distribution grouped by base tag.
    pub error_per_basetag_dist: Histogram,
    /// Number of observed events.
    pub num_events: u32,
    /// Most recent event tag.
    pub cur_tag: u8,
    /// Optional user-side identifier.
    pub uuid: u64,
}

impl ChipHistograms {
    /// Number of ToT bins.
    pub const TOT_BINS: usize = 16;
    /// Number of tag bins.
    pub const TAG_BINS: usize = 256;
    /// Number of error-code bins (matches `endec::EVENT_ERROR_COUNT`; kept in sync manually
    /// since `ds` sits below `endec` in the layering).
    pub const ERROR_CODE_BINS: usize = 14;
    /// Number of qcol bins in the error distribution (one extra overflow bin).
    pub const ERROR_QCOL_BINS: usize = N_CCOL as usize + 1;
    /// Number of qrow bins in the error distribution (one extra overflow bin).
    pub const ERROR_QROW_BINS: usize = N_QROW as usize + 1;
    /// Overflow bin index on the qcol axis.
    pub const ERROR_QCOL_OVERFLOW_BIN: usize = Self::ERROR_QCOL_BINS - 1;
    /// Overflow bin index on the qrow axis.
    pub const ERROR_QROW_OVERFLOW_BIN: usize = Self::ERROR_QROW_BINS - 1;
    /// Number of base-tag bins.
    pub const BASE_TAG_BINS: usize = 64;

    /// Construct the histogram container for a storage mode.
    #[must_use]
    pub fn new(pixel_mode: PixelStorageMode) -> Self {
        let pixel_layout = PixelHistogramLayout::new(pixel_mode);
        Self {
            pixel_hists: Histogram::new(
                pixel_layout.channel_count(),
                N_COL as usize,
                N_ROW as usize,
                0,
            ),
            pixel_layout,
            global_tot_stats: Histogram::with_channels(TotStatsLayout::CHANNEL_COUNT),
            tot_dist: Histogram::with_channels(Self::TOT_BINS),
            tag_dist: Histogram::with_channels(Self::TAG_BINS),
            error_dist: Histogram::new(
                Self::ERROR_CODE_BINS,
                Self::ERROR_QCOL_BINS,
                Self::ERROR_QROW_BINS,
                0,
            ),
            error_per_basetag_dist: Histogram::with_channels(Self::BASE_TAG_BINS),
            num_events: 0,
            cur_tag: 0,
            uuid: 0,
        }
    }

    /// Reset all stored histograms and counters.
    pub fn reset(&mut self) {
        self.pixel_hists.fill(0);
        self.global_tot_stats.fill(0);
        self.tot_dist.fill(0);
        self.tag_dist.fill(0);
        self.error_dist.fill(0);
        self.error_per_basetag_dist.fill(0);
        self.num_events = 0;
        self.cur_tag = 0;
    }

    /// Merge another set of histograms into this one by summing all bins.
    ///
    /// All per-pixel and global histograms are additive, so a combined result over multiple
    /// decoded shards is the bin-wise sum. This enables a parallel decode-then-reduce: each
    /// worker fills a private `ChipHistograms`, then the parent merges them. Returns `false`
    /// (merging nothing) if any histogram dimension mismatches.
    #[must_use]
    pub fn merge(&mut self, other: &ChipHistograms) -> bool {
        if self.pixel_layout.channel_count() != other.pixel_layout.channel_count() {
            return false;
        }
        let ok = self.pixel_hists.merge(&other.pixel_hists)
            && self.global_tot_stats.merge(&other.global_tot_stats)
            && self.tot_dist.merge(&other.tot_dist)
            && self.tag_dist.merge(&other.tag_dist)
            && self.error_dist.merge(&other.error_dist)
            && self.error_per_basetag_dist.merge(&other.error_per_basetag_dist);
        if !ok {
            return false;
        }
        self.num_events = self.num_events.wrapping_add(other.num_events);
        true
    }

    /// The six additive histograms, in a fixed order, for (de)serialization.
    fn flat_members(&self) -> [&Histogram; 6] {
        [
            &self.pixel_hists,
            &self.global_tot_stats,
            &self.tot_dist,
            &self.tag_dist,
            &self.error_dist,
            &self.error_per_basetag_dist,
        ]
    }

    /// Mutable view of [`flat_members`](Self::flat_members), same fixed order.
    fn flat_members_mut(&mut self) -> [&mut Histogram; 6] {
        [
            &mut self.pixel_hists,
            &mut self.global_tot_stats,
            &mut self.tot_dist,
            &mut self.tag_dist,
            &mut self.error_dist,
            &mut self.error_per_basetag_dist,
        ]
    }

    /// Number of `u32` values needed to serialize all histogram bins.
    ///
    /// This is the flat buffer length for [`flatten_into`](Self::flatten_into) /
    /// [`accumulate_from`](Self::accumulate_from). It excludes the scalar `num_events` (carried
    /// separately). Determined solely by the layout, so all instances with the same
    /// [`PixelStorageMode`] agree.
    #[must_use]
    pub fn flat_size(&self) -> usize {
        self.flat_members().iter().map(|h| h.size()).sum()
    }

    /// Serialize all histogram bins into a flat buffer (for IPC / MPI reduction).
    ///
    /// `out` must have length at least [`flat_size`](Self::flat_size).
    pub fn flatten_into(&self, out: &mut [u32]) {
        let mut off = 0;
        for h in self.flat_members() {
            let v = h.values();
            out[off..off + v.len()].copy_from_slice(v);
            off += v.len();
        }
    }

    /// Add a flat buffer produced by [`flatten_into`](Self::flatten_into) (from another process)
    /// into this one.
    ///
    /// `input` must have length at least [`flat_size`](Self::flat_size) and describe the same
    /// layout as this instance.
    pub fn accumulate_from(&mut self, input: &[u32]) {
        let mut off = 0;
        for h in self.flat_members_mut() {
            let v = h.values_mut();
            for bin in v.iter_mut() {
                *bin = bin.wrapping_add(input[off]);
                off += 1;
            }
        }
    }

    /// Record the start of a new event.
    pub fn record_event(&mut self, tag: u8) {
        self.num_events = self.num_events.wrapping_add(1);
        self.cur_tag = tag;
        self.tag_dist.increment(usize::from(tag), 0, 0, 1);
    }

    /// Record a decoded hit.
    pub fn record_hit(&mut self, col: u16, row: u16, tot: u16) {
        debug_assert!(i32::from(col) < N_COL && i32::from(row) < N_ROW);
        debug_assert!((tot as usize) < Self::TOT_BINS);
        let col = usize::from(col);
        let row = usize::from(row);
        let tot_u = u32::from(tot);

        self.pixel_hists
            .increment(self.pixel_layout.hit_count_channel(), col, row, 1);
        if self.pixel_layout.has_tot_stats() {
            self.pixel_hists
                .increment(self.pixel_layout.tot_sum_channel(), col, row, tot_u);
            self.pixel_hists
                .increment(self.pixel_layout.totsq_sum_channel(), col, row, tot_u * tot_u);
        }
        if self.pixel_layout.has_tot_dist() {
            self.pixel_hists
                .increment(self.pixel_layout.tot_dist_channel(usize::from(tot)), col, row, 1);
        }

        self.global_tot_stats
            .increment(TotStatsLayout::COUNT_CHANNEL, 0, 0, 1);
        self.global_tot_stats
            .increment(TotStatsLayout::SUM_CHANNEL, 0, 0, tot_u);
        self.global_tot_stats
            .increment(TotStatsLayout::SUMSQ_CHANNEL, 0, 0, tot_u * tot_u);
        self.tot_dist.increment(usize::from(tot), 0, 0, 1);
    }

    /// Record a decode error at the given quarter-core position.
    pub fn record_error(&mut self, error_code: usize, qcol: usize, qrow: usize) {
        debug_assert!(error_code < Self::ERROR_CODE_BINS);
        let qcol_bin = if qcol < N_CCOL as usize {
            qcol
        } else {
            Self::ERROR_QCOL_OVERFLOW_BIN
        };
        let qrow_bin = if qrow < N_QROW as usize {
            qrow
        } else {
            Self::ERROR_QROW_OVERFLOW_BIN
        };
        self.error_dist.increment(error_code, qcol_bin, qrow_bin, 1);
        self.error_per_basetag_dist
            .increment(usize::from(self.cur_tag >> 2), 0, 0, 1);
    }

    /// Whether per-pixel ToT statistics are stored.
    #[must_use]
    pub fn has_pixel_tot_stats(&self) -> bool {
        self.pixel_layout.has_tot_stats()
    }
    /// Whether per-pixel ToT distributions are stored.
    #[must_use]
    pub fn has_pixel_tot_dist(&self) -> bool {
        self.pixel_layout.has_tot_dist()
    }

    fn pixel_stats(&self) -> HistogramStatsChannels {
        HistogramStatsChannels {
            count: self.pixel_layout.hit_count_channel(),
            sum: self.pixel_layout.tot_sum_channel(),
            sum2: self.pixel_layout.totsq_sum_channel(),
        }
    }

    /// Per-pixel mean ToT.
    #[must_use]
    pub fn pixel_tot_mean(&self, col: u16, row: u16) -> f64 {
        self.pixel_hists
            .get_mean(self.pixel_stats(), usize::from(col), usize::from(row))
    }
    /// Per-pixel sample variance of ToT.
    #[must_use]
    pub fn pixel_tot_variance(&self, col: u16, row: u16) -> f64 {
        self.pixel_hists
            .get_variance(self.pixel_stats(), usize::from(col), usize::from(row))
    }
    /// Per-pixel sample standard deviation of ToT.
    #[must_use]
    pub fn pixel_tot_stddev(&self, col: u16, row: u16) -> f64 {
        self.pixel_hists
            .get_stddev(self.pixel_stats(), usize::from(col), usize::from(row))
    }
    /// Per-pixel hit count.
    #[must_use]
    pub fn pixel_hit_count(&self, col: u16, row: u16) -> u32 {
        self.pixel_hists.get(
            self.pixel_layout.hit_count_channel(),
            usize::from(col),
            usize::from(row),
        )
    }

    /// Global mean ToT.
    #[must_use]
    pub fn global_tot_mean(&self) -> f64 {
        self.global_tot_stats.get_mean(TotStatsLayout::STATS_CHANNELS, 0, 0)
    }
    /// Global sample variance of ToT.
    #[must_use]
    pub fn global_tot_variance(&self) -> f64 {
        self.global_tot_stats
            .get_variance(TotStatsLayout::STATS_CHANNELS, 0, 0)
    }
    /// Global sample standard deviation of ToT.
    #[must_use]
    pub fn global_tot_stddev(&self) -> f64 {
        self.global_tot_stats
            .get_stddev(TotStatsLayout::STATS_CHANNELS, 0, 0)
    }
    /// Global hit count.
    #[must_use]
    pub fn global_hit_count(&self) -> u32 {
        self.global_tot_stats
            .get_count(TotStatsLayout::STATS_CHANNELS, 0, 0)
    }
}

impl Default for ChipHistograms {
    fn default() -> Self {
        Self::new(PixelStorageMode::Full)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn record_hit_updates_counts() {
        let mut h = ChipHistograms::new(PixelStorageMode::HitCountAndStats);
        h.record_event(12);
        h.record_hit(3, 4, 5);
        h.record_hit(3, 4, 7);
        assert_eq!(h.num_events, 1);
        assert_eq!(h.pixel_hit_count(3, 4), 2);
        assert!((h.pixel_tot_mean(3, 4) - 6.0).abs() < 1e-12);
        assert_eq!(h.global_hit_count(), 2);
    }

    #[test]
    fn error_recording() {
        let mut h = ChipHistograms::new(PixelStorageMode::Full);
        h.record_event(0xff);
        h.record_error(4, 3, 7);
        assert_eq!(h.error_dist.get(4, 3, 7), 1);
        assert_eq!(h.error_per_basetag_dist.get(0xff >> 2, 0, 0), 1);
    }

    #[test]
    fn flatten_accumulate_matches_merge() {
        // Two independently-filled histograms; accumulating one's flat buffer into the other
        // must equal an in-process merge, bin for bin.
        let mut a = ChipHistograms::new(PixelStorageMode::HitCountAndStats);
        a.record_event(10);
        a.record_hit(3, 4, 5);
        a.record_hit(7, 2, 9);
        a.record_error(4, 3, 7);

        let mut b = ChipHistograms::new(PixelStorageMode::HitCountAndStats);
        b.record_event(12);
        b.record_hit(3, 4, 6);
        b.record_error(2, 1, 1);

        // Reference path: in-process merge of b into a copy of a.
        let mut merged = a.clone();
        assert!(merged.merge(&b));

        // IPC path: flatten b, accumulate into a copy of a.
        assert_eq!(a.flat_size(), b.flat_size());
        let mut buf = vec![0u32; b.flat_size()];
        b.flatten_into(&mut buf);
        let mut acc = a.clone();
        acc.accumulate_from(&buf);

        // num_events is carried separately, so replicate the merge's scalar sum for comparison.
        acc.num_events = acc.num_events.wrapping_add(b.num_events);

        assert_eq!(acc.pixel_hists.values(), merged.pixel_hists.values());
        assert_eq!(acc.global_tot_stats.values(), merged.global_tot_stats.values());
        assert_eq!(acc.tot_dist.values(), merged.tot_dist.values());
        assert_eq!(acc.tag_dist.values(), merged.tag_dist.values());
        assert_eq!(acc.error_dist.values(), merged.error_dist.values());
        assert_eq!(
            acc.error_per_basetag_dist.values(),
            merged.error_per_basetag_dist.values()
        );
        assert_eq!(acc.num_events, merged.num_events);
    }
}
