#pragma once

#include "itksw/pix/endec/DecCore.hpp"
#include "itksw/pix/endec/HitMap.hpp"
#include "itksw/pix/endec/HitVec.hpp"
#include "itksw/pix/endec/intf/options.hpp"
#include "itksw/pix/endec/EventCallbacks.hpp"

namespace itksw::pix::endec {

class Decoder {
 public:
  inline Decoder(intf::Options opt, ChipType type = ChipType::RD53C, uint8_t chip_id_filter=0b1111);
  inline ~Decoder() = default;

  inline void initialize();
  inline void finalize();

  inline void decode(uint64_t data);
  inline void decode(std::span<const uint64_t> buff64);
  inline void decode(std::span<const uint8_t> buff8);

  inline const std::vector<HitVec>& get_hitvecs();
  inline const std::vector<intf::EventError>& get_errors();
  inline void clear();

 private:
  HitVecCallback cb_;
  DecCore<intf::EventCallback> core_;
};

}

#include "Decoder.ipp"
