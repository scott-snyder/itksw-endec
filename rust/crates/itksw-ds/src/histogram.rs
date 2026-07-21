//! Multi-channel histogram with derived statistics. Rust port of
//! `itksw/pix/ds/Histogram.hpp` (the `detail::Histogram<uint32_t>` alias `Histogram`).

/// Channel assignment for derived statistics within a histogram cell.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct HistogramStatsChannels {
    /// Channel holding the sample count.
    pub count: usize,
    /// Channel holding the sum of values.
    pub sum: usize,
    /// Channel holding the sum of squared values.
    pub sum2: usize,
}

/// A flat `channels × columns × rows` histogram of `u32` counters.
///
/// Storage layout matches the C++ `flat_index`: `((row * columns) + column) * channels + channel`.
#[derive(Debug, Clone, PartialEq, Eq, Default)]
pub struct Histogram {
    columns: usize,
    rows: usize,
    channels: usize,
    values: Vec<u32>,
}

impl Histogram {
    /// Construct a histogram with the given geometry, filled with `init`.
    #[must_use]
    pub fn new(channels: usize, columns: usize, rows: usize, init: u32) -> Self {
        Self {
            columns,
            rows,
            channels,
            values: vec![init; columns * rows * channels],
        }
    }

    /// Construct a 1×1 histogram with `channels` channels (C++ single-arg constructor).
    #[must_use]
    pub fn with_channels(channels: usize) -> Self {
        Self::new(channels, 1, 1, 0)
    }

    /// Number of columns.
    #[must_use]
    pub fn columns(&self) -> usize {
        self.columns
    }
    /// Number of rows.
    #[must_use]
    pub fn rows(&self) -> usize {
        self.rows
    }
    /// Number of channels per cell.
    #[must_use]
    pub fn channels(&self) -> usize {
        self.channels
    }
    /// Total number of stored values.
    #[must_use]
    pub fn size(&self) -> usize {
        self.values.len()
    }
    /// Whether storage is empty.
    #[must_use]
    pub fn is_empty(&self) -> bool {
        self.values.is_empty()
    }

    #[inline]
    fn flat_index(&self, channel: usize, column: usize, row: usize) -> usize {
        debug_assert!(column < self.columns && row < self.rows && channel < self.channels);
        (((row * self.columns) + column) * self.channels) + channel
    }

    /// Read one value (no bounds check beyond debug assertions).
    #[inline]
    #[must_use]
    pub fn get(&self, channel: usize, column: usize, row: usize) -> u32 {
        self.values[self.flat_index(channel, column, row)]
    }

    /// Write one value.
    #[inline]
    pub fn set(&mut self, channel: usize, column: usize, row: usize, value: u32) {
        let i = self.flat_index(channel, column, row);
        self.values[i] = value;
    }

    /// Resize and reinitialize.
    pub fn resize(&mut self, channels: usize, columns: usize, rows: usize, init: u32) {
        self.columns = columns;
        self.rows = rows;
        self.channels = channels;
        self.values = vec![init; columns * rows * channels];
    }

    /// Clear storage and reset geometry to zero.
    pub fn clear(&mut self) {
        self.columns = 0;
        self.rows = 0;
        self.channels = 0;
        self.values.clear();
    }

    /// Fill every value with `value`.
    pub fn fill(&mut self, value: u32) {
        self.values.fill(value);
    }

    /// Increment one value by `delta` (wrapping like the C++ `+=` on `uint32_t`).
    pub fn increment(&mut self, channel: usize, column: usize, row: usize, delta: u32) {
        let i = self.flat_index(channel, column, row);
        self.values[i] = self.values[i].wrapping_add(delta);
    }

    /// Whether dimensions match another histogram.
    #[must_use]
    pub fn same_dimensions(&self, other: &Histogram) -> bool {
        self.columns == other.columns && self.rows == other.rows && self.channels == other.channels
    }

    /// Add another histogram's counts into this one. Returns false (no-op) on mismatch.
    pub fn merge(&mut self, other: &Histogram) -> bool {
        if !self.same_dimensions(other) {
            return false;
        }
        for col in 0..self.columns {
            for row in 0..self.rows {
                for ch in 0..self.channels {
                    self.increment(ch, col, row, other.get(ch, col, row));
                }
            }
        }
        true
    }

    /// Stored count for a stats view.
    #[must_use]
    pub fn get_count(&self, stats: HistogramStatsChannels, column: usize, row: usize) -> u32 {
        self.get(stats.count, column, row)
    }

    /// Mean, or 0.0 when the count is zero.
    #[must_use]
    pub fn get_mean(&self, stats: HistogramStatsChannels, column: usize, row: usize) -> f64 {
        let count = self.get_count(stats, column, row);
        if count == 0 {
            return 0.0;
        }
        f64::from(self.get(stats.sum, column, row)) / f64::from(count)
    }

    /// Sample (Bessel-corrected) variance; NaN for zero count, 0.0 for a single sample.
    #[must_use]
    pub fn get_variance(&self, stats: HistogramStatsChannels, column: usize, row: usize) -> f64 {
        let count = self.get_count(stats, column, row);
        if count == 0 {
            return f64::NAN;
        }
        if count == 1 {
            return 0.0;
        }
        let x_sum = f64::from(self.get(stats.sum, column, row));
        let x2_sum = f64::from(self.get(stats.sum2, column, row));
        let count_d = f64::from(count);
        (x2_sum - (x_sum * x_sum) / count_d) / (count_d - 1.0)
    }

    /// Sample standard deviation.
    #[must_use]
    pub fn get_stddev(&self, stats: HistogramStatsChannels, column: usize, row: usize) -> f64 {
        self.get_variance(stats, column, row).sqrt()
    }

    /// Underlying flat storage (immutable).
    #[must_use]
    pub fn values(&self) -> &[u32] {
        &self.values
    }

    /// Underlying flat storage (mutable).
    pub fn values_mut(&mut self) -> &mut [u32] {
        &mut self.values
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn increment_and_stats() {
        let mut h = Histogram::new(3, 1, 1, 0);
        let stats = HistogramStatsChannels { count: 0, sum: 1, sum2: 2 };
        // Record values 2 and 4.
        for v in [2u32, 4u32] {
            h.increment(0, 0, 0, 1);
            h.increment(1, 0, 0, v);
            h.increment(2, 0, 0, v * v);
        }
        assert_eq!(h.get_count(stats, 0, 0), 2);
        assert!((h.get_mean(stats, 0, 0) - 3.0).abs() < 1e-12);
        assert!((h.get_variance(stats, 0, 0) - 2.0).abs() < 1e-12);
    }

    #[test]
    fn variance_edge_cases() {
        let h = Histogram::new(3, 1, 1, 0);
        let stats = HistogramStatsChannels { count: 0, sum: 1, sum2: 2 };
        assert!(h.get_variance(stats, 0, 0).is_nan());
    }
}
