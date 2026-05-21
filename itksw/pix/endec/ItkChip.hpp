#pragma once

namespace itksw::pix::endec {

/**
 * @brief The ITkPix chip definitions.
 *
 * This defines the number of columns, rows, and the number of pixels in the chip.
 * It also provides methods to iterate over the QCore coordinates.
 */
struct ItkChip {
    /**
     * @brief The number of pixel columns in the chip.
     */
    static constexpr int nCol = 400;
    /**
     * @brief The number of pixel rows in the chip.
     */
    static constexpr int nRow = 384;
    /**
     * @brief The number of pixel columns in a quarter core.
     */
    static constexpr int nColInCCol = 8;
    /**
     * @brief The number of pixel rows in a quarter core.
     */
    static constexpr int nRowInQRow = 2;
    /**
     * @brief The number of quarter core columns in a chip.
     */
    static constexpr int nCCol = nCol / nColInCCol;
    /**
     * @brief The number of quarter core rows in a chip.
     */
    static constexpr int nQRow = nRow / nRowInQRow;
    /**
     * @brief The total number of pixels in the chip.
     */
    static constexpr int nPixels = nCol * nRow;

    /**
     * @brief Iterate over the global pixel addresses in a quarter core.
     *
     * @tparam Func The function type to call for each pixel
     * @param c_col The column address of the quarter core
     * @param q_row The row address of the quarter core
     * @param func The function to call for each pixel, using the global pixel coordinates
     */
    template <typename Func>
    static inline void iterate_q_core(int c_col, int q_row, Func func) {
        int end_col = c_col * nColInCCol;
        int end_row = q_row * nRowInQRow;
        int start_col = end_col + nColInCCol - 1;
        int start_row = end_row + nRowInQRow - 1;

        for (int col = start_col; col >= end_col; col--) {
            for (int row = start_row; row >= end_row; row--) {
                func(col, row);
            }
        }
    }

    /**
     * @brief Iterate over all quarter cores in the chip.
     *
     * @tparam Func The function type to call for each pixel
     * @param func The function to call for each pixel, using the global pixel coordinates
     */
    template <typename Func>
    static inline void iterate_by_q_core(Func func) {
        for (int col = 0; col < nCCol; col++) {
            for (int row = 0; row < nQRow; row++) {
                iterate_q_core(col, row, func);
            }
        }
    }
};

/**
 * @brief The chip type, either RD53B or RD53C.
 */
enum class ChipType { RD53B, RD53C };

}  // namespace itksw::pix::endec
