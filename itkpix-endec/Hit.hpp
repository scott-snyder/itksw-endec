#pragma once

#include <cstdint>
#include <cstddef>

namespace itksw::itkpix::endec {
struct Hit {
  Hit(const Hit& other) = default;
  Hit(Hit&& other) = default;
  Hit& operator=(const Hit& other) = default;
  Hit& operator=(Hit&& other) = default;
  bool operator!=(const Hit& other) const;
  
  // Satisfy concept
  Hit() = default;
  ~Hit() noexcept = default;
  Hit(uint16_t col, uint16_t row, uint16_t tot);
  bool operator==(const Hit& other) const;

  void clear();
  uint16_t get_col() const;
  uint16_t get_row() const;
  uint16_t get_tot() const;
  void set_col(uint16_t col);
  void set_row(uint16_t row);
  void set_tot(uint16_t tot);

  size_t get_qcore_index() const;

  uint16_t col{};
  uint16_t row{};
  uint16_t tot{};
};
}
