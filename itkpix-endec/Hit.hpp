#pragma once

#include <cstdint>
#include <cstddef>
#include "utils.hpp"

namespace itksw::itkpix::endec {
struct Hit {
  Hit(const Hit& other) = default;
  Hit(Hit&& other) = default;
  Hit& operator=(const Hit& other) = default;
  Hit& operator=(Hit&& other) = default;

  // Satisfy concept
  Hit() = default;
  ~Hit() noexcept = default;
  inline Hit(uint16_t col, uint16_t row, uint16_t tot) : col(col), row(row), tot(tot) {}
  inline bool operator==(const Hit& other) const {
    return col == other.col && row == other.row && tot == other.tot;
  }
  inline bool operator!=(const Hit& other) const {
    return !(*this == other);
  }

  inline void clear() { tot = ZERO_TOT; }
  inline uint16_t get_col() const { return col; }
  inline uint16_t get_row() const { return row; }
  inline uint16_t get_tot() const { return tot; }
  inline void set_col(uint16_t col) {
    assert(col <= ItkChip::nCol - 1);
    this->col = col;
  }
  inline void set_row(uint16_t row) {
    assert(col <= ItkChip::nRow - 1);
    this->row = row;
  }
  inline void set_tot(uint16_t tot) {
    assert(tot <= 15);
    this->tot = tot;
  }

  inline size_t get_qcore_index() const {
    int qcol, qrow, qcoff, qroff;
    std::tie(qcol, qrow, qcoff, qroff) = global_to_qcore(col, row);
    assert(qcol >= 0);
    assert(qrow >= 0);
    return qcol * ItkChip::nQRow + qrow;
  }

  uint16_t col{};
  uint16_t row{};
  uint16_t tot{};
};

static_assert(itk::itkpix::endec::concepts::Hit<Hit>);

}
