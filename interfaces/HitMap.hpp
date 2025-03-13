#pragma once
#include <cstdlib>
#include <iostream>
#include <vector>
#include "interfaces/ItkChip.hpp"
#include "interfaces/Hit.hpp"
#include "interfaces/QCoreHit.hpp"
namespace itk::itkpix::endec {
namespace detail {

  /**
 * @class Map2D
 * @brief A class template for holdinga 2D hit map.
 *
 * This class provides a 2-dimensional hit map
 *
 * @tparam Cols Number of columns in the hit map.
 * @tparam Rows Number of rows in the hit map.
 * @tparam DataType Type of the data stored for each hit.
 */
template <size_t Cols = itk::itkpix::endec::ItkChip::nCol,
    size_t Rows = ItkChip::nRow, typename DataType = uint16_t>
class Map2D {
class Event;
 public:
 Map2D() = default;
  ~Map2D() = default;

  Map2D(const Map2D &other) : data_(other.data_) {}

  Map2D(Map2D &&other) noexcept : data_(std::move(other.data_)) {}

  Map2D &operator=(const Map2D &other) {
    if (this != &other) {
      data_ = other.data_;
    }
    return *this;
  }

  Map2D &operator=(Map2D &&other) noexcept {
    if (this != &other) {
      data_ = std::move(other.data_);
    }
    return *this;
  }

  const DataType &operator()(size_t col, size_t row) const { return data_[row * Cols + col]; };

  DataType &operator()(size_t col, size_t row) { return data_[row * Cols + col]; };

  bool operator==(const Map2D &other) const { return data_ == other.data_; }
  bool operator!=(const Map2D &other) const { return !(*this == other); }

  void start_event(uint16_t  tag) {}
  void end_event() {}
  void fill_all(DataType value) { std::fill(data_.begin(), data_.end(), value); }
  void clear() { fill_all(DataType(0)); }

  size_t hits() {
    size_t counts = 0;
    for(const auto &d: data_) if(d>0) counts++;
    return counts;
  }
  double occupancy() {
    return (hits()*100) / static_cast<double>(data_.size());
  }

 private:
  std::vector<DataType> data_{std::vector<DataType>(Rows * Cols, 0)};
};
using HitMapQcore = Map2D<itk::itkpix::endec::ItkChip::nCCol, itk::itkpix::endec::ItkChip::nQRow, uint64_t>;

}  // namespace detail

class HitVec; // need to declare because of circular dependency HitMap <=> HitVec

class HitMap2D : public detail::Map2D<itk::itkpix::endec::ItkChip::nCol, itk::itkpix::endec::ItkChip::nRow, uint16_t> {
public:
  HitMap2D() = default;
  HitMap2D(const HitVec& hit_vec);
  HitMap2D(const std::vector<QCoreHit>& qcore_vec);

  void add_hit(Hit hit);
  void add_hits(Hit *data, size_t n);

  // fulfill concept
  // clear implemented in base class
  uint32_t get_status();
  uint16_t get_hit(uint16_t col, uint16_t row);
  void set_hit(uint16_t col, uint16_t row, uint16_t tot);
  uint64_t get_qcore(uint16_t qcol, uint16_t qrow);
  void set_qcore(uint16_t qcol, uint16_t qrow, uint64_t qtot);
};

class HitSum2D : public detail::Map2D<itk::itkpix::endec::ItkChip::nCol, itk::itkpix::endec::ItkChip::nRow, int> {
public:
  using sum_t = int;

  void add_hit(uint16_t col, uint16_t row);
  sum_t get_sum(uint16_t col, uint16_t row);
  void add_qcore(uint16_t col, uint16_t row, uint16_t hitmap);
  uint32_t get_status();
};

using HitMap = HitMap2D;
using HitMapQcore = HitSum2D;
}  // namespace itk::data
