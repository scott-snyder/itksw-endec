#pragma once

#include <cstdlib>
#include <array>
#include <memory>
#include <functional>

#include "itkpix-endec/ItkChip.hpp"
#include "itkpix-endec/ChipArray.hpp"

namespace itksw::itkpix::endec {

struct HitSum final {
  using sum_t = int;
  
  // Constructors
  HitSum();
  HitSum(const HitSum& other);
  HitSum(HitSum&& other) noexcept = default;
  // Destructor
  ~HitSum() = default;

  // Standard operators
  HitSum& operator=(const HitSum &other) = default;
  HitSum& operator=(HitSum &&other) noexcept = default;
  bool operator==(const HitSum &other) const = default;
  bool operator!=(const HitSum &other) const = default;

  const sum_t& operator()(uint16_t col, uint16_t row) const;
  sum_t& operator()(uint16_t col, uint16_t row);

  // Interface concept functions
  void add_hit(uint16_t col, uint16_t row);
  void add_qcore(uint16_t qcol, uint16_t qrow, uint16_t hitmap);
  sum_t get_sum(uint16_t col, uint16_t row);
  void clear();
  uint32_t get_status(); // to be deleted...

  ChipArray<sum_t> sums;
};

}
