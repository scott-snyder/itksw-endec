// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <cassert>
#include <memory>
#include <utility>
#include <vector>

#include "itksw/pix/endec/intf/OutputCallback.hpp"

namespace itksw::pix::endec {

/**
 * @brief A callback that writes output to multiple other callbacks.
 */
class OutputCallbackDispatcher : public intf::OutputCallback {
   public:
    /**
     * @brief Construct a new MultiOutputCallback object
     * @param callbacks The callbacks to distribute output to
     */
    explicit OutputCallbackDispatcher(std::vector<std::shared_ptr<intf::OutputCallback>> callbacks)
        : callbacks_(std::move(callbacks)) {
    }

    /**
     * @brief Destroy the MultiOutputCallback object
     */
    ~OutputCallbackDispatcher() override = default;

    /**
     * @brief Add a callback to the list of callbacks
     * @param callback The callback to add
     */
    void add_callback(std::shared_ptr<intf::OutputCallback> callback) {
        callbacks_.push_back(std::move(callback));
    }

    void out_init() override {
        for (auto& callback : callbacks_) {
            callback->out_init();
        }
    }

    void out_done() override {
        for (auto& callback : callbacks_) {
            callback->out_done();
        }
    }

    void out_data(uint64_t data) override {
        for (auto& callback : callbacks_) {
            callback->out_data(data);
        }
    }

    intf::ErrorRecoveryStrategy on_error(intf::OutputError error) override {
        auto result = intf::ErrorRecoveryStrategy::CONTINUE_DECODING;
        for (auto& callback : callbacks_) {
            if (callback->on_error(error) == intf::ErrorRecoveryStrategy::DROP_EVENT) {
                result = intf::ErrorRecoveryStrategy::DROP_EVENT;
            }
        }
        return result;
    }

   private:
    std::vector<std::shared_ptr<intf::OutputCallback>> callbacks_;
};

}  // namespace itksw::pix::endec
