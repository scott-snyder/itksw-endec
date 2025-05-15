#pragma once

#include "itkpix-endec/interface/options.hpp"
#include "itkpix-endec/ItkChip.hpp"

namespace itksw::itkpix::endec {

struct DataFormat {
    ChipType chip_type = ChipType::RD53C;
    itk::itkpix::endec::Options options;
    bool includes_tag = true;

    bool operator==(const DataFormat& other) const = default;
};
  
}
