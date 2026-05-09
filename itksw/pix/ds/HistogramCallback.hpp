#pragma once

#include <memory>

#include "itksw/pix/ds/ChipHistograms.hpp"
#include "itksw/pix/endec/DecCore.hpp"
#include "itksw/pix/endec/intf/DecCore.hpp"
#include "itksw/pix/endec/intf/EventCallback.hpp"
#include "itksw/pix/endec/intf/options.hpp"

namespace itksw::pix::ds {

/**
 * \brief Decoder callback that accumulates decoded hits into \ref ChipHistograms.
 */
class HistogramCallback : public itksw::pix::endec::intf::EventCallback {
public:
    /**
     * \brief Construct the histogram callback.
     * \param[in] pixel_mode Requested per-pixel storage mode.
     */
    explicit HistogramCallback(PixelStorageMode pixel_mode = PixelStorageMode::FULL) : histograms(pixel_mode) {}

    /// \brief Owned histogram storage updated by the callback methods.
    ChipHistograms histograms;

    /**
     * \brief Create a decoder bound to this callback instance.
     * \param[in] opt Decoder options.
     * \param[in] chip_type Chip type of the input stream.
     * \return Decoder instance writing into this callback.
     */
    [[nodiscard]] std::unique_ptr<itksw::pix::endec::intf::DecCore> make_decoder(
        itksw::pix::endec::intf::Options opt,
        itksw::pix::endec::ChipType chip_type = itksw::pix::endec::ChipType::RD53C);

    /// \brief Start a new event.
    inline void evt_init(uint8_t tag) override { histograms.record_event(tag); }

    /// \brief Finish the current event and start the next one.
    inline void evt_next(uint8_t tag) override { histograms.record_event(tag); }

    /// \brief Finalize the current event.
    inline void evt_done() override {}

    /// \brief Record one decoded hit.
    inline void add_hit(uint16_t col, uint16_t row, uint16_t tot) override { histograms.record_hit(col, row, tot); }

    /// \brief Placeholder for raw hitmap callback handling.
    inline void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) override {}

    /// \brief Placeholder for qcore callback handling.
    inline void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) override {}

    /// \brief Record one decode error and continue decoding.
    inline uint8_t on_error(itksw::pix::endec::intf::EventError error) override {
        histograms.record_error(error.code);
        return 0;
    }
};

inline std::unique_ptr<itksw::pix::endec::intf::DecCore> HistogramCallback::make_decoder(
    itksw::pix::endec::intf::Options opt, itksw::pix::endec::ChipType chip_type) {
    return std::make_unique<itksw::pix::endec::DecCore<HistogramCallback>>(opt, *this, nullptr, chip_type);
}

static_assert(itksw::pix::endec::concepts::EventCallback<HistogramCallback>);

}  // namespace itksw::pix::ds
