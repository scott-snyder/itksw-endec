// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <cassert>
#include <cstdint>
#include <random>

#include "itksw/pix/defs/ChipUtils.hpp"
#include "itksw/pix/ds/HitGen.hpp"

namespace itksw::pix::ds {

/**
 * @brief Place a fixed number of N randomly placed hits on the chip
 * for each event, with evenly distributed ToT.
 */
class FixedOccHitGen : public HitGen {
   public:
    /**
     * @brief Construct a new FixedOccHitGen object.
     *
     * @param seed The RNG seed.
     * @param occupancy The target occupancy, as a fixed number of pixels in the output.
     */
    FixedOccHitGen(uint32_t seed, int occupancy) : HitGen(seed), occupancy_(occupancy) {
        // Review for large occupancies: discarding occupied candidates gets costly.
        assert(occupancy <= defs::ItkChip::N_PIXELS / 2);
    }

    /**
     * @brief Generate the next event, to be output to the given hitmap view.
     */
    bool gen_next(HitMapView& map_ref) override {
        map_ref.clear();
        for (int i = 0; i < occupancy_; i++) {
            uint16_t col = col_dist_(rng_);
            uint16_t row = row_dist_(rng_);
            uint16_t tot = tot_dist_(rng_);
            if (map_ref.get_hit(col, row) == defs::ZERO_TOT) {
                map_ref.set_hit(col, row, tot);
            } else {
                i--;
            }
        }
        return true;
    }

   private:
    int occupancy_;
    std::uniform_int_distribution<uint16_t> col_dist_{0, defs::ItkChip::N_COL - 1};
    std::uniform_int_distribution<uint16_t> row_dist_{0, defs::ItkChip::N_ROW - 1};
    std::uniform_int_distribution<uint16_t> tot_dist_{0, 14};
};

}  // namespace itksw::pix::ds
