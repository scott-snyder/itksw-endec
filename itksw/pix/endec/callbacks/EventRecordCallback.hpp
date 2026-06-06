#pragma once

#include <vector>
#include <cstdint>
#include <utility>

#include "itksw/pix/ds/HitVec.hpp"
#include "itksw/pix/endec/DecCore.hpp"
#include "itksw/pix/endec/intf/EventCallback.hpp"

namespace itksw::pix::endec {

/// A fully-decoded event: trigger tag, hit data, and per-event decode errors.
struct EventRecord {
    uint8_t                       tag    = 0;
    ds::HitVec                    hits;
    std::vector<intf::EventError> errors;
};

/// Result of a single atomic drain from EventRecordCallback.
/// All three fields are populated together under one lock by
/// EndecDecoderAdapter::drain() — they can never be out of sync.
struct DrainResult {
    std::vector<EventRecord>      records;       ///< fully-decoded events (tag+hits+per-event errors)
    std::vector<intf::EventError> orphan_errors; ///< errors that arrived outside any event
    std::size_t                   dropped_count = 0; ///< events silently replaced due to buffer overflow
};

/// Callback that accumulates fully-decoded EventRecords.
///
/// Mirror of HitVecCallback but preserves the trigger tag and per-event
/// errors alongside hits.  Use take_records() to drain.
///
/// Errors arriving outside any event (before evt_init or after evt_done)
/// collect in a separate orphan list via take_orphan_errors().
class EventRecordCallback : public intf::EventCallback {
public:
    /// Maximum number of EventRecords buffered before the oldest is dropped.
    static constexpr std::size_t kMaxPendingRecords = 16384;

    EventRecordCallback() = default;
    ~EventRecordCallback() override = default;

    void evt_init(uint8_t tag) override {
        current_ = EventRecord{};
        current_.tag = tag;
        in_event_ = true;
    }

    void evt_next(uint8_t tag) override {
        current_ = EventRecord{};
        current_.tag = tag;
        // in_event_ stays true
    }

    void evt_done() override {
        push_current();
        in_event_ = false;
    }

    void add_hit(uint16_t col, uint16_t row, uint16_t tot) override {
        current_.hits.set_hit(col, row, tot);
    }

    void add_hmap(uint8_t, uint8_t, uint16_t, uint64_t) override { assert(false); }
    void add_qcore(uint8_t, uint8_t, uint64_t) override           { assert(false); }

    uint8_t on_error(intf::EventError error) override {
        if (in_event_) {
            current_.errors.push_back(error);
        } else {
            orphan_errors_.push_back(error);
        }
        return 0;
    }

    void clear() {
        current_      = {};
        records_.clear();
        orphan_errors_.clear();
        dropped_count_ = 0;
        in_event_      = false;
    }

    void reserve(size_t num_events) {
        records_.reserve(std::min(num_events, kMaxPendingRecords));
    }

    /// Move all completed EventRecords out (caller holds lock).
    std::vector<EventRecord> take_records() {
        return std::exchange(records_, {});
    }

    /// Move errors that arrived outside any event (caller holds lock).
    std::vector<intf::EventError> take_orphan_errors() {
        return std::exchange(orphan_errors_, {});
    }

    std::size_t take_dropped_count() {
        return std::exchange(dropped_count_, 0);
    }

    std::size_t dropped_count() const { return dropped_count_; }

    /// Take together records, orphan errors and dropped count in one call.
    /// After this returns, the callback is empty and the dropped counter is 0.
    DrainResult take_all() {
        return {
            std::exchange(records_,       {}),
            std::exchange(orphan_errors_, {}),
            std::exchange(dropped_count_, 0)
        };
    }

    std::unique_ptr<intf::DecCore> make_decoder(intf::Options opt, defs::ChipType type);

    // ---- Legacy accessors (single-threaded use after finalize()) ----
    const std::vector<EventRecord>&      get_records()       { return records_; }
    const std::vector<intf::EventError>& get_orphan_errors() { return orphan_errors_; }

private:
    void push_current() {
        if (records_.size() >= kMaxPendingRecords) {
            records_.erase(records_.begin());
            ++dropped_count_;
        }
        records_.push_back(std::move(current_));
        current_ = {};
    }

    bool                          in_event_     = false;
    EventRecord                   current_;
    std::vector<EventRecord>      records_;
    std::vector<intf::EventError> orphan_errors_;
    std::size_t                   dropped_count_ = 0;
};

inline std::unique_ptr<intf::DecCore> EventRecordCallback::make_decoder(intf::Options opt, defs::ChipType type) {
    return std::make_unique<DecCore<EventRecordCallback>>(opt, (*this), DebugEventVoid{}, type);
}

}
