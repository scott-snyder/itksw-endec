#pragma once

#include <iostream>
#include <optional>

#include "itksw/pix/defs/PrintUtils.hpp"
#include "itksw/pix/endec/intf/EventCallback.hpp"

namespace itksw::pix::endec {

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
        std::cout << "add_hmap(qcol=" << static_cast<int>(qcol) << ",qrow=" << static_cast<int>(qrow)
                  << ",hmap=" << defs::HexFmt(hmap, 16) << ",tots=" << defs::HexFmt(tots) << ")" << std::endl;
    }

    void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) override {
        std::cout << "add_qcore(qcol=" << static_cast<int>(qcol) << ",qrow=" << static_cast<int>(qrow)
                  << ",qtot=" << defs::HexFmt(qtot) << ")" << std::endl;
    }

    intf::ErrorRecoveryStrategy on_error(intf::EventError error, std::optional<ErrorContext>) override {
        std::cout << "on_error(" << error.to_string() << ")" << std::endl;
        return intf::ErrorRecoveryStrategy::ContinueDecoding;
    }
};

}  // namespace itksw::pix::endec
