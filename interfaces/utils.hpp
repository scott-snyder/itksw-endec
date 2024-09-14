#pragma once
#include "interfaces/Event.hpp"
#include "interfaces/HitMap.hpp"
namespace itk::data::utils {
static inline Event from_hitmap(HitMap const &hitmap) {
  Event result;
  itkpix::frontend::ItkChip::iterate_by_q_core([&hitmap, &result](uint16_t col, uint16_t row) mutable {
    auto tot = hitmap(col, row);
    if (tot > 0) result.add_hit({col, row, tot});
  });
  return result;
}
static inline HitMap from_event(Event const &event) {
  HitMap result;
  for (auto const &e : event.hits) {
    result.add_hit({e.col, e.row, e.tot});
  }
  return result;
}

}
