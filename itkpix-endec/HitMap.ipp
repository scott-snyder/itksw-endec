#pragma once
#include "itkpix-endec/interface/endec.hpp"
#include "itkpix-endec/utils.hpp"


namespace itksw::itkpix::endec {

// Constructors

HitMap::HitMap() {
    clear();
}

HitMap::HitMap(const HitMap &other) {
    tots = ChipArray(other.tots);
}

HitMap::HitMap(const std::vector<QCoreHit>& qcore_vec) {
    clear();
    for (const auto& h : qcore_vec) {
        set_qcore(h.get_qcol(), h.get_qrow(), h.get_qtot());
    }
}


// Helper functions

int count_hits(const HitMap& hitmap) {
  int count = 0;
  hitmap.iterate_hits([&] (Hit hit) {
    (void)hit; // declare unused
    count += 1;
  });
  return count;
}

double occupancy(const HitMap& hitmap) {
  return static_cast<double>(count_hits(hitmap)) / ItkChip::nPixels;
}


}
