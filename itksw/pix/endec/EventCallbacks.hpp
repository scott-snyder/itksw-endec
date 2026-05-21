#pragma once

#include <cassert>
#include <memory>
#include <utility>

#include "itksw/pix/endec/HitMap.hpp"
#include "itksw/pix/endec/ServiceFrame.hpp"
#include "itksw/pix/endec/intf/EventCallback.hpp"
#include "itksw/pix/endec/intf/options.hpp"
#include "itksw/pix/endec/PrintUtils.hpp"

namespace itksw::pix::endec {

/**
 * @brief A class for distributing event callbacks to multiple callbacks.
 */
class MultiEventCallback : public intf::EventCallback {
public:
    /**
     * @brief Construct a new MultiEventCallback object
     * @param callbacks The callbacks to distribute events to
     */
    explicit MultiEventCallback(std::vector<std::shared_ptr<intf::EventCallback>> callbacks)
        : callbacks_(std::move(callbacks)) {}

    /**
     * @brief Destroy the MultiEventCallback object
     */
    ~MultiEventCallback() override = default;

    /**
     * @brief Add a callback to the list of callbacks
     * @param callback The callback to add
     */
    void add_callback(const std::shared_ptr<intf::EventCallback>& callback) {
        callbacks_.emplace_back(callback);
    }

    void evt_init(uint8_t tag) override {
        for (auto& callback : callbacks_) {
            callback->evt_init(tag);
        }
    }

    void evt_next(uint8_t tag) override {
        for (auto& callback : callbacks_) {
            callback->evt_next(tag);
        }
    }

    void evt_done() override {
        for (auto& callback : callbacks_) {
            callback->evt_done();
        }
    }

    void add_hit(uint16_t col, uint16_t row, uint16_t tot) override {
        for (auto& callback : callbacks_) {
            callback->add_hit(col, row, tot);
        }
    }

    void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) override {
        for (auto& callback : callbacks_) {
            callback->add_hmap(qcol, qrow, hmap, tots);
        }
    }

    void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) override {
        for (auto& callback : callbacks_) {
            callback->add_qcore(qcol, qrow, qtot);
        }
    }

    uint8_t on_error(intf::EventError error) override {
        uint8_t result = 0;
        for (auto& callback : callbacks_) {
            result |= callback->on_error(error);
        }
        return result;
    }

private:
    /**
     * @brief The callbacks to distribute events to
     */
    std::vector<std::shared_ptr<intf::EventCallback>> callbacks_;
};

// TODO: Make like HitVecCallback
/**
 * @brief A callback that writes hits into HitMap(s).
 */
class HitMapCallback : public intf::EventCallback {
public:
    /**
     * @brief Construct a new HitMapCallback object
     * @param map The HitMap to write hits to
     */
    explicit HitMapCallback(std::vector<HitMap>& maps_out) : maps_out_(maps_out), has_errors_(false) {}

    /**
     * @brief Destroy the HitMapCallback object
     */
    ~HitMapCallback() override = default;

    void evt_init(uint8_t tag) override {
        current_.clear();
    }

    void evt_next(uint8_t tag) override {
        current_.clear();
    }

    void evt_done() override {
        maps_out_.push_back(current_);
    }

    inline void add_hit(uint16_t col, uint16_t row, uint16_t tot) override {
        current_(col, row) = tot;
    }

    void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) override {
        assert(false);  // Unimplemented
    }

    void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) override {
        assert(false);  // Unimplemented
    }

    uint8_t on_error(intf::EventError error) override {
        has_errors_ = true;
        std::cerr << "on_error(" << evt_error_to_string(error) << ")" << std::endl;
        return 0;
    }

    bool has_errors() {
        return has_errors_;
    }

private:
    bool has_errors_;
    std::vector<HitMap>& maps_out_;
    HitMap current_;
};

class HitVecCallback : public intf::EventCallback {
public:
    explicit HitVecCallback() {}
    ~HitVecCallback() override = default;

    void evt_init(uint8_t tag) override {
        current_.clear();
    }

    void evt_next(uint8_t tag) override {
        current_.clear();
    }

    void evt_done() override {
        vecs_.push_back(current_);
    }

    inline void add_hit(uint16_t col, uint16_t row, uint16_t tot) override {
        current_.set_hit(col, row, tot);
    }

    void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) override {
        assert(false);  // Unimplemented
    }

    void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) override {
        assert(false);  // Unimplemented
    }

    uint8_t on_error(intf::EventError error) override {
        errs_.push_back(error);
        return 0;
    }

    void clear() {
        vecs_.clear();
        errs_.clear();
    }

    const std::vector<HitVec>& get_hitvecs() {
        return vecs_;
    }

    const std::vector<intf::EventError>& get_errors() {
        return errs_;
    }

private:
    std::vector<HitVec> vecs_;
    std::vector<intf::EventError> errs_;
    HitVec current_;
};

/// A fully-decoded event: trigger tag, hit data, and per-event decode errors.
struct EventRecord {
    uint8_t                       tag    = 0;
    HitVec                        hits;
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

    inline void add_hit(uint16_t col, uint16_t row, uint16_t tot) override {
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


/**
 * @brief A callback that prints the events to the console.
 */
class PrintEventCallback : public intf::EventCallback {
public:
    /**
     * @brief Destroy the PrintEventCallback object
     */
    ~PrintEventCallback() override = default;

    void evt_init(uint8_t tag) override {
        std::cout << "evt_init(" << static_cast<int>(tag) << ")" << std::endl;
    }

    void evt_next(uint8_t tag) override {
        std::cout << "evt_next(" << static_cast<int>(tag) << ")" << std::endl;
    }

    void evt_done() override {
        std::cout << "evt_done()" << std::endl;
    }

    void add_hit(uint16_t col, uint16_t row, uint16_t tot) override {
        std::cout << "add_hit(" << col << "," << row << "," << tot << ")" << std::endl;
    }

    void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) override {
        std::cout << "add_hmap(qcol=" << static_cast<int>(qcol)
                  << ",qrow=" << static_cast<int>(qrow)
                  << ",hmap=" << HexFmt(hmap, 16)
                  << ",tots=" << HexFmt(tots) << ")" << std::endl;
    }

    void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) override {
        std::cout << "add_qcore(qcol=" << static_cast<int>(qcol)
                  << ",qrow=" << static_cast<int>(qrow)
                  << ",qtot=" << HexFmt(qtot) << ")" << std::endl;
    }

    uint8_t on_error(intf::EventError error) override {
        std::cout << "on_error(" << evt_error_to_string(error) << ")" << std::endl;
        return 0;
    }
};

}  // namespace itksw::pix::endec
