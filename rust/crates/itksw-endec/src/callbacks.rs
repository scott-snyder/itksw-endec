//! Concrete decode-side callbacks. Rust port of `endec/callbacks/EventRecordCallback.hpp`
//! and `HistogramCallback.hpp`.

use crate::callbacks_traits::EventCallback;
use crate::errors::{ErrorAction, ErrorContext, EventError};
use itksw_ds::{ChipHistograms, HitContainer, PixelStorageMode};

/// A fully-decoded event: trigger tag, hit data, and per-event decode errors.
#[derive(Debug, Clone, Default)]
pub struct EventRecord<T: HitContainer> {
    /// Chip ID (unused by the decoder; kept for parity, default 0).
    pub id: u8,
    /// Trigger tag.
    pub tag: u8,
    /// Decoded hits.
    pub hits: T,
    /// Per-event decode errors.
    pub errors: Vec<EventError>,
}

/// Result of a single atomic drain from [`EventRecordCallback`].
#[derive(Debug, Clone, Default)]
pub struct DrainResult<T: HitContainer> {
    /// Fully-decoded events.
    pub records: Vec<EventRecord<T>>,
    /// Errors that arrived outside any event.
    pub orphan_errors: Vec<EventError>,
    /// Events silently dropped due to buffer overflow.
    pub dropped_count: usize,
}

/// Accumulates fully-decoded [`EventRecord`]s, bounding the pending buffer.
pub struct EventRecordCallback<T: HitContainer> {
    in_event: bool,
    current: EventRecord<T>,
    records: Vec<EventRecord<T>>,
    orphan_errors: Vec<EventError>,
    dropped_count: usize,
    max_pending_records: usize,
}

impl<T: HitContainer> EventRecordCallback<T> {
    /// Default pending-record capacity before the oldest is dropped.
    pub const DEFAULT_MAX_PENDING_RECORDS: usize = 16384;

    /// Construct with the default capacity.
    #[must_use]
    pub fn new() -> Self {
        Self::with_capacity(Self::DEFAULT_MAX_PENDING_RECORDS)
    }

    /// Construct with a specific pending-record capacity (clamped to at least 1).
    #[must_use]
    pub fn with_capacity(max_pending_records: usize) -> Self {
        Self {
            in_event: false,
            current: EventRecord::default(),
            records: Vec::new(),
            orphan_errors: Vec::new(),
            dropped_count: 0,
            max_pending_records: max_pending_records.max(1),
        }
    }

    /// Reset all accumulated state.
    pub fn clear(&mut self) {
        self.current = EventRecord::default();
        self.records.clear();
        self.orphan_errors.clear();
        self.dropped_count = 0;
        self.in_event = false;
    }

    /// Reserve capacity for pending records.
    pub fn reserve(&mut self, num_events: usize) {
        self.records.reserve(num_events.min(self.max_pending_records));
    }

    /// Move out all completed records.
    pub fn take_records(&mut self) -> Vec<EventRecord<T>> {
        std::mem::take(&mut self.records)
    }

    /// Move out orphan errors.
    pub fn take_orphan_errors(&mut self) -> Vec<EventError> {
        std::mem::take(&mut self.orphan_errors)
    }

    /// Move out and reset the dropped count.
    pub fn take_dropped_count(&mut self) -> usize {
        std::mem::replace(&mut self.dropped_count, 0)
    }

    /// Whether any decode errors were seen.
    #[must_use]
    pub fn has_decode_errors(&self) -> bool {
        !self.orphan_errors.is_empty() || self.records.iter().any(|r| !r.errors.is_empty())
    }

    /// Current dropped count.
    #[must_use]
    pub fn dropped_count(&self) -> usize {
        self.dropped_count
    }

    /// Configured pending-record capacity.
    #[must_use]
    pub fn max_pending_records(&self) -> usize {
        self.max_pending_records
    }

    /// Drain records, orphan errors, and dropped count together.
    pub fn take_all(&mut self) -> DrainResult<T> {
        DrainResult {
            records: std::mem::take(&mut self.records),
            orphan_errors: std::mem::take(&mut self.orphan_errors),
            dropped_count: std::mem::replace(&mut self.dropped_count, 0),
        }
    }

