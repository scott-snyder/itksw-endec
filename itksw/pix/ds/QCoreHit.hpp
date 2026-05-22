#pragma once

#include <cstdint>

#include "itksw/pix/ds/Hit.hpp"
#include "itksw/pix/defs/utils.hpp"

namespace itksw::pix::ds {

/**
 * @brief Stores the 16 ToT values of a quarter core of the ITkPix.
 *
 * The quarter core stores both the raw 16x4-bit ToT payload and an explicit hitmap.
 * This makes the type expressive enough to represent both the usual non-inclusive
 * qcore representation and test/error cases where a hit with ToT 0xf must be retained.
 */
struct QCoreHit {
    /**
     * @brief Construct a new QCoreHit object with invalid values
     */
    inline QCoreHit() : qcol(-1), qrow(-1), qtot(itksw::pix::defs::QCORE_ZERO_TOT), hitmap(0) {}

    /**
     * @brief Construct a new QCoreHit object
     * @param qcol The quarter core column index
     * @param qrow The quarter core row index
     * @param qtot The quarter core ToT values
     */
    inline QCoreHit(uint16_t qcol, uint16_t qrow, uint64_t qtot)
        : qcol(qcol), qrow(qrow), qtot(qtot), hitmap(itksw::pix::defs::hitmap_from_qtot(qtot)) {}

    /**
     * @brief Construct a new QCoreHit object
     * @param qcol The quarter core column index
     * @param qrow The quarter core row index
     * @param qtot The quarter core ToT values
     * @param hitmap Explicit hitmap specifying which ToT entries are valid hits
     */
    inline QCoreHit(uint16_t qcol, uint16_t qrow, uint64_t qtot, uint16_t hitmap)
        : qcol(qcol), qrow(qrow), qtot(qtot), hitmap(hitmap) {}

    /**
     * @brief Create a QCoreHit from a single hit
     * @param hit The hit to create the QCoreHit from
     */
    inline QCoreHit(Hit& hit) {
        int qcol, qrow, qcol_off, qrow_off;
        std::tie(qcol, qrow, qcol_off, qrow_off) = itksw::pix::defs::global_to_qcore(hit.get_col(), hit.get_row());
        this->qcol = qcol;
        this->qrow = qrow;
        this->qtot = itksw::pix::defs::qtot_set_hit(itksw::pix::defs::QCORE_ZERO_TOT, qcol_off, qrow_off, hit.get_tot());
        this->hitmap = 1 << itksw::pix::defs::qcore_offset_to_index(qcol_off, qrow_off);
    }

    /**
     * @brief Check if the given global column and row addresses are contained in the quarter core described by
     * QCoreHit.
     *
     * @param col The column index
     * @param row The row index
     * @return true if the QCoreHit stores the ToT of the pixel at the given column and row
     */
    inline bool contains(uint16_t col, uint16_t row) const {
        int qcol, qrow, qcol_off, qrow_off;
        std::tie(qcol, qrow, qcol_off, qrow_off) = itksw::pix::defs::global_to_qcore(col, row);
        return qcol == this->qcol && qrow == this->qrow;
    }

    /**
     * @brief Check if the given hit is contained in the quarter core described by QCoreHit BY LOCATION not by
     * ToT.
     *
     * @param hit The hit to check
     * @return true if the QCoreHit stores the ToT of the pixel at the given column and row
     */
    inline bool contains(Hit& hit) const { return contains(hit.get_col(), hit.get_row()); }

    /**
     * @brief Apply a hit to the QCoreHit.
     *
     * @param col The pixel column
     * @param row The pixel row
     * @param tot The pixel ToT
     * @return true if the hit was applied successfully
     * @return false if the hit could not be applied, because the address is not in the quarter core
     */
    inline bool set_hit(uint16_t col, uint16_t row, uint8_t tot) {
        if (contains(col, row)) {
            int qcol, qrow, qcol_off, qrow_off;
            std::tie(qcol, qrow, qcol_off, qrow_off) = itksw::pix::defs::global_to_qcore(col, row);
            this->qtot = itksw::pix::defs::qtot_set_hit(this->qtot, qcol_off, qrow_off, tot);
            this->hitmap = this->hitmap | (1 << itksw::pix::defs::qcore_offset_to_index(qcol_off, qrow_off));
            return true;
        } else {
            return false;
        }
    }

    /**
     * @brief Apply a hit to the QCoreHit using the non-inclusive convention.
     *
     * If the ToT is ZERO_TOT, the location is cleared instead of stored as a hit.
     *
     * @param col The pixel column
     * @param row The pixel row
     * @param tot The pixel ToT
     * @return true if the location belongs to the quarter core
     * @return false if the location is not in the quarter core
     */
    inline bool set_hit_noninclusive(uint16_t col, uint16_t row, uint8_t tot) {
        if (tot == itksw::pix::defs::ZERO_TOT) {
            return clear_hit(col, row);
        }
        return set_hit(col, row, tot);
    }

