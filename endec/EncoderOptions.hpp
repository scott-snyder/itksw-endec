#pragma once

#include "interface/options.hpp"

namespace itk::itkpix::endec {

  struct EncoderOptions {
    Options base;
    bool enable_tag = true;
    uint8_t chip_id = 0;
    uint8_t events = 1;
    uint8_t orphan_bits = 6;
  };

}