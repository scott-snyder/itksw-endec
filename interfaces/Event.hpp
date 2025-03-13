#pragma once

#include <cstdint>
#include <vector>
#include <iostream>
#include "interfaces/ItkChip.hpp"
#include "concepts/VectorLike.hpp"
#include "interfaces/Hit.hpp"

namespace itk::itkpix::endec {
namespace detail {
using ItkChip = itk::itkpix::endec::ItkChip;

template <typename T = std::vector<Hit>>
  requires itk::itkpix::endec::VectorLike<T, Hit>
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
  [[gnu::always_inline]] void add_hit(Hit hit) {hits.emplace_back(hit);}
  [[gnu::always_inline]] void add_hits(Hit const *hit, size_t n) { hits.insert(hits.end(), hit, hit + n); }
  T hits;
};
}  // namespace detail

using Event = detail::Event<>;
}  // namespace itk::data
