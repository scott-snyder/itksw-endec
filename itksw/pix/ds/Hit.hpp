#pragma once

#include <cstddef>
#include <cstdint>

#include "itksw/pix/endec/concepts/DataFmt.hpp"
#include "itksw/pix/endec/utils.hpp"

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
    inline Hit(uint16_t col, uint16_t row, uint16_t tot)
        : col(col), row(row), tot(tot) {}

    /**
     * @brief Check equality by value
     *
     * @param other The hit to check against
     * @return Equality?
     */
    inline bool operator==(const Hit& other) const {
        return col == other.col && row == other.row && tot == other.tot;
    }
    /**
     * @brief Check inequality by value
     *
     * @param other The hit to check against
     * @return Inequality?
     */
    inline bool operator!=(const Hit& other) const {
        return !(*this == other);
    }

    /**
     * @brief Set ToT to that of an empty hit.
     */
    inline void clear() {
        tot = itksw::pix::endec::ZERO_TOT;
    }

    /**
     * @brief Get the pixel column
     *
     * @return uint16_t The pixel column
     */
    inline uint16_t get_col() const {
        return col;
    }

    /**
     * @brief Get the pixel row
     *
     * @return uint16_t The pixel row
     */
    inline uint16_t get_row() const {
        return row;
    }
    /**
     * @brief Get the pixel ToT
     *
     * @return uint16_t The pixel ToT
     */
    inline uint16_t get_tot() const {
        return tot;
    }

    /**
     * @brief Set the pixel column address
     *
     * @param col The pixel column
     */
    inline void set_col(uint16_t col) {
        assert(col <= itksw::pix::endec::ItkChip::nCol - 1);
        this->col = col;
    }

    /**
     * @brief Set the pixel row address
     *
     * @param row The pixel row
     */
    inline void set_row(uint16_t row) {
        assert(row <= itksw::pix::endec::ItkChip::nRow - 1);
        this->row = row;
    }

    /**
     * @brief Set the pixel ToT
     *
     * @param tot The pixel ToT
     */
    inline void set_tot(uint16_t tot) {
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
    inline size_t get_qcore_index() const {
        int qcol, qrow, qcoff, qroff;
        std::tie(qcol, qrow, qcoff, qroff) = itksw::pix::endec::global_to_qcore(col, row);
        assert(qcol >= 0);
        assert(qrow >= 0);
        return qcol * itksw::pix::endec::ItkChip::nQRow + qrow;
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

static_assert(itksw::pix::endec::concepts::Hit<Hit>);

}  // namespace itksw::pix::ds
