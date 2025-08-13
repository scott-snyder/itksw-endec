#include "itksw/pix/endec/HitMapGenerator.hpp"

namespace itksw::pix::endec {

bool apply_generator(HitGen& gen, HitVec& vec) {
  HitMapView view(vec);
  return gen.gen_next(view);
}

bool apply_generator(HitGen& gen, HitMap& map) {
  HitMapView view(map);
  return gen.gen_next(view);
}

// FixedOccHitGen

FixedOccHitGen::FixedOccHitGen(uint32_t seed, int occupancy) : HitGen(seed), occupancy_(occupancy) {
  // Implementation should be reviewed for large occupancies,
  // because discarding Hit candidates when they are already occupied
  // becomes costly at high occupancies
  assert(occupancy <= ItkChip::nPixels / 2);
}

bool FixedOccHitGen::gen_next(HitMapView& map_ref) {
  map_ref.clear();
  for (int i = 0; i < occupancy_; i++) {
    uint16_t col = col_dist_(rng_);
    uint16_t row = row_dist_(rng_);
    uint16_t tot = tot_dist_(rng_);
    Hit candidate(col, row, tot);
    if (map_ref.get_hit(col, row) == ZERO_TOT) {
      map_ref.set_hit(col, row, tot);
    } else {
      i--;  // retry
    }
  }
  return true;
}

// FixedProbGenerator

FixedProbGenerator::FixedProbGenerator(uint32_t seed, float occupancy)
    : HitGen(seed), occupancy_(static_cast<int>(occupancy * 1000000)) {}

bool FixedProbGenerator::gen_next(HitMapView& map_ref) {
  map_ref.clear();
  ItkChip::iterate_by_q_core([this, &map_ref](uint16_t col, uint16_t row) {
    auto hit_prob = hitProb_(rng_);
    if (hit_prob < occupancy_) {
      auto tot = totProb_(rng_);
      map_ref.set_hit(col, row, tot);
    }
  });
  return true;
}

}  // namespace itksw::pix::endec
