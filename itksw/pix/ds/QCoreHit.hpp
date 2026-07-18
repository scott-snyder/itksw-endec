#pragma once

#include <cstdint>

#include "itksw/pix/defs/ChipUtils.hpp"
#include "itksw/pix/ds/Hit.hpp"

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
    QCoreHit() : qcol(-1), qrow(-1), qtot(defs::QCORE_ZERO_TOT), hitmap(0) {
    }  // NOLINT(modernize-use-equals-default)

    /**
     * @brief Construct a new QCoreHit object
     * @param qcol The quarter core column index
     * @param qrow The quarter core row index
     * @param qtot The quarter core ToT values
     */
    QCoreHit(uint16_t qcol, uint16_t qrow, uint64_t qtot)
        : qcol(qcol), qrow(qrow), qtot(qtot), hitmap(defs::hitmap_from_qtot(qtot)) {
    }

    /**
     * @brief Construct a new QCoreHit object
     * @param qcol The quarter core column index
     * @param qrow The quarter core row index
     * @param qtot The quarter core ToT values
     * @param hitmap Explicit hitmap specifying which ToT entries are valid hits
     */
    QCoreHit(uint16_t qcol, uint16_t qrow, uint64_t qtot, uint16_t hitmap)
        : qcol(qcol), qrow(qrow), qtot(qtot), hitmap(hitmap) {
    }

    /**
     * @brief Create a QCoreHit from a single hit
     * @param hit The hit to create the QCoreHit from
     */
    explicit QCoreHit(Hit& hit) {
        int qcol;
        int qrow;
        int qcol_off;
        int qrow_off;
        std::tie(qcol, qrow, qcol_off, qrow_off) = defs::global_to_qcore(hit.get_col(), hit.get_row());
        this->qcol = qcol;
        this->qrow = qrow;
        this->qtot = defs::qtot_set_hit(defs::QCORE_ZERO_TOT, qcol_off, qrow_off, hit.get_tot());
        this->hitmap = 1 << defs::qcore_offset_to_index(qcol_off, qrow_off);
    }

    /**
     * @brief Check if the given global column and row addresses are contained in the quarter core described by
     * QCoreHit.
     *
     * @param col The column index
     * @param row The row index
     * @return true if the QCoreHit stores the ToT of the pixel at the given column and row
     */
    bool contains(uint16_t col, uint16_t row) const {  // NOLINT(misc-no-recursion)
        int qcol;
        int qrow;
        int qcol_off;
        int qrow_off;
        std::tie(qcol, qrow, qcol_off, qrow_off) = defs::global_to_qcore(col, row);
        return qcol == this->qcol && qrow == this->qrow;
    }

    /**
     * @brief Check if the given hit is contained in the quarter core described by QCoreHit BY LOCATION not by
     * ToT.
     *
     * @param hit The hit to check
     * @return true if the QCoreHit stores the ToT of the pixel at the given column and row
     */
    bool contains(Hit& hit) const {  // NOLINT(misc-no-recursion)
        return contains(hit.get_col(), hit.get_row());
    }

    /**
     * @brief Apply a hit to the QCoreHit.
     *
     * @param col The pixel column
     * @param row The pixel row
     * @param tot The pixel ToT
     * @return true if the hit was applied successfully
     * @return false if the hit could not be applied, because the address is not in the quarter core
     */
    bool set_hit(uint16_t col, uint16_t row, uint8_t tot) {  // NOLINT(misc-no-recursion)
        if (contains(col, row)) {
            int qcol;
            int qrow;
            int qcol_off;
            int qrow_off;
            std::tie(qcol, qrow, qcol_off, qrow_off) = defs::global_to_qcore(col, row);
            this->qtot = defs::qtot_set_hit(this->qtot, qcol_off, qrow_off, tot);
            this->hitmap = this->hitmap | (1 << defs::qcore_offset_to_index(qcol_off, qrow_off));
            return true;
        }
        return false;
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
    bool set_hit_noninclusive(uint16_t col, uint16_t row, uint8_t tot) {  // NOLINT(misc-no-recursion)
        if (tot == defs::ZERO_TOT) {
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
    bool set_hit(Hit& hit) {  // NOLINT(misc-no-recursion)
        return set_hit(hit.get_col(), hit.get_row(), hit.get_tot());
    }

    /**
     * @brief Apply a hit to the QCoreHit using the non-inclusive convention.
     *
     * If the hit ToT is ZERO_TOT, the location is cleared instead of stored as a hit.
     *
     * @param hit The hit to apply
     * @return true if the location belongs to the quarter core
     * @return false if the location is not in the quarter core
     */
    bool set_hit_noninclusive(Hit& hit) {  // NOLINT(misc-no-recursion)
        return set_hit_noninclusive(hit.get_col(), hit.get_row(), hit.get_tot());
    }

    /**
     * @brief Check if this QCoreHit is equal to another QCoreHit.
     *
     * @param other The other QCoreHit to compare to
     * @return true if the two QCoreHits are equal
     * @return false if the two QCoreHits are not equal
     */
    bool clear_hit(uint16_t col, uint16_t row) {  // NOLINT(misc-no-recursion)
        if (contains(col, row)) {
            int qcol;
            int qrow;
            int qcol_off;
            int qrow_off;
            std::tie(qcol, qrow, qcol_off, qrow_off) = defs::global_to_qcore(col, row);
            this->qtot = defs::qtot_set_hit(this->qtot, qcol_off, qrow_off, defs::ZERO_TOT);
            this->hitmap = this->hitmap & ~(1 << defs::qcore_offset_to_index(qcol_off, qrow_off));
            return true;
        }
        return false;
    }

    /**
     * @brief Clear a hit from the QCoreHit.
     *
     * @param hit The hit to clear
     * @return true if the hit was cleared successfully
     * @return false if the hit was not in the quarter core
     */
    bool clear_hit(Hit& hit) {  // NOLINT(misc-no-recursion)
        return clear_hit(hit.get_col(), hit.get_row());
    }

    /**
     * @brief Reset this QCoreHit to hold a single hit at the given qcore location and offset.
     *
     * The caller must have already resolved the global coordinates into qcore column/row and the
     * in-qcore offsets (e.g. via defs::global_to_qcore), avoiding a redundant div/mod here.
     *
     * @param qcol_ The quarter core column index
     * @param qrow_ The quarter core row index
     * @param qcol_off The in-qcore column offset
     * @param qrow_off The in-qcore row offset
     * @param tot The pixel ToT
     */
    void reset_to(uint16_t qcol_, uint16_t qrow_, int qcol_off, int qrow_off, uint8_t tot) {
        int index = defs::qcore_offset_to_index(qcol_off, qrow_off);
        this->qcol = qcol_;
        this->qrow = qrow_;
        this->qtot = defs::qtot_set_hit(defs::QCORE_ZERO_TOT, qcol_off, qrow_off, tot);
        this->hitmap = static_cast<uint16_t>(1U << index);
    }

    /**
     * @brief Add a hit at a precomputed in-qcore offset, assuming it belongs to this QCoreHit.
     *
     * Unlike set_hit(col,row,tot), this performs no bounds/containment check and no coordinate
     * conversion; the caller guarantees the offset is within this quarter core.
     *
     * @param qcol_off The in-qcore column offset
     * @param qrow_off The in-qcore row offset
     * @param tot The pixel ToT
     */
    void set_offset_hit(int qcol_off, int qrow_off, uint8_t tot) {
        int index = defs::qcore_offset_to_index(qcol_off, qrow_off);
        int shift = index * 4;
        this->qtot = (this->qtot & ~(0xfUL << shift)) | ((static_cast<uint64_t>(tot) & 0xfUL) << shift);
        this->hitmap = static_cast<uint16_t>(this->hitmap | (1U << index));
    }

    /**
     * @brief Get the ToT at an offset within the qcore.
     */
    uint8_t get_tot(uint16_t qcol_off, uint16_t qrow_off) const {
        return defs::qtot_get_hit(qtot, qcol_off, qrow_off);
    }

    /**
     * @brief Check whether a qcore offset stores a hit.
     */
    bool has_hit(uint16_t qcol_off, uint16_t qrow_off) const {
        int index = defs::qcore_offset_to_index(qcol_off, qrow_off);
        return ((hitmap >> index) & 1) == 1;
    }

    /**
     * @brief Check if this QCoreHit is equal to another QCoreHit.
     */
    bool operator==(const QCoreHit& other) const {
        return this->qcol == other.qcol && this->qrow == other.qrow && this->qtot == other.qtot &&
               this->hitmap == other.hitmap;
    }

    /**
     * @brief Clear the ToT values of the QCoreHit.
     */
    void clear() {
        qtot = defs::QCORE_ZERO_TOT;
        hitmap = 0;
    }

    /**
     * @brief Check if this QCoreHit has any hits.
     * @return true if the QCoreHit has no hits (all ToT values are 15)
     */
    bool is_empty() const {
        return qtot == defs::QCORE_ZERO_TOT && hitmap == 0;
    }

    /**
     * @brief Get the quarter core column
     */
    uint16_t get_qcol() const {
        return qcol;
    }

    /**
     * @brief Get the quarter core row
     */
    uint16_t get_qrow() const {
        return qrow;
    }

    /**
     * @brief Get the quarter core ToT values
     */
    uint64_t get_qtot() const {
        return qtot;
    }

    /**
     * @brief Get the quarter core hitmap
     */
    uint16_t get_hitmap() const {
        return hitmap;
    }

    /**
     * @brief Set the quarter core column
     *
     * @param qcol The quarter core column index
     */
    void set_qcol(uint16_t qcol) {
        this->qcol = qcol;
    }

    /**
     * @brief Set the quarter core row
     *
     * @param qrow The quarter core row index
     */
    void set_qrow(uint16_t qrow) {
        this->qrow = qrow;
    }

    /**
     * @brief Set the quarter core ToT values
     *
     * @param qtot The quarter core ToT values
     */
    void set_qtot(uint64_t qtot) {
        this->qtot = qtot;
    }

    /**
     * @brief Set the quarter core hitmap
     *
     * @param hitmap The quarter core hitmap
     */
    void set_hitmap(uint16_t hitmap) {
        this->hitmap = hitmap;
    }

    uint16_t qcol{};
    uint16_t qrow{};
    uint64_t qtot{defs::QCORE_ZERO_TOT};
    uint16_t hitmap{};
};
}  // namespace itksw::pix::ds
