// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include "itksw/pix/ds/HitMap.hpp"
#include "itksw/pix/ds/HitVec.hpp"
#include "itksw/pix/ds/concepts/DataFmt.hpp"
#include "itksw/pix/endec/DecCore.hpp"
#include "itksw/pix/endec/intf/EventCallback.hpp"

namespace itksw::pix::endec {

namespace detail {

/// A fully-decoded event: trigger tag, hit data, and per-event decode errors.
template <ds::concepts::HitContainer THitContainer>
struct EventRecord {
    uint8_t id = 0;
    uint8_t tag = 0;
    THitContainer hits;
    std::vector<intf::EventError> errors;
};

/// Result of a single atomic drain from EventRecordCallback.
/// All three fields are populated together under one lock by
/// EndecDecoderAdapter::drain() — they can never be out of sync.
template <ds::concepts::HitContainer THitContainer>
struct DrainResult {
    std::vector<EventRecord<THitContainer>> records;  ///< fully-decoded events (tag+hits+per-event errors)
    std::vector<intf::EventError> orphan_errors;      ///< errors that arrived outside any event
    std::size_t dropped_count = 0;                    ///< events silently replaced due to buffer overflow
};

/// Callback that accumulates fully-decoded EventRecords.
///
/// Accumulates hit data while preserving the trigger tag and per-event
/// errors alongside hits. Use take_records() to drain.
///
/// Errors arriving outside any event (before evt_init or after evt_done)
/// collect in a separate orphan list via take_orphan_errors().
template <ds::concepts::HitContainer THitContainer>
class EventRecordCallback : public intf::EventCallback {
   public:
    using HitContainer = THitContainer;
    using Record = EventRecord<THitContainer>;
    using Drain = DrainResult<THitContainer>;

    /// Default number of EventRecords buffered before the oldest is dropped.
    static constexpr std::size_t DEFAULT_MAX_PENDING_RECORDS = 16384;

    explicit EventRecordCallback(std::size_t max_pending_records = DEFAULT_MAX_PENDING_RECORDS)
        : max_pending_records_(std::max<std::size_t>(max_pending_records, 1)) {
    }
    ~EventRecordCallback() override = default;

    void evt_init(uint8_t tag) override {
        current_ = Record{};
        current_.tag = tag;
        in_event_ = true;
    }

    void evt_next(uint8_t tag) override {
        current_ = Record{};
        current_.tag = tag;
        // in_event_ stays true
    }

    void evt_done() override {
        push_current();
        in_event_ = false;
    }

    void add_hit(uint16_t col, uint16_t row, uint16_t tot) override {
        // The decoder emits each pixel at most once per event, so the uniqueness scan in set_hit
        // is unnecessary here; append_hit skips it (O(hits) instead of O(hits^2) per event).
        current_.hits.append_hit(col, row, tot);
    }

    void add_hmap(uint8_t, uint8_t, uint16_t, uint64_t) override {
        assert(false);
    }
    void add_qcore(uint8_t, uint8_t, uint64_t) override {
        assert(false);
    }

    intf::ErrorRecoveryStrategy on_error(intf::EventError error, std::optional<ErrorContext>) override {
        if (in_event_) {
            current_.errors.push_back(error);
        } else {
            orphan_errors_.push_back(error);
        }
        return intf::ErrorRecoveryStrategy::CONTINUE_DECODING;
    }

    void clear() {
        current_ = {};
        records_.clear();
        orphan_errors_.clear();
        dropped_count_ = 0;
        in_event_ = false;
    }

    void reserve(size_t num_events) {
        records_.reserve(std::min(num_events, max_pending_records_));
    }

    /// Move all completed EventRecords out (caller holds lock).
    std::vector<Record> take_records() {
        return std::exchange(records_, {});
    }

    /// Move errors that arrived outside any event (caller holds lock).
    std::vector<intf::EventError> take_orphan_errors() {
        return std::exchange(orphan_errors_, {});
    }

    std::size_t take_dropped_count() {
        return std::exchange(dropped_count_, 0);
    }

    bool has_decode_errors() const {
        if (!orphan_errors_.empty()) return true;
        return std::any_of(records_.begin(), records_.end(),
                           [](const Record& record) { return !record.errors.empty(); });
    }

    std::size_t dropped_count() const {
        return dropped_count_;
    }
    std::size_t max_pending_records() const {
        return max_pending_records_;
    }

    /// Take together records, orphan errors and dropped count in one call.
    /// After this returns, the callback is empty and the dropped counter is 0.
    Drain take_all() {
        return {std::exchange(records_, {}), std::exchange(orphan_errors_, {}), std::exchange(dropped_count_, 0)};
    }

    std::unique_ptr<intf::DecCore> make_decoder(intf::Options opt, defs::ChipType type);

    // ---- Legacy accessors (single-threaded use after finalize()) ----
    const std::vector<Record>& get_records() const {
        return records_;
    }
    const std::vector<intf::EventError>& get_orphan_errors() const {
        return orphan_errors_;
    }

   private:
    void push_current() {
        if (records_.size() >= max_pending_records_) {
            records_.erase(records_.begin());
            ++dropped_count_;
        }
        records_.push_back(std::move(current_));
        current_ = {};
    }

    bool in_event_ = false;
    Record current_;
    std::vector<Record> records_;
    std::vector<intf::EventError> orphan_errors_;
    std::size_t dropped_count_ = 0;
    std::size_t max_pending_records_;
};

template <ds::concepts::HitContainer THitContainer>
inline std::unique_ptr<intf::DecCore> EventRecordCallback<THitContainer>::make_decoder(intf::Options opt,
                                                                                       defs::ChipType type) {
    return std::make_unique<DecCore<EventRecordCallback<THitContainer>>>(opt, (*this), DebugEventVoid{}, type);
}

}  // namespace detail

using HitVecRecord = detail::EventRecord<ds::HitVec>;
using HitVecDrainResult = detail::DrainResult<ds::HitVec>;
using HitVecRecordCallback = detail::EventRecordCallback<ds::HitVec>;

using HitMapRecord = detail::EventRecord<ds::HitMap>;
using HitMapDrainResult = detail::DrainResult<ds::HitMap>;
using HitMapRecordCallback = detail::EventRecordCallback<ds::HitMap>;

}  // namespace itksw::pix::endec
