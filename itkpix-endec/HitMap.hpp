#pragma once

#include <cstdlib>
#include <iostream>
#include <array>
#include <memory>

#include "itkpix-endec/ItkChip.hpp"
#include "itkpix-endec/Hit.hpp"
#include "itkpix-endec/QCoreHit.hpp"

namespace itksw::itkpix::endec {

// need to declare because of circular dependency HitMap <=> HitVec
struct HitVec; 

struct HitMap final {
  using ArrayType = std::array<std::array<uint16_t, ItkChip::nRow>, ItkChip::nCol>;
  using ArrayPointerType = std::unique_ptr<ArrayType>;
  
  // Constructors
  HitMap();
  HitMap(const HitMap &other);
  HitMap(HitMap &&other) noexcept;
  HitMap(const HitVec& hit_vec);
  HitMap(const std::vector<QCoreHit>& qcore_vec);
  // Destructor
  ~HitMap();

  // Standard operators
  HitMap& operator=(const HitMap &other);
  HitMap& operator=(HitMap &&other) noexcept;
  const uint16_t& operator()(uint16_t col, uint16_t row) const;
  uint16_t& operator()(uint16_t col, uint16_t row);
  bool operator==(const HitMap &other) const;
  bool operator!=(const HitMap &other) const;

  // Helper functions
  void fill_all(uint16_t value);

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
  using PixelIterFN = std::function<void(uint16_t col, uint16_t row, uint16_t tot)>;
  void iterate_hits(PixelIterFN fn) const;
  void iterate_pixels(PixelIterFN fn) const;
  
  ArrayPointerType tots;
};

// Helper functions

// Outside of HitMap class to make it work with e.g. HitVec as well
int count_hits(const HitMap& hitmap);
double occupancy(const HitMap& hitmap);

}
