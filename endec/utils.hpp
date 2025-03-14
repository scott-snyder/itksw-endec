#pragma once

#include "endec/Event.hpp"
#include "endec/HitMap.hpp"
#include "interface/options.hpp"

namespace itk::itkpix::endec {

int reserved_bits(Options& options);

inline Event from_hitmap(HitMap const &hitmap) {
  Event result;
  ItkChip::iterate_by_q_core([&hitmap, &result](uint16_t col, uint16_t row) mutable {
    auto tot = hitmap(col, row);
    if (tot > 0) result.add_hit({col, row, tot});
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

}
