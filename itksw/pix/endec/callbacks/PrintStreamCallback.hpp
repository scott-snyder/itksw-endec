// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <cassert>
#include <iostream>

#include "itksw/pix/defs/PrintUtils.hpp"
#include "itksw/pix/endec/intf/OutputCallback.hpp"

namespace itksw::pix::endec {

/**
 * @brief A callback that prints the stream data to the console.
 */
class PrintStreamCallback : public intf::StreamCallback {
   public:
    PrintStreamCallback() = default;
    ~PrintStreamCallback() override = default;

    void stream_init() override {
        std::cout << "stream_init()" << '\n';
    }
    void stream_done() override {
        std::cout << "stream_done()" << '\n';
    }
    void stream_bits(uint64_t data, uint8_t num) override {
        std::cout << "out_data(" << defs::HexFmt(data) << ", " << num << ")" << '\n';
    }
    intf::ErrorRecoveryStrategy on_error(intf::OutputError error) override {
        std::cout << "on_error(" << error.to_string() << ")" << '\n';
        return intf::ErrorRecoveryStrategy::CONTINUE_DECODING;
    }
};

}  // namespace itksw::pix::endec
