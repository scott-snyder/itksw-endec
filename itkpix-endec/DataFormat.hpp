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
     * @brief Is the tag (/the event header) included in the file? If false, only the hit data itself is included.
     */
    bool includes_tag = true;

    /**
     * @brief Check for equality
     */
    bool operator==(const DataFormat& other) const = default;
};
  
}
