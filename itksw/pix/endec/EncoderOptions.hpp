#pragma once

#include <cstdint>

#include "itksw/pix/endec/ItkChip.hpp"

namespace itksw::pix::endec {

/**
 * @brief Encoding-specific options
 */
struct EncoderOptions {
    /**
     * @brief Select the chip output format (RD53B vs. RD53C)
     */
    ChipType chip_type = ChipType::RD53C;
    /**
     * @brief The chip ID to report in the output frames
     */
    uint8_t chip_id = 0;
};

}  // namespace itksw::pix::endec
