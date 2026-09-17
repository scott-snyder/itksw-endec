// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <cassert>
#include <vector>

#include "itksw/pix/endec/intf/OutputCallback.hpp"

namespace itksw::pix::endec {

/**
 * @brief A callback that collects output frames into a vector.
 */
class Vec64OutputCallback : public intf::OutputCallback {
   public:
    Vec64OutputCallback() = default;
    ~Vec64OutputCallback() override = default;

    void out_init() override {
    }
    void out_done() override {
    }
    void out_data(uint64_t data) override {
        frames.push_back(data);
    }
    intf::ErrorRecoveryStrategy on_error(intf::OutputError error) override {
        errors.emplace_back(error);
        return intf::ErrorRecoveryStrategy::CONTINUE_DECODING;
    }

    std::vector<uint64_t> frames;
    std::vector<intf::OutputError> errors;
};

}  // namespace itksw::pix::endec
