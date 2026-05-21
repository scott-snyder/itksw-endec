#pragma once

#include "itksw/pix/endec/ItkChip.hpp"
#include "itksw/pix/endec/intf/options.hpp"

namespace itksw::pix::endec {

/**
 * @brief The format of ITkPix (V1 or V2) data. Extends itksw::pix::endec::intf::Options
 */
struct DataFormat {
    /**
     * @brief Specify the chip type (ITkPixV1/RD53B or ITkPixV2/RD53C)
     */
    ChipType chip_type = ChipType::RD53C;
    /**
     * @brief The hit data format options
     */
    intf::Options options;

    /**
     * @brief Check for equality
     */
    bool operator==(const DataFormat& other) const = default;
};

}  // namespace itksw::pix::endec
