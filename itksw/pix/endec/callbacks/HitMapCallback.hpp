#pragma once

#include <vector>
#include <cstdint>
#include <iostream>

#include "itksw/pix/endec/PrintUtils.hpp"
#include "itksw/pix/ds/HitMap.hpp"
#include "itksw/pix/endec/intf/EventCallback.hpp"

namespace itksw::pix::endec {

// TODO: Make like HitVecCallback
/**
 * @brief A callback that writes hits into HitMap(s).
 */
class HitMapCallback : public intf::EventCallback {
public:
    /**
     * @brief Construct a new HitMapCallback object
     * @param map The HitMap to write hits to
     */
    explicit HitMapCallback(std::vector<ds::HitMap>& maps_out) : maps_out_(maps_out), has_errors_(false) {}

    /**
     * @brief Destroy the HitMapCallback object
     */
    ~HitMapCallback() override = default;

    void evt_init(uint8_t tag) override {
        current_.clear();
    }

    void evt_next(uint8_t tag) override {
        current_.clear();
    }

    void evt_done() override {
        maps_out_.push_back(current_);
    }

    inline void add_hit(uint16_t col, uint16_t row, uint16_t tot) override {
        current_(col, row) = tot;
    }

    void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) override {
        assert(false);  // Unimplemented
    }

    void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) override {
        assert(false);  // Unimplemented
    }

    uint8_t on_error(intf::EventError error) override {
        has_errors_ = true;
        std::cerr << "on_error(" << evt_error_to_string(error) << ")" << std::endl;
        return 0;
    }

    bool has_errors() {
        return has_errors_;
    }

private:
    bool has_errors_;
    std::vector<ds::HitMap>& maps_out_;
    ds::HitMap current_;
};

}
