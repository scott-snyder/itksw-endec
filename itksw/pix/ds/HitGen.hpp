// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <cstdint>
#include <random>

#include "itksw/pix/ds/HitMap.hpp"
#include "itksw/pix/ds/HitMapView.hpp"
#include "itksw/pix/ds/HitVec.hpp"

namespace itksw::pix::ds {

/**
 * @brief The abstract definition of a hit/pattern generator.
 */
class HitGen {
   public:
    /**
     * @brief Construct a new HitGen object.
     *
     * @param seed The seed to use for the RNG.
     */
    explicit HitGen(uint32_t seed) : seed_(seed), rng_(seed) {
    }

    /**
     * @brief Destroy the HitGen object.
     */
    virtual ~HitGen() = default;

    /**
     * @brief Generate the next event, to be output to the given hitmap view.
     *
     * @param view The hitmap view, writing to either HitVec or HitMap internally.
     */
    virtual bool gen_next(HitMapView& view) = 0;

    /**
     * @brief Generate the next event into a HitVec.
     */
    bool apply(HitVec& vec) {
        HitMapView view(vec);
        return gen_next(view);
    }

    /**
     * @brief Generate the next event into a HitMap.
     */
    bool apply(HitMap& map) {
        HitMapView view(map);
        return gen_next(view);
    }

    /**
     * @brief Reset the RNG to the original seed.
     */
    void reset() {
        rng_ = std::mt19937(seed_);
    }

   protected:
    /**
     * @brief Store the seed.
     */
    uint32_t seed_;  // NOLINT(readability-identifier-naming)
    /**
     * @brief Store the RNG.
     */
    std::mt19937 rng_;  // NOLINT(readability-identifier-naming)
};

}  // namespace itksw::pix::ds
