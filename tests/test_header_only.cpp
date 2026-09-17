// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#include <iostream>
#include <optional>
#include <vector>

#include "itksw/pix/endec/DataFormat.hpp"
#include "itksw/pix/endec/DecCore.hpp"
#include "itksw/pix/endec/intf/Errors.hpp"

namespace {

using itksw::pix::endec::DataFormat;
using itksw::pix::endec::DecCore;
using itksw::pix::endec::ErrorContext;
using itksw::pix::endec::intf::ErrorRecoveryStrategy;
using itksw::pix::endec::intf::EventError;

class TestEventCallback {
   public:
    ~TestEventCallback() = default;

    static void evt_init(uint8_t tag) {
        std::cout << "evt_init(" << tag << ")" << '\n';
    }

    static void evt_next(uint8_t tag) {
        std::cout << "evt_next(" << tag << ")" << '\n';
    }

    static void evt_done() {
        std::cout << "evt_done()" << '\n';
    }

    static void add_hit(uint16_t col, uint16_t row, uint16_t tot) {
        std::cout << "add_hit(" << col << "," << row << "," << tot << ")" << '\n';
    }

    static void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) {
        std::cout << "add_hmap(qcol=" << qcol << ",qrow=" << qrow << ",hmap=" << hmap << ",tots=" << tots << ")"
                  << '\n';
    }

    static void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) {
        std::cout << "add_qcore(qcol=" << qcol << ",qrow=" << qrow << ",qtot=" << qtot << ")" << '\n';
    }

    static ErrorRecoveryStrategy on_error(EventError error, std::optional<ErrorContext>) {
        std::cout << "on_error(" << static_cast<int>(error.code) << ")" << '\n';
        return ErrorRecoveryStrategy::CONTINUE_DECODING;
    }
};
}  // namespace

int main() {
    DataFormat fmt;
    fmt.options.en_chip_id = false;
    fmt.options.en_eos = true;
    TestEventCallback cb;
    DecCore<TestEventCallback> core(fmt, cb);
    core.initialize();
    std::vector<uint64_t> data = {0x000d1328a3d52911, 0x2ae54a3e22a52c4b, 0x40a6e1455cfd0149, 0x118811551415457f,
                                  0xaaa0000000000000};
    core.decode(data);
    core.finalize();
}
