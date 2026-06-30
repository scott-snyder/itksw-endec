#pragma once

#include "itksw/pix/ds/HitMap.hpp"
#include "itksw/pix/ds/HitVec.hpp"
#include "itksw/pix/endec/EncCore.hpp"
#include "itksw/pix/endec/intf/options.hpp"
#include "itksw/pix/endec/intf/outcallback.hpp"

namespace itksw::pix::endec {

/**
 * @brief Higher-level encoder to encode from full hitmaps into a 64-bit frame buffer.
 */
class Encoder : intf::OutputCallback {
   public:
    /**
     * @brief Construct a new Encoder object
     *
     * @param opt The ITkPix options
     * @param enc_opt Encoding-specific options
     */
    inline Encoder(intf::Options opt, EncoderOptions enc_opt) : core_(opt, *this, enc_opt) {
    }

    ~Encoder() override = default;

    /**
     * @brief Initialize the encoder
     */
    inline void initialize() {
        core_.initialize();
    }
    /**
     * @brief Finalize the encoder (flushing buffers)
     */
    inline void finalize() {
        core_.finalize();
    }

    /**
     * @brief Encode the given hitmap
     *
     * @param tag The tag the event should have
     * @param hmap The hitmap of the event
     */
    inline void encode(uint8_t tag, const ds::HitMap& hmap) {
        core_.evt_init(tag);
        defs::ItkChip::iterate_by_q_core([&](int col, int row) {
            if (hmap(col, row) != defs::ZERO_TOT) {
                core_.add_hit(col, row, hmap(col, row));
            }
        });
        core_.evt_done();
    }

    inline void encode(uint8_t tag, const ds::HitVec& hvec) {
        encode(tag, hvec.hits);
    }

    /**
     * @brief Encode the given hitmap
     *
     * @param tag The tag the event should have
     * @param hvec The hitmap of the event given as only the non-zero hits
     */
    inline void encode(uint8_t tag, const std::vector<ds::Hit>& hvec) {
        core_.evt_init(tag);
        std::vector<ds::Hit> sorted_hvec = hvec;
        std::sort(sorted_hvec.begin(), sorted_hvec.end(),
                  [](ds::Hit& a, ds::Hit& b) { return a.get_row() < b.get_row(); });
        for (auto hit : sorted_hvec) {
            core_.add_hit(hit.get_col(), hit.get_row(), hit.get_tot());
        }
        core_.evt_done();
    }
    // virtual void encode(uint8_t tag, const datafmt::QCoreVec &qvec) = 0;

    inline const std::vector<uint64_t>& get_data() {
        return data_;
    }
    inline const std::vector<intf::OutputError>& get_errors() {
        return errors_;
    }
    inline void clear() {
        data_.clear();
        errors_.clear();
    }

   private:
    // Implement output callback interface
    inline void out_init() override {
    }
    inline void out_done() override {
    }
    inline void out_data(uint64_t data) override {
        data_.push_back(data);
    }
    inline uint8_t on_error(intf::OutputError error) override {
        errors_.push_back(error);
        return 0;
    }

    EncCore<intf::OutputCallback> core_;

    std::vector<uint64_t> data_;
    std::vector<intf::OutputError> errors_;
};  // Encoder

}  // namespace itksw::pix::endec
