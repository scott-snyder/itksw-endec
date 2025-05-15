#pragma once

#include <cstdint>
#include <vector>

#include "Hit.hpp"
#include "HitMap.hpp"

namespace itksw::itkpix::endec {

// HitVec defines a set of hits, with additional rules
// Each hit position may only be used once.
// Empty hits are not stored.
// 
// It implements the HitMap interface,
// where each chip pixel has tot value ZERO_TOT unless
// a different value is saved in the internal list of hits.
struct HitVec {
    using hit_t = Hit; // Define hit type
    std::vector<Hit> hits; // Must be accessible as a member

    HitVec() = default;
    explicit HitVec(std::vector<hit_t>&& hits);
    explicit HitVec(const std::vector<hit_t>& hits);
    HitVec(const HitVec& hitvec); // no explicit so that glaze works
    HitVec(HitVec&& hitvec) noexcept; // no explicit so that glaze works
    explicit HitVec(const HitMap& hmap);
    explicit HitVec(const std::vector<QCoreHit>& qcore_vec);
    HitVec(std::initializer_list<hit_t> hits);

    bool contains(const HitVec& other) const;
    bool operator==(const HitVec& other) const;
    bool operator!=(const HitVec& other) const;
    HitVec& operator=(const HitVec &other) = default;
    HitVec& operator=(HitVec &&other) noexcept = default;

    // Needed if the hits shall be input to the encoder,
    // to avoid QROW_OUT_OF_ORDER errors.
    void reorder_by_qcore();
    
    // HitMap functions

    void clear();
    static uint32_t get_status(); // don't use, to be deleted...
    void add_hit(const hit_t& hit);
    void add_hit(uint16_t col, uint16_t row, uint16_t tot);
    void add_qcore(uint16_t qcol, uint16_t qrow, uint64_t qtot);

    // HitMap interface
    uint16_t get_hit(uint16_t col, uint16_t row) const;
    void set_hit(uint16_t col, uint16_t row, uint16_t tot);
    uint64_t get_qcore(uint16_t qcol, uint16_t qrow) const;
    void set_qcore(uint16_t qcol, uint16_t qrow, uint64_t qtot);

    void set_hit(Hit& hit);
    void set_hit(Hit&& hit);

    void iterate_hits(std::function<void(Hit hit)> fn) const; // to match HitMap
};

// Overloaded in HitMap
int count_hits(const HitVec& hitvec);
double occupancy(const HitVec& hitvec);

}
