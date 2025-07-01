#pragma once

#include "itkpix-endec/HitMap.hpp"
#include "itkpix-endec/HitMapView.hpp"
#include "itkpix-endec/utils.hpp"

#include <cstdint>
#include <random>

namespace itksw::itkpix::endec {

class HitGen {
public:
  explicit HitGen(uint32_t seed) : seed_(seed), rng_(seed) {}
  virtual ~HitGen() = default;
  virtual bool gen_next(HitMapView& view) = 0;
  void reset() {
    rng_ = std::mt19937(seed_);
  }
protected:
  uint32_t seed_;
  std::mt19937 rng_;
};

bool apply_generator(HitGen& gen, HitVec& vec);
bool apply_generator(HitGen& gen, HitMap& map);

// Places N randomly placed hits on the chip for each event
class FixedOccHitGen : public HitGen {
public:
  FixedOccHitGen(uint32_t seed, int occupancy);
  bool gen_next(HitMapView& map_ref) override;
private:
  int occupancy_;
  std::uniform_int_distribution<uint16_t> col_dist_{0, ItkChip::nCol-1};
  std::uniform_int_distribution<uint16_t> row_dist_{0, ItkChip::nRow-1};
  std::uniform_int_distribution<uint16_t> tot_dist_{0, 14};
};

// Generator, where each Pixel has a fixed probability to be hit,
// meaning the overall chip occupancy can fluctuate.
class FixedProbGenerator : public HitGen {
 public:
  FixedProbGenerator(uint32_t seed, float occupancy);
  bool gen_next(HitMapView& map_ref) override;
private:
  int occupancy_;
  std::uniform_int_distribution<uint32_t> hitProb_{0, 1000000};
  std::uniform_int_distribution<uint8_t> totProb_{0, 14};
};

}
#include "HitMapGenerator.ipp"
