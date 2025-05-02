#pragma once

#include <cstdint>
#include <vector>

#include "Hit.hpp"
#include "HitMap.hpp"

namespace itksw::itkpix::endec {

struct HitVec {
    using hit_t = Hit; // Define hit type
    
    std::vector<hit_t> hits; // Must be accessible as a member

    HitVec() = default;
    explicit HitVec(std::vector<hit_t>&& hits);
    explicit HitVec(const std::vector<hit_t>& hits);
    explicit HitVec(const HitVec& hitvec);
    explicit HitVec(HitVec&& hitvec);
    explicit HitVec(const HitMap& hmap);

    // TODO:
    // contains(HitVec& other)
    // ==
    // !=
    // HitMap functions

    void clear();
    uint32_t get_status();
    void add_hit(const hit_t& hit);
    void add_hit(uint16_t col, uint16_t row, uint16_t tot);
    void add_qcore(uint16_t qcol, uint16_t qrow, uint64_t qtot);

    void iterate_hits(std::function<void(Hit hit)> fn) const; // to match HitMap
};

// Overloaded in HitMap
int count_hits(const HitVec& hitvec);
double occupancy(const HitVec& hitvec);

}
