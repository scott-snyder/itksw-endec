#pragma once

#include "itkpix-endec/ItkChip.hpp"

#include <cstdint>

namespace itksw::itkpix::endec {

  struct EncoderOptions {
    bool enable_tag = true;
    ChipType chip_type = ChipType::RD53C;
    uint8_t chip_id = 0;
  };

}
