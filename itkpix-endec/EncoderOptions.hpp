#pragma once

#include "itkpix-endec/interface/options.hpp"

namespace itksw::itkpix::endec {

  struct EncoderOptions {
    bool enable_tag = true;
    bool rd53b_not_rd53c = false;
    uint8_t chip_id = 0;
  };

}