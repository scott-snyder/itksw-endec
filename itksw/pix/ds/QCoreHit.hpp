#pragma once

#include <cstdint>

#include "itksw/pix/ds/Hit.hpp"
#include "itksw/pix/endec/utils.hpp"

namespace itksw::pix::ds {

/**
 * @brief Stores the 16 ToT values of a quarter core of the ITkPix.
 *
 * In this version, the ToT values are stored as 64 bits, where each 4 bits represent a ToT value of a pixel.
 * The ToT values are stored as sent from the chip, so 0-14 for a hit and 15 for empty.
 * This means that one cannot store (invalid) hits with ToT 15, which might be desired for
 * testing error cases.
 * For this the QCoreInclusive alternative can be used.
 */
struct QCoreHit {
    /**
     * @brief Construct a new QCoreHit object with invalid values
     */
    inline QCoreHit() : qcol(-1), qrow(-1), qtot(itksw::pix::endec::QCORE_ZERO_TOT) {}

    /**
     * @brief Construct a new QCoreHit object
     * @param qcol The quarter core column index
     * @param qrow The quarter core row index
     * @param qtot The quarter core ToT values
     */
    inline QCoreHit(uint16_t qcol, uint16_t qrow, uint64_t qtot) : qcol(qcol), qrow(qrow), qtot(qtot) {}

    /**
     * @brief Create a QCoreHit from a single hit
     * @param hit The hit to create the QCoreHit from
     */
    inline QCoreHit(Hit& hit) {
        int qcol, qrow, qcol_off, qrow_off;
        std::tie(qcol, qrow, qcol_off, qrow_off) = itksw::pix::endec::global_to_qcore(hit.get_col(), hit.get_row());
        this->qcol = qcol;
        this->qrow = qrow;
        this->qtot = itksw::pix::endec::qtot_set_hit(itksw::pix::endec::QCORE_ZERO_TOT, qcol_off, qrow_off, hit.get_tot());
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
        std::tie(qcol, qrow, qcol_off, qrow_off) = itksw::pix::endec::global_to_qcore(col, row);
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
            std::tie(qcol, qrow, qcol_off, qrow_off) = itksw::pix::endec::global_to_qcore(col, row);
            this->qtot = itksw::pix::endec::qtot_set_hit(this->qtot, qcol_off, qrow_off, tot);
            return true;
        } else {
            return false;
        }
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
     * @brief Check if this QCoreHit is equal to another QCoreHit.
     *
     * @param other The other QCoreHit to compare to
     * @return true if the two QCoreHits are equal
     * @return false if the two QCoreHits are not equal
     */
    inline bool operator==(const QCoreHit& other) const {
        return this->qcol == other.qcol && this->qrow == other.qrow && this->qtot == other.qtot;
    }

    /**
     * @brief Clear the ToT values of the QCoreHit.
     */
    inline void clear() { qtot = itksw::pix::endec::QCORE_ZERO_TOT; }

    /**
     * @brief Check if this QCoreHit has any hits.
     * @return true if the QCoreHit has no hits (all ToT values are 15)
     */
    inline bool is_empty() const { return qtot == itksw::pix::endec::QCORE_ZERO_TOT; }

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

    uint16_t qcol{};
    uint16_t qrow{};
    uint64_t qtot{itksw::pix::endec::QCORE_ZERO_TOT};
};
static_assert(itksw::pix::endec::concepts::QCoreHit<QCoreHit>);
}  // namespace itksw::pix::ds
