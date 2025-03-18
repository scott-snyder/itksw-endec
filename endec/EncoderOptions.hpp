#pragma once

#include "interface/options.hpp"

namespace itk::itkpix::endec::codec {

  struct EncoderOptions {
    bool enable_tag = true;
    bool rd53b_not_rd53c = false;
    uint8_t chip_id = 0;
  };

}