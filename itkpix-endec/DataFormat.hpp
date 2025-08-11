#pragma once

#include "itkpix-endec/interface/options.hpp"
#include "itkpix-endec/ItkChip.hpp"

namespace itksw::itkpix::endec {

/**
 * @brief The format of ITkPix (V1 or V2) data. Extends itk::itkpix::endec::Options
 */
struct DataFormat {
    /**
     * @brief Specify the chip type (ITkPixV1/RD53B or ITkPixV2/RD53C)
     */
    ChipType chip_type = ChipType::RD53C;
    /**
     * @brief The hit data format options
     */
    itk::itkpix::endec::Options options;

    /**
     * @brief Check for equality
     */
    bool operator==(const DataFormat& other) const = default;
};
  
}
