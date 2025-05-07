#pragma once

namespace itksw::itkpix::endec {

struct ItkChip {
  static constexpr int nCol = 400;
  static constexpr int nRow = 384;
  static constexpr int nColInCCol = 8;
  static constexpr int nRowInQRow = 2;
  static constexpr int nCCol = nCol / nColInCCol;
  static constexpr int nQRow = nRow / nRowInQRow;
  static constexpr int nPixels = nCol * nRow;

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

  template <typename Func>
  static inline void iterate_by_q_core(Func func) {
    for (int col = 0; col < nCCol; col++) {
      for (int row = 0; row < nQRow; row++) {
        iterate_q_core(col, row, func);
      }
    }
  }
};

enum class ChipType {
    RD53B, RD53C
};

}
