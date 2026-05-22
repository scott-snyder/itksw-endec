#pragma once

#include <vector>
#include <cstdint>

#include "itksw/pix/ds/HitVec.hpp"
#include "itksw/pix/endec/intf/EventCallback.hpp"

namespace itksw::pix::endec {

class HitVecCallback : public intf::EventCallback {
public:
    explicit HitVecCallback() {}
    ~HitVecCallback() override = default;

    void evt_init(uint8_t tag) override {
        current_.clear();
    }

    void evt_next(uint8_t tag) override {
        current_.clear();
    }

    void evt_done() override {
        vecs_.push_back(current_);
    }

    inline void add_hit(uint16_t col, uint16_t row, uint16_t tot) override {
        current_.set_hit(col, row, tot);
    }

    void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) override {
        assert(false);  // Unimplemented
    }

    void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) override {
        assert(false);  // Unimplemented
    }

    uint8_t on_error(intf::EventError error) override {
        errs_.push_back(error);
        return 0;
    }

    void clear() {
        vecs_.clear();
        errs_.clear();
    }

    const std::vector<ds::HitVec>& get_hitvecs() {
        return vecs_;
    }

    const std::vector<intf::EventError>& get_errors() {
        return errs_;
    }

private:
    std::vector<ds::HitVec> vecs_;
    std::vector<intf::EventError> errs_;
    ds::HitVec current_;
};

}
