#pragma once

#include <memory>

#include "itksw/pix/ds/ChipHistograms.hpp"
#include "itksw/pix/endec/DecCore.hpp"
#include "itksw/pix/endec/intf/DecCore.hpp"
#include "itksw/pix/endec/intf/EventCallback.hpp"
#include "itksw/pix/endec/intf/options.hpp"

namespace itksw::pix::ds {

class HistogramCallback : public itksw::pix::endec::intf::EventCallback {
 public:
  explicit HistogramCallback(PixelStorageMode pixel_mode = PixelStorageMode::FULL) : histograms(pixel_mode) {}

  ChipHistograms histograms;

  [[nodiscard]] std::unique_ptr<itksw::pix::endec::intf::DecCore> make_decoder(
      itksw::pix::endec::intf::Options opt,
      itksw::pix::endec::ChipType chip_type = itksw::pix::endec::ChipType::RD53C);

  inline void evt_init(uint8_t tag) override { histograms.record_event(tag); }

  inline void evt_next(uint8_t tag) override { histograms.record_event(tag); }

  inline void evt_done() override {}

  inline void add_hit(uint16_t col, uint16_t row, uint16_t tot) override { histograms.record_hit(col, row, tot); }

  inline void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) override {}

  inline void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) override {}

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
