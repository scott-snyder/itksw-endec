#pragma once

#include <cstdint>
#include <vector>

#include "Hit.hpp"
#include "QCoreHit.hpp"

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

    inline HitVec() = default;
    inline explicit HitVec(std::vector<hit_t>&& hits);
    inline explicit HitVec(const std::vector<hit_t>& hits);
    inline HitVec(const HitVec& hitvec); // no explicit so that glaze works
    inline HitVec(HitVec&& hitvec) noexcept; // no explicit so that glaze works
    template<typename Map> explicit inline HitVec(const Map& hmap) {
    hmap.iterate_hits([&] (Hit hit) {
        add_hit(hit);
    });
}
    inline explicit HitVec(const std::vector<QCoreHit>& qcore_vec);
    inline HitVec(std::initializer_list<hit_t> hits);

    inline bool contains(const HitVec& other) const;
    inline bool operator==(const HitVec& other) const;
    inline bool operator!=(const HitVec& other) const;
    inline HitVec& operator=(const HitVec &other) = default;
    inline HitVec& operator=(HitVec &&other) noexcept = default;

    // Needed if the hits shall be input to the encoder,
    // to avoid QROW_OUT_OF_ORDER errors.
    inline void reorder_by_qcore();
    
    // HitMap functions

    inline void clear();
    inline static uint32_t get_status(); // don't use, to be deleted...
    inline void add_hit(const hit_t& hit);
    inline void add_hit(uint16_t col, uint16_t row, uint16_t tot);
    inline void add_qcore(uint16_t qcol, uint16_t qrow, uint64_t qtot);

    // HitMap interface
    inline uint16_t get_hit(uint16_t col, uint16_t row) const;
    inline void set_hit(uint16_t col, uint16_t row, uint16_t tot);
    inline uint64_t get_qcore(uint16_t qcol, uint16_t qrow) const;
    inline void set_qcore(uint16_t qcol, uint16_t qrow, uint64_t qtot);

    inline void set_hit(Hit& hit);
    inline void set_hit(Hit&& hit);

    inline void iterate_hits(std::function<void(Hit hit)> fn) const; // to match HitMap
};

// Overloaded in HitMap
inline int count_hits(const HitVec& hitvec);
inline double occupancy(const HitVec& hitvec);

}
#include "HitVec.ipp"