    /**
     * @brief Apply a hit to the QCoreHit.
     *
     * @param hit The hit to apply
     * @return true if the hit was applied successfully
     * @return false if the hit could not be applied, because the address is not in the quarter core
     */
    inline bool set_hit(Hit& hit) { return set_hit(hit.get_col(), hit.get_row(), hit.get_tot()); }

    /**
     * @brief Apply a hit to the QCoreHit using the non-inclusive convention.
     *
     * If the hit ToT is ZERO_TOT, the location is cleared instead of stored as a hit.
     *
     * @param hit The hit to apply
     * @return true if the location belongs to the quarter core
     * @return false if the location is not in the quarter core
     */
    inline bool set_hit_noninclusive(Hit& hit) { return set_hit_noninclusive(hit.get_col(), hit.get_row(), hit.get_tot()); }

    /**
     * @brief Check if this QCoreHit is equal to another QCoreHit.
     *
     * @param other The other QCoreHit to compare to
     * @return true if the two QCoreHits are equal
     * @return false if the two QCoreHits are not equal
     */
    inline bool clear_hit(uint16_t col, uint16_t row) {
        if (contains(col, row)) {
            int qcol, qrow, qcol_off, qrow_off;
            std::tie(qcol, qrow, qcol_off, qrow_off) = itksw::pix::defs::global_to_qcore(col, row);
            this->qtot = itksw::pix::defs::qtot_set_hit(this->qtot, qcol_off, qrow_off, itksw::pix::defs::ZERO_TOT);
            this->hitmap = this->hitmap & ~(1 << itksw::pix::defs::qcore_offset_to_index(qcol_off, qrow_off));
            return true;
        } else {
            return false;
        }
    }

    /**
     * @brief Clear a hit from the QCoreHit.
     *
     * @param hit The hit to clear
     * @return true if the hit was cleared successfully
     * @return false if the hit was not in the quarter core
     */
    inline bool clear_hit(Hit& hit) { return clear_hit(hit.get_col(), hit.get_row()); }

    /**
     * @brief Get the ToT at an offset within the qcore.
     */
    inline uint8_t get_tot(uint16_t qcol_off, uint16_t qrow_off) const {
        return itksw::pix::defs::qtot_get_hit(qtot, qcol_off, qrow_off);
    }

    /**
     * @brief Check whether a qcore offset stores a hit.
     */
    inline bool has_hit(uint16_t qcol_off, uint16_t qrow_off) const {
        int index = itksw::pix::defs::qcore_offset_to_index(qcol_off, qrow_off);
        return ((hitmap >> index) & 1) == 1;
    }

    /**
     * @brief Check if this QCoreHit is equal to another QCoreHit.
     */
    inline bool operator==(const QCoreHit& other) const {
        return this->qcol == other.qcol && this->qrow == other.qrow && this->qtot == other.qtot &&
               this->hitmap == other.hitmap;
    }

    /**
     * @brief Clear the ToT values of the QCoreHit.
     */
    inline void clear() {
        qtot = itksw::pix::defs::QCORE_ZERO_TOT;
        hitmap = 0;
    }

    /**
     * @brief Check if this QCoreHit has any hits.
     * @return true if the QCoreHit has no hits (all ToT values are 15)
     */
    inline bool is_empty() const { return qtot == itksw::pix::defs::QCORE_ZERO_TOT && hitmap == 0; }

    /**
     * @brief Get the quarter core column
     */
    inline uint16_t get_qcol() const { return qcol; }

    /**
     * @brief Get the quarter core row
     */
    inline uint16_t get_qrow() const { return qrow; }

    /**
     * @brief Get the quarter core ToT values
     */
    inline uint64_t get_qtot() const { return qtot; }

    /**
     * @brief Get the quarter core hitmap
     */
    inline uint16_t get_hitmap() const { return hitmap; }

    /**
     * @brief Set the quarter core column
     *
     * @param qcol The quarter core column index
     */
    inline void set_qcol(uint16_t qcol) { this->qcol = qcol; }

    /**
     * @brief Set the quarter core row
     *
     * @param qrow The quarter core row index
     */
    inline void set_qrow(uint16_t qrow) { this->qrow = qrow; }

    /**
     * @brief Set the quarter core ToT values
     *
     * @param qtot The quarter core ToT values
     */
    inline void set_qtot(uint64_t qtot) { this->qtot = qtot; }

    /**
     * @brief Set the quarter core hitmap
     *
     * @param hitmap The quarter core hitmap
     */
    inline void set_hitmap(uint16_t hitmap) { this->hitmap = hitmap; }

    uint16_t qcol{};
    uint16_t qrow{};
    uint64_t qtot{itksw::pix::defs::QCORE_ZERO_TOT};
    uint16_t hitmap{};
};
static_assert(concepts::QCoreHit<QCoreHit>);
}  // namespace itksw::pix::ds
