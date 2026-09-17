// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <cstddef>
#include <cstdint>

#include "itksw/pix/defs/ChipUtils.hpp"

namespace itksw::pix::ds {

/**
 * @brief A hit in an ITkPix pixel.
 *
 * The ToT is stored as sent from the chip, so 0-14 for a hit and 15 for empty.
 */
struct Hit {
    /**
     * @brief Construct a new Hit object from another
     *
     * @param other The source hit
     */
    Hit(const Hit& other) = default;
    /**
     * @brief Construct a new Hit object from another
     *
     * @param other The source hit
     */
    Hit(Hit&& other) = default;
    /**
     * @brief Assign a hit
     *
     * @param other The source hit
     * @return Hit& The modified hit
     */
    Hit& operator=(const Hit& other) = default;
    /**
     * @brief Assign a hit
     *
     * @param other The source hit
     * @return Hit& The modified hit
     */
    Hit& operator=(Hit&& other) = default;

    // Satisfy concept
    /**
     * @brief Construct a new Hit object (0, 0, 0)
     */
    Hit() = default;
    /**
     * @brief Destroy the Hit object
     */
    ~Hit() noexcept = default;
    /**
     * @brief Construct a new Hit object from the coordinates
     *
     * @param col The pixel column
     * @param row The pixel row
     * @param tot The pixel ToT
     */
    Hit(uint16_t col, uint16_t row, uint16_t tot) : col(col), row(row), tot(tot) {
    }

    /**
     * @brief Check equality by value
     *
     * @param other The hit to check against
     * @return Equality?
     */
    bool operator==(const Hit& other) const {
        return col == other.col && row == other.row && tot == other.tot;
    }
    /**
     * @brief Check inequality by value
     *
     * @param other The hit to check against
     * @return Inequality?
     */
    bool operator!=(const Hit& other) const {
        return !(*this == other);
    }

    /**
     * @brief Set ToT to that of an empty hit.
     */
    void clear() {
        tot = defs::ZERO_TOT;
    }

    /**
     * @brief Get the pixel column
     *
     * @return uint16_t The pixel column
     */
    uint16_t get_col() const {
        return col;
    }

    /**
     * @brief Get the pixel row
     *
     * @return uint16_t The pixel row
     */
    uint16_t get_row() const {
        return row;
    }
    /**
     * @brief Get the pixel ToT
     *
     * @return uint16_t The pixel ToT
     */
    uint16_t get_tot() const {
        return tot;
    }

    /**
     * @brief Set the pixel column address
     *
     * @param col The pixel column
     */
    void set_col(uint16_t col) {
        assert(col <= defs::ItkChip::N_COL - 1);
        this->col = col;
    }

    /**
     * @brief Set the pixel row address
     *
     * @param row The pixel row
     */
    void set_row(uint16_t row) {
        assert(row <= defs::ItkChip::N_ROW - 1);
        this->row = row;
    }

    /**
     * @brief Set the pixel ToT
     *
     * @param tot The pixel ToT
     */
    void set_tot(uint16_t tot) {
        assert(tot <= 15);
        this->tot = tot;
    }

    /**
     * @brief Get the quarter core index of the hit
     *
     * The index is the shift one needs to apply to 1 to get the mask in a hitmap,
     * or the shift one needs to apply to 0xf to get the ToT in a QToT value.
     *
     * @return size_t The quarter core index
     */
    size_t get_qcore_index() const {
        int qcol;
        int qrow;
        int qcoff;
        int qroff;
        std::tie(qcol, qrow, qcoff, qroff) = defs::global_to_qcore(col, row);
        assert(qcol >= 0);
        assert(qrow >= 0);
        return (qcol * defs::ItkChip::N_Q_ROW) + qrow;
    }

    /**
     * @brief The pixel column address
     */
    uint16_t col{};
    /**
     * @brief The pixel row address
     */
    uint16_t row{};
    /**
     * @brief The pixel ToT
     */
    uint16_t tot{};
};

}  // namespace itksw::pix::ds
