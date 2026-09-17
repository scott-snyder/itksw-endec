// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <memory>
#include <optional>

#include "itksw/pix/ds/ChipHistograms.hpp"
#include "itksw/pix/endec/DecCore.hpp"
#include "itksw/pix/endec/intf/DecCore.hpp"
#include "itksw/pix/endec/intf/EventCallback.hpp"
#include "itksw/pix/endec/intf/Options.hpp"

namespace itksw::pix::endec {

/**
 * \brief Decoder callback that accumulates decoded hits into \ref ChipHistograms.
 */
class HistogramCallback : public intf::EventCallback {
   public:
    /**
     * \brief Construct the histogram callback.
     * \param[in] pixel_mode Requested per-pixel storage mode.
     */
    explicit HistogramCallback(ds::PixelStorageMode pixel_mode = ds::PixelStorageMode::FULL) : histograms(pixel_mode) {
    }

    /// \brief Owned histogram storage updated by the callback methods.
    ds::ChipHistograms histograms;

    /**
     * \brief Create a decoder bound to this callback instance.
     * \param[in] opt Decoder options.
     * \param[in] chip_type Chip type of the input stream.
     * \return Decoder instance writing into this callback.
     */
    [[nodiscard]] std::unique_ptr<intf::DecCore> make_decoder(intf::Options opt,
                                                              defs::ChipType chip_type = defs::ChipType::RD53C);

    /// \brief Start a new event.
    void evt_init(uint8_t tag) override {
        histograms.record_event(tag);
    }

    /// \brief Finish the current event and start the next one.
    void evt_next(uint8_t tag) override {
        histograms.record_event(tag);
    }

    /// \brief Finalize the current event.
    void evt_done() override {
    }

    /// \brief Record one decoded hit.
    void add_hit(uint16_t col, uint16_t row, uint16_t tot) override {
        histograms.record_hit(col, row, tot);
    }

    /// \brief Placeholder for raw hitmap callback handling.
    void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) override {
    }

    /// \brief Placeholder for qcore callback handling.
    void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) override {
    }

    /// \brief Record one decode error and continue decoding.
    intf::ErrorRecoveryStrategy on_error(intf::EventError error, std::optional<ErrorContext>) override {
        histograms.record_error(static_cast<std::size_t>(error.code), error.qcol, error.qrow);
        return intf::ErrorRecoveryStrategy::CONTINUE_DECODING;
    }
};

inline std::unique_ptr<intf::DecCore> HistogramCallback::make_decoder(intf::Options opt, defs::ChipType chip_type) {
    return std::make_unique<DecCore<HistogramCallback>>(opt, *this, DebugEventVoid{}, chip_type);
}

static_assert(concepts::EventCallback<HistogramCallback>);

}  // namespace itksw::pix::endec
