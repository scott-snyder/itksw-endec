#pragma once
#include <cstdint>

namespace itk::data {
struct Hit {
  Hit() = default;
  Hit(uint16_t col, uint16_t row, uint16_t tot) : col(col), row(row), tot(tot) {}
  Hit(const Hit& other) = default;
  Hit(Hit&& other) = default;
  Hit& operator=(const Hit& other) = default;
  Hit& operator=(Hit&& other) = default;
  bool operator==(const Hit& other) const { return col == other.col && row == other.row && tot == other.tot; }
  bool operator!=(const Hit& other) const { return !(*this == other); }
  uint16_t col{};
  uint16_t row{};
  uint16_t tot{};
};
}