    /// Immutable access to the accumulated records (legacy single-threaded accessor).
    #[must_use]
    pub fn records(&self) -> &[EventRecord<T>] {
        &self.records
    }

    /// Immutable access to orphan errors.
    #[must_use]
    pub fn orphan_errors(&self) -> &[EventError] {
        &self.orphan_errors
    }

    fn push_current(&mut self) {
        if self.records.len() >= self.max_pending_records {
            self.records.remove(0);
            self.dropped_count += 1;
        }
        self.records.push(std::mem::take(&mut self.current));
    }
}

impl<T: HitContainer> Default for EventRecordCallback<T> {
    fn default() -> Self {
        Self::new()
    }
}

impl<T: HitContainer> EventCallback for EventRecordCallback<T> {
    fn evt_init(&mut self, tag: u8) {
        self.current = EventRecord::default();
        self.current.tag = tag;
        self.in_event = true;
    }

    fn evt_next(&mut self, tag: u8) {
        self.current = EventRecord::default();
        self.current.tag = tag;
        // in_event stays true
    }

    fn evt_done(&mut self) {
        self.push_current();
        self.in_event = false;
    }

    fn add_hit(&mut self, col: u16, row: u16, tot: u16) {
        // The decoder emits each pixel at most once per event, so the uniqueness scan in set_hit
        // is unnecessary here; append_hit skips it (O(hits) instead of O(hits^2) per event).
        self.current.hits.append_hit(col, row, tot);
    }

    fn add_hmap(&mut self, _qcol: u8, _qrow: u8, _hmap: u16, _tots: u64) {
        debug_assert!(false, "EventRecordCallback only supports per-hit decoding");
    }

    fn add_qcore(&mut self, _qcol: u8, _qrow: u8, _qtot: u64) {
        debug_assert!(false, "EventRecordCallback only supports per-hit decoding");
    }

    fn on_error(&mut self, error: EventError, _context: Option<ErrorContext<'_>>) -> ErrorAction {
        if self.in_event {
            self.current.errors.push(error);
        } else {
            self.orphan_errors.push(error);
        }
        ErrorAction::Continue
    }
}

/// Decoder callback that accumulates decoded hits into a [`ChipHistograms`].
pub struct HistogramCallback {
    /// The owned histogram storage.
    pub histograms: ChipHistograms,
}

impl HistogramCallback {
    /// Construct with the given per-pixel storage mode.
    #[must_use]
    pub fn new(pixel_mode: PixelStorageMode) -> Self {
        Self {
            histograms: ChipHistograms::new(pixel_mode),
        }
    }
}

impl Default for HistogramCallback {
    fn default() -> Self {
        Self::new(PixelStorageMode::Full)
    }
}

impl EventCallback for HistogramCallback {
    fn evt_init(&mut self, tag: u8) {
        self.histograms.record_event(tag);
    }
    fn evt_next(&mut self, tag: u8) {
        self.histograms.record_event(tag);
    }
    fn evt_done(&mut self) {}
    fn add_hit(&mut self, col: u16, row: u16, tot: u16) {
        self.histograms.record_hit(col, row, tot);
    }
    fn add_hmap(&mut self, _qcol: u8, _qrow: u8, _hmap: u16, _tots: u64) {}
    fn add_qcore(&mut self, _qcol: u8, _qrow: u8, _qtot: u64) {}
    fn on_error(&mut self, error: EventError, _context: Option<ErrorContext<'_>>) -> ErrorAction {
        self.histograms
            .record_error(error.code.as_usize(), usize::from(error.qcol), usize::from(error.qrow));
        ErrorAction::Continue
    }
}

/// Type alias matching the C++ `HitVecRecordCallback`.
pub type HitVecRecordCallback = EventRecordCallback<itksw_ds::HitVec>;
/// Type alias matching the C++ `HitMapRecordCallback`.
pub type HitMapRecordCallback = EventRecordCallback<itksw_ds::HitMap>;
