#pragma once

#include <cstdint>
#include <random>

#include "itksw/pix/ds/HitMap.hpp"
#include "itksw/pix/ds/HitMapView.hpp"
#include "itksw/pix/defs/ChipUtils.hpp"

namespace itksw::pix::endec {

/**
 * @brief The abstract definition of a hit/pattern generator
 */
class HitGen {
public:

    /**
     * @brief Construct a new HitGen object
     *
     * @param seed The seed to use for the RNG.
     */
    explicit HitGen(uint32_t seed) : seed_(seed), rng_(seed) {}

    /**
     * @brief Destroy the HitGen object
     */
    virtual ~HitGen() = default;

    /**
     * @brief Generate the next event, to be output to the given hitmap (view)
     *
     * @param view The hitmap view (writes to either HitVec or HitMap internally)
     */
    virtual bool gen_next(ds::HitMapView& view) = 0;

    /**
     * @brief Reset the RNG to the original seed.
     */
    void reset() { rng_ = std::mt19937(seed_); }

protected:
    /**
     * @brief Store the seed
     */
    uint32_t seed_;
    /**
     * @brief Store the RNG.
     */
    std::mt19937 rng_;
};

/**
 * @brief Apply the given generator to a HitVec
 *
 * @param gen The generator
 * @param vec The HitVec to place the output into
 * @return The return value of HitGen::gen_next(HitMapView&)
 */
bool apply_generator(HitGen& gen, ds::HitVec& vec) {
    ds::HitMapView view(vec);
    return gen.gen_next(view);
}

/**
 * @brief Apply the given generator to a HitMap
 *
 * @param gen The generator
 * @param map The HitMap to place the output into
 * @return The return value of HitGen::gen_next(HitMapView&)
 */
bool apply_generator(HitGen& gen, ds::HitMap& map) {
    ds::HitMapView view(map);
    return gen.gen_next(view);
}

/**
 * @brief Place a fixed number of N randomly placed hits on the chip
 * for each event, with evenly distributed ToT.
 */
class FixedOccHitGen : public HitGen {
public:
    /**
     * @brief Construct a new FixedOccHitGen object
     *
     * @param seed The RNG seed
     * @param occupancy The target occupancy (fixed number of pixels in the output)
     */
    FixedOccHitGen(uint32_t seed, int occupancy)
        : HitGen(seed), occupancy_(occupancy) {
        // Implementation should be reviewed for large occupancies,
        // because discarding Hit candidates when they are already occupied
        // becomes costly at high occupancies
        assert(occupancy <= defs::ItkChip::nPixels / 2);
    }


    /**
     * @brief Generate the next event, to be output to the given hitmap (view)
     *
     * @param map_ref The hitmap view (writes to either HitVec or HitMap internally)
     * @return Success?
     */
    bool gen_next(ds::HitMapView& map_ref) override {
        map_ref.clear();
        for (int i = 0; i < occupancy_; i++) {
            uint16_t col = col_dist_(rng_);
            uint16_t row = row_dist_(rng_);
            uint16_t tot = tot_dist_(rng_);
            if (map_ref.get_hit(col, row) == defs::ZERO_TOT) {
                map_ref.set_hit(col, row, tot);
            } else {
                i--;  // retry
            }
        }
        return true;
    }

private:
    int occupancy_;
    std::uniform_int_distribution<uint16_t> col_dist_{0, defs::ItkChip::nCol - 1};
    std::uniform_int_distribution<uint16_t> row_dist_{0, defs::ItkChip::nRow - 1};
    std::uniform_int_distribution<uint16_t> tot_dist_{0, 14};
};

/**
 * @brief A generator, where each Pixel has a fixed probability to be hit.
 * The occupancy of an individual event may then fluctuate.
 */
class FixedProbHitGen : public HitGen {
public:
    /**
     * @brief Construct a new FixedProbGenerator object
     *
     * @param seed The RNG seed
     * @param occupancy The probability that a pixel is being hit. 1.0 for 100% chip occupancy, 0.0 for no hits
     */
    FixedProbHitGen(uint32_t seed, float occupancy)
        : HitGen(seed), occupancy_(static_cast<int>(occupancy * 1000000)) {}

    /**
     * @brief Generate the next event, to be output to the given hitmap (view)
     *
     * @param map_ref The hitmap view (writes to either HitVec or HitMap internally)
     * @return Success?
     */
    bool gen_next(ds::HitMapView& map_ref) override {
        map_ref.clear();
        defs::ItkChip::iterate_by_q_core([this, &map_ref](uint16_t col, uint16_t row) {
            auto hit_prob = hitProb_(rng_);
            if (hit_prob < occupancy_) {
                auto tot = totProb_(rng_);
                map_ref.set_hit(col, row, tot);
            }
        });
        return true;
    }

private:
    int occupancy_;
    std::uniform_int_distribution<uint32_t> hitProb_{0, 1000000};
    std::uniform_int_distribution<uint8_t> totProb_{0, 14};
};

}  // namespace itksw::pix::endec
