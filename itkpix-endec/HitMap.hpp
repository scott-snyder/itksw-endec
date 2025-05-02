#pragma once

#include <cstdlib>
#include <array>
#include <memory>

#include "itkpix-endec/ItkChip.hpp"
#include "itkpix-endec/ChipArray.hpp"
#include "itkpix-endec/Hit.hpp"
#include "itkpix-endec/QCoreHit.hpp"

namespace itksw::itkpix::endec {

// need to declare because of circular dependency HitMap <=> HitVec
struct HitVec; 

struct HitMap final {
  // Constructors
  HitMap();
  HitMap(const HitMap &other);
  HitMap(HitMap &&other) noexcept = default;
  explicit HitMap(const HitVec& hit_vec);
  explicit HitMap(const std::vector<QCoreHit>& qcore_vec);
  // Destructor
  ~HitMap() = default;

  // Standard operators
  HitMap& operator=(const HitMap &other) = default;
  HitMap& operator=(HitMap &&other) noexcept = default;
  bool operator==(const HitMap &other) const = default;
  bool operator!=(const HitMap &other) const = default;

  const uint16_t& operator()(uint16_t col, uint16_t row) const;
  uint16_t& operator()(uint16_t col, uint16_t row);

  // Interface concept functions
  void clear();
  uint16_t get_hit(uint16_t col, uint16_t row) const;
  void set_hit(uint16_t col, uint16_t row, uint16_t tot);
  uint64_t get_qcore(uint16_t qcol, uint16_t qrow) const;
  void set_qcore(uint16_t qcol, uint16_t qrow, uint64_t qtot);
  uint32_t get_status(); // to be deleted...

  // Others
  void set_hit(Hit& hit);

  // Iterating
  using PixelHitFn = std::function<void(uint16_t col, uint16_t row, uint16_t tot)>;
  void iterate_hits(PixelHitFn fn) const;
  
  ChipArray<uint16_t> tots;
};

// Helper functions

// Outside of HitMap class to make it work with e.g. HitVec as well
int count_hits(const HitMap& hitmap);
double occupancy(const HitMap& hitmap);

}
