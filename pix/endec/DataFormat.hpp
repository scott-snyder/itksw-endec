#pragma once

#include "pix/endec/intf/options.hpp"
#include "pix/endec/ItkChip.hpp"

namespace itksw::pix::endec {

/**
 * @brief The format of ITkPix (V1 or V2) data. Extends itksw::pix::endec::Options
 */
struct DataFormat {
    /**
     * @brief Specify the chip type (ITkPixV1/RD53B or ITkPixV2/RD53C)
     */
    ChipType chip_type = ChipType::RD53C;
    /**
     * @brief The hit data format options
     */
    itksw::pix::endec::Options options;

    /**
     * @brief Check for equality
     */
    bool operator==(const DataFormat& other) const = default;
};
  
}
