#pragma once

#include <cstdlib>
#include <vector>

#include "itkpix-endec/ChipArray.hpp"
#include "itkpix-endec/Hit.hpp"
#include "itkpix-endec/QCoreHit.hpp"
#include "itkpix-endec/utils.hpp"

namespace itksw::itkpix::endec {


struct HitMap final {
  ChipArray<uint16_t> tots;

  // Constructors
  inline HitMap();
  inline HitMap(const HitMap &other);
  inline HitMap(HitMap &&other) noexcept = default;
  template<typename Vec> explicit inline HitMap(const Vec& hit_vec) {
    clear();
    for (auto hit : hit_vec.hits) {
        set_hit(hit);
    }
  }
  explicit inline HitMap(const std::vector<QCoreHit>& qcore_vec);
  // Destructor
  inline ~HitMap() = default;

  // Standard operators
  inline HitMap& operator=(const HitMap &other) = default;
  inline HitMap& operator=(HitMap &&other) noexcept = default;
  inline bool operator==(const HitMap &other) const = default;
  inline bool operator!=(const HitMap &other) const = default;

  inline const uint16_t& operator()(uint16_t col, uint16_t row) const { return tots(col, row); }
  inline uint16_t& operator()(uint16_t col, uint16_t row) { return tots(col, row); }

  // Interface concept functions
  inline void clear() { tots.fill_all(ZERO_TOT); }
  inline uint16_t get_hit(uint16_t col, uint16_t row) const { return tots(col, row); }
  inline void set_hit(uint16_t col, uint16_t row, uint16_t tot) { tots(col, row) = tot; }
  inline uint64_t get_qcore(uint16_t qcol, uint16_t qrow) const {
    auto qtot = 0;
    for (int col_off = 0; col_off < 8; col_off++) {
      for (int row_off = 0; row_off < 2; row_off++) {
        int col;
        int row;
        std::tie(col, row) = qcore_to_global(qcol, qrow, col_off, row_off);
        auto tot = get_hit(col, row);
        qtot = qtot_set_hit(qtot, col_off, row_off, tot);
      }
    }
    return qtot;
  }
  inline void set_qcore(uint16_t qcol, uint16_t qrow, uint64_t qtot) {
    for (int col_off = 0; col_off < 8; col_off++) {
      for (int row_off = 0; row_off < 2; row_off++) {
        int col;
        int row;
        std::tie(col, row) = qcore_to_global(qcol, qrow, col_off, row_off);
        auto tot = qtot_get_hit(qtot, col_off, row_off);
        set_hit(col, row, tot);
      }
    }
  }
  static inline uint32_t get_status() { return 0; }  // don't use, to be deleted...

  // Others
  inline void set_hit(Hit& hit) { tots(hit.col, hit.row) = hit.tot; }
  inline void set_hit(Hit&& hit) { tots(hit.col, hit.row) = hit.tot; }
  // Iterating
  inline void iterate_hits(const std::function<void(Hit hit)>& fn) const {
    for (size_t col = 0; col < ItkChip::nCol; col++) {
      for (size_t row = 0; row < ItkChip::nRow; row++) {
        uint16_t tot = get_hit(col, row);
        if (tot != ZERO_TOT) {
          fn(Hit(col, row, tot));
        }
      }
    }
  }
};

// Helper functions

// Overloaded in HitVec
inline int count_hits(const HitMap& hitmap);
inline double occupancy(const HitMap& hitmap);

}

#include "HitMap.ipp"
