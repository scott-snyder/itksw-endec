#pragma once

#include "itkpix-endec/concepts/VectorLike.hpp"
#include "itkpix-endec/ItkChip.hpp"
#include "itkpix-endec/Hit.hpp"
#include "itkpix-endec/HitMap.hpp"
#include "itkpix-endec/utils.hpp"

#include <cstdint>
#include <vector>
#include <iostream>

namespace itksw::itkpix::endec {
namespace detail {
using ItkChip = itksw::itkpix::endec::ItkChip;

template <typename T = std::vector<Hit>>
  requires itksw::itkpix::endec::VectorLike<T, Hit>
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

// Copied from utils:

inline Event from_hitmap(HitMap const &hitmap) {
  Event result;
  ItkChip::iterate_by_q_core([&hitmap, &result](uint16_t col, uint16_t row) mutable {
    auto tot = hitmap(col, row);
    if (tot != ZERO_TOT) result.add_hit({col, row, tot});
  });
  return result;
}

inline HitMap from_event(Event const &event) {
  HitMap result;
  for (auto const &e : event.hits) {
    result.add_hit({e.col, e.row, e.tot});
  }
  return result;
}

}  // namespace itk::data
