#pragma once

#include <cassert>
#include <memory>
#include <vector>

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
            std::cout << "out_init()" << std::endl;
        }
    }

    void out_done() override {
        if (!data_only_) {
            std::cout << "out_done()" << std::endl;
        }
    }

    void out_data(uint64_t data) override {
        if (data_only_) {
            std::cout << defs::HexFmt(data) << std::endl;
        } else {
            std::cout << "out_data(" << defs::HexFmt(data) << ")" << std::endl;
        }
    }

    intf::ErrorRecoveryStrategy on_error(intf::OutputError error) override {
        std::cerr << "on_error(" << error.to_string() << ")" << std::endl;
        return intf::ErrorRecoveryStrategy::ContinueDecoding;
    }

   private:
    bool data_only_;
};

}  // namespace itksw::pix::endec
