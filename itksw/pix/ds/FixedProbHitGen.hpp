// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <cstdint>
#include <random>

#include "itksw/pix/defs/ChipUtils.hpp"
#include "itksw/pix/ds/HitGen.hpp"

namespace itksw::pix::ds {

/**
 * @brief A generator where each pixel has a fixed probability to be hit.
 *
 * The occupancy of an individual event may fluctuate.
 */
class FixedProbHitGen : public HitGen {
   public:
    /**
     * @brief Construct a new FixedProbHitGen object.
     *
     * @param seed The RNG seed.
     * @param occupancy The probability that a pixel is hit. 1.0 is full occupancy, 0.0 is no hits.
     */
    FixedProbHitGen(uint32_t seed, float occupancy) : HitGen(seed), occupancy_(static_cast<int>(occupancy * 1000000)) {
    }

    /**
     * @brief Generate the next event, to be output to the given hitmap view.
     */
    bool gen_next(HitMapView& map_ref) override {
        map_ref.clear();
        defs::ItkChip::iterate_by_q_core([this, &map_ref](uint16_t col, uint16_t row) {
            auto hit_val = hit_prob_(rng_);
            if (hit_val < occupancy_) {
                auto tot = tot_prob_(rng_);
                map_ref.set_hit(col, row, tot);
            }
        });
        return true;
    }

   private:
    int occupancy_;
    std::uniform_int_distribution<uint32_t> hit_prob_{0, 1000000};
    std::uniform_int_distribution<uint8_t> tot_prob_{0, 14};
};

}  // namespace itksw::pix::ds
