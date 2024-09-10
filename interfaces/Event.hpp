#pragma once

#include <cstdint>
#include <vector>
#include <iostream>
#include "concepts/VectorLike.hpp"
#include "interfaces/ItkChip.hpp"

namespace itk::data {
namespace detail {
using ItkChip = itkpix::frontend::ItkChip;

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

template <typename T = std::vector<Hit>>
  requires itk::concepts::VectorLike<T, Hit>
struct Event {
  Event() = default;
  explicit Event(uint16_t tag) : tag(tag) {}
  Event(uint16_t tag, T hits) : tag(tag), hits(std::move(hits)) {}
  Event(const Event& other) = default;
  Event(Event&& other) = default;
  Event& operator=(const Event& other) = default;
  Event& operator=(Event&& other) = default;
  Event(uint16_t tag, size_t reserve) : tag(tag) { hits.reserve(reserve); }
  bool operator==(const Event& other) const { return (tag == other.tag && hits == other.hits); }
  bool operator!=(const Event& other) const { return !(*this == other); }

  uint16_t tag{};
  [[gnu::always_inline]] void add_hit(Hit hit) { hits.emplace_back(hit); }
  T hits;
};
}  // namespace detail

using Event = detail::Event<>;
using Hit = detail::Hit;
}  // namespace itk::data
