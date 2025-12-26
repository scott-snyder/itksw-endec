#pragma once

#include "itksw/pix/endec/EncCore.hpp"
#include "itksw/pix/endec/HitMap.hpp"
#include "itksw/pix/endec/HitVec.hpp"
#include "itksw/pix/endec/intf/options.hpp"
#include "itksw/pix/endec/EventCallbacks.hpp"

namespace itksw::pix::endec {

class Decoder {
 public:
  Decoder(intf::Options opt, ChipType type = ChipType::RD53C, uint8_t chip_id_filter=0b1111);
  ~Decoder() = default;

  void initialize();
  void finalize();

  void decode(uint64_t data);
  void decode(std::span<const uint64_t> buff64);
  void decode(std::span<const uint8_t> buff8);

  const std::vector<HitVec>& get_hitvecs();
  const std::vector<intf::EventError>& get_errors();
  void clear();

 private:
  HitVecCallback cb_;
  DecCore<intf::EventCallback> core_;
};

}

#include "Decoder.ipp"
