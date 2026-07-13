#pragma once

#include <cassert>
#include <memory>
#include <vector>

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
        std::cout << "stream_init()" << std::endl;
    }
    void stream_done() override {
        std::cout << "stream_done()" << std::endl;
    }
    void stream_bits(uint64_t data, uint8_t num) override {
        std::cout << "out_data(" << defs::HexFmt(data) << ", " << num << ")" << std::endl;
    }
    intf::ErrorRecoveryStrategy on_error(intf::OutputError error) override {
        std::cout << "on_error(" << error.to_string() << ")" << std::endl;
        return intf::ErrorRecoveryStrategy::ContinueDecoding;
    }
};

}  // namespace itksw::pix::endec
