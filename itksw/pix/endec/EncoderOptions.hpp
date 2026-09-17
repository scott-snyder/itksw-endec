// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <cstdint>

#include "itksw/pix/defs/ItkChip.hpp"

namespace itksw::pix::endec {

/**
 * @brief Encoding-specific options
 */
struct EncoderOptions {
    /**
     * @brief Select the chip output format (RD53B vs. RD53C)
     */
    defs::ChipType chip_type = defs::ChipType::RD53C;
    /**
     * @brief The chip ID to report in the output frames
     */
    uint8_t chip_id = 0;
};

}  // namespace itksw::pix::endec
