// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <cstddef>
#include <iostream>
#include <optional>
#include <sstream>
#include <stdexcept>

#include "itksw/pix/endec/intf/EventCallback.hpp"

namespace itksw::pix::endec {

/**
 * @brief A callback that discards everything but errors
 *
 * Primarily intended for performance measurement.
 * Throws on error.
 */
struct NoopEventCallback : public intf::EventCallback {
    ~NoopEventCallback() override = default;

    void evt_init([[maybe_unused]] uint8_t tag) override {
    }

    void evt_next([[maybe_unused]] uint8_t tag) override {
    }

    void evt_done() override {
        nb_events_ += 1;
    }

    void add_hit([[maybe_unused]] uint16_t col, [[maybe_unused]] uint16_t row, [[maybe_unused]] uint16_t tot) override {
        nb_hits_ += 1;
    }

    void add_hmap([[maybe_unused]] uint8_t qcol, [[maybe_unused]] uint8_t qrow, [[maybe_unused]] uint16_t hmap,
                  [[maybe_unused]] uint64_t tots) override {
        nb_hmaps_ += 1;
    }

    void add_qcore([[maybe_unused]] uint8_t qcol, [[maybe_unused]] uint8_t qrow,
                   [[maybe_unused]] uint64_t qtot) override {
        nb_qcores_ += 1;
    }

    intf::ErrorRecoveryStrategy on_error(intf::EventError error, std::optional<ErrorContext>) override {
        std::cout << "error, current state: "
                  << "events: " << nb_events_ << ", "
                  << "hits: " << nb_hits_ << ", "
                  << "hmaps: " << nb_hmaps_ << ", "
                  << "qcores: " << nb_qcores_ << "\n";
        std::ostringstream oss;
        oss << "decodering error: " << error.to_string();
        throw std::runtime_error(oss.str());
    }

    size_t nb_events_{0};
    size_t nb_hits_{0};
    size_t nb_hmaps_{0};
    size_t nb_qcores_{0};

    void clear() {
        nb_events_ = 0;
        nb_hits_ = 0;
        nb_hmaps_ = 0;
        nb_qcores_ = 0;
    }
};

}  // namespace itksw::pix::endec
