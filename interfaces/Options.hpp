#pragma once

#include <cstdint>

namespace itk::itkpix::endec {
struct Options {
  bool enable_id = true;
  bool compress_hitmap = true;
  bool enable_tag = true;
  bool enable_tot = true;
  bool enable_eos = true;
  uint8_t chip_id = 0;
  uint8_t events = 1;
  uint8_t orphan_bits = 6;
};
};  // namespace itkpix::codec
