#pragma once

#include <cstdint>
#include <vector>

#include "Hit.hpp"
#include "QCoreHit.hpp"

namespace itksw::itkpix::endec {

/**
 * @brief HitVec defines a set of hits on a chip, with only one hit per pixel.
 *
 * The rules are: 
 * Each hit position may only be used once.
 * Empty hits are not stored.
 *
 * The methods of this class need to ensure that these rules are followed.
 *
 * HitVec implements the HitMap interface, where each chip pixel has tot value ZERO_TOT unless
 * a different value is saved in the internal list of hits.
 * Thus, it is a more compact alternative to HitMap.
 */
struct HitVec {
    /**
     * @brief Define hit type
     */
    using hit_t = Hit;
    /**
     * @brief The vector of hits, which must be accessible as a member
     */
    std::vector<Hit> hits;

    /**
     * @brief Default constructor (empty HitVec)
     */
    inline HitVec() = default;
    /**
     * @brief Construct a new HitVec object from a vector of hits
     * @param hits
     */
    inline explicit HitVec(std::vector<hit_t>&& hits);
    /**
     * @brief Construct a new HitVec object from a vector of hits
     * @param hits
     */
    inline explicit HitVec(const std::vector<hit_t>& hits);
    /**
     * @brief Construct a new HitVec object from another HitVec
     * @param hitvec The source HitVec
     */
    inline HitVec(const HitVec& hitvec); // no explicit so that glaze works
    /**
     * @brief Construct a new HitVec object from another HitVec
     * @param hitvec The source HitVec
     */
    inline HitVec(HitVec&& hitvec) noexcept; // no explicit so that glaze works
    /**
     * @brief Construct a new HitVec object from a HitMap
     * @param hmap The source HitMap
     */
    template<typename Map> explicit inline HitVec(const Map& hmap) {
        hmap.iterate_hits([&] (Hit hit) {
            add_hit(hit);
        });
    }
    /**
     * @brief Construct a new HitVec object from a vector of QCore hits
     * @param qcore_vec The source vector of QCore hits
     */
    inline explicit HitVec(const std::vector<QCoreHit>& qcore_vec);
    /**
     * @brief Construct a new HitVec object from the list of hits
     * @param hits The source list of hits
     */
    inline HitVec(std::initializer_list<hit_t> hits);

    /**
     * @brief Are all of the other hits contained in this HitVec by address AND ToT?
     *
     * Used to check equality by value.
     *
     * @param other The other HitVec to check
     * @return true if all hits are contained, false otherwise
     */
    inline bool contains(const HitVec& other) const;
    /**
     * @brief Check equality by value
     * @param other The other HitVec to check against
     * @return true if equal, false otherwise
     */
    inline bool operator==(const HitVec& other) const;
    /**
     * @brief Check inequality by value
     * @param other The other HitVec to check against
     * @return true if not equal, false otherwise
     */
    inline bool operator!=(const HitVec& other) const;
    /**
     * @brief Assignment operator
     * @param other The other HitVec to assign from
     * @return HitVec& 
     */
    inline HitVec& operator=(const HitVec &other) = default;
    /**
     * @brief Move assignment operator
     * @param other The other HitVec to move from
     * @return HitVec& 
     */
    inline HitVec& operator=(HitVec &&other) noexcept = default;

    /**
     * @brief Reorder hits by QCore coordinates.
     *
     * This is needed if the hits shall be input to the encoder,
     * to avoid QROW_OUT_OF_ORDER errors.
     */
    inline void reorder_by_qcore();
    
    // HitMap functions

    /**
     * @brief Clear the HitVec
     */
    inline void clear();
    /**
     * @brief Don't use this, to be deleted...
     */
    inline static uint32_t get_status();
    /**
     * @brief Add a hit to the HitVec
     * @param hit The hit to add
     */
    inline void add_hit(const hit_t& hit);
    /**
     * @brief Add a hit to the HitVec
     * @param col The pixel column
     * @param row The pixel row
     * @param tot The pixel ToT
     */
    inline void add_hit(uint16_t col, uint16_t row, uint16_t tot);
    /**
     * @brief Add hits of a QCore
     * 
     * @param qcol The quarter core column
     * @param qrow The quarter core row
     * @param hmap The hitmap (1 bit for each pixel)
     * @param tots The ToTs (16x4 bits = 64 bit). The ToT of a Pixel is valid if it is non-empty (non-0xf)
     */
    inline void add_qcore(uint16_t qcol, uint16_t qrow, uint64_t qtot);

    // HitMap interface

    /**
     * @brief Get the ToT value at the specified column and row
     * @param col The pixel column
     * @param row The pixel row
     * @return uint16_t The ToT value
     */
    inline uint16_t get_hit(uint16_t col, uint16_t row) const;
    /**
     * @brief Set the ToT value at the specified column and row
     * @param col The pixel column
     * @param row The pixel row
     * @param tot The ToT value
     */
    inline void set_hit(uint16_t col, uint16_t row, uint16_t tot);
    /**
     * @brief Get the qcore ToT value at the specified quarter core column and row
     * @param qcol The quarter core column
     * @param qrow The quarter core row
     * @return uint64_t The qcore ToT value
     */
    inline uint64_t get_qcore(uint16_t qcol, uint16_t qrow) const;
    /**
     * @brief Set the qcore ToT value at the specified quarter core column and row
     * @param qcol The quarter core column
     * @param qrow The quarter core row
     * @param qtot The qcore ToT value
     */
    inline void set_qcore(uint16_t qcol, uint16_t qrow, uint64_t qtot);

    /**
     * @brief Set the hit at the specified position
     * @param hit 
     */
    inline void set_hit(Hit& hit);
    /**
     * @brief Set the hit at the specified position
     * @param hit 
     */
    inline void set_hit(Hit&& hit);

    /**
     * @brief Iterate over all hits (non-empty ToT values) in the HitVec
     * @param fn The function to call for each hit
     */
    inline void iterate_hits(std::function<void(Hit hit)> fn) const; // to match HitMap
};

/**
 * @brief Count the number of hits in the HitVec
 *
 * Mirroring the HitMap interface. 
 *
 * @param hitvec The HitVec to count hits in
 * @return int The number of hits in the HitVec
 */
inline int count_hits(const HitVec& hitvec);
/**
 * @brief Calculate the occupancy of the HitVec
 *
 * The occupancy is defined as the number of hits divided by the total number of pixels.
 *
 * @param hitvec The HitVec to calculate the occupancy for
 * @return double The occupancy of the HitVec
 */
inline double occupancy(const HitVec& hitvec);

}
#include "HitVec.ipp"
