// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <cassert>
#include <iostream>

#include "itksw/pix/defs/PrintUtils.hpp"
#include "itksw/pix/endec/intf/OutputCallback.hpp"

namespace itksw::pix::endec {

/**
 * @brief A callback that prints the output to the console.
 */
class PrintOutputCallback : public intf::OutputCallback {
   public:
    /**
     * @brief Construct a new PrintOutputCallback object
     * @param data_only If true, the output will only contain the data, not the init/done messages
     */
    explicit PrintOutputCallback(bool data_only = false) : data_only_(data_only) {
    }

    /**
     * @brief Destroy the PrintOutputCallback object
     */
    ~PrintOutputCallback() override = default;

    void out_init() override {
        if (!data_only_) {
            std::cout << "out_init()" << '\n';
        }
    }

    void out_done() override {
        if (!data_only_) {
            std::cout << "out_done()" << '\n';
        }
    }

    void out_data(uint64_t data) override {
        if (data_only_) {
            std::cout << defs::HexFmt(data) << '\n';
        } else {
            std::cout << "out_data(" << defs::HexFmt(data) << ")" << '\n';
        }
    }

    intf::ErrorRecoveryStrategy on_error(intf::OutputError error) override {
        std::cerr << "on_error(" << error.to_string() << ")" << '\n';
        return intf::ErrorRecoveryStrategy::CONTINUE_DECODING;
    }

   private:
    bool data_only_;
};

}  // namespace itksw::pix::endec
