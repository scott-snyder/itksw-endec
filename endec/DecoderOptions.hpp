#pragma once

#include "interface/options.hpp"

namespace itk::itkpix::endec {

  struct DecoderOptions {
    Options base;
    bool enable_tag = true;
  };

}