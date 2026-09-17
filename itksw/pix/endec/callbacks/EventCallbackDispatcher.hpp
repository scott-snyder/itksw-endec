// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include "itksw/pix/endec/intf/EventCallback.hpp"

namespace itksw::pix::endec {

/**
 * @brief A class for distributing event callbacks to multiple callbacks.
 */
class EventCallbackDispatcher : public intf::EventCallback {
   public:
    /**
     * @brief Construct a new MultiEventCallback object
     * @param callbacks The callbacks to distribute events to
     */
    explicit EventCallbackDispatcher(std::vector<std::shared_ptr<intf::EventCallback>> callbacks)
        : callbacks_(std::move(callbacks)) {
    }

    /**
     * @brief Destroy the MultiEventCallback object
     */
    ~EventCallbackDispatcher() override = default;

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

    intf::ErrorRecoveryStrategy on_error(intf::EventError error, std::optional<ErrorContext> context) override {
        auto result = intf::ErrorRecoveryStrategy::CONTINUE_DECODING;
        for (auto& callback : callbacks_) {
            if (callback->on_error(error, context) == intf::ErrorRecoveryStrategy::DROP_EVENT) {
                result = intf::ErrorRecoveryStrategy::DROP_EVENT;
            }
        }
        return result;
    }

   private:
    /**
     * @brief The callbacks to distribute events to
     */
    std::vector<std::shared_ptr<intf::EventCallback>> callbacks_;
};

}  // namespace itksw::pix::endec
