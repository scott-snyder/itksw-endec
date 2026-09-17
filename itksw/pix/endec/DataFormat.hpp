// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include "itksw/pix/defs/ItkChip.hpp"
#include "itksw/pix/endec/intf/Options.hpp"

namespace itksw::pix::endec {

/**
 * @brief The format of ITkPix (V1 or V2) data. Extends itksw::pix::endec::intf::Options
 */
struct DataFormat {
    /**
     * @brief Specify the chip type (ITkPixV1/RD53B or ITkPixV2/RD53C)
     */
    defs::ChipType chip_type = defs::ChipType::RD53C;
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
