#pragma once

#include "itkpix-endec/ItkChip.hpp"

#include <cstdint>

namespace itksw::itkpix::endec {

  /**
   * @brief Encoding-specific options
   */
  struct EncoderOptions {
    /**
     * @brief Enable writing the tag to the bit stream of an event
     */
    bool enable_tag = true;
    /**
     * @brief Select the chip output format (RD53B vs. RD53C)
     */
    ChipType chip_type = ChipType::RD53C;
    /**
     * @brief The chip ID to report in the output frames
     */
    uint8_t chip_id = 0;
  };

}